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
 * Even/odd GPIO dispatcher for the calls in modules/io/digital/gecko2.
 * The digital-only image does not build sl_gpio.c, so this file owns
 * GPIO_EVEN_IRQHandler and GPIO_ODD_IRQHandler. A BLE image builds sl_gpio.c,
 * which owns those handlers, and links the Simplicity SDK gpiointerrupt.c
 * instead of this file. The public entry points match gpiointerrupt.h.
 */

#include <stddef.h>
#include "em_gpio.h"
#include "gpiointerrupt.h"

#define kGpioIntSlots 32

typedef struct {
	void *callback;
	void *context;
	uint8_t extended;
} GpioIntSlot;

static GpioIntSlot gSlots[kGpioIntSlots];

static uint32_t irqLock(void)
{
	uint32_t primask = __get_PRIMASK();

	__disable_irq();
	return primask;
}

static void irqUnlock(uint32_t primask)
{
	if (0 == primask)
		__enable_irq();
}

#define kGpioIrqPriority 6

static void enableLine(IRQn_Type irq)
{
	if (NVIC_GetEnableIRQ(irq))
		return;
	NVIC_SetPriority(irq, kGpioIrqPriority);
	NVIC_ClearPendingIRQ(irq);
	NVIC_EnableIRQ(irq);
}

static void dispatch(uint32_t flags)
{
	while (flags) {
		uint32_t index = (uint32_t)__builtin_ctz(flags);
		GpioIntSlot *slot = &gSlots[index];

		flags &= ~(1UL << index);
		if (NULL == slot->callback)
			continue;
		if (slot->extended) {
			GPIOINT_IrqCallbackPtrExt_t callback = slot->callback;
			callback((uint8_t)index, slot->context);
		}
		else {
			GPIOINT_IrqCallbackPtr_t callback = slot->callback;
			callback((uint8_t)index);
		}
	}
}

void GPIOINT_Init(void)
{
	enableLine(GPIO_ODD_IRQn);
	enableLine(GPIO_EVEN_IRQn);
}

void GPIOINT_CallbackRegister(uint8_t intNo, GPIOINT_IrqCallbackPtr_t callbackPtr)
{
	uint32_t primask;

	if (intNo >= kGpioIntSlots)
		return;

	primask = irqLock();
	gSlots[intNo].callback = (void *)callbackPtr;
	gSlots[intNo].context = NULL;
	gSlots[intNo].extended = 0;
	irqUnlock(primask);
}

unsigned int GPIOINT_CallbackRegisterExt(uint8_t pin, GPIOINT_IrqCallbackPtrExt_t callbackPtr, void *callbackCtx)
{
	uint32_t primask;
	unsigned int intNo = INTERRUPT_UNAVAILABLE;

	if (pin >= kGpioIntSlots)
		return intNo;

	primask = irqLock();
	if (NULL == gSlots[pin].callback) {
		gSlots[pin].callback = (void *)callbackPtr;
		gSlots[pin].context = callbackCtx;
		gSlots[pin].extended = 1;
		intNo = pin;
	}
	irqUnlock(primask);
	return intNo;
}

void GPIO_EVEN_IRQHandler(void)
{
	uint32_t flags = GPIO_IntGetEnabled() & ((_GPIO_IF_MASK) & 0x55555555UL);

	GPIO_IntClear(flags);
	dispatch(flags);
}

void GPIO_ODD_IRQHandler(void)
{
	uint32_t flags = GPIO_IntGetEnabled() & ((_GPIO_IF_MASK) & 0xAAAAAAAAUL);

	GPIO_IntClear(flags);
	dispatch(flags);
}
