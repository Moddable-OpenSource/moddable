/*
 * Copyright (c) 2026  Moddable Tech, Inc.
 *
 *   This file is part of the Moddable SDK Runtime.
 *
 *   The Moddable SDK Runtime is free software: you can redistribute it and/or modify
 *   it under the terms of the GNU Lesser General Public License as published by
 *   the Free Software Foundation, either version 3 of the License, or
 *   (at your option) any later version.
 *
 *   The Moddable SDK Runtime is distributed in the hope that it will be useful,
 *   but WITHOUT ANY WARRANTY; without even the implied warranty of
 *   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *   GNU Lesser General Public License for more details.
 *
 *   You should have received a copy of the GNU Lesser General Public License
 *   along with the Moddable SDK Runtime.  If not, see <http://www.gnu.org/licenses/>.
 *
 */

/*
	Series 2 application UART. USART0 is the debug console. This part has
	no USART1. EUSART0 is the EM2 instance: its FIFO accepts bytes, but an
	HF UART does not shift them out. The port is EUSART1. SPI uses that
	same instance when serial has not claimed it. EUSART1 is clocked from
	EM01GRPCCLK. Select that branch, then enable cmuClock_EUSART1.

	TX is polled. Series 2 TX-level interrupts stay pending while the FIFO
	has space, which is how the debug console stalled. RX is the FIFO IRQ.
 */

#include "xsmc.h"
#include "xsHost.h"
#include "mc.xs.h"
#include "builtinCommon.h"

#include "em_cmu.h"
#include "em_eusart.h"
#include "em_gpio.h"
#include "geckoPins.h"

#define kInvalidPin (-1)
#define kRxBytes 256
#define kRxMask (kRxBytes - 1)
#define kSerialIndex 1
#define kSerialEusart EUSART1
#define kSerialIrq EUSART1_RX_IRQn
#define kSerialClock cmuClock_EUSART1

typedef struct SerialRecord SerialRecord;
typedef struct SerialRecord *Serial;

struct SerialRecord {
	xsSlot			obj;
	uint8_t			format;
	uint8_t			closed;
	uint8_t			posted;
	uint8_t			readablePending;
	uint8_t			writablePending;
	volatile uint8_t useCount;
	int				transmit;
	int				receive;
	xsMachine		*the;
	xsSlot			*onReadable;
	xsSlot			*onWritable;
	volatile uint16_t head;
	volatile uint16_t tail;
	uint8_t			rx[kRxBytes];
};

static Serial gSerial;
static uint8_t gInDeliver;

static void serialDeliver(void *the, void *refcon, uint8_t *message, uint16_t messageLength);
static void xs_serial_mark(xsMachine *the, void *it, xsMarkRoot markRoot);

static const xsHostHooks ICACHE_RODATA_ATTR xsSerialHooks = {
	xs_serial_destructor,
	xs_serial_mark,
	NULL
};

static uint32_t eusartRoute(int pin, uint32_t portShift, uint32_t pinShift)
{
	return ((uint32_t)geckoPort(pin) << portShift) | ((uint32_t)geckoIndex(pin) << pinShift);
}

static int rxCount(Serial serial)
{
	return (serial->tail - serial->head) & kRxMask;
}

static void serialRelease(Serial serial)
{
	if (serial->closed)
		return;
	serial->closed = 1;

	NVIC_DisableIRQ(kSerialIrq);
	EUSART_IntDisable(kSerialEusart, EUSART_IEN_RXFL);
	EUSART_Reset(kSerialEusart);
	GPIO->EUSARTROUTE[kSerialIndex].ROUTEEN = _GPIO_EUSART_ROUTEEN_RESETVALUE;
	GPIO->EUSARTROUTE[kSerialIndex].TXROUTE = _GPIO_EUSART_TXROUTE_RESETVALUE;
	GPIO->EUSARTROUTE[kSerialIndex].RXROUTE = _GPIO_EUSART_RXROUTE_RESETVALUE;
	CMU_ClockEnable(kSerialClock, false);
	geckoReleaseEusart(kSerialIndex);

	if (kInvalidPin != serial->transmit)
		builtinFreePin(serial->transmit);
	if (kInvalidPin != serial->receive)
		builtinFreePin(serial->receive);

	if (gSerial == serial)
		gSerial = NULL;
}

