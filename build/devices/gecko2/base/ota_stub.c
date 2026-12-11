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
	Reset stub at 0x08000000. Linked only when the update manifest sets
	GECKO2_OTA. This runs before the application copies .data, so it has
	no globals and calls nothing outside .ota_stub_text. Series 2 MSC
	program and erase stall instruction fetch; the wait loop stays in
	this page, which the copy never erases. A valid mark copies slot B
	onto slot A and then clears the mark, so a power loss retries.
*/

#include "em_device.h"
#include "ota_mark.h"

extern uint32_t __StackTop;
extern uint8_t _OTA_SLOT_A;
extern uint8_t _OTA_SLOT_B;
extern uint8_t _OTA_SLOT_SIZE;

#define STUB __attribute__((section(".ota_stub_text"), noinline, used))

STUB static int msc_wait(void)
{
	uint32_t timeOut = 10000000UL;
	uint32_t mask = MSC_STATUS_BUSY | MSC_STATUS_PENDING;

	while (timeOut--) {
		uint32_t status = MSC->STATUS;
		if (status & MSC_STATUS_INVADDR)
			return 0;
		if ((status & (MSC_STATUS_LOCKED | MSC_STATUS_REGLOCK)) && !(status & MSC_STATUS_BUSY))
			return 0;
		if ((status & mask) == 0) {
			if (status & (MSC_STATUS_LOCKED | MSC_STATUS_REGLOCK))
				return 0;
			return 1;
		}
	}
	return 0;
}

STUB static void msc_open(void)
{
	CMU->CLKEN1_SET = CMU_CLKEN1_MSC;
	MSC->LOCK = MSC_LOCK_LOCKKEY_UNLOCK;
	MSC->WRITECTRL_SET = MSC_WRITECTRL_WREN;
}

STUB static int msc_erase(uint32_t address)
{
	MSC->ADDRB = address;
	if (MSC->STATUS & MSC_STATUS_INVADDR)
		return 0;
	MSC->WRITECMD = MSC_WRITECMD_ERASEPAGE;
	if (!msc_wait())
		return 0;
	return msc_wait();
}

STUB static int msc_write(uint32_t address, const uint32_t *words, uint32_t bytes)
{
	if ((bytes < 4u) || (bytes & 3u))
		return 0;
	MSC->ADDRB = address;
	if (MSC->STATUS & MSC_STATUS_INVADDR)
		return 0;

	MSC->WDATA = *words++;
	bytes -= 4;
	while (bytes) {
		uint32_t timeOut = 10000000UL;
		while (timeOut-- && !(MSC->STATUS & MSC_STATUS_WDATAREADY))
			;
		if (!(MSC->STATUS & MSC_STATUS_WDATAREADY))
			return 0;
		MSC->WDATA = *words++;
		bytes -= 4;
	}
	MSC->WRITECMD = MSC_WRITECMD_WRITEEND;
	if (!msc_wait())
		return 0;
	return msc_wait();
}

STUB static int image_ok(uint32_t slotB, uint32_t slotA, uint32_t slotSize)
{
	uint32_t sp = *(uint32_t *)slotB;
	uint32_t reset = *(uint32_t *)(slotB + 4);
	uint32_t target;

	if ((sp < 0x20000000u) || (sp > 0x20080000u) || (sp & 3u))
		return 0;
	if ((reset & 1u) == 0)
		return 0;
	target = reset & ~1u;
	return (target >= slotA) && (target < (slotA + slotSize));
}

