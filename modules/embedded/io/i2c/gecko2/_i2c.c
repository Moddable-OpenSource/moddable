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

#include "xsmc.h"
#include "xsHost.h"
#include "mc.xs.h"
#include "builtinCommon.h"

#include "em_cmu.h"
#include "em_gpio.h"
#include "em_i2c.h"
#include "geckoPins.h"

/*
	Series 2 routes I2C through GPIO->I2CROUTE. There is no ROUTELOC.
	A pin pair takes the first free I2C instance. Another address on the
	same pins shares that instance when hz matches. I2C0 is on LSPCLK and
	I2C1 is on PCLK; I2C_Init reads that from CMU_ClockFreqGet.
*/

typedef struct I2CRecord I2CRecord;
typedef I2CRecord *I2C;

struct I2CRecord {
	xsSlot		obj;
	I2C_TypeDef	*regs;
	I2C			next;
	int			data;
	int			clock;
	int			hz;
	int			address;
	int			timeout;
	uint8_t		pullup;
	uint8_t		index;
	uint8_t		owner;
};

typedef struct {
	int		data;
	int		clock;
	int		hz;
	uint8_t	pullup;
	uint8_t	opens;
	uint8_t	held;
} I2CBus;

static I2C gI2C;
static I2CBus gBus[I2C_COUNT];

static const CMU_Clock_TypeDef gI2cClock[I2C_COUNT] = {
	cmuClock_I2C0,
#if I2C_COUNT > 1
	cmuClock_I2C1,
#endif
#if I2C_COUNT > 2
	cmuClock_I2C2,
#endif
#if I2C_COUNT > 3
	cmuClock_I2C3,
#endif
};

static I2C_TypeDef * const gI2cRegs[I2C_COUNT] = {
	I2C0,
#if I2C_COUNT > 1
	I2C1,
#endif
#if I2C_COUNT > 2
	I2C2,
#endif
#if I2C_COUNT > 3
	I2C3,
#endif
};

static int i2cExpired(uint32_t start, int timeout)
{
	return (int32_t)(gecko_milliseconds() - start) >= timeout;
}

static int i2cWaitFlag(I2C_TypeDef *i2c, uint32_t flag, uint32_t start, int timeout)
{
	while (!(i2c->IF & flag)) {
		uint32_t pending = i2c->IF;

		if (pending & I2C_IF_NACK)
			return -1;
		if (pending & I2C_IF_ARBLOST)
			return -3;
		if (pending & I2C_IF_BUSERR)
			return -4;
		if (i2cExpired(start, timeout))
			return -2;
	}
	I2C_IntClear(i2c, flag);
	return 0;
}

static int i2cStop(I2C_TypeDef *i2c, int index, uint32_t start, int timeout)
{
	int err = 0;

	i2c->CMD = I2C_CMD_STOP;
	while (!(i2c->IF & I2C_IF_MSTOP)) {
		if (i2cExpired(start, timeout)) {
			err = -2;
			break;
		}
	}
	I2C_IntClear(i2c, I2C_IF_MSTOP | I2C_IF_NACK | I2C_IF_ARBLOST | I2C_IF_BUSERR);
	gBus[index].held = 0;
	return err;
}

static void i2cStart(I2C_TypeDef *regs, uint8_t byte, int repeated)
{
	/* A repeated START is issued before the address. The first START waits for TXDATA. */
	if (repeated) {
		regs->CMD = I2C_CMD_START;
		regs->TXDATA = byte;
	}
	else {
		regs->TXDATA = byte;
		regs->CMD = I2C_CMD_START;
	}
}