void EUSART1_RX_IRQHandler(void)
{
	Serial serial = gSerial;
	uint32_t flags = EUSART_IntGet(kSerialEusart);

	/* RXFL stays set until it is cleared. Leaving it set retriggers
	   the interrupt and the run loop never runs. */
	EUSART_IntClear(kSerialEusart, flags);
	if (!serial || serial->closed || (0 == (flags & EUSART_IF_RXFL)))
		return;

	while (kSerialEusart->STATUS & EUSART_STATUS_RXFL) {
		uint8_t byte = (uint8_t)kSerialEusart->RXDATA;
		uint16_t next = (serial->tail + 1) & kRxMask;

		if (next != serial->head) {
			serial->rx[serial->tail] = byte;
			serial->tail = next;
		}
	}

	if (serial->onReadable && rxCount(serial))
		serial->readablePending = 1;
	if (serial->readablePending && !serial->posted) {
		serial->posted = 1;
		serial->useCount++;
		if (modMessagePostToMachineFromPool(serial->the, serialDeliver, serial)) {
			serial->posted = 0;
			serial->useCount--;
		}
	}
}

void xs_serial_constructor(xsMachine *the)
{
	Serial serial;
	int baud, port = 0;
	int transmit = kInvalidPin, receive = kInvalidPin;
	uint8_t format;
	EUSART_UartInit_TypeDef init = EUSART_UART_INIT_DEFAULT_HF;
	EUSART_Enable_TypeDef enable = eusartDisable;
	xsSlot *onReadable, *onWritable;

	xsmcVars(1);

	if (xsmcGet(xsVar(0), xsArg(0), xsID_transmit)) {
		transmit = builtinGetPin(the, &xsVar(0));
		if (!builtinIsPinFree(transmit))
			xsUnknownError("in use");
	}
	if (xsmcGet(xsVar(0), xsArg(0), xsID_receive)) {
		receive = builtinGetPin(the, &xsVar(0));
		if (!builtinIsPinFree(receive))
			xsUnknownError("in use");
	}
	else if (kInvalidPin == transmit)
		xsUnknownError("invalid");

	if (xsmcGet(xsVar(0), xsArg(0), xsID_port)) {
		port = builtinGetSignedInteger(the, &xsVar(0));
		if (0 != port)
			xsRangeError("invalid port");
	}

	if (!xsmcGet(xsVar(0), xsArg(0), xsID_baud))
		xsUnknownError("baud required");
	baud = xsmcToInteger(xsVar(0));
	if ((baud <= 0) || (baud > 2000000))
		xsRangeError("invalid baud");

	if (gSerial)
		xsRangeError("port in use");
	if (geckoEusartClaimed(kSerialIndex))
		xsRangeError("port in use");

	onReadable = builtinGetCallback(the, xsID_onReadable);
	onWritable = builtinGetCallback(the, xsID_onWritable);

	builtinInitializeTarget(the);
	format = builtinInitializeFormat(the, kIOFormatBuffer);
	if ((kIOFormatNumber != format) && (kIOFormatBuffer != format))
		xsRangeError("invalid format");

	serial = c_calloc(1, sizeof(SerialRecord));
	if (!serial)
		xsRangeError("no memory");

	serial->obj = xsThis;
	serial->format = format;
	serial->transmit = transmit;
	serial->receive = receive;
	serial->useCount = 1;
	serial->the = the;
	if ((kInvalidPin != receive) && onReadable)
		serial->onReadable = onReadable;
	if ((kInvalidPin != transmit) && onWritable)
		serial->onWritable = onWritable;

	CMU_ClockSelectSet(cmuClock_EM01GRPCCLK, cmuSelect_HFRCODPLL);
	CMU_ClockEnable(kSerialClock, true);
	CMU_ClockEnable(cmuClock_GPIO, true);

	if (kInvalidPin != transmit)
		enable = (kInvalidPin != receive) ? eusartEnable : eusartEnableTx;
	else
		enable = eusartEnableRx;

	init.baudrate = (uint32_t)baud;
	init.enable = enable;
	EUSART_UartInitHf(kSerialEusart, &init);

	/* Route after the UART is enabled. EUSART_UartInitHf resets the
	   peripheral, and a route programmed before that does not drive the pin. */
	if (kInvalidPin != transmit) {
		GPIO_PinModeSet((GPIO_Port_TypeDef)geckoPort(transmit), geckoIndex(transmit), gpioModePushPull, 1);
		GPIO->EUSARTROUTE[kSerialIndex].TXROUTE = eusartRoute(transmit, _GPIO_EUSART_TXROUTE_PORT_SHIFT, _GPIO_EUSART_TXROUTE_PIN_SHIFT);
		GPIO->EUSARTROUTE[kSerialIndex].ROUTEEN |= GPIO_EUSART_ROUTEEN_TXPEN;
	}
	if (kInvalidPin != receive) {
		GPIO_PinModeSet((GPIO_Port_TypeDef)geckoPort(receive), geckoIndex(receive), gpioModeInputPull, 1);
		GPIO->EUSARTROUTE[kSerialIndex].RXROUTE = eusartRoute(receive, _GPIO_EUSART_RXROUTE_PORT_SHIFT, _GPIO_EUSART_RXROUTE_PIN_SHIFT);
		GPIO->EUSARTROUTE[kSerialIndex].ROUTEEN |= GPIO_EUSART_ROUTEEN_RXPEN;
	}
	geckoClaimEusart(kSerialIndex);

	gSerial = serial;
	xsmcSetHostData(xsThis, serial);
	xsSetHostHooks(xsThis, (xsHostHooks *)&xsSerialHooks);
	xsRemember(serial->obj);

	if (kInvalidPin != transmit)
		builtinUsePin(transmit);
	if (kInvalidPin != receive)
		builtinUsePin(receive);

	if (kInvalidPin != receive) {
		EUSART_IntClear(kSerialEusart, _EUSART_IF_MASK);
		NVIC_SetPriority(kSerialIrq, 6);
		NVIC_ClearPendingIRQ(kSerialIrq);
		NVIC_EnableIRQ(kSerialIrq);
		EUSART_IntEnable(kSerialEusart, EUSART_IEN_RXFL);
	}

	if (serial->onWritable) {
		serial->writablePending = 1;
		serial->posted = 1;
		serial->useCount++;
		if (modMessagePostToMachine(the, NULL, 0, serialDeliver, serial)) {
			serial->posted = 0;
			serial->writablePending = 0;
			serial->useCount--;
		}
	}
}

