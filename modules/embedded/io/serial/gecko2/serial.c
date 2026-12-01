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
	Series 2 application UART. USART0 is the debug console. The port
	property is the EUSART number, 1 by default. EUSART0 is the EM2
	instance: its FIFO accepts bytes, but an HF UART does not shift them
	out, so it is not a port. MG24 has EUSART1; MG26 adds EUSART2 and
	EUSART3. SPI takes the first EUSART that serial has not claimed.
	EUSART1 and later are clocked from EM01GRPCCLK. Select that branch,
	then enable the instance's clock.

	TX is a ring the TX FIFO-level interrupt drains. That interrupt stays
	pending while the FIFO has space (how the debug console stalled), so it is
	enabled only while the ring holds data. RX is the FIFO IRQ.
 */

#include "xsmc.h"
#include "xsHost.h"
#include "mc.xs.h"
#include "mc.defines.h"
#include "builtinCommon.h"

#include "em_cmu.h"
#include "em_eusart.h"
#include "em_gpio.h"
#include "geckoPins.h"

#define kInvalidPin (-1)
// defines.serial.rx.bufsize and defines.serial.tx.bufsize, as on Zephyr. Each a power of two.
#ifndef MODDEF_SERIAL_RX_BUFSIZE
	#define MODDEF_SERIAL_RX_BUFSIZE (256)
#endif
#ifndef MODDEF_SERIAL_TX_BUFSIZE
	#define MODDEF_SERIAL_TX_BUFSIZE (256)
#endif
#define kRxBytes (MODDEF_SERIAL_RX_BUFSIZE)
#define kRxMask (kRxBytes - 1)
#define kTxBytes (MODDEF_SERIAL_TX_BUFSIZE)
#define kTxMask (kTxBytes - 1)
#if (kRxBytes & kRxMask) || (kTxBytes & kTxMask) || (kRxBytes > 32768) || (kTxBytes > 32768)
	#error "serial bufsize must be a power of two, at most 32768"
#endif
#define kDefaultPort 1

typedef struct {
	EUSART_TypeDef		*eusart;
	CMU_Clock_TypeDef	clock;
	IRQn_Type			rxIrq;
	IRQn_Type			txIrq;
} SerialPortRecord;

static const SerialPortRecord gPorts[EUSART_COUNT] = {
	{0},		// EUSART0: not a port
	{EUSART1, cmuClock_EUSART1, EUSART1_RX_IRQn, EUSART1_TX_IRQn},
#if EUSART_COUNT > 2
	{EUSART2, cmuClock_EUSART2, EUSART2_RX_IRQn, EUSART2_TX_IRQn},
#endif
#if EUSART_COUNT > 3
	{EUSART3, cmuClock_EUSART3, EUSART3_RX_IRQn, EUSART3_TX_IRQn},
#endif
};

typedef struct SerialRecord SerialRecord;
typedef struct SerialRecord *Serial;

struct SerialRecord {
	xsSlot			obj;
	uint8_t			port;
	uint8_t			format;
	uint8_t			closed;
	volatile uint8_t posted;
	uint8_t			txNotify;
	volatile uint8_t isReadable;
	volatile uint8_t isWritable;
	volatile uint8_t useCount;
	int				transmit;
	int				receive;
	xsMachine		*the;
	xsSlot			*onReadable;
	xsSlot			*onWritable;
	volatile uint16_t head;
	volatile uint16_t tail;
	volatile uint16_t txHead;
	volatile uint16_t txTail;
	uint8_t			rx[kRxBytes];
	uint8_t			tx[kTxBytes];
};

static Serial gSerial[EUSART_COUNT];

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

static int txCount(Serial serial)
{
	return (serial->txTail - serial->txHead) & kTxMask;
}

static int txFree(Serial serial)
{
	return kTxBytes - 1 - txCount(serial);
}

