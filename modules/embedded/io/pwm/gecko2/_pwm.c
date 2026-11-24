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
#include "em_timer.h"
#include "geckoPins.h"

/*
	Series 2 routes PWM through GPIO->TIMERROUTE. There is no ROUTELOC.
	A pin takes the first free TIMER compare channel. Another pin on the
	same TIMER shares it when hz matches.
*/

#define kPwmChannels 3

typedef struct {
	xsSlot			obj;
	TIMER_TypeDef	*timer;
	uint32_t		pin;
	uint32_t		top;
	uint16_t		duty;
	uint8_t			resolution;
	uint8_t			index;
	uint8_t			channel;
} PWMRecord, *PWM;

typedef struct {
	uint8_t		channels;
	uint32_t	hz;			// requested: channels share a timer only at the same requested hz
	uint32_t	actualHz;	// what the prescaler and TOP produce, reported by the hz getter
} TimerUse;

static TimerUse gTimerUse[TIMER_COUNT];

static TIMER_TypeDef * const gTimerRegs[TIMER_COUNT] = {
	TIMER0,
#if TIMER_COUNT > 1
	TIMER1,
#endif
#if TIMER_COUNT > 2
	TIMER2,
#endif
#if TIMER_COUNT > 3
	TIMER3,
#endif
#if TIMER_COUNT > 4
	TIMER4,
#endif
#if TIMER_COUNT > 5
	TIMER5,
#endif
#if TIMER_COUNT > 6
	TIMER6,
#endif
#if TIMER_COUNT > 7
	TIMER7,
#endif
#if TIMER_COUNT > 8
	TIMER8,
#endif
#if TIMER_COUNT > 9
	TIMER9,
#endif
};

static const CMU_Clock_TypeDef gTimerClock[TIMER_COUNT] = {
	cmuClock_TIMER0,
#if TIMER_COUNT > 1
	cmuClock_TIMER1,
#endif
#if TIMER_COUNT > 2
	cmuClock_TIMER2,
#endif
#if TIMER_COUNT > 3
	cmuClock_TIMER3,
#endif
#if TIMER_COUNT > 4
	cmuClock_TIMER4,
#endif
#if TIMER_COUNT > 5
	cmuClock_TIMER5,
#endif
#if TIMER_COUNT > 6
	cmuClock_TIMER6,
#endif
#if TIMER_COUNT > 7
	cmuClock_TIMER7,
#endif
#if TIMER_COUNT > 8
	cmuClock_TIMER8,
#endif
#if TIMER_COUNT > 9
	cmuClock_TIMER9,
#endif
};

static const TIMER_Prescale_TypeDef gPrescale[] = {
	timerPrescale1, timerPrescale2, timerPrescale4, timerPrescale8,
	timerPrescale16, timerPrescale32, timerPrescale64, timerPrescale128,
	timerPrescale256, timerPrescale512, timerPrescale1024
};

static const uint32_t gPen[kPwmChannels] = {
	GPIO_TIMER_ROUTEEN_CC0PEN,
	GPIO_TIMER_ROUTEEN_CC1PEN,
	GPIO_TIMER_ROUTEEN_CC2PEN
};

static uint32_t pwmRoute(int pin)
{
	return ((uint32_t)geckoPort(pin) << _GPIO_TIMER_CC0ROUTE_PORT_SHIFT) |
		((uint32_t)geckoIndex(pin) << _GPIO_TIMER_CC0ROUTE_PIN_SHIFT);
}

static volatile uint32_t *pwmCcRoute(uint8_t timer, uint8_t channel)
{
	return &GPIO->TIMERROUTE[timer].CC0ROUTE + channel;
}

static void pwmLevel(PWM pwm, int value)
{
	uint32_t span = pwm->top + 1;
	uint32_t max = (1u << pwm->resolution) - 1;
	uint32_t level = (((uint32_t)value * span) + (max >> 1)) / max;		// 0 -> 0%, max -> span (compare above TOP: 100%)
	if (level > span)
		level = span;
	TIMER_CompareBufSet(pwm->timer, pwm->channel, level);
	pwm->duty = (uint16_t)value;
}

