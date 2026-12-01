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
#include "em_timer.h"
#include "geckoPins.h"

typedef struct {
	xsSlot			obj;
	TIMER_TypeDef	*timer;
	uint32_t		pin;
	uint32_t		hz;
	uint32_t		top;
	uint16_t		duty;
	uint8_t			resolution;
	uint8_t			index;
	uint8_t			channel;
} PWMRecord, *PWM;

static const TIMER_Prescale_TypeDef gPrescale[] = {
	timerPrescale1, timerPrescale2, timerPrescale4, timerPrescale8,
	timerPrescale16, timerPrescale32, timerPrescale64, timerPrescale128,
	timerPrescale256, timerPrescale512, timerPrescale1024
};

static const uint32_t gShift[3] = {
	_TIMER_ROUTELOC0_CC0LOC_SHIFT,
	_TIMER_ROUTELOC0_CC1LOC_SHIFT,
	_TIMER_ROUTELOC0_CC2LOC_SHIFT
};
static const uint32_t gMask[3] = {
	_TIMER_ROUTELOC0_CC0LOC_MASK,
	_TIMER_ROUTELOC0_CC1LOC_MASK,
	_TIMER_ROUTELOC0_CC2LOC_MASK
};
static const uint32_t gPen[3] = {
	TIMER_ROUTEPEN_CC0PEN,
	TIMER_ROUTEPEN_CC1PEN,
	TIMER_ROUTEPEN_CC2PEN
};

static void pwmLevel(PWM pwm, int value)
{
	uint32_t span = pwm->top + 1;
	uint32_t level = ((uint32_t)value * span) >> pwm->resolution;
	if (level > span)
		level = span;
	TIMER_CompareBufSet(pwm->timer, pwm->channel, level);
	pwm->duty = (uint16_t)value;
}

void xs_pwm_constructor_(xsMachine *the)
{
	PWM pwm;
	int pin, hz = 10240, resolution = 10;
	GeckoPwmRoute route;
	int result;

	xsmcVars(1);
	if (xsmcGet(xsVar(0), xsArg(0), xsID_from))
		xsUnknownError("from unimplemented");
	if (!xsmcGet(xsVar(0), xsArg(0), xsID_pin))
		xsUnknownError("pin required");
	pin = (int)builtinGetPin(the, &xsVar(0));
	if (!builtinIsPinFree(pin))
		xsUnknownError("in use");

	if (xsmcGet(xsVar(0), xsArg(0), xsID_hz)) {
		hz = xsmcToInteger(xsVar(0));
		if (hz <= 0)
			xsRangeError("invalid hz");
	}
	if (xsmcGet(xsVar(0), xsArg(0), xsID_resolution)) {
		resolution = xsmcToInteger(xsVar(0));
		if ((resolution <= 0) || (resolution > 16))
			xsRangeError("invalid resolution");
	}
	if (kIOFormatNumber != builtinInitializeFormat(the, kIOFormatNumber))
		xsRangeError("invalid format");
	builtinInitializeTarget(the);

	result = geckoRoutePwm(pin, (uint32_t)hz, &route);
	if (-2 == result)
		xsUnknownError("in use");
	if (result)
		xsUnknownError("no route");

	CMU_ClockEnable(route.clock, true);
	if (route.initTimer) {
		uint32_t clock = CMU_ClockFreqGet(route.clock);
		uint32_t period = 1u << resolution;
		uint32_t div = clock / ((uint32_t)hz * period);
		uint32_t prescale = 0;
		uint32_t actual, top;
		TIMER_Init_TypeDef init = TIMER_INIT_DEFAULT;

		if (!div)
			div = 1;
		while (((prescale + 1) < 11) && ((1u << (prescale + 1)) <= div))
			prescale++;
		actual = 1u << prescale;
		top = clock / ((uint32_t)hz * actual);
		if ((top < 2) || (top > 65536))
			xsRangeError("invalid hz");

		init.prescale = gPrescale[prescale];
		TIMER_Init(route.regs, &init);
		TIMER_TopSet(route.regs, top - 1);
	}

	pwm = c_malloc(sizeof(PWMRecord));
	if (!pwm)
		xsRangeError("no memory");
	pwm->obj = xsThis;
	pwm->timer = route.regs;
	pwm->pin = (uint32_t)pin;
	pwm->hz = (uint32_t)hz;
	pwm->top = TIMER_TopGet(route.regs);
	pwm->duty = 0;
	pwm->resolution = (uint8_t)resolution;
	pwm->index = route.timer;
	pwm->channel = route.channel;
	xsRemember(pwm->obj);
	xsmcSetHostData(xsThis, pwm);

	{
		TIMER_InitCC_TypeDef cc = TIMER_INITCC_DEFAULT;
		cc.mode = timerCCModePWM;
		TIMER_InitCC(route.regs, route.channel, &cc);
	}
	route.regs->ROUTELOC0 = (route.regs->ROUTELOC0 & ~gMask[route.channel]) |
		((uint32_t)route.loc << gShift[route.channel]);
	route.regs->ROUTEPEN |= gPen[route.channel];
	GPIO_PinModeSet((GPIO_Port_TypeDef)geckoPort(pin), geckoIndex(pin), gpioModePushPull, 0);
	builtinUsePin(pin);
	geckoClaimPwm(route.timer, route.channel, (uint32_t)hz);
	TIMER_CompareBufSet(route.regs, route.channel, 0);
	TIMER_Enable(route.regs, true);
}

void xs_pwm_destructor_(void *data)
{
	PWM pwm = data;
	if (!pwm)
		return;
	if (pwm->timer) {
		pwm->timer->ROUTEPEN &= ~gPen[pwm->channel];
		geckoReleasePwm(pwm->index, pwm->channel);
	}
	builtinFreePin(pwm->pin);
	c_free(pwm);
}

void xs_pwm_close_(xsMachine *the)
{
	PWM pwm = xsmcGetHostData(xsThis);
	if (pwm && xsmcGetHostDataValidate(xsThis, xs_pwm_destructor_)) {
		xsForget(pwm->obj);
		xs_pwm_destructor_(pwm);
		xsmcSetHostData(xsThis, NULL);
		xsmcSetHostDestructor(xsThis, NULL);
	}
}

void xs_pwm_write_(xsMachine *the)
{
	PWM pwm = xsmcGetHostDataValidate(xsThis, xs_pwm_destructor_);
	int max = (1 << pwm->resolution) - 1;
	int value = xsmcToInteger(xsArg(0));

	if ((value < 0) || (value > max))
		xsRangeError("invalid value");
	pwmLevel(pwm, value);
}

void xs_pwm_get_hz_(xsMachine *the)
{
	PWM pwm = xsmcGetHostDataValidate(xsThis, xs_pwm_destructor_);
	xsmcSetInteger(xsResult, (int)pwm->hz);
}

void xs_pwm_get_resolution_(xsMachine *the)
{
	PWM pwm = xsmcGetHostDataValidate(xsThis, xs_pwm_destructor_);
	xsmcSetInteger(xsResult, pwm->resolution);
}