/* 1 valid, 0 absent, -1 present but not an image we can copy. */
STUB static int mark_valid(uint32_t mark, uint32_t slotB, uint32_t slotSize, uint32_t *lengthOut)
{
	uint32_t magic = *(uint32_t *)mark;
	uint32_t length = *(uint32_t *)(mark + 4);
	uint32_t crc = *(uint32_t *)(mark + 8);
	uint32_t crcBar = *(uint32_t *)(mark + 12);
	uint32_t got;
	const uint8_t *bytes;

	if (magic != kGecko2OTAMagic)
		return 0;
	if ((length < 8u) || (length > (slotSize - kGecko2OTAPage)) || (crcBar != ~crc))
		return -1;

	got = 0xFFFFFFFFu;
	bytes = (const uint8_t *)slotB;
	got = gecko2OTACrc32Update(got, bytes, length);
	if ((~got) != crc)
		return -1;
	*lengthOut = length;
	return 1;
}

STUB static int copy_image(uint32_t slotA, uint32_t slotB, uint32_t length)
{
	uint32_t done = 0;

	while (done < length) {
		uint32_t buffer[64];
		uint8_t *bytes = (uint8_t *)buffer;
		uint32_t pageLeft, n, program, i;

		if ((done & (kGecko2OTAPage - 1u)) == 0) {
			if (!msc_erase(slotA + done))
				return 0;
		}
		pageLeft = kGecko2OTAPage - (done & (kGecko2OTAPage - 1u));
		n = length - done;
		if (n > pageLeft)
			n = pageLeft;
		if (n > sizeof(buffer))
			n = sizeof(buffer);
		program = (n + 3u) & ~3u;
		if ((program > pageLeft) || (program & 3u))
			return 0;
		for (i = 0; i < program; i++)
			bytes[i] = 0xFF;
		for (i = 0; i < n; i++)
			bytes[i] = *(volatile uint8_t *)(slotB + done + i);
		if (!msc_write(slotA + done, buffer, program))
			return 0;
		done += n;
	}
	return 1;
}

STUB static void boot_slot(uint32_t slot)
{
	uint32_t sp = *(volatile uint32_t *)slot;
	uint32_t reset = *(volatile uint32_t *)(slot + 4);

	/* A normal reset leaves PRIMASK clear. The copy path disables IRQs.
	   Leaving them disabled stops SysTick, so the debugger's startup
	   delay never ends and the console stays silent. */
	*(volatile uint32_t *)0xE000ED08UL = slot;
	__asm volatile(
		"cpsie i\n"
		"msr msp, %0\n"
		"bx %1\n"
		:: "r"(sp), "r"(reset) : "memory");
	for (;;)
		;
}

STUB static void fault_loop(void)
{
	for (;;)
		;
}

STUB static void ota_stub_reset(void)
{
	uint32_t slotA = (uint32_t)&_OTA_SLOT_A;
	uint32_t slotB = (uint32_t)&_OTA_SLOT_B;
	uint32_t slotSize = (uint32_t)&_OTA_SLOT_SIZE;
	uint32_t mark = slotB + slotSize - kGecko2OTAPage;
	uint32_t length = 0;
	int valid;

	__asm volatile("cpsid i" ::: "memory");

	valid = mark_valid(mark, slotB, slotSize, &length);
	if ((valid < 0) || ((1 == valid) && !image_ok(slotB, slotA, slotSize))) {
		msc_open();
		msc_erase(mark);
		MSC->WRITECTRL_CLR = MSC_WRITECTRL_WREN;
		boot_slot(slotA);
	}
	if (1 != valid)
		boot_slot(slotA);

	msc_open();
	while (!copy_image(slotA, slotB, length) || !msc_erase(mark))
		;
	MSC->WRITECTRL_CLR = MSC_WRITECTRL_WREN;
	boot_slot(slotA);
}

typedef void (*ota_handler_t)(void);
typedef union {
	uint32_t *topOfStack;
	ota_handler_t handler;
} ota_vector_t;

__attribute__((section(".ota_stub_vectors"), used, aligned(128)))
const ota_vector_t ota_vectors[16] = {
	{ .topOfStack = &__StackTop },
	{ .handler = ota_stub_reset },
	[2 ... 15] = { .handler = fault_loop },
};
