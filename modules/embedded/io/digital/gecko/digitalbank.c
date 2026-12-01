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

#include "em_gpio.h"
#include "gpiointerrupt.h"
#include "geckoPins.h"

enum {
	kDigitalInput = 0,
	kDigitalInputPullUp = 1,
	kDigitalInputPullDown = 2,
	kDigitalInputPullUpDown = 3,
	kDigitalOutput = 8,
	kDigitalOutputOpenDrain = 9,
	kDigitalEdgeRising = 1,
	kDigitalEdgeFalling = 2
};

struct DigitalRecord {
	uint32_t	pins;
	uint32_t	activeLow;
	xsSlot		obj;
	uint8_t		bank;
	uint8_t		hasOnReadable;
	uint8_t		isInput;
	uint8_t		useCount;
	uint32_t	triggered;
	uint32_t	rises;
	uint32_t	falls;
	uint8_t		posted;
	xsMachine	*the;
	xsSlot		*onReadable;
	struct DigitalRecord *next;
};
typedef struct DigitalRecord DigitalRecord;
typedef struct DigitalRecord *Digital;

static Digital gDigitals;
static uint8_t gExtiOwner[16];
static uint8_t gExtiReady;
static void digitalDeliver(void *the, void *refcon, uint8_t *message, uint16_t messageLength);
static void xs_digitalbank_mark(xsMachine *the, void *it, xsMarkRoot markRoot);

static const xsHostHooks ICACHE_RODATA_ATTR xsDigitalBankHooks = {
	xs_digitalbank_destructor,
	xs_digitalbank_mark,
	NULL
};

static void digitalIRQ(uint8_t intNo)
{
	uint8_t port = gExtiOwner[intNo];
	uint8_t bank;
	uint32_t mask;
	Digital walker;

	if (port == 0xFF)
		return;
	bank = port >> 1;
	mask = 1u << (intNo + ((port & 1) ? 16 : 0));

	for (walker = gDigitals; walker; walker = walker->next) {
		if ((walker->bank != bank) || !(walker->pins & mask))
			continue;
		walker->triggered |= mask;
		if (!walker->posted) {
			if (0 == modMessagePostToMachineFromPool(walker->the, digitalDeliver, walker)) {
				walker->posted = 1;
				__atomic_add_fetch(&walker->useCount, 1, __ATOMIC_SEQ_CST);
			}
		}
		break;
	}
}

static void unlinkDigital(Digital digital)
{
	if (gDigitals == digital)
		gDigitals = digital->next;
	else {
		Digital walker;
		for (walker = gDigitals; walker; walker = walker->next) {
			if (walker->next == digital) {
				walker->next = digital->next;
				break;
			}
		}
	}
}

