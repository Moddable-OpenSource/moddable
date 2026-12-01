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

#include "geckoPins.h"

/* USART0 is the board-controller VCOM. Later IO classes check this claim. */
static uint8_t gUsartClaimed;

void geckoClaimUsart(uint8_t index)
{
	if (index < 8)
		gUsartClaimed |= (uint8_t)(1u << index);
}

void geckoReleaseUsart(uint8_t index)
{
	if (index < 8)
		gUsartClaimed &= (uint8_t)~(1u << index);
}

uint8_t geckoUsartClaimed(uint8_t index)
{
	if (index >= 8)
		return 1;
	return (uint8_t)((gUsartClaimed >> index) & 1u);
}

/* EUSART0 has its own clock mux. EUSART1 and later share EM01GRPCCLK. */
static uint8_t gEusartClaimed;

void geckoClaimEusart(uint8_t index)
{
	if (index < 8)
		gEusartClaimed |= (uint8_t)(1u << index);
}

void geckoReleaseEusart(uint8_t index)
{
	if (index < 8)
		gEusartClaimed &= (uint8_t)~(1u << index);
}

uint8_t geckoEusartClaimed(uint8_t index)
{
	if (index >= 8)
		return 1;
	return (uint8_t)((gEusartClaimed >> index) & 1u);
}