// RX and TX interrupts share one priority, so they never nest. A post from the constructor that races the RX interrupt posts twice, which is harmless.
static void serialPost(Serial serial)
{
	if (serial->posted)
		return;
	serial->posted = 1;
	__atomic_add_fetch(&serial->useCount, 1, __ATOMIC_SEQ_CST);
	if (modMessagePostToMachineFromPool(serial->the, serialDeliver, serial)) {
		serial->posted = 0;
		__atomic_sub_fetch(&serial->useCount, 1, __ATOMIC_SEQ_CST);
	}
}

static void serialRelease(Serial serial)
{
	if (serial->closed)
		return;
	/* Disable the interrupts before setting closed. An RX interrupt that sees
	   closed returns without draining the FIFO, and RXFL retriggers forever. */
	const SerialPortRecord *hw = &gPorts[serial->port];
	NVIC_DisableIRQ(hw->rxIrq);
	NVIC_DisableIRQ(hw->txIrq);
	serial->closed = 1;
	serial->isReadable = serial->isWritable = 0;

	EUSART_IntDisable(hw->eusart, EUSART_IEN_RXFL | EUSART_IEN_TXFL);
	EUSART_Reset(hw->eusart);
	GPIO->EUSARTROUTE[serial->port].ROUTEEN = _GPIO_EUSART_ROUTEEN_RESETVALUE;
	GPIO->EUSARTROUTE[serial->port].TXROUTE = _GPIO_EUSART_TXROUTE_RESETVALUE;
	GPIO->EUSARTROUTE[serial->port].RXROUTE = _GPIO_EUSART_RXROUTE_RESETVALUE;
	CMU_ClockEnable(hw->clock, false);
	geckoReleaseEusart(serial->port);

	if (kInvalidPin != serial->transmit)
		builtinFreePin(serial->transmit);
	if (kInvalidPin != serial->receive)
		builtinFreePin(serial->receive);

	if (gSerial[serial->port] == serial)
		gSerial[serial->port] = NULL;
}

static void serialRxIRQ(uint8_t port)
{
	Serial serial = gSerial[port];
	EUSART_TypeDef *eusart = gPorts[port].eusart;
	uint32_t flags = EUSART_IntGet(eusart);

	/* RXFL stays set until it is cleared. Leaving it set retriggers
	   the interrupt and the run loop never runs. */
	EUSART_IntClear(eusart, flags);
	if (!serial || serial->closed || (0 == (flags & EUSART_IF_RXFL)))
		return;

	while (eusart->STATUS & EUSART_STATUS_RXFL) {
		uint8_t byte = (uint8_t)eusart->RXDATA;
		uint16_t next = (serial->tail + 1) & kRxMask;

		if (next != serial->head) {
			serial->rx[serial->tail] = byte;
			serial->tail = next;
		}
	}

	if (serial->onReadable && rxCount(serial)) {
		serial->isReadable = 1;
		serialPost(serial);
	}
}

static void serialTxIRQ(uint8_t port)
{
	Serial serial = gSerial[port];
	EUSART_TypeDef *eusart = gPorts[port].eusart;

	EUSART_IntClear(eusart, EUSART_IF_TXFL);
	if (!serial || serial->closed) {
		EUSART_IntDisable(eusart, EUSART_IEN_TXFL);
		return;
	}

	while ((serial->txHead != serial->txTail) && (eusart->STATUS & EUSART_STATUS_TXFL)) {		// TXFL: the FIFO has room
		eusart->TXDATA = serial->tx[serial->txHead];
		serial->txHead = (serial->txHead + 1) & kTxMask;
	}
	if (serial->txHead == serial->txTail)
		EUSART_IntDisable(eusart, EUSART_IEN_TXFL);

	if (serial->txNotify && (txCount(serial) <= (kTxBytes / 2))) {
		serial->txNotify = 0;
		serial->isWritable = 1;
		serialPost(serial);
	}
}