void xs_digitalbank_constructor(xsMachine *the)
{
	Digital digital;
	int mode, pin;
	uint32_t pins, rises = 0, falls = 0, activeLow = 0, initial = 0;
	uint8_t bank = 0, isInput = 1;
	xsSlot *onReadable;
	xsSlot tmp;

	if (!gExtiReady) {
		c_memset(gExtiOwner, 0xFF, sizeof(gExtiOwner));
		gExtiReady = 1;
	}

#if kPinBanks > 1
	if (xsmcGet(tmp, xsArg(0), xsID_bank)) {
		uint32_t b = xsmcToUnsigned(tmp);
		if (b >= kPinBanks)
			xsUnknownError("invalid bank");
		bank = (uint8_t)b;
	}
#endif

	xsmcGet(tmp, xsArg(0), xsID_pins);
	pins = xsmcToUnsigned(tmp);
	if (!pins)
		xsUnknownError("invalid");
	if (!builtinArePinsFree(bank, pins))
		xsUnknownError("in use");

	xsmcGet(tmp, xsArg(0), xsID_mode);
	mode = builtinGetSignedInteger(the, &tmp);
	if (!(((kDigitalInput <= mode) && (mode <= kDigitalInputPullUpDown)) ||
		(kDigitalOutput == mode) || (kDigitalOutputOpenDrain == mode)))
		xsRangeError("invalid mode");
	if (kDigitalInputPullUpDown == mode)
		xsUnknownError("no pull up-down");

	if (xsmcGet(tmp, xsArg(0), xsID_activeLow) && xsmcTest(tmp))
		activeLow = pins;

	if ((kDigitalOutput == mode) || (kDigitalOutputOpenDrain == mode)) {
		if (xsmcGet(tmp, xsArg(0), xsID_initialValue))
			initial = xsmcToUnsigned(tmp) & pins;
		isInput = 0;
	}

	onReadable = builtinGetCallback(the, xsID_onReadable);
	if (onReadable) {
		if (!isInput)
			xsRangeError("invalid mode");
		if (xsmcGet(tmp, xsArg(0), xsID_rises))
			rises = xsmcToUnsigned(tmp) & pins;
		if (xsmcGet(tmp, xsArg(0), xsID_falls))
			falls = xsmcToUnsigned(tmp) & pins;
		if (!rises && !falls)
			xsRangeError("invalid edges");
		if (activeLow) {
			uint32_t swap = rises;
			rises = falls;
			falls = swap;
		}
		if (((rises | falls) & 0xFFFF) & ((rises | falls) >> 16))
			xsUnknownError("interrupt conflict");
		{
			uint32_t edges = rises | falls;
			for (pin = 0; pin < 32; pin++) {
				uint32_t mask = 1u << pin;
				int index, port;
				if (!(edges & mask))
					continue;
				port = (bank * 2) + (pin >> 4);
				index = pin & 15;
				if ((gExtiOwner[index] != 0xFF) && (gExtiOwner[index] != (uint8_t)port))
					xsUnknownError("in use");
			}
		}
	}

	builtinInitializeTarget(the);
	if (kIOFormatNumber != builtinInitializeFormat(the, kIOFormatNumber))
		xsRangeError("invalid format");

	digital = c_malloc(onReadable ? sizeof(DigitalRecord) : offsetof(DigitalRecord, triggered));
	if (!digital)
		xsRangeError("no memory");

	xsmcSetHostData(xsThis, digital);
	digital->pins = 0;
	digital->obj = xsThis;
	digital->useCount = 1;
	xsRemember(digital->obj);

	for (pin = 0; pin < 32; pin++) {
		uint32_t mask = 1u << pin;
		int index, port, dout;
		GPIO_Mode_TypeDef gpioMode;

		if (!(pins & mask))
			continue;
		port = (bank * 2) + (pin >> 4);
		index = pin & 15;
		dout = (int)(((initial ^ activeLow) >> pin) & 1);
		switch (mode) {
			case kDigitalInput:
				gpioMode = gpioModeInput;
				dout = 0;
				break;
			case kDigitalInputPullUp:
				gpioMode = gpioModeInputPull;
				dout = 1;
				break;
			case kDigitalInputPullDown:
				gpioMode = gpioModeInputPull;
				dout = 0;
				break;
			case kDigitalOutput:
				gpioMode = gpioModePushPull;
				break;
			default:
				gpioMode = gpioModeWiredAnd;
				break;
		}
		GPIO_PinModeSet((GPIO_Port_TypeDef)port, index, gpioMode, (unsigned int)dout);
	}

	if (onReadable) {
		uint32_t edges = rises | falls;

		digital->the = the;
		digital->rises = rises;
		digital->falls = falls;
		digital->triggered = 0;
		digital->posted = 0;
		digital->onReadable = onReadable;

		if (NULL == gDigitals)
			GPIOINT_Init();

		builtinCriticalSectionBegin();
		digital->next = gDigitals;
		gDigitals = digital;
		builtinCriticalSectionEnd();

		for (pin = 0; pin < 32; pin++) {
			uint32_t mask = 1u << pin;
			int index, port;
			if (!(edges & mask))
				continue;
			port = (bank * 2) + (pin >> 4);
			index = pin & 15;
			gExtiOwner[index] = (uint8_t)port;
			GPIOINT_CallbackRegister((uint8_t)index, digitalIRQ);
			GPIO_ExtIntConfig((GPIO_Port_TypeDef)port, index, index,
				(rises & mask) ? true : false,
				(falls & mask) ? true : false,
				true);
		}
	}

	xsSetHostHooks(xsThis, (xsHostHooks *)&xsDigitalBankHooks);
	digital->pins = pins;
	digital->activeLow = activeLow;
	digital->bank = bank;
	digital->hasOnReadable = onReadable ? 1 : 0;
	digital->isInput = isInput;
	builtinUsePins(bank, pins);
}

