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
#include "em_adc.h"
#include "geckoPins.h"

/*
	Port C only. Even indexes are APORT1 X, odd indexes are APORT1 Y.
	PC0 = APORT1XCH0, PC1 = APORT1YCH1, matching the BRD4162A capsense table.
	Other ports have no verified map and throw.
*/

typedef struct {
	xsSlot		obj;
	uint32_t	pin;
	uint8_t		index;
	uint32_t	posSel;
} AnalogRecord, *Analog;

static uint8_t gAdcReady;

void xs_analog_constructor_(xsMachine *the)
{
	Analog analog;
	int pin, port, index;

	xsmcVars(1);
	if (!xsmcGet(xsVar(0), xsArg(0), xsID_pin))
		xsUnknownError("pin required");
	pin = (int)builtinGetPin(the, &xsVar(0));
	if (!builtinIsPinFree(pin))
		xsUnknownError("in use");

	port = geckoPort(pin);
	index = geckoIndex(pin);
	if ((2 != port) || (index > 15))
		xsUnknownError("no ADC route");

	builtinInitializeTarget(the);
	if (kIOFormatNumber != builtinInitializeFormat(the, kIOFormatNumber))
		xsRangeError("invalid format");

	analog = c_malloc(sizeof(AnalogRecord));
	if (!analog)
		xsRangeError("no memory");
	analog->obj = xsThis;
	analog->pin = (uint32_t)pin;
	analog->index = (uint8_t)index;
	analog->posSel = 0x20 + ((index & 1) ? 0x10 : 0) + (uint32_t)index;
	xsRemember(analog->obj);
	xsmcSetHostData(xsThis, analog);

	if (!gAdcReady) {
		ADC_Init_TypeDef init = ADC_INIT_DEFAULT;
		CMU_ClockEnable(cmuClock_ADC0, true);
		ADC_Init(ADC0, &init);
		gAdcReady = 1;
	}
	GPIO_PinModeSet(gpioPortC, index, gpioModeDisabled, 0);
	builtinUsePin(pin);
}

void xs_analog_destructor_(void *data)
{
	Analog analog = data;
	if (!analog)
		return;
	builtinFreePin(analog->pin);
	c_free(analog);
}

void xs_analog_close_(xsMachine *the)
{
	Analog analog = xsmcGetHostData(xsThis);
	if (analog && xsmcGetHostDataValidate(xsThis, xs_analog_destructor_)) {
		xsForget(analog->obj);
		xs_analog_destructor_(analog);
		xsmcSetHostData(xsThis, NULL);
		xsmcSetHostDestructor(xsThis, NULL);
	}
}

void xs_analog_read_(xsMachine *the)
{
	Analog analog = xsmcGetHostDataValidate(xsThis, xs_analog_destructor_);
	ADC_InitSingle_TypeDef single = ADC_INITSINGLE_DEFAULT;

	single.reference = adcRefVDD;
	single.resolution = adcRes12Bit;
	single.negSel = adcNegSelVSS;
	single.posSel = (ADC_PosSel_TypeDef)analog->posSel;
	ADC_InitSingle(ADC0, &single);
	ADC_Start(ADC0, adcStartSingle);
	while (!(ADC0->STATUS & ADC_STATUS_SINGLEDV))
		;
	xsmcSetInteger(xsResult, (int)ADC_DataSingleGet(ADC0));
}

void xs_analog_get_resolution_(xsMachine *the)
{
	xsmcGetHostDataValidate(xsThis, xs_analog_destructor_);
	xsmcSetInteger(xsResult, 12);
}
