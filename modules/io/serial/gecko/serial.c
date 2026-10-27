/*
 * Copyright (c) 2019-2026  Moddable Tech, Inc.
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

#include "xsmc.h"
#include "xsHost.h"
#include "mc.xs.h"
#include "builtinCommon.h"

#include "em_cmu.h"
#include "em_gpio.h"
#include "em_usart.h"
#include "geckoPins.h"

#define kNoPin		(-1)
#define kRxBytes	128

typedef struct SerialRecord SerialRecord;
typedef SerialRecord *Serial;

struct SerialRecord {
	xsSlot		obj;
	USART_TypeDef *usart;
	uint32_t	transmit;
	uint32_t	receive;
	uint8_t		index;
	uint8_t		format;
	uint8_t		useCount;
	uint8_t		posted;
	uint8_t		rx[kRxBytes];
	uint8_t		rxRead;
	uint8_t		rxCount;
	xsMachine	*the;
	xsSlot		*onReadable;
};

static Serial gSerial[4];

static void serialDeliver(void *the, void *refcon, uint8_t *message, uint16_t messageLength);
static void serialOnRx(uint8_t index);

static void serialPush(Serial serial, uint8_t byte)
{
	if (serial->rxCount >= kRxBytes)
		return;
	serial->rx[(serial->rxRead + serial->rxCount) % kRxBytes] = byte;
	serial->rxCount++;
	if (serial->onReadable && !serial->posted) {
		if (0 == modMessagePostToMachineFromPool(serial->the, serialDeliver, serial)) {
			serial->posted = 1;
			__atomic_add_fetch(&serial->useCount, 1, __ATOMIC_SEQ_CST);
		}
	}
}

static void serialOnRx(uint8_t index)
{
	Serial serial = gSerial[index];
	USART_TypeDef *usart;

	if (!serial)
		return;
	usart = serial->usart;
	while (usart->STATUS & USART_STATUS_RXDATAV)
		serialPush(serial, (uint8_t)USART_Rx(usart));
	USART_IntClear(usart, USART_IF_RXDATAV);
}

#if !mxDebug
void USART0_RX_IRQHandler(void) { serialOnRx(0); }
#endif
void USART1_RX_IRQHandler(void) { serialOnRx(1); }
#if USART_COUNT > 2
void USART2_RX_IRQHandler(void) { serialOnRx(2); }
#endif
#if USART_COUNT > 3
void USART3_RX_IRQHandler(void) { serialOnRx(3); }
#endif

static uint8_t serialPull(Serial serial)
{
	uint8_t byte = serial->rx[serial->rxRead];
	serial->rxRead = (serial->rxRead + 1) % kRxBytes;
	serial->rxCount--;
	return byte;
}

void xs_serial_constructor(xsMachine *the)
{
	Serial serial;
	int baud, tx = kNoPin, rx = kNoPin;
	uint8_t format;
	xsSlot *onReadable;
	GeckoUsartRoute route;
	int result;

	xsmcVars(1);

	if (builtinGetCallback(the, xsID_onWritable))
		xsUnknownError("onWritable unimplemented");

	if (xsmcGet(xsVar(0), xsArg(0), xsID_transmit)) {
		tx = (int)builtinGetPin(the, &xsVar(0));
		if (!builtinIsPinFree(tx))
			xsUnknownError("in use");
	}
	if (xsmcGet(xsVar(0), xsArg(0), xsID_receive)) {
		rx = (int)builtinGetPin(the, &xsVar(0));
		if (!builtinIsPinFree(rx) || ((tx != kNoPin) && (rx == tx)))
			xsUnknownError("in use");
	}
	if ((kNoPin == tx) && (kNoPin == rx))
		xsUnknownError("invalid");

	if (!xsmcGet(xsVar(0), xsArg(0), xsID_baud))
		xsUnknownError("baud required");
	baud = xsmcToInteger(xsVar(0));
	if ((baud <= 0) || (baud > 8000000))
		xsRangeError("invalid baud");

	onReadable = builtinGetCallback(the, xsID_onReadable);
	builtinInitializeTarget(the);
	format = builtinInitializeFormat(the, kIOFormatBuffer);
	if ((kIOFormatNumber != format) && (kIOFormatBuffer != format))
		xsRangeError("invalid format");

	result = geckoRouteUsart(tx, rx, kNoPin, &route);
	if (-2 == result)
		xsUnknownError("in use");
	if (result)
		xsUnknownError("no route");

	serial = c_calloc(1, sizeof(SerialRecord));
	if (!serial)
		xsRangeError("no memory");

	serial->obj = xsThis;
	serial->usart = route.regs;
	serial->transmit = (uint32_t)tx;
	serial->receive = (uint32_t)rx;
	serial->index = route.index;
	serial->format = format;
	serial->useCount = 1;
	serial->the = the;
	serial->onReadable = onReadable;
	xsRemember(serial->obj);
	xsmcSetHostData(xsThis, serial);

	{
		USART_InitAsync_TypeDef init = USART_INITASYNC_DEFAULT;
		init.enable = usartDisable;
		init.baudrate = (uint32_t)baud;
		CMU_ClockEnable(route.clock, true);
		USART_InitAsync(route.regs, &init);
	}

	route.regs->ROUTEPEN = 0;
	route.regs->ROUTELOC0 &= ~(_USART_ROUTELOC0_TXLOC_MASK | _USART_ROUTELOC0_RXLOC_MASK);
	if (kNoPin != tx) {
		GPIO_PinModeSet((GPIO_Port_TypeDef)geckoPort(tx), geckoIndex(tx), gpioModePushPull, 1);
		route.regs->ROUTEPEN |= USART_ROUTEPEN_TXPEN;
		route.regs->ROUTELOC0 |= ((uint32_t)route.txLoc << _USART_ROUTELOC0_TXLOC_SHIFT);
		builtinUsePin(tx);
	}
	if (kNoPin != rx) {
		GPIO_PinModeSet((GPIO_Port_TypeDef)geckoPort(rx), geckoIndex(rx), gpioModeInput, 0);
		route.regs->ROUTEPEN |= USART_ROUTEPEN_RXPEN;
		route.regs->ROUTELOC0 |= ((uint32_t)route.rxLoc << _USART_ROUTELOC0_RXLOC_SHIFT);
		builtinUsePin(rx);
		USART_IntClear(route.regs, _USART_IF_MASK);
		USART_IntEnable(route.regs, USART_IF_RXDATAV);
		NVIC_ClearPendingIRQ(route.rxIrq);
		NVIC_EnableIRQ(route.rxIrq);
	}

	USART_Enable(route.regs, usartEnable);
	geckoClaimUsart(route.index);
	gSerial[route.index] = serial;
}

void xs_serial_destructor(void *data)
{
	Serial serial = data;
	if (!serial)
		return;

	if (serial->usart) {
		USART_IntDisable(serial->usart, _USART_IF_MASK);
		USART_Reset(serial->usart);
		gSerial[serial->index] = NULL;
		geckoReleaseUsart(serial->index);
	}
	if (kNoPin != (int)serial->transmit)
		builtinFreePin(serial->transmit);
	if (kNoPin != (int)serial->receive)
		builtinFreePin(serial->receive);

	if (0 == __atomic_sub_fetch(&serial->useCount, 1, __ATOMIC_SEQ_CST))
		c_free(serial);
}

void xs_serial_close(xsMachine *the)
{
	Serial serial = xsmcGetHostData(xsThis);
	if (serial && xsmcGetHostDataValidate(xsThis, xs_serial_destructor)) {
		xsForget(serial->obj);
		xs_serial_destructor(serial);
		xsmcSetHostData(xsThis, NULL);
		xsmcSetHostDestructor(xsThis, NULL);
	}
}

void xs_serial_get_format(xsMachine *the)
{
	Serial serial = xsmcGetHostDataValidate(xsThis, xs_serial_destructor);
	builtinGetFormat(the, serial->format);
}

void xs_serial_set_format(xsMachine *the)
{
	Serial serial = xsmcGetHostDataValidate(xsThis, xs_serial_destructor);
	uint8_t format = builtinSetFormat(the);
	if ((kIOFormatNumber != format) && (kIOFormatBuffer != format))
		xsRangeError("unimplemented");
	serial->format = format;
}

void xs_serial_read(xsMachine *the)
{
	Serial serial = xsmcGetHostDataValidate(xsThis, xs_serial_destructor);

	if (kIOFormatNumber == serial->format) {
		if (!serial->rxCount)
			xsUnknownError("no data");
		xsmcSetInteger(xsResult, serialPull(serial));
		return;
	}

	{
		uint8_t *buffer;
		int requested, available = serial->rxCount;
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
		while (requested--)
			*buffer++ = serialPull(serial);
	}
}

void xs_serial_write(xsMachine *the)
{
	Serial serial = xsmcGetHostDataValidate(xsThis, xs_serial_destructor);

	if (kNoPin == (int)serial->transmit)
		xsUnknownError("read only");

	if (kIOFormatNumber == serial->format) {
		USART_Tx(serial->usart, (uint8_t)xsmcToInteger(xsArg(0)));
		return;
	}

	{
		uint8_t *buffer;
		xsUnsignedValue count;
		xsmcGetBufferReadable(xsArg(0), (void **)&buffer, &count);
		while (count--)
			USART_Tx(serial->usart, *buffer++);
	}
}

static void serialDeliver(void *the, void *refcon, uint8_t *message, uint16_t messageLength)
{
	Serial serial = refcon;
	(void)the;
	(void)message;
	(void)messageLength;

	if (0 == __atomic_sub_fetch(&serial->useCount, 1, __ATOMIC_SEQ_CST)) {
		c_free(serial);
		return;
	}
	serial->posted = 0;
	if (!serial->onReadable)
		return;

	xsBeginHost(serial->the);
		xsCallFunction0(xsReference(serial->onReadable), serial->obj);
	xsEndHost(serial->the);
}