static void i2cOpenPins(int data, int clock, uint8_t pullup)
{
	GPIO_Mode_TypeDef mode = pullup ? gpioModeWiredAndPullUp : gpioModeWiredAnd;
	GPIO_Port_TypeDef sclPort = (GPIO_Port_TypeDef)geckoPort(clock);
	GPIO_Port_TypeDef sdaPort = (GPIO_Port_TypeDef)geckoPort(data);
	unsigned int sclPin = (unsigned int)geckoIndex(clock);
	unsigned int sdaPin = (unsigned int)geckoIndex(data);
	int pulse;

	/* SCL first, then nine clocks, so a part holding SDA can release it. */
	GPIO_PinModeSet(sclPort, sclPin, mode, 1);
	GPIO_PinModeSet(sdaPort, sdaPin, mode, 1);
	for (pulse = 0; pulse < 9; pulse++) {
		GPIO_PinOutClear(sclPort, sclPin);
		gecko_delay(1);
		GPIO_PinOutSet(sclPort, sclPin);
		gecko_delay(1);
	}
	builtinUsePin(data);
	builtinUsePin(clock);
}

static void i2cRoute(int index, int data, int clock)
{
	uint32_t sclPort = (uint32_t)geckoPort(clock);
	uint32_t sclPin = (uint32_t)geckoIndex(clock);
	uint32_t sdaPort = (uint32_t)geckoPort(data);
	uint32_t sdaPin = (uint32_t)geckoIndex(data);

	GPIO->I2CROUTE[index].SCLROUTE =
		(sclPin << _GPIO_I2C_SCLROUTE_PIN_SHIFT) |
		(sclPort << _GPIO_I2C_SCLROUTE_PORT_SHIFT);
	GPIO->I2CROUTE[index].SDAROUTE =
		(sdaPin << _GPIO_I2C_SDAROUTE_PIN_SHIFT) |
		(sdaPort << _GPIO_I2C_SDAROUTE_PORT_SHIFT);
	GPIO->I2CROUTE[index].ROUTEEN = GPIO_I2C_ROUTEEN_SDAPEN | GPIO_I2C_ROUTEEN_SCLPEN;
}

static void i2cUnroute(int index)
{
	GPIO->I2CROUTE[index].ROUTEEN = _GPIO_I2C_ROUTEEN_RESETVALUE;
	GPIO->I2CROUTE[index].SCLROUTE = _GPIO_I2C_SCLROUTE_RESETVALUE;
	GPIO->I2CROUTE[index].SDAROUTE = _GPIO_I2C_SDAROUTE_RESETVALUE;
}

