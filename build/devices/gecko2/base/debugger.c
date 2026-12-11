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

#include "em_cmu.h"
#include "em_gpio.h"
#include "em_usart.h"
#include "xs.h"
#include "xsPlatform.h"
#include "xsHost.h"
#include "mc.defines.h"
#include "geckoPins.h"

#ifndef MODDEF_DEBUGGER_INTERFACE_USART
	#error gecko2 debugger requires defines.debugger.interface.USART
#endif
#if MODDEF_DEBUGGER_INTERFACE_USART != 0
	#error gecko2 VCOM debugger is USART0
#endif

#if mxDebug

#define DEBUGGER_PORT	USART0
#define DEBUGGER_RX_IRQ	USART0_RX_IRQn
#define RX_BUFFERSIZE	2048

static volatile struct {
	uint8_t		data[RX_BUFFERSIZE];
	uint16_t	readIdx;
	uint16_t	writeIdx;
	uint16_t	pendingBytes;
} gRx;

static void rxPush(uint8_t byte)
{
	if (gRx.pendingBytes < RX_BUFFERSIZE) {
		gRx.data[gRx.writeIdx] = byte;
		gRx.writeIdx = (gRx.writeIdx + 1) % RX_BUFFERSIZE;
		gRx.pendingBytes++;
	}
}

/* The FIFO is two bytes deep. A stuck RXDATAV must not spin in the IRQ. */
static void rxDrain(void)
{
	int n;

	for (n = 0; n < 8; n++) {
		if (0 == (DEBUGGER_PORT->STATUS & USART_STATUS_RXDATAV))
			break;
		rxPush((uint8_t)DEBUGGER_PORT->RXDATA);
	}
	USART_IntClear(DEBUGGER_PORT, USART_IF_RXDATAV | USART_IF_FERR | USART_IF_PERR | USART_IF_RXOF);
}

void USART0_RX_IRQHandler(void)
{
	rxDrain();
	/* Pico posts fxReceiveLoop from its CDC RX callback. ESP8266 calls
	   esp_schedule from the UART ISR. Wake gecko_pause the same way. */
	gecko_schedule();
}

/* Polled TX. Series 2 TXBL does not pend again after it is cleared while the
   shift register is empty, so an interrupt transmitter sends the login and
   then stalls. The instrument console uses this same USART_Tx. */
static void consoleTx(int c)
{
	USART_Tx(DEBUGGER_PORT, (uint8_t)c);
}

void modLog_transmit(const char *msg)
{
	uint8_t c;

	if (gThe) {
		while (0 != (c = c_read8(msg++)))
			fx_putc(gThe, c);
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
	consoleTx(c);
}

int ESP_getc(void)
{
	uint8_t byte;

	/* ESP8266 uart_rx_available drains the hardware FIFO on every read.
	   Bytes that never raised the IRQ are still sitting there. */
	NVIC_DisableIRQ(DEBUGGER_RX_IRQ);
	rxDrain();
	if (gRx.pendingBytes < 1) {
		NVIC_EnableIRQ(DEBUGGER_RX_IRQ);
		return -1;
	}
	byte = gRx.data[gRx.readIdx];
	gRx.readIdx = (gRx.readIdx + 1) % RX_BUFFERSIZE;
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

static void routeUsart0(int withRx)
{
	GPIO->USARTROUTE[0].TXROUTE =
		((uint32_t)MODDEF_DEBUGGER_TX_PORT << _GPIO_USART_TXROUTE_PORT_SHIFT) |
		((uint32_t)MODDEF_DEBUGGER_TX_PIN << _GPIO_USART_TXROUTE_PIN_SHIFT);
	GPIO->USARTROUTE[0].ROUTEEN = GPIO_USART_ROUTEEN_TXPEN;
	if (withRx) {
		GPIO->USARTROUTE[0].RXROUTE =
			((uint32_t)MODDEF_DEBUGGER_RX_PORT << _GPIO_USART_RXROUTE_PORT_SHIFT) |
			((uint32_t)MODDEF_DEBUGGER_RX_PIN << _GPIO_USART_RXROUTE_PIN_SHIFT);
		GPIO->USARTROUTE[0].ROUTEEN = GPIO_USART_ROUTEEN_TXPEN | GPIO_USART_ROUTEEN_RXPEN;
	}
}

void setupDebugger(void)
{
#if mxDebug
	USART_InitAsync_TypeDef init = USART_INITASYNC_DEFAULT;

	CMU_ClockEnable(cmuClock_USART0, true);
	GPIO_PinModeSet(MODDEF_DEBUGGER_TX_PORT, MODDEF_DEBUGGER_TX_PIN, gpioModePushPull, 1);
	GPIO_PinModeSet(MODDEF_DEBUGGER_RX_PORT, MODDEF_DEBUGGER_RX_PIN, gpioModeInputPull, 1);

	init.enable = usartDisable;
	init.baudrate = MODDEF_DEBUGGER_BAUD;
	USART_InitAsync(DEBUGGER_PORT, &init);
	routeUsart0(1);

	USART_IntClear(DEBUGGER_PORT, _USART_IF_MASK);
	USART_IntEnable(DEBUGGER_PORT, USART_IF_RXDATAV);
	NVIC_ClearPendingIRQ(DEBUGGER_RX_IRQ);
	NVIC_EnableIRQ(DEBUGGER_RX_IRQ);
	/* Radio is 4 and the link layer is 5. Priority 0 preempts both. */
	NVIC_SetPriority(DEBUGGER_RX_IRQ, 6);
	USART_Enable(DEBUGGER_PORT, usartEnable);

	geckoClaimUsart(0);
#elif mxInstrument
	USART_InitAsync_TypeDef init = USART_INITASYNC_DEFAULT;

	CMU_ClockEnable(cmuClock_USART0, true);
	GPIO_PinModeSet(MODDEF_DEBUGGER_TX_PORT, MODDEF_DEBUGGER_TX_PIN, gpioModePushPull, 1);

	init.enable = usartDisable;
	init.baudrate = MODDEF_DEBUGGER_BAUD;
	USART_InitAsync(USART0, &init);
	routeUsart0(0);

	USART_Enable(USART0, usartEnableTx);
	geckoClaimUsart(0);
#endif
}