void xs_digitalbank_destructor(void *data)
{
	Digital digital = data;
	int pin;

	if (!digital)
		return;

	builtinCriticalSectionBegin();
	unlinkDigital(digital);
	builtinCriticalSectionEnd();

	if (digital->pins && digital->hasOnReadable) {
		uint32_t edges = digital->rises | digital->falls;
		for (pin = 0; pin < 32; pin++) {
			uint32_t mask = 1u << pin;
			int index, port;
			if (!(edges & mask))
				continue;
			port = (digital->bank * 2) + (pin >> 4);
			index = pin & 15;
			GPIO_ExtIntConfig((GPIO_Port_TypeDef)port, index, index, false, false, false);
			GPIOINT_CallbackRegister((uint8_t)index, NULL);
			if (gExtiOwner[index] == (uint8_t)port)
				gExtiOwner[index] = 0xFF;
		}
	}

	if (digital->pins)
		builtinFreePins(digital->bank, digital->pins);

	if (0 == __atomic_sub_fetch(&digital->useCount, 1, __ATOMIC_SEQ_CST))
		c_free(data);
}

void xs_digitalbank_mark(xsMachine *the, void *it, xsMarkRoot markRoot)
{
	Digital digital = it;
	if (digital->hasOnReadable)
		(*markRoot)(the, digital->onReadable);
}

void xs_digitalbank_close(xsMachine *the)
{
	Digital digital = xsmcGetHostData(xsThis);
	if (digital && xsmcGetHostDataValidate(xsThis, (void *)&xsDigitalBankHooks)) {
		xsForget(digital->obj);
		xs_digitalbank_destructor(digital);
		xsmcSetHostData(xsThis, NULL);
		xsmcSetHostDestructor(xsThis, NULL);
	}
}

void xs_digitalbank_read(xsMachine *the)
{
	Digital digital = xsmcGetHostDataValidate(xsThis, (void *)&xsDigitalBankHooks);
	GPIO_Port_TypeDef lo = (GPIO_Port_TypeDef)(digital->bank * 2);
	GPIO_Port_TypeDef hi = (GPIO_Port_TypeDef)(digital->bank * 2 + 1);
	uint32_t result;

	if (!digital->isInput)
		xsUnknownError("can't read output");

	result = GPIO_PortInGet(lo) | (GPIO_PortInGet(hi) << 16);
	result = (result ^ digital->activeLow) & digital->pins;
	xsmcSetUnsigned(xsResult, result);
}

void xs_digitalbank_write(xsMachine *the)
{
	Digital digital = xsmcGetHostDataValidate(xsThis, (void *)&xsDigitalBankHooks);
	uint32_t value, mask0, mask1;
	GPIO_Port_TypeDef lo, hi;

	if (digital->isInput)
		xsUnknownError("can't write input");

	value = (xsmcToInteger(xsArg(0)) ^ digital->activeLow) & digital->pins;
	mask0 = digital->pins & 0xFFFF;
	mask1 = digital->pins >> 16;
	lo = (GPIO_Port_TypeDef)(digital->bank * 2);
	hi = (GPIO_Port_TypeDef)(digital->bank * 2 + 1);
	if (mask0) {
		GPIO_PortOutSet(lo, value & mask0);
		GPIO_PortOutClear(lo, (~value) & mask0);
	}
	if (mask1) {
		GPIO_PortOutSet(hi, (value >> 16) & mask1);
		GPIO_PortOutClear(hi, ((~value) >> 16) & mask1);
	}
}

static void digitalDeliver(void *the, void *refcon, uint8_t *message, uint16_t messageLength)
{
	Digital digital = refcon;
	uint32_t triggered;

	(void)the;
	(void)message;
	(void)messageLength;

	if (0 == __atomic_sub_fetch(&digital->useCount, 1, __ATOMIC_SEQ_CST)) {
		c_free(digital);
		return;
	}

	builtinCriticalSectionBegin();
	triggered = digital->triggered;
	digital->triggered = 0;
	digital->posted = 0;
	builtinCriticalSectionEnd();

	xsBeginHost(digital->the);
		xsmcSetUnsigned(xsResult, triggered);
		xsCallFunction1(xsReference(digital->onReadable), digital->obj, xsResult);
	xsEndHost(digital->the);
}