void xs_serial_destructor(void *data)
{
	Serial serial = data;

	if (!serial)
		return;

	serialRelease(serial);
	if ((0 == --serial->useCount) && !gInDeliver)
		c_free(serial);
}

void xs_serial_close(xsMachine *the)
{
	Serial serial = xsmcGetHostData(xsThis);

	if (serial && xsmcGetHostDataValidate(xsThis, (void *)&xsSerialHooks)) {
		xsForget(serial->obj);
		xs_serial_destructor(serial);
		xsmcSetHostData(xsThis, NULL);
		xsmcSetHostDestructor(xsThis, NULL);
	}
}

void xs_serial_get_format(xsMachine *the)
{
	Serial serial = xsmcGetHostDataValidate(xsThis, (void *)&xsSerialHooks);
	builtinGetFormat(the, serial->format);
}

void xs_serial_set_format(xsMachine *the)
{
	Serial serial = xsmcGetHostDataValidate(xsThis, (void *)&xsSerialHooks);
	uint8_t format = builtinSetFormat(the);

	if ((kIOFormatNumber != format) && (kIOFormatBuffer != format))
		xsRangeError("invalid format");
	serial->format = format;
}

void xs_serial_read(xsMachine *the)
{
	Serial serial = xsmcGetHostDataValidate(xsThis, (void *)&xsSerialHooks);
	int available = rxCount(serial);

	if (kInvalidPin == serial->receive)
		xsUnknownError("invalid");

	if (kIOFormatNumber == serial->format) {
		if (0 == available)
			xsUnknownError("no data");
		xsmcSetInteger(xsResult, serial->rx[serial->head]);
		serial->head = (serial->head + 1) & kRxMask;
		return;
	}

	{
		uint8_t *buffer;
		int requested;
		xsUnsignedValue byteLength;
		uint8_t allocate = 1;

		if (0 == xsmcArgc)
			requested = available;
		else if (xsReferenceType == xsmcTypeOf(xsArg(0))) {
			xsResult = xsArg(0);
			xsmcGetBufferWritable(xsResult, (void **)&buffer, &byteLength);
			requested = (int)byteLength;
			allocate = 0;
		}
		else
			requested = xsmcToInteger(xsArg(0));

		if ((requested <= 0) || (requested > available))
			xsUnknownError("invalid");

		if (allocate)
			buffer = xsmcSetArrayBuffer(xsResult, NULL, requested);

		while (requested--) {
			*buffer++ = serial->rx[serial->head];
			serial->head = (serial->head + 1) & kRxMask;
		}
	}
}