static int pwmFind(uint32_t hz, uint8_t *timerOut, uint8_t *channelOut, uint8_t *initOut)
{
	int timer, channel, sawUsed = 0;

	for (timer = 0; timer < TIMER_COUNT; timer++) {
		if (gTimerUse[timer].channels && (gTimerUse[timer].hz != hz)) {
			sawUsed = 1;
			continue;
		}
		for (channel = 0; channel < kPwmChannels; channel++) {
			if (gTimerUse[timer].channels & (1 << channel))
				continue;
			*timerOut = (uint8_t)timer;
			*channelOut = (uint8_t)channel;
			*initOut = gTimerUse[timer].channels ? 0 : 1;
			return 0;
		}
	}
	return sawUsed ? -2 : -1;
}

static void pwmClaim(uint8_t timer, uint8_t channel, uint32_t hz)
{
	if (!gTimerUse[timer].channels)
		gTimerUse[timer].hz = hz;
	gTimerUse[timer].channels |= (uint8_t)(1 << channel);
}

static void pwmRelease(uint8_t timer, uint8_t channel)
{
	gTimerUse[timer].channels &= (uint8_t)~(1 << channel);
	if (!gTimerUse[timer].channels)
		gTimerUse[timer].hz = 0;
}

void xs_pwm_constructor_(xsMachine *the)
{
	PWM pwm;
	int pin, hz = 10240, resolution = 10;
	uint8_t timer, channel, initTimer;
	int result;
	TIMER_TypeDef *regs;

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

	result = pwmFind((uint32_t)hz, &timer, &channel, &initTimer);
	if (-2 == result)
		xsUnknownError("in use");
	if (result)
		xsUnknownError("no route");

	regs = gTimerRegs[timer];
	CMU_ClockEnable(cmuClock_GPIO, true);
	CMU_ClockEnable(gTimerClock[timer], true);
	if (initTimer) {
		uint32_t clock = CMU_ClockFreqGet(gTimerClock[timer]);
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
		TIMER_Init(regs, &init);
		TIMER_TopSet(regs, top - 1);
		gTimerUse[timer].actualHz = (clock + ((actual * top) >> 1)) / (actual * top);
	}

	pwm = c_malloc(sizeof(PWMRecord));
	if (!pwm)
		xsRangeError("no memory");
	pwm->obj = xsThis;
	pwm->timer = regs;
	pwm->pin = (uint32_t)pin;
	pwm->top = TIMER_TopGet(regs);
	pwm->duty = 0;
	pwm->resolution = (uint8_t)resolution;
	pwm->index = timer;
	pwm->channel = channel;
	xsRemember(pwm->obj);
	xsmcSetHostData(xsThis, pwm);

	{
		TIMER_InitCC_TypeDef cc = TIMER_INITCC_DEFAULT;
		cc.mode = timerCCModePWM;
		TIMER_InitCC(regs, channel, &cc);
	}
	*pwmCcRoute(timer, channel) = pwmRoute(pin);
	GPIO->TIMERROUTE[timer].ROUTEEN |= gPen[channel];
	GPIO_PinModeSet((GPIO_Port_TypeDef)geckoPort(pin), geckoIndex(pin), gpioModePushPull, 0);
	builtinUsePin(pin);
	pwmClaim(timer, channel, (uint32_t)hz);
	TIMER_CompareBufSet(regs, channel, 0);
	TIMER_Enable(regs, true);
}

void xs_pwm_destructor_(void *data)
{
	PWM pwm = data;
	if (!pwm)
		return;
	if (pwm->timer) {
		GPIO->TIMERROUTE[pwm->index].ROUTEEN &= ~gPen[pwm->channel];
		*pwmCcRoute(pwm->index, pwm->channel) = _GPIO_TIMER_CC0ROUTE_RESETVALUE;
		pwmRelease(pwm->index, pwm->channel);
		if (!gTimerUse[pwm->index].channels)
			TIMER_Enable(pwm->timer, false);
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
	xsmcSetInteger(xsResult, (int)gTimerUse[pwm->index].actualHz);
}

void xs_pwm_get_resolution_(xsMachine *the)
{
	PWM pwm = xsmcGetHostDataValidate(xsThis, xs_pwm_destructor_);
	xsmcSetInteger(xsResult, pwm->resolution);
}