void EUSART1_RX_IRQHandler(void) { serialRxIRQ(1); }
void EUSART1_TX_IRQHandler(void) { serialTxIRQ(1); }
#if EUSART_COUNT > 2
void EUSART2_RX_IRQHandler(void) { serialRxIRQ(2); }
void EUSART2_TX_IRQHandler(void) { serialTxIRQ(2); }
#endif
#if EUSART_COUNT > 3
void EUSART3_RX_IRQHandler(void) { serialRxIRQ(3); }
void EUSART3_TX_IRQHandler(void) { serialTxIRQ(3); }
#endif

void xs_serial_constructor(xsMachine *the)
{
	Serial serial;
	int baud, port = kDefaultPort;
	const SerialPortRecord *hw;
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
		if ((port < 1) || (port >= EUSART_COUNT))
			xsRangeError("invalid port");
	}
	hw = &gPorts[port];

	if (!xsmcGet(xsVar(0), xsArg(0), xsID_baud))
		xsUnknownError("baud required");
	baud = xsmcToInteger(xsVar(0));
	if ((baud <= 0) || (baud > 2000000))
		xsRangeError("invalid baud");

	if (geckoEusartClaimed(port))		// also held by SPI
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
	serial->port = (uint8_t)port;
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
	CMU_ClockEnable(hw->clock, true);
	CMU_ClockEnable(cmuClock_GPIO, true);

	if (kInvalidPin != transmit)
		enable = (kInvalidPin != receive) ? eusartEnable : eusartEnableTx;
	else
		enable = eusartEnableRx;

	init.baudrate = (uint32_t)baud;
	init.enable = enable;
	EUSART_UartInitHf(hw->eusart, &init);

	/* Route after the UART is enabled. EUSART_UartInitHf resets the
	   peripheral, and a route programmed before that does not drive the pin. */
	if (kInvalidPin != transmit) {
		GPIO_PinModeSet((GPIO_Port_TypeDef)geckoPort(transmit), geckoIndex(transmit), gpioModePushPull, 1);
		GPIO->EUSARTROUTE[port].TXROUTE = eusartRoute(transmit, _GPIO_EUSART_TXROUTE_PORT_SHIFT, _GPIO_EUSART_TXROUTE_PIN_SHIFT);
		GPIO->EUSARTROUTE[port].ROUTEEN |= GPIO_EUSART_ROUTEEN_TXPEN;
	}
	if (kInvalidPin != receive) {
		GPIO_PinModeSet((GPIO_Port_TypeDef)geckoPort(receive), geckoIndex(receive), gpioModeInputPull, 1);
		GPIO->EUSARTROUTE[port].RXROUTE = eusartRoute(receive, _GPIO_EUSART_RXROUTE_PORT_SHIFT, _GPIO_EUSART_RXROUTE_PIN_SHIFT);
		GPIO->EUSARTROUTE[port].ROUTEEN |= GPIO_EUSART_ROUTEEN_RXPEN;
	}
	geckoClaimEusart(port);

	gSerial[port] = serial;
	xsmcSetHostData(xsThis, serial);
	xsSetHostHooks(xsThis, (xsHostHooks *)&xsSerialHooks);
	xsRemember(serial->obj);

	if (kInvalidPin != transmit)
		builtinUsePin(transmit);
	if (kInvalidPin != receive)
		builtinUsePin(receive);

	EUSART_IntClear(hw->eusart, _EUSART_IF_MASK);
	if (kInvalidPin != receive) {
		NVIC_SetPriority(hw->rxIrq, 6);
		NVIC_ClearPendingIRQ(hw->rxIrq);
		NVIC_EnableIRQ(hw->rxIrq);
		EUSART_IntEnable(hw->eusart, EUSART_IEN_RXFL);
	}
	if (kInvalidPin != transmit) {			// EUSART_IEN_TXFL is enabled by write
		NVIC_SetPriority(hw->txIrq, 6);
		NVIC_ClearPendingIRQ(hw->txIrq);
		NVIC_EnableIRQ(hw->txIrq);
	}

	if (serial->onWritable) {
		serial->isWritable = 1;
		serialPost(serial);
	}
}

