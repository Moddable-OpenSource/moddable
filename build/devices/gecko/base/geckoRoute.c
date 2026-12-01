/*
 * Copyright (c) 2016-2026  Moddable Tech, Inc.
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

#include "geckoPins.h"

static uint8_t gUsartUsed[4];
static uint8_t gI2cUsed[2];

typedef struct {
	uint32_t	hz;
	uint8_t		channels;
} GeckoTimerUse;

static GeckoTimerUse gTimerUse[2];

#define FIND_LOC(portMacro, pinMacro, wantPort, wantIndex, locOut) \
	do { \
		int _loc; \
		(locOut) = -1; \
		for (_loc = 0; _loc < 32; _loc++) { \
			if ((portMacro(_loc) == (wantPort)) && (pinMacro(_loc) == (wantIndex))) { \
				(locOut) = _loc; \
				break; \
			} \
		} \
	} while (0)

#define TRY_USART(n, usart, clk, irq) \
	do { \
		int txLoc = -1, rxLoc = -1, clkLoc = -1, ok = 1; \
		if (tx >= 0) { \
			FIND_LOC(AF_USART##n##_TX_PORT, AF_USART##n##_TX_PIN, geckoPort(tx), geckoIndex(tx), txLoc); \
			if (txLoc < 0) ok = 0; \
		} \
		if (ok && (rx >= 0)) { \
			FIND_LOC(AF_USART##n##_RX_PORT, AF_USART##n##_RX_PIN, geckoPort(rx), geckoIndex(rx), rxLoc); \
			if (rxLoc < 0) ok = 0; \
		} \
		if (ok && (clock >= 0)) { \
			FIND_LOC(AF_USART##n##_CLK_PORT, AF_USART##n##_CLK_PIN, geckoPort(clock), geckoIndex(clock), clkLoc); \
			if (clkLoc < 0) ok = 0; \
		} \
		if (ok) { \
			if (gUsartUsed[n]) \
				sawUsed = 1; \
			else { \
				out->regs = (usart); \
				out->clock = (clk); \
				out->rxIrq = (irq); \
				out->index = (n); \
				out->txLoc = (int8_t)txLoc; \
				out->rxLoc = (int8_t)rxLoc; \
				out->clkLoc = (int8_t)clkLoc; \
				return 0; \
			} \
		} \
	} while (0)

int geckoRouteUsart(int tx, int rx, int clock, GeckoUsartRoute *out)
{
	int sawUsed = 0;

	if ((tx < 0) && (rx < 0) && (clock < 0))
		return -1;

	/* USART0 is the debug VCOM. Prefer a free higher USART when one can reach the pins. */
	TRY_USART(1, USART1, cmuClock_USART1, USART1_RX_IRQn);
#if USART_COUNT > 2
	TRY_USART(2, USART2, cmuClock_USART2, USART2_RX_IRQn);
#endif
#if USART_COUNT > 3
	TRY_USART(3, USART3, cmuClock_USART3, USART3_RX_IRQn);
#endif
	TRY_USART(0, USART0, cmuClock_USART0, USART0_RX_IRQn);
	return sawUsed ? -2 : -1;
}

