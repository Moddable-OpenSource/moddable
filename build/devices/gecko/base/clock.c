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

#include <errno.h>
#include <stdint.h>
#include "malloc.h"
#include "em_cmu.h"
#include "em_emu.h"
#include "em_rmu.h"
#include "geckoPins.h"

uint32_t gResetCause;

static volatile uint32_t gMilliseconds;
static volatile uint8_t gSchedule;

extern char __HeapBase;
extern char __HeapLimit;

void SysTick_Handler(void)
{
	gMilliseconds++;
}

void geckoSetupClocks(void)
{
	/* Stay on the reset HFRCO. Selecting ULFRCO as HFCLK stops the USART. */
	CMU_ClockSelectSet(cmuClock_HF, cmuSelect_HFRCO);
	CMU_ClockEnable(cmuClock_HFPER, true);
	CMU_ClockEnable(cmuClock_GPIO, true);
	SystemCoreClockUpdate();
	SysTick_Config(SystemCoreClock / 1000);

	gResetCause = RMU_ResetCauseGet();
	RMU_ResetCauseClear();
}

uint32_t gecko_milliseconds(void)
{
	return gMilliseconds;
}

void gecko_schedule(void)
{
	gSchedule = 1;
}

void gecko_delay(uint32_t ms)
{
	uint32_t end;

	if (!ms)
		return;

	/* Timer.delay must run the full interval. A debugger byte sets gSchedule. */
	end = gMilliseconds + ms;
	while ((int32_t)(end - gMilliseconds) > 0)
		EMU_EnterEM1();
}

void gecko_pause(uint32_t ms)
{
	uint32_t end;

	if (!ms)
		return;

	end = gMilliseconds + ms;
	while ((int32_t)(end - gMilliseconds) > 0) {
		if (gSchedule) {
			gSchedule = 0;
			return;
		}
		EMU_EnterEM1();
	}
}

void *_sbrk(intptr_t incr)
{
	static char *heap;
	char *prev;

	if (!heap)
		heap = &__HeapBase;
	if ((heap + incr) > &__HeapLimit) {
		errno = ENOMEM;
		return (void *)-1;
	}
	prev = heap;
	heap += incr;
	return prev;
}

uint32_t gecko_memory_remaining(void)
{
	struct mallinfo info = mallinfo();
	uint32_t heap = (uint32_t)(&__HeapLimit - &__HeapBase);

	/* uordblks is space malloc has handed out. The rest of the heap is free. */
	if (info.uordblks >= heap)
		return 0;
	return heap - (uint32_t)info.uordblks;
}