void xs_serial_destructor(void *data)
{
	Serial serial = data;

	if (!serial)
		return;

	serialRelease(serial);
	if (0 == __atomic_sub_fetch(&serial->useCount, 1, __ATOMIC_SEQ_CST))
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

// 10.9.2: undefined when no data is available. A count or buffer larger than what is available reads what is available.
void xs_serial_read(xsMachine *the)
{
	Serial serial = xsmcGetHostDataValidate(xsThis, (void *)&xsSerialHooks);
	int available = rxCount(serial);

	if (kInvalidPin == serial->receive)
		xsUnknownError("write-only");
	if (0 == available)
		return;

	if (kIOFormatNumber == serial->format) {
		xsmcSetInteger(xsResult, serial->rx[serial->head]);
		serial->head = (serial->head + 1) & kRxMask;
		return;
	}

	{
		uint8_t *buffer;
		int requested;
		xsUnsignedValue byteLength;

		if (0 == xsmcArgc)
			requested = available;
		else if (xsReferenceType == xsmcTypeOf(xsArg(0))) {
			xsmcGetBufferWritable(xsArg(0), (void **)&buffer, &byteLength);
			requested = (byteLength < (xsUnsignedValue)available) ? (int)byteLength : available;
			xsmcSetInteger(xsResult, requested);
		}
		else {
			requested = xsmcToInteger(xsArg(0));
			if (requested <= 0)
				xsRangeError("invalid byteLength");
			if (requested > available)
				requested = available;
			buffer = xsmcSetArrayBuffer(xsResult, NULL, requested);
		}

		while (requested--) {
			*buffer++ = serial->rx[serial->head];
			serial->head = (serial->head + 1) & kRxMask;
		}
	}
}

void xs_serial_write(xsMachine *the)
{
	Serial serial = xsmcGetHostDataValidate(xsThis, (void *)&xsSerialHooks);
	modCriticalSectionDeclare;
	uint8_t byte, *buffer;
	xsUnsignedValue requested;

	if (kInvalidPin == serial->transmit)
		xsUnknownError("read-only");

	if (kIOFormatNumber == serial->format) {
		byte = (uint8_t)xsmcToInteger(xsArg(0));
		buffer = &byte;
		requested = 1;
	}
	else {
		xsmcGetBufferReadable(xsArg(0), (void **)&buffer, &requested);
		if (!requested)
			return;
	}
	if (requested > (xsUnsignedValue)txFree(serial))
		xsUnknownError("output full");

	uint16_t tail = serial->txTail;
	while (requested--) {
		serial->tx[tail] = *buffer++;
		tail = (tail + 1) & kTxMask;
	}

	modCriticalSectionBegin();
	serial->txTail = tail;
	if (serial->onWritable)
		serial->txNotify = 1;
	EUSART_IntEnable(gPorts[serial->port].eusart, EUSART_IEN_TXFL);
	modCriticalSectionEnd();
}

static void serialDeliver(void *theIn, void *refcon, uint8_t * /* message */, uint16_t /* messageLength */)
{
	xsMachine *the = theIn;
	Serial serial = refcon;

	serial->posted = 0;

	uint8_t isWritable = __atomic_exchange_n(&serial->isWritable, 0, __ATOMIC_SEQ_CST);
	int count = txFree(serial);
	if (isWritable && count) {
		xsBeginHost(the);
			xsmcSetInteger(xsResult, count);
			xsCallFunction1(xsReference(serial->onWritable), serial->obj, xsResult);
		xsEndHost(the);
	}

	uint8_t isReadable = __atomic_exchange_n(&serial->isReadable, 0, __ATOMIC_SEQ_CST);
	count = rxCount(serial);
	if (isReadable && count) {
		xsBeginHost(the);
			xsmcSetInteger(xsResult, count);
			xsCallFunction1(xsReference(serial->onReadable), serial->obj, xsResult);
		xsEndHost(the);
	}

	if (0 == __atomic_sub_fetch(&serial->useCount, 1, __ATOMIC_SEQ_CST))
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