static int i2cTransfer(I2C i2c, uint8_t *write, int writeLength, uint8_t *read, int readLength, uint8_t stop)
{
	I2C_TypeDef *regs = i2c->regs;
	uint32_t start = gecko_milliseconds();
	int i, err, repeated;
	uint8_t addr = (uint8_t)(i2c->address << 1);

	repeated = gBus[i2c->index].held;
	if (!repeated) {
		/*
			I2C_Init leaves STATE.BUSY set, and a STOP can too.
			ABORT raises ARBLOST when it finishes. Clearing the flag
			before that completion makes the next address look like
			arbitration was lost. A stuck RXDATAV must not spin forever.
		*/
		if (regs->STATE & I2C_STATE_BUSY) {
			regs->CMD = I2C_CMD_ABORT;
			while (regs->STATE & I2C_STATE_BUSY) {
				if (i2cExpired(start, i2c->timeout))
					return -2;
			}
		}
		regs->CMD = I2C_CMD_CLEARPC | I2C_CMD_CLEARTX;
		while (regs->STATUS & I2C_STATUS_RXDATAV) {
			(void)regs->RXDATA;
			if (i2cExpired(start, i2c->timeout))
				return -2;
		}
	}
	I2C_IntClear(regs, _I2C_IF_MASK);

	/* A zero-length write is the address cycle the Si7210 needs to wake. */
	if (!writeLength && !readLength) {
		i2cStart(regs, addr, repeated);
		err = i2cWaitFlag(regs, I2C_IF_ACK, start, i2c->timeout);
		if (err) {
			i2cStop(regs, i2c->index, start, i2c->timeout);
			return err;
		}
	}

	if (writeLength) {
		i2cStart(regs, addr, repeated);
		err = i2cWaitFlag(regs, I2C_IF_ACK, start, i2c->timeout);
		if (err) {
			i2cStop(regs, i2c->index, start, i2c->timeout);
			return err;
		}
		for (i = 0; i < writeLength; i++) {
			regs->TXDATA = write[i];
			err = i2cWaitFlag(regs, I2C_IF_ACK, start, i2c->timeout);
			if (err) {
				i2cStop(regs, i2c->index, start, i2c->timeout);
				return err;
			}
		}
	}

	if (readLength) {
		repeated = writeLength || gBus[i2c->index].held;
		if ((1 == readLength) && repeated)
			regs->CMD = I2C_CMD_NACK;
		i2cStart(regs, (uint8_t)(addr | 1), repeated);
		err = i2cWaitFlag(regs, I2C_IF_ACK, start, i2c->timeout);
		if (err) {
			i2cStop(regs, i2c->index, start, i2c->timeout);
			return err;
		}
		for (i = 0; i < readLength; i++) {
			if (i == readLength - 1)
				regs->CMD = I2C_CMD_NACK;
			else
				regs->CMD = I2C_CMD_ACK;
			err = i2cWaitFlag(regs, I2C_IF_RXDATAV, start, i2c->timeout);
			if (err) {
				i2cStop(regs, i2c->index, start, i2c->timeout);
				return err;
			}
			read[i] = (uint8_t)regs->RXDATA;
#if defined(_SILICON_LABS_32B_SERIES_2)
			I2C_IntClear(regs, I2C_IF_RXDATAV);
#endif
		}
	}

	if (stop || readLength) {
		err = i2cStop(regs, i2c->index, start, i2c->timeout);
		if (err)
			return err;
	}
	else
		gBus[i2c->index].held = 1;
	return 0;
}

static void i2cFail(xsMachine *the, int err)
{
	if (-2 == err)
		xsUnknownError("timeout");
	if (-3 == err)
		xsUnknownError("arbitration lost");
	if (-4 == err)
		xsUnknownError("bus error");
	xsUnknownError("nack");
}

static void i2cPrepareBuses(void)
{
	static uint8_t ready;
	int i;

	if (ready)
		return;
	ready = 1;
	for (i = 0; i < I2C_COUNT; i++) {
		gBus[i].data = -1;
		gBus[i].clock = -1;
	}
}

static int i2cFindFree(void)
{
	int i;

	for (i = 0; i < I2C_COUNT; i++) {
		if (!gBus[i].opens)
			return i;
	}
	return -1;
}

