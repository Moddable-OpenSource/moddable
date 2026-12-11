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

/*
	JavaScript pin numbers match modules/io/digital/digital.js:
	bank = pin >> 5, bit = pin & 0x1F. On this port that encoding is
	port * 16 + index (PA0 = 0, PB0 = 16, PF4 = 84).
*/

#ifndef __GECKOPINS_H__
#define __GECKOPINS_H__

#include <stdint.h>
#include "em_cmu.h"
#include "em_usart.h"
#include "em_i2c.h"
#include "em_timer.h"

#define geckoPort(pin)		((int)((pin) >> 4))
#define geckoIndex(pin)		((int)((pin) & 15))

typedef struct {
	USART_TypeDef		*regs;
	CMU_Clock_TypeDef	clock;
	IRQn_Type			rxIrq;
	uint8_t				index;
	int8_t				txLoc;
	int8_t				rxLoc;
	int8_t				clkLoc;
} GeckoUsartRoute;

typedef struct {
	I2C_TypeDef			*regs;
	CMU_Clock_TypeDef	clock;
	uint8_t				index;
	int8_t				sdaLoc;
	int8_t				sclLoc;
} GeckoI2cRoute;

typedef struct {
	TIMER_TypeDef		*regs;
	CMU_Clock_TypeDef	clock;
	uint8_t				timer;
	uint8_t				channel;
	uint8_t				loc;
	uint8_t				initTimer;
	uint32_t			hz;
} GeckoPwmRoute;

/* Negative pin arguments are "not connected". Returns 0, -1 (no route), or -2 (in use).
   On 0 and -2, out is filled. -2 still names the peripheral that can reach the pins. */
int geckoRouteUsart(int tx, int rx, int clk, GeckoUsartRoute *out);
int geckoRouteI2c(int sda, int scl, GeckoI2cRoute *out);
int geckoRoutePwm(int pin, uint32_t hz, GeckoPwmRoute *out);

void geckoClaimUsart(uint8_t index);
void geckoReleaseUsart(uint8_t index);
void geckoClaimI2c(uint8_t index);
void geckoReleaseI2c(uint8_t index);
void geckoClaimPwm(uint8_t timer, uint8_t channel, uint32_t hz);
void geckoReleasePwm(uint8_t timer, uint8_t channel);

void geckoSetupClocks(void);
void gecko_pause(uint32_t ms);
uint32_t gecko_memory_remaining(void);

#endif