void xs_serial_write(xsMachine *the)
{
	Serial serial = xsmcGetHostDataValidate(xsThis, (void *)&xsSerialHooks);

	if (kInvalidPin == serial->transmit)
		xsUnknownError("invalid");

	if (kIOFormatNumber == serial->format)
		EUSART_Tx(kSerialEusart, (uint8_t)xsmcToInteger(xsArg(0)));
	else {
		uint8_t *buffer;
		xsUnsignedValue requested;

		xsmcGetBufferReadable(xsArg(0), (void **)&buffer, &requested);
		while (requested--)
			EUSART_Tx(kSerialEusart, *buffer++);
	}
}

static void serialDeliver(void *theIn, void *refcon, uint8_t *message, uint16_t messageLength)
{
	xsMachine *the = theIn;
	Serial serial = refcon;
	int count;

	(void)message;
	(void)messageLength;

	serial->posted = 0;
	if (0 == --serial->useCount) {
		c_free(serial);
		return;
	}
	if (serial->closed)
		return;

	gInDeliver = 1;
	if (serial->readablePending && serial->onReadable) {
		serial->readablePending = 0;
		count = rxCount(serial);
		if (count) {
			xsBeginHost(the);
				xsmcSetInteger(xsResult, count);
				xsCallFunction1(xsReference(serial->onReadable), serial->obj, xsResult);
			xsEndHost(the);
		}
	}

	if (!serial->closed && serial->writablePending && serial->onWritable) {
		serial->writablePending = 0;
		xsBeginHost(the);
			xsmcSetInteger(xsResult, 64);
			xsCallFunction1(xsReference(serial->onWritable), serial->obj, xsResult);
		xsEndHost(the);
	}
	gInDeliver = 0;

	if (serial->closed && (0 == serial->useCount))
		c_free(serial);
}

static void xs_serial_mark(xsMachine *the, void *it, xsMarkRoot markRoot)
{
	Serial serial = it;

	if (serial->onReadable)
		(*markRoot)(the, serial->onReadable);
	if (serial->onWritable)
		(*markRoot)(the, serial->onWritable);
}