void _xs_i2c_constructor(xsMachine *the)
{
	I2C i2c;
	int data, clock, hz, address, timeout = 100;
	uint8_t pullup = 1;
	int index = -1;
	I2C_TypeDef *regs = NULL;
	I2C walker;

	xsmcVars(1);
	i2cPrepareBuses();

	if (!xsmcGet(xsVar(0), xsArg(0), xsID_data))
		xsRangeError("data required");
	data = (int)builtinGetPin(the, &xsVar(0));
	if ((uint32_t)(data >> 5) >= kPinBanks)
		xsRangeError("invalid data");
	if (!xsmcGet(xsVar(0), xsArg(0), xsID_clock))
		xsRangeError("clock required");
	clock = (int)builtinGetPin(the, &xsVar(0));
	if ((uint32_t)(clock >> 5) >= kPinBanks)
		xsRangeError("invalid clock");
	if (!xsmcGet(xsVar(0), xsArg(0), xsID_address))
		xsRangeError("address required");
	address = (int)builtinGetPin(the, &xsVar(0));
	if ((address < 0) || (address > 127))
		xsRangeError("invalid address");

	if (!xsmcGet(xsVar(0), xsArg(0), xsID_hz))
		xsRangeError("hz required");
	hz = xsmcToInteger(xsVar(0));
	if ((hz <= 0) || (hz > 1000000))
		xsRangeError("invalid hz");
	if (xsmcGet(xsVar(0), xsArg(0), xsID_timeout)) {
		timeout = xsmcToInteger(xsVar(0));
		if (timeout <= 0)
			xsRangeError("invalid timeout");
	}
	if (xsmcGet(xsVar(0), xsArg(0), xsID_pullup))
		pullup = xsmcToBoolean(xsVar(0)) ? 1 : 0;

	for (walker = gI2C; walker; walker = walker->next) {
		if ((walker->data == data) && (walker->clock == clock) && (walker->address == address))
			xsRangeError("duplicate address");
	}

	builtinInitializeTarget(the);
	if (kIOFormatBuffer != builtinInitializeFormat(the, kIOFormatBuffer))
		xsRangeError("invalid format");

	for (walker = gI2C; walker; walker = walker->next) {
		if ((walker->data == data) && (walker->clock == clock)) {
			if ((walker->hz != hz) || (walker->pullup != pullup))
				xsUnknownError("in use");
			index = walker->index;
			regs = walker->regs;
			break;
		}
	}
	if (index < 0) {
		index = i2cFindFree();
		if (index < 0)
			xsUnknownError("in use");
		regs = gI2cRegs[index];
	}

	if (!builtinIsPinFree(data) || !builtinIsPinFree(clock)) {
		int sharedPins = 0;

		for (walker = gI2C; walker; walker = walker->next) {
			if ((walker->data == data) && (walker->clock == clock)) {
				sharedPins = 1;
				break;
			}
		}
		if (!sharedPins)
			xsUnknownError("in use");
	}

	i2c = c_malloc(sizeof(I2CRecord));
	if (!i2c)
		xsRangeError("no memory");
	i2c->obj = xsThis;
	i2c->regs = regs;
	i2c->data = data;
	i2c->clock = clock;
	i2c->hz = hz;
	i2c->address = address;
	i2c->timeout = timeout;
	i2c->pullup = pullup;
	i2c->index = (uint8_t)index;
	i2c->owner = gBus[index].opens ? 0 : 1;
	i2c->next = gI2C;
	gI2C = i2c;
	xsRemember(i2c->obj);
	xsmcSetHostData(xsThis, i2c);

	if (i2c->owner) {
		I2C_Init_TypeDef init = I2C_INIT_DEFAULT;

		CMU_ClockEnable(gI2cClock[index], true);
		i2cOpenPins(data, clock, pullup);
		i2cRoute(index, data, clock);
		init.freq = (uint32_t)hz;
		I2C_Init(regs, &init);
		gBus[index].data = data;
		gBus[index].clock = clock;
		gBus[index].hz = hz;
		gBus[index].pullup = pullup;
	}
	gBus[index].opens++;
}

static void i2cReleasePins(I2C i2c)
{
	I2C walker;
	I2CBus *bus = &gBus[i2c->index];

	for (walker = gI2C; walker; walker = walker->next) {
		if ((walker->data == i2c->data) && (walker->clock == i2c->clock))
			return;
	}
	GPIO_PinModeSet((GPIO_Port_TypeDef)geckoPort(i2c->data), (unsigned int)geckoIndex(i2c->data), gpioModeDisabled, 0);
	GPIO_PinModeSet((GPIO_Port_TypeDef)geckoPort(i2c->clock), (unsigned int)geckoIndex(i2c->clock), gpioModeDisabled, 0);
	builtinFreePin(i2c->data);
	builtinFreePin(i2c->clock);
	if ((bus->data == i2c->data) && (bus->clock == i2c->clock)) {
		bus->data = -1;
		bus->clock = -1;
	}
}

