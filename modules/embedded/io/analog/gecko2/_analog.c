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
#include "em_iadc.h"
#include "geckoPins.h"

/*
	Series 2 IADC. Any GPIO is an analog input via IADC_portPinToPosInput.
	IADCCLK is a branch: select it, then enable cmuClock_IADC0. Do not
	CMU_ClockEnable the branch. The even and odd pins of a port also need
	that port's analog bus allocated to ADC0, or the conversion reads the
	unconnected pad.
*/

typedef struct {
	xsSlot		obj;
	uint32_t	pin;
	IADC_PosInput_t posInput;
} AnalogRecord, *Analog;

static uint8_t gAdcReady;

static void analogConnect(int port, int index)
{
	volatile uint32_t *bus;
	uint32_t shift;

	if (gpioPortA == port)
		bus = &GPIO->ABUSALLOC;
	else if (gpioPortB == port)
		bus = &GPIO->BBUSALLOC;
	else
		bus = &GPIO->CDBUSALLOC;

	/* Group 0 is pins 0-7, group 1 is pins 8-15. Odd groups sit 16 bits up. */
	shift = (index & 1) ? 16 : 0;
	if (index >= 8)
		shift += 8;
	*bus = (*bus & ~(0xFu << shift)) | (1u << shift);
}

static void analogEnsure(void)
{
	IADC_Init_t init = IADC_INIT_DEFAULT;
	IADC_AllConfigs_t configs = IADC_ALLCONFIGS_DEFAULT;

	if (gAdcReady)
		return;

	CMU_ClockSelectSet(cmuClock_IADCCLK, cmuSelect_FSRCO);
	CMU_ClockEnable(cmuClock_IADC0, true);
	CMU_ClockEnable(cmuClock_GPIO, true);

	configs.configs[0].reference = iadcCfgReferenceVddx;
	configs.configs[0].vRef = 3300;
	/* srcClkPrescale 0 lets IADC_init pick a divider for the 40 MHz limit.
	   Passing 0 into IADC_calcSrcClkPrescale asserts. */
	IADC_init(IADC0, &init, &configs);
	gAdcReady = 1;
}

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
	if ((port < 0) || (port > 3) || (index < 0) || (index > 15))
		xsUnknownError("no ADC route");

	builtinInitializeTarget(the);
	if (kIOFormatNumber != builtinInitializeFormat(the, kIOFormatNumber))
		xsRangeError("invalid format");

	analog = c_malloc(sizeof(AnalogRecord));
	if (!analog)
		xsRangeError("no memory");
	analog->obj = xsThis;
	analog->pin = (uint32_t)pin;
	analog->posInput = IADC_portPinToPosInput((GPIO_Port_TypeDef)port, (uint8_t)index);
	xsRemember(analog->obj);
	xsmcSetHostData(xsThis, analog);

	analogEnsure();
	analogConnect(port, index);
	GPIO_PinModeSet((GPIO_Port_TypeDef)port, (unsigned int)index, gpioModeDisabled, 0);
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
	IADC_InitSingle_t single = IADC_INITSINGLE_DEFAULT;
	IADC_SingleInput_t input = IADC_SINGLEINPUT_DEFAULT;
	IADC_Result_t result;

	input.posInput = analog->posInput;
	IADC_initSingle(IADC0, &single, &input);
	IADC_command(IADC0, iadcCmdStartSingle);
	while (0 == IADC_getSingleFifoCnt(IADC0))
		;
	result = IADC_pullSingleFifoResult(IADC0);
	xsmcSetInteger(xsResult, (int)(result.data & 0xfff));
}

void xs_analog_get_resolution_(xsMachine *the)
{
	xsmcGetHostDataValidate(xsThis, xs_analog_destructor_);
	xsmcSetInteger(xsResult, 12);
}
