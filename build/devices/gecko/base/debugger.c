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

#include "em_cmu.h"
#include "em_gpio.h"
#include "em_usart.h"
#include "xs.h"
#include "xsPlatform.h"
#include "xsHost.h"
#include "mc.defines.h"
#include "geckoPins.h"

#ifndef MODDEF_DEBUGGER_INTERFACE_USART
	#error Mighty Gecko debugger requires defines.debugger.interface.USART
#endif
#if MODDEF_DEBUGGER_INTERFACE_USART != 0
	#error Mighty Gecko VCOM debugger is USART0
#endif

#if mxDebug

#define DEBUGGER_PORT	USART0
#define DEBUGGER_RX_IRQ	USART0_RX_IRQn
#define DEBUGGER_TX_IRQ	USART0_TX_IRQn
#define BUFFERSIZE		256

static volatile struct {
	uint8_t		data[BUFFERSIZE];
	uint16_t	readIdx;
	uint16_t	writeIdx;
	uint16_t	pendingBytes;
} gRx, gTx;

void USART0_RX_IRQHandler(void)
{
	if (DEBUGGER_PORT->STATUS & USART_STATUS_RXDATAV) {
		uint8_t byte = (uint8_t)USART_Rx(DEBUGGER_PORT);
		if (gRx.pendingBytes < BUFFERSIZE) {
			gRx.data[gRx.writeIdx] = byte;
			gRx.writeIdx = (gRx.writeIdx + 1) % BUFFERSIZE;
			gRx.pendingBytes++;
		}
		USART_IntClear(DEBUGGER_PORT, USART_IF_RXDATAV);
	}
}

void USART0_TX_IRQHandler(void)
{
	if (DEBUGGER_PORT->STATUS & USART_STATUS_TXBL) {
		if (gTx.pendingBytes) {
			USART_Tx(DEBUGGER_PORT, gTx.data[gTx.readIdx]);
			gTx.readIdx = (gTx.readIdx + 1) % BUFFERSIZE;
			gTx.pendingBytes--;
		}
		if (!gTx.pendingBytes)
			USART_IntDisable(DEBUGGER_PORT, USART_IF_TXBL);
	}
	USART_IntClear(DEBUGGER_PORT, USART_IF_TXBL);
}

static void txByte(int c)
{
	while (gTx.pendingBytes >= BUFFERSIZE)
		;
	NVIC_DisableIRQ(DEBUGGER_TX_IRQ);
	gTx.data[gTx.writeIdx] = (uint8_t)c;
	gTx.writeIdx = (gTx.writeIdx + 1) % BUFFERSIZE;
	gTx.pendingBytes++;
	NVIC_EnableIRQ(DEBUGGER_TX_IRQ);
	USART_IntEnable(DEBUGGER_PORT, USART_IF_TXBL);
}

void modLog_transmit(const char *msg)
{
	uint8_t c;

	if (gThe) {
		while (0 != (c = c_read8(msg++)))
			fx_putc(gThe, c);
		fx_putc(gThe, 13);
		fx_putc(gThe, 10);
		fx_putc(gThe, 0);
	}
	else {
		while (0 != (c = c_read8(msg++)))
			ESP_putc(c);
		ESP_putc(13);
		ESP_putc(10);
		ESP_putc(0);
	}
}

void ESP_putc(int c)
{
	txByte(c);
}

int ESP_getc(void)
{
	uint8_t byte;

	if (gRx.pendingBytes < 1)
		return -1;
	NVIC_DisableIRQ(DEBUGGER_RX_IRQ);
	byte = gRx.data[gRx.readIdx];
	gRx.readIdx = (gRx.readIdx + 1) % BUFFERSIZE;
	gRx.pendingBytes--;
	NVIC_EnableIRQ(DEBUGGER_RX_IRQ);
	return byte;
}

uint8_t ESP_isReadable(void)
{
	return gRx.pendingBytes ? 1 : 0;
}

#elif mxInstrument

/* Plain-text console on the same VCOM pins. No xsbug protocol and no RX IRQ. */

static void consoleTx(int c)
{
	USART_Tx(USART0, (uint8_t)c);
}