void _xs_i2c_destructor(void *data)
{
	I2C i2c = data;
	I2CBus *bus;
	if (!i2c)
		return;

	if (gI2C == i2c)
		gI2C = i2c->next;
	else {
		I2C walker;
		for (walker = gI2C; walker; walker = walker->next) {
			if (walker->next == i2c) {
				walker->next = i2c->next;
				break;
			}
		}
	}

	bus = &gBus[i2c->index];
	if (bus->opens)
		bus->opens--;
	i2cReleasePins(i2c);
	if (!bus->opens) {
		if (i2c->regs) {
			i2cUnroute(i2c->index);
			I2C_Reset(i2c->regs);
			CMU_ClockEnable(gI2cClock[i2c->index], false);
		}
		bus->held = 0;
		bus->data = -1;
		bus->clock = -1;
	}
	c_free(i2c);
}

void _xs_i2c_close(xsMachine *the)
{
	I2C i2c = xsmcGetHostData(xsThis);
	if (i2c && xsmcGetHostDataValidate(xsThis, _xs_i2c_destructor)) {
		xsForget(i2c->obj);
		_xs_i2c_destructor(i2c);
		xsmcSetHostData(xsThis, NULL);
		xsmcSetHostDestructor(xsThis, NULL);
	}
}

void _xs_i2c_read(xsMachine *the)
{
	I2C i2c = xsmcGetHostDataValidate(xsThis, _xs_i2c_destructor);
	xsUnsignedValue length;
	uint8_t stop = 1;
	void *buffer;
	int err;

	if (xsmcArgc > 1)
		stop = xsmcToBoolean(xsArg(1));
	if (xsReferenceType == xsmcTypeOf(xsArg(0))) {
		xsResult = xsArg(0);
		xsmcGetBufferWritable(xsResult, &buffer, &length);
		xsmcSetInteger(xsResult, length);
	}
	else {
		length = (xsUnsignedValue)xsmcToInteger(xsArg(0));
		buffer = xsmcSetArrayBuffer(xsResult, NULL, length);
	}
	if (!length) {		// SMBus readQuick
		uint8_t ignore;
		err = i2cTransfer(i2c, NULL, 0, &ignore, 1, stop);
	}
	else
		err = i2cTransfer(i2c, NULL, 0, buffer, (int)length, stop);
	if (err)
		i2cFail(the, err);
}

void _xs_i2c_write(xsMachine *the)
{
	I2C i2c = xsmcGetHostDataValidate(xsThis, _xs_i2c_destructor);
	xsUnsignedValue length;
	uint8_t stop = 1;
	void *buffer;
	int err;

	if (xsmcArgc > 1)
		stop = xsmcToBoolean(xsArg(1));
	xsmcGetBufferReadable(xsArg(0), &buffer, &length);
	err = i2cTransfer(i2c, buffer, (int)length, NULL, 0, stop);
	if (err)
		i2cFail(the, err);
}

void _xs_i2c_writeRead(xsMachine *the)
{
	I2C i2c = xsmcGetHostDataValidate(xsThis, _xs_i2c_destructor);
	xsUnsignedValue lengthWrite, lengthRead;
	void *bufferWrite, *bufferRead;
	uint8_t stop = 1;
	int err;

	if (xsmcArgc > 2)
		stop = xsmcToBoolean(xsArg(2));
	if (xsReferenceType == xsmcTypeOf(xsArg(1))) {
		xsResult = xsArg(1);
		xsmcGetBufferWritable(xsResult, &bufferRead, &lengthRead);
		xsmcSetInteger(xsResult, lengthRead);
	}
	else {
		lengthRead = (xsUnsignedValue)xsmcToInteger(xsArg(1));
		bufferRead = xsmcSetArrayBuffer(xsResult, NULL, lengthRead);
	}
	xsmcGetBufferReadable(xsArg(0), &bufferWrite, &lengthWrite);

	/* One transfer: the register pointer and the read share a repeated START. */
	err = i2cTransfer(i2c, bufferWrite, (int)lengthWrite, bufferRead, (int)lengthRead, stop);
	if (err)
		i2cFail(the, err);
}
