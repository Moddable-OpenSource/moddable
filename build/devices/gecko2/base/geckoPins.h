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

/*
	JavaScript pin numbers match modules/io/digital/digital.js:
	bank = pin >> 5, bit = pin & 0x1F. On this port that encoding is
	port * 16 + index (PA0 = 0, PB0 = 16, PD7 = 55).
	EFR32MG26B510F3200IM68 exposes ports A through D, so two banks.
*/

#ifndef __GECKO2PINS_H__
#define __GECKO2PINS_H__

#include <stdint.h>

#define geckoPort(pin)		((int)((pin) >> 4))
#define geckoIndex(pin)		((int)((pin) & 15))

void geckoSetupClocks(void);
void gecko_pause(uint32_t ms);
void gecko_delay(uint32_t ms);
uint32_t gecko_milliseconds(void);
uint32_t gecko_memory_remaining(void);
void setupDebugger(void);

void geckoClaimUsart(uint8_t index);
void geckoReleaseUsart(uint8_t index);
uint8_t geckoUsartClaimed(uint8_t index);

/* EUSART is not the debugger USART. SPI claims the first free instance. */
void geckoClaimEusart(uint8_t index);
void geckoReleaseEusart(uint8_t index);
uint8_t geckoEusartClaimed(uint8_t index);

/* No-op unless the target defines flash.external. */
void gecko2ExternalFlashShutdown(void);
uint8_t gecko2ExternalFlashPresent(void);
uint32_t gecko2ExternalFlashSize(void);
uint32_t gecko2ExternalFlashBlock(void);
uint8_t gecko2ExternalFlashOpen(void);
void gecko2ExternalFlashClose(void);
uint8_t gecko2ExternalFlashRead(uint32_t offset, uint32_t size, uint8_t *dst);
uint8_t gecko2ExternalFlashWrite(uint32_t offset, uint32_t size, const uint8_t *src);
uint8_t gecko2ExternalFlashErase(uint32_t offset, uint32_t size);

#endif