void modLog_transmit(const char *msg)
{
	uint8_t c;

	while (0 != (c = c_read8(msg++))) {
		if ('\n' == c)
			consoleTx('\r');
		consoleTx(c);
	}
	consoleTx('\r');
	consoleTx('\n');
}

void ESP_putc(int c)
{
	consoleTx(c);
}

int ESP_getc(void)
{
	return -1;
}

uint8_t ESP_isReadable(void)
{
	return 0;
}

int _write(int file, char *ptr, int len)
{
	int i;

	(void)file;
	for (i = 0; i < len; i++) {
		if ('\n' == ptr[i])
			consoleTx('\r');
		consoleTx(ptr[i]);
	}
	return len;
}

#else

void modLog_transmit(const char *msg) {}
void ESP_putc(int c) { (void)c; }
int ESP_getc(void) { return -1; }
uint8_t ESP_isReadable(void) { return 0; }

#endif

void setupDebugger(void)
{
#if mxDebug
	USART_InitAsync_TypeDef init = USART_INITASYNC_DEFAULT;

	CMU_ClockEnable(cmuClock_USART0, true);
	GPIO_PinModeSet(MODDEF_DEBUGGER_ENABLE_PORT, MODDEF_DEBUGGER_ENABLE_PIN, gpioModePushPull, 1);
	GPIO_PinModeSet(MODDEF_DEBUGGER_TX_PORT, MODDEF_DEBUGGER_TX_PIN, gpioModePushPull, 1);
	GPIO_PinModeSet(MODDEF_DEBUGGER_RX_PORT, MODDEF_DEBUGGER_RX_PIN, gpioModeInput, 0);

	init.enable = usartDisable;
	init.baudrate = MODDEF_DEBUGGER_BAUD;
	USART_InitAsync(DEBUGGER_PORT, &init);

	DEBUGGER_PORT->ROUTEPEN = USART_ROUTEPEN_RXPEN | USART_ROUTEPEN_TXPEN;
	DEBUGGER_PORT->ROUTELOC0 &= ~(_USART_ROUTELOC0_TXLOC_MASK | _USART_ROUTELOC0_RXLOC_MASK);
	DEBUGGER_PORT->ROUTELOC0 |= MODDEF_DEBUGGER_TX_LOCATION << _USART_ROUTELOC0_TXLOC_SHIFT;
	DEBUGGER_PORT->ROUTELOC0 |= MODDEF_DEBUGGER_RX_LOCATION << _USART_ROUTELOC0_RXLOC_SHIFT;

	USART_IntClear(DEBUGGER_PORT, _USART_IF_MASK);
	USART_IntEnable(DEBUGGER_PORT, USART_IF_RXDATAV);
	NVIC_ClearPendingIRQ(DEBUGGER_RX_IRQ);
	NVIC_ClearPendingIRQ(DEBUGGER_TX_IRQ);
	NVIC_EnableIRQ(DEBUGGER_RX_IRQ);
	NVIC_EnableIRQ(DEBUGGER_TX_IRQ);
	USART_Enable(DEBUGGER_PORT, usartEnable);

	/* PA0/PA1/PA5 are already removed from the pin mask in debug builds. */
	geckoClaimUsart(0);
#elif mxInstrument
	USART_InitAsync_TypeDef init = USART_INITASYNC_DEFAULT;

	CMU_ClockEnable(cmuClock_USART0, true);
	GPIO_PinModeSet(MODDEF_DEBUGGER_ENABLE_PORT, MODDEF_DEBUGGER_ENABLE_PIN, gpioModePushPull, 1);
	GPIO_PinModeSet(MODDEF_DEBUGGER_TX_PORT, MODDEF_DEBUGGER_TX_PIN, gpioModePushPull, 1);

	init.enable = usartDisable;
	init.baudrate = MODDEF_DEBUGGER_BAUD;
	USART_InitAsync(USART0, &init);

	USART0->ROUTEPEN = USART_ROUTEPEN_TXPEN;
	USART0->ROUTELOC0 &= ~_USART_ROUTELOC0_TXLOC_MASK;
	USART0->ROUTELOC0 |= MODDEF_DEBUGGER_TX_LOCATION << _USART_ROUTELOC0_TXLOC_SHIFT;

	USART_Enable(USART0, usartEnableTx);
	geckoClaimUsart(0);
#endif
}