#define TRY_I2C(n, i2c, clk) \
	do { \
		int sdaLoc = -1, sclLoc = -1; \
		FIND_LOC(AF_I2C##n##_SDA_PORT, AF_I2C##n##_SDA_PIN, geckoPort(sda), geckoIndex(sda), sdaLoc); \
		FIND_LOC(AF_I2C##n##_SCL_PORT, AF_I2C##n##_SCL_PIN, geckoPort(scl), geckoIndex(scl), sclLoc); \
		if ((sdaLoc >= 0) && (sclLoc >= 0)) { \
			out->regs = (i2c); \
			out->clock = (clk); \
			out->index = (n); \
			out->sdaLoc = (int8_t)sdaLoc; \
			out->sclLoc = (int8_t)sclLoc; \
			if (gI2cUsed[n]) \
				sawUsed = 1; \
			else \
				return 0; \
		} \
	} while (0)

int geckoRouteI2c(int sda, int scl, GeckoI2cRoute *out)
{
	int sawUsed = 0;

	if ((sda < 0) || (scl < 0))
		return -1;

	TRY_I2C(0, I2C0, cmuClock_I2C0);
#if I2C_COUNT > 1
	TRY_I2C(1, I2C1, cmuClock_I2C1);
#endif
	return sawUsed ? -2 : -1;
}

static int timerHasPin(int timer, int channel, int pin, int *locOut)
{
	int loc = -1;
	int port = geckoPort(pin);
	int index = geckoIndex(pin);

	if (0 == timer) {
		if (0 == channel)
			FIND_LOC(AF_TIMER0_CC0_PORT, AF_TIMER0_CC0_PIN, port, index, loc);
		else if (1 == channel)
			FIND_LOC(AF_TIMER0_CC1_PORT, AF_TIMER0_CC1_PIN, port, index, loc);
		else
			FIND_LOC(AF_TIMER0_CC2_PORT, AF_TIMER0_CC2_PIN, port, index, loc);
	}
	else {
		if (0 == channel)
			FIND_LOC(AF_TIMER1_CC0_PORT, AF_TIMER1_CC0_PIN, port, index, loc);
		else if (1 == channel)
			FIND_LOC(AF_TIMER1_CC1_PORT, AF_TIMER1_CC1_PIN, port, index, loc);
		else
			FIND_LOC(AF_TIMER1_CC2_PORT, AF_TIMER1_CC2_PIN, port, index, loc);
	}
	*locOut = loc;
	return loc >= 0;
}

int geckoRoutePwm(int pin, uint32_t hz, GeckoPwmRoute *out)
{
	int timer, channel, sawUsed = 0;

	if (pin < 0)
		return -1;

	for (timer = 0; timer < 2; timer++) {
		if (gTimerUse[timer].channels && (gTimerUse[timer].hz != hz)) {
			for (channel = 0; channel < 3; channel++) {
				int loc;
				if (timerHasPin(timer, channel, pin, &loc))
					sawUsed = 1;
			}
			continue;
		}
		for (channel = 0; channel < 3; channel++) {
			int loc;
			if (gTimerUse[timer].channels & (1 << channel))
				continue;
			if (!timerHasPin(timer, channel, pin, &loc))
				continue;
			out->regs = timer ? TIMER1 : TIMER0;
			out->clock = timer ? cmuClock_TIMER1 : cmuClock_TIMER0;
			out->timer = (uint8_t)timer;
			out->channel = (uint8_t)channel;
			out->loc = (uint8_t)loc;
			out->initTimer = gTimerUse[timer].channels ? 0 : 1;
			out->hz = hz;
			return 0;
		}
	}
	return sawUsed ? -2 : -1;
}

void geckoClaimUsart(uint8_t index)
{
	if (index < 4)
		gUsartUsed[index] = 1;
}

void geckoReleaseUsart(uint8_t index)
{
	if (index < 4)
		gUsartUsed[index] = 0;
}

void geckoClaimI2c(uint8_t index)
{
	if (index < 2)
		gI2cUsed[index] = 1;
}

void geckoReleaseI2c(uint8_t index)
{
	if (index < 2)
		gI2cUsed[index] = 0;
}

void geckoClaimPwm(uint8_t timer, uint8_t channel, uint32_t hz)
{
	if (timer > 1)
		return;
	if (!gTimerUse[timer].channels)
		gTimerUse[timer].hz = hz;
	gTimerUse[timer].channels |= 1 << channel;
}

void geckoReleasePwm(uint8_t timer, uint8_t channel)
{
	if (timer > 1)
		return;
	gTimerUse[timer].channels &= ~(1 << channel);
	if (!gTimerUse[timer].channels)
		gTimerUse[timer].hz = 0;
}
