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

#include <errno.h>
#include <stddef.h>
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

/* USERDATA manufacturing token. Same address sl_device_init_hfxo reads. */
#define kHfxoMfgCtune 0x0FE00100UL

/* BRD2608A fallback when the factory token is blank. */
#define kHfxoBoardCtune 140
#define kHfxoPrecisionPpm 50

static int geckoHfxoCtune(void)
{
	int ctune = -1;
	int maxCtune = (int)(_HFXO_XTALCTRL_CTUNEXIANA_MASK >> _HFXO_XTALCTRL_CTUNEXIANA_SHIFT);

#if defined(_DEVINFO_MODXOCAL_HFXOCTUNEXIANA_MASK)
	if ((DEVINFO->MODULEINFO & _DEVINFO_MODULEINFO_HFXOCALVAL_MASK) == 0)
		ctune = (int)(DEVINFO->MODXOCAL & _DEVINFO_MODXOCAL_HFXOCTUNEXIANA_MASK);
#endif
	if ((ctune < 0) && (*(volatile uint16_t *)kHfxoMfgCtune != 0xFFFF))
		ctune = *(volatile uint16_t *)kHfxoMfgCtune;
	if ((ctune < 0) || (ctune > maxCtune))
		ctune = kHfxoBoardCtune;
	return ctune;
}

void SysTick_Handler(void)
{
	gMilliseconds++;
}

void geckoSetupClocks(void)
{
	CMU_HFXOInit_TypeDef hfxoInit = CMU_HFXOINIT_DEFAULT;
	int ctune = geckoHfxoCtune();
	int ctuneXo = ctune + (int)CMU_HFXOCTuneDeltaGet();
	int maxXo = (int)(_HFXO_XTALCTRL_CTUNEXOANA_MASK >> _HFXO_XTALCTRL_CTUNEXOANA_SHIFT);
	/* 39 MHz * (3039+1) / (1519+1) = 78 MHz. N stays inside 300..4095. */
	CMU_DPLLInit_TypeDef dpllInit = {
		.frequency = 78000000,
		.n = 3039,
		.m = 1519,
		.refClk = cmuSelect_HFXO,
		.edgeSel = cmuDPLLEdgeSel_Fall,
		.lockMode = cmuDPLLLockMode_Freq,
		.autoRecover = true,
		.ditherEn = false
	};

	/* Tune before the crystal starts. Changing CTUNE later moves SYSCLK. */
	hfxoInit.ctuneXiAna = (uint8_t)ctune;
	if (ctuneXo < 0)
		ctuneXo = 0;
	else if (ctuneXo > maxXo)
		ctuneXo = maxXo;
	hfxoInit.ctuneXoAna = (uint8_t)ctuneXo;

	CMU_HFXOInit(&hfxoInit);
	CMU_HFXOPrecisionSet(kHfxoPrecisionPpm);
	if (!CMU_DPLLLock(&dpllInit)) {
		for (;;)
			;
	}
	SystemHFRCODPLLClockSet(78000000);
	CMU_ClockSelectSet(cmuClock_SYSCLK, cmuSelect_HFRCODPLL);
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

/* Busy-waits on the SysTick counter, not gMilliseconds, so it also works with
   interrupts masked, as bit-banged protocols often are. Preemption only makes
   the delay longer. */
static void delayCycles(uint64_t remaining)
{
	uint32_t reload = SysTick->LOAD + 1;
	uint32_t last = SysTick->VAL;

	while (remaining) {
		uint32_t now = SysTick->VAL, elapsed;

		elapsed = (last >= now) ? (last - now) : (last + reload - now);		/* VAL counts down, then reloads */
		last = now;
		if (elapsed >= remaining)
			break;
		remaining -= elapsed;
	}
}

void gecko_delay_us(uint32_t us)
{
	delayCycles((uint64_t)us * (SystemCoreClock / 1000000));
}

void gecko_delay(uint32_t ms)
{
	uint32_t end, at, now;

	if (!ms)
		return;

	/* Timer.delay must run the full interval. A debugger byte sets gSchedule.
	   Sleep to the tick ms ticks ahead, then busy-wait the part of the first
	   millisecond that had already passed. */
	do {
		now = gMilliseconds;
		at = SysTick->VAL;
	} while (now != gMilliseconds);
	end = now + ms;
	while ((int32_t)(end - gMilliseconds) > 0)
		EMU_EnterEM1();
	delayCycles(SysTick->LOAD - at);
}
}

/* Sleep until ms elapse or gecko_schedule is called: by a message post, the
 * debugger UART, or the Bluetooth stack's host wakeup (lib/sisdk/sl_bluetooth.c).
 * gSchedule is tested with interrupts masked by PRIMASK, and WFI still wakes
 * on an interrupt pending under PRIMASK. A wakeup that arrives between the
 * test and the sleep ends the sleep instead of waiting for the next SysTick.
 */
void gecko_pause(uint32_t ms)
{
	uint32_t end;

	if (!ms)
		return;

	end = gMilliseconds + ms;
	while ((int32_t)(end - gMilliseconds) > 0) {
		__disable_irq();
		if (gSchedule) {
			gSchedule = 0;
			__enable_irq();
			return;
		}
		EMU_EnterEM1();
		__enable_irq();
	}
}

/* Digital images bump this pointer. A Bluetooth image wraps malloc onto
 * the memory manager, which already owns __HeapBase. Both must not.
 */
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

/* Declaration only. The memory manager defines this when the BLE image links it. */
extern size_t sl_memory_get_free_heap_size(void) __attribute__((weak));

uint32_t gecko_memory_remaining(void)
{
	if (sl_memory_get_free_heap_size)
		return (uint32_t)sl_memory_get_free_heap_size();

	struct mallinfo info = mallinfo();
	uint32_t heap = (uint32_t)(&__HeapLimit - &__HeapBase);

	/* uordblks is space malloc has handed out. The rest of the heap is free. */
	if (info.uordblks >= heap)
		return 0;
	return heap - (uint32_t)info.uordblks;
}
