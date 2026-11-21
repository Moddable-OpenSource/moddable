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

#include "xsHost.h"
#include "mc.defines.h"
#include "modSPI.h"

#include "em_cmu.h"
#include "em_eusart.h"
#include "em_gpio.h"
#include "em_ldma.h"
#include "geckoPins.h"

#define SPI_CHUNKSIZE	(480)

#ifndef MODDEF_SPI_BUFFERSIZE
	#define MODDEF_SPI_BUFFERSIZE	SPI_CHUNKSIZE
#endif

#ifndef MODDEF_SPI_SCK_PIN
	#define MODDEF_SPI_SCK_PIN	-1
#endif
#ifndef MODDEF_SPI_MOSI_PIN
	#define MODDEF_SPI_MOSI_PIN	-1
#endif
#ifndef MODDEF_SPI_MISO_PIN
	#define MODDEF_SPI_MISO_PIN	-1
#endif

#define kMaxHz	20000000

/* Transfers this short are written by the CPU. Setting up DMA costs more. */
#define kSPIPolledMax	(32)

/* Last channel, so other users are free to take the low channels. */
#define kSPIDMAChannel	(DMA_CHAN_COUNT - 1)
#define kSPIDMAMask		(1UL << kSPIDMAChannel)

/* One descriptor moves at most 2048 units (XFERCNT is 11 bits, count - 1). */
#define kSPIDMAMaxBytes	(2048)

/* Below the radio (4) and link layer (5). The handler loads the next chunk. */
#define kSPIDMAPriority	(7)

typedef uint16_t (*modSPIBufferLoader)(uint8_t *data, uint16_t bytes, uint16_t *bitsOut);

static uint16_t modSpiLoadBufferAsIs(uint8_t *data, uint16_t bytes, uint16_t *bitsOut);
static uint16_t modSpiLoadBufferSwap16(uint8_t *data, uint16_t bytes, uint16_t *bitsOut);
static uint16_t modSpiLoadBufferRGB565LEtoRGB444(uint8_t *data, uint16_t bytes, uint16_t *bitsOut);
static uint16_t modSpiLoadBufferRGB332To16BE(uint8_t *data, uint16_t bytes, uint16_t *bitsOut);
static uint16_t modSpiLoadBufferGray256To16BE(uint8_t *data, uint16_t bytes, uint16_t *bitsOut);
static uint16_t modSpiLoadBufferGray16To16BE(uint8_t *data, uint16_t bytes, uint16_t *bitsOut);

static EUSART_TypeDef * const gEusartRegs[EUSART_COUNT] = {
	EUSART0,
#if EUSART_COUNT > 1
	EUSART1,
#endif
#if EUSART_COUNT > 2
	EUSART2,
#endif
#if EUSART_COUNT > 3
	EUSART3,
#endif
};

static const CMU_Clock_TypeDef gEusartClock[EUSART_COUNT] = {
	cmuClock_EUSART0,
#if EUSART_COUNT > 1
	cmuClock_EUSART1,
#endif
#if EUSART_COUNT > 2
	cmuClock_EUSART2,
#endif
#if EUSART_COUNT > 3
	cmuClock_EUSART3,
#endif
};

static const LDMA_PeripheralSignal_t gEusartTxSignal[EUSART_COUNT] = {
	ldmaPeripheralSignal_EUSART0_TXFL,
#if EUSART_COUNT > 1
	ldmaPeripheralSignal_EUSART1_TXFL,
#endif
#if EUSART_COUNT > 2
	ldmaPeripheralSignal_EUSART2_TXFL,
#endif
#if EUSART_COUNT > 3
	ldmaPeripheralSignal_EUSART3_TXFL,
#endif
};

static modSPIConfiguration gConfig;
static EUSART_TypeDef *gEusart;
static uint8_t gEusartIndex;
static uint8_t gSPIInited;
static uint32_t *gSPITxBuffer;		// two slots of MODDEF_SPI_BUFFERSIZE
static uint32_t *gSPILoad;			// slot the loader writes into

/*
	Bulk transmit state, shared with LDMA_IRQHandler.

	The caller's buffer is converted a chunk at a time into one of two slots.
	While DMA sends one slot, the other is loaded. The handler starts the
	loaded slot and then refills the one that just finished. Data that needs
	no conversion is not copied: a slot then points into the caller's buffer,
	which the caller leaves alone until the next flush.

	gDMABusy clears when the last slot has been handed to the EUSART, which
	is before the last byte is on the wire. modSPIFlush waits for gDMABusy
	and then for TXC, so CS and D/C may change once it returns.
*/
static LDMA_TransferCfg_t gTransferCfg;
static LDMA_Descriptor_t gDescriptor;
static modSPIBufferLoader gSPILoader;
static uint8_t *gSPIData;
static volatile int32_t gSPIDataCount;
static volatile uint16_t gSlotBytes[2];		// 0 when the slot is empty
static const uint8_t *gSlotSource[2];		// slot buffer, or the caller's buffer for as-is data
static volatile uint8_t gXferSlot;
static volatile uint8_t gDMABusy;
static uint8_t gTxPending;					// DMA sent data and TXC has not been seen

/* Each configuration has its own bit rate (an SD card starts at 400 kHz, a
   display runs at 20 MHz). SDIV changes only while the EUSART is disabled. */
static uint32_t gClockFreq;
static int16_t gSDiv = -1;

static int eusartFindFree(void)
{
	uint8_t pass, index;

	for (pass = 0; pass < 2; pass++) {
		for (index = 0; index < EUSART_COUNT; index++) {
			if ((0 == pass) && EUSART_EM2_CAPABLE(index))
				continue;
			if (!geckoEusartClaimed(index))
				return (int)index;
		}
	}
	return -1;
}

static void eusartClockOn(uint8_t index)
{
	CMU_ClockSelectSet(cmuClock_EM01GRPCCLK, cmuSelect_HFRCODPLL);
	if (0 == index)
		CMU_ClockSelectSet(cmuClock_EUSART0CLK, cmuSelect_EM01GRPCCLK);
	CMU_ClockEnable(gEusartClock[index], true);
	CMU_ClockEnable(cmuClock_GPIO, true);
}

static uint32_t routePin(int pin, uint32_t portShift, uint32_t pinShift)
{
	return ((uint32_t)geckoPort(pin) << portShift) | ((uint32_t)geckoIndex(pin) << pinShift);
}

static void spiFlushRx(EUSART_TypeDef *eusart)
{
	while (eusart->STATUS & EUSART_STATUS_RXFL)
		(void)eusart->RXDATA;
}

/* Keep the TX FIFO full instead of a TX/RX round trip per byte. RX is left
   to overflow and flushed at the end. (RXBLOCKEN looks like the better
   choice, but after RXBLOCKDIS the receiver stops delivering frames.)
   TXC is set when the FIFO and shift register are empty, so the caller may
   change D/C or CS on return. A single byte keeps the round trip, since TXC
   may still read as set right after the write. */
static void spiWrite(const uint8_t *data, uint32_t count)
{
	EUSART_TypeDef *eusart = gEusart;

	if (count < 2) {
		if (count) {
			spiFlushRx(eusart);
			EUSART_Spi_TxRx(eusart, *data);
		}
		return;
	}

	while (count--) {
		while (!(eusart->STATUS & EUSART_STATUS_TXFL))
			;
		eusart->TXDATA = *data++;
	}
	while (!(eusart->STATUS & EUSART_STATUS_TXC))
		;
	spiFlushRx(eusart);
}

static void spiRead(uint8_t *data, uint32_t count)
{
	spiFlushRx(gEusart);
	while (count--) {
		uint8_t out = *data;
		*data++ = (uint8_t)EUSART_Spi_TxRx(gEusart, out);
	}
}

static void loadSlot(uint8_t slot)
{
	uint16_t loaded, bitsOut;

	if (gSPIDataCount <= 0)
		return;

	if (modSpiLoadBufferAsIs == gSPILoader) {
		/* No conversion: DMA from the caller's buffer, which stays valid
		   until the next flush. */
		uint16_t bytes = (gSPIDataCount <= kSPIDMAMaxBytes) ? (uint16_t)gSPIDataCount : kSPIDMAMaxBytes;
		gSlotSource[slot] = gSPIData;
		gSPIData += bytes;
		gSPIDataCount -= bytes;
		gSlotBytes[slot] = bytes;
		return;
	}

	gSPILoad = (uint32_t *)((uint8_t *)gSPITxBuffer + (slot * MODDEF_SPI_BUFFERSIZE));
	gSlotSource[slot] = (const uint8_t *)gSPILoad;
	loaded = (gSPILoader)(gSPIData, (gSPIDataCount <= SPI_CHUNKSIZE) ? (uint16_t)gSPIDataCount : SPI_CHUNKSIZE, &bitsOut);
	if (!loaded) {
		gSPIDataCount = 0;
		return;
	}
	gSPIData += loaded;
	gSPIDataCount -= loaded;
	gSlotBytes[slot] = (uint16_t)((bitsOut + 7) >> 3);
}

static void startSlot(uint8_t slot)
{
	gXferSlot = slot;
	gDescriptor = (LDMA_Descriptor_t)LDMA_DESCRIPTOR_SINGLE_M2P_BYTE(gSlotSource[slot], &gEusart->TXDATA, gSlotBytes[slot]);
	LDMA_StartTransfer(kSPIDMAChannel, &gTransferCfg, &gDescriptor);
}

/* This is the only LDMA handler when SPI is in the build. It replaces the
   weak one in build/devices/gecko2/lib/sisdk/sl_bluetooth.c, which only
   clears stray flags raised during radio startup, so do the same for
   channels this module does not own. RAIL uses a channel only when given
   one with sl_rail_use_dma(), which this port does not call. */
void LDMA_IRQHandler(void)
{
	uint32_t all = LDMA->IF, pending = all & LDMA->IEN;

	if (all & ~(kSPIDMAMask | LDMA_IF_ERROR))
		LDMA->IF_CLR = all & ~(kSPIDMAMask | LDMA_IF_ERROR);

	if (pending & kSPIDMAMask) {
		uint8_t done = gXferSlot, next = !done;

		LDMA->IF_CLR = kSPIDMAMask;
		gSlotBytes[done] = 0;
		if (gSlotBytes[next]) {
			startSlot(next);
			loadSlot(done);
		}
		else
			gDMABusy = 0;
	}

	if (pending & LDMA_IF_ERROR) {
		/* Bus error. Stop rather than leave modSPIFlush waiting forever. */
		LDMA->IF_CLR = LDMA_IF_ERROR;
		LDMA_StopTransfer(kSPIDMAChannel);
		gSlotBytes[0] = gSlotBytes[1] = 0;
		gSPIDataCount = 0;
		gDMABusy = 0;
	}
}

void modSPIFlush(void)
{
	if (!gEusart)
		return;

	while (gDMABusy)
		;

	if (gTxPending) {
		while (!(gEusart->STATUS & EUSART_STATUS_TXC))
			;
		spiFlushRx(gEusart);
		gTxPending = 0;
	}
}

// Round toward slower: emlib rounds toward faster, so 20 MHz from 78 MHz became 26 MHz.
static void spiSetHz(uint32_t hz)
{
	uint32_t sdiv;

	if ((0 == hz) || (hz > kMaxHz))
		hz = kMaxHz;
	sdiv = ((gClockFreq + hz - 1) / hz) - 1;
	if (sdiv > 255)
		sdiv = 255;
	if ((int16_t)sdiv == gSDiv)
		return;

	EUSART_Enable(gEusart, eusartDisable);		// waits until disabled
	gEusart->CFG2 = (gEusart->CFG2 & ~_EUSART_CFG2_SDIV_MASK) | (sdiv << _EUSART_CFG2_SDIV_SHIFT);
	EUSART_Enable(gEusart, eusartEnable);
	gSDiv = (int16_t)sdiv;
}

void modSPIActivateConfiguration(modSPIConfiguration config)
{
	modSPIFlush();

	if (config == gConfig)
		return;

	if (gConfig)
		(gConfig->doChipSelect)(0, gConfig);

	gConfig = config;
	if (gConfig) {
		spiSetHz(gConfig->hz);
		(gConfig->doChipSelect)(1, gConfig);
	}
}

void modSPIInit(modSPIConfiguration config)
{
	int index, sck, mosi, miso;
	uint32_t hz, freq, clkdiv;
	EUSART_SpiAdvancedInit_TypeDef advanced = EUSART_SPI_ADVANCED_INIT_DEFAULT;
	EUSART_SpiInit_TypeDef init = EUSART_SPI_MASTER_INIT_DEFAULT_HF;
	LDMA_Init_t ldmaInit = LDMA_INIT_DEFAULT;

	if (gSPIInited)
		return;

	index = eusartFindFree();
	if (index < 0)
		return;

	hz = config->hz;
	if ((0 == hz) || (hz > kMaxHz))
		hz = kMaxHz;

	eusartClockOn((uint8_t)index);
	freq = CMU_ClockFreqGet(gEusartClock[index]);
	clkdiv = freq / hz;
	if (!freq || (hz > freq) || (clkdiv < 1) || ((clkdiv - 1) > 255)) {
		CMU_ClockEnable(gEusartClock[index], false);
		return;
	}

	gSPITxBuffer = c_malloc(MODDEF_SPI_BUFFERSIZE * 2);
	if (!gSPITxBuffer) {
		CMU_ClockEnable(gEusartClock[index], false);
		return;
	}

	sck = (254 == config->clock_pin) ? MODDEF_SPI_SCK_PIN : config->clock_pin;
	mosi = (254 == config->mosi_pin) ? MODDEF_SPI_MOSI_PIN : config->mosi_pin;
	miso = (254 == config->miso_pin) ? MODDEF_SPI_MISO_PIN : config->miso_pin;

	gEusart = gEusartRegs[index];
	gEusartIndex = (uint8_t)index;
	GPIO->EUSARTROUTE[index].ROUTEEN = _GPIO_EUSART_ROUTEEN_RESETVALUE;

	if (sck >= 0) {
		GPIO_PinModeSet((GPIO_Port_TypeDef)geckoPort(sck), geckoIndex(sck), gpioModePushPull, 0);
		GPIO->EUSARTROUTE[index].SCLKROUTE = routePin(sck, _GPIO_EUSART_SCLKROUTE_PORT_SHIFT, _GPIO_EUSART_SCLKROUTE_PIN_SHIFT);
		GPIO->EUSARTROUTE[index].ROUTEEN |= GPIO_EUSART_ROUTEEN_SCLKPEN;
	}
	if (mosi >= 0) {
		GPIO_PinModeSet((GPIO_Port_TypeDef)geckoPort(mosi), geckoIndex(mosi), gpioModePushPull, 0);
		GPIO->EUSARTROUTE[index].TXROUTE = routePin(mosi, _GPIO_EUSART_TXROUTE_PORT_SHIFT, _GPIO_EUSART_TXROUTE_PIN_SHIFT);
		GPIO->EUSARTROUTE[index].ROUTEEN |= GPIO_EUSART_ROUTEEN_TXPEN;
	}
	if (miso >= 0) {
		GPIO_PinModeSet((GPIO_Port_TypeDef)geckoPort(miso), geckoIndex(miso), gpioModeInputPull, 1);		// SD data out idles high
		GPIO->EUSARTROUTE[index].RXROUTE = routePin(miso, _GPIO_EUSART_RXROUTE_PORT_SHIFT, _GPIO_EUSART_RXROUTE_PIN_SHIFT);
		GPIO->EUSARTROUTE[index].ROUTEEN |= GPIO_EUSART_ROUTEEN_RXPEN;
	}

	/* emlib computes SDIV = (freq / bitRate) - 1, rounding toward faster. Pass
	   the rate of the slower-rounded divider, so the EUSART needs no
	   reprogramming before its first transfer. */
	{
		uint32_t sdiv = ((freq + hz - 1) / hz) - 1;
		if (sdiv > 255)
			sdiv = 255;
		hz = freq / (sdiv + 1);
	}

	advanced.msbFirst = true;
	advanced.autoCsEnable = false;
	init.bitRate = hz;
	init.clockMode = eusartClockMode0;
	init.advancedSettings = &advanced;
	EUSART_SpiInit(gEusart, &init);
	geckoClaimEusart((uint8_t)index);
	gClockFreq = freq;
	gSDiv = (int16_t)((gEusart->CFG2 & _EUSART_CFG2_SDIV_MASK) >> _EUSART_CFG2_SDIV_SHIFT);

	/* LDMA_Init disables every channel. No other part of this port owns one:
	   the BLE glue only clears stray flags, and RAIL is not given a channel. */
	ldmaInit.ldmaInitIrqPriority = kSPIDMAPriority;
	LDMA_Init(&ldmaInit);
	gTransferCfg = (LDMA_TransferCfg_t)LDMA_TRANSFER_CFG_PERIPHERAL(gEusartTxSignal[index]);
	gSlotBytes[0] = gSlotBytes[1] = 0;
	gSPIDataCount = 0;
	gDMABusy = 0;
	gTxPending = 0;

	gSPIInited = 1;
	gConfig = config;
	if (config->doChipSelect)
		(config->doChipSelect)(0, config);
}

void modSPIUninit(modSPIConfiguration config)
{
	if (!gSPIInited)
		return;
	modSPIFlush();
	LDMA_StopTransfer(kSPIDMAChannel);
	if (config == gConfig)
		gConfig = NULL;
	EUSART_Reset(gEusart);
	GPIO->EUSARTROUTE[gEusartIndex].ROUTEEN = _GPIO_EUSART_ROUTEEN_RESETVALUE;
	geckoReleaseEusart(gEusartIndex);
	CMU_ClockEnable(gEusartClock[gEusartIndex], false);
	if (gSPITxBuffer) {
		c_free(gSPITxBuffer);
		gSPITxBuffer = NULL;
	}
	gEusart = NULL;
	gSDiv = -1;
	gSPIInited = 0;
}

static void modSPITxCommon(modSPIConfiguration config, uint8_t *data, uint16_t count, modSPIBufferLoader loader)
{
	if (!gEusart || !gSPITxBuffer || !count)
		return;

	modSPIActivateConfiguration(config);		// waits for the previous transfer

	if (count <= kSPIPolledMax) {
		uint16_t bitsOut, loaded;

		gSPILoad = gSPITxBuffer;
		while (count > 0) {
			loaded = (loader)(data, (count <= SPI_CHUNKSIZE) ? count : SPI_CHUNKSIZE, &bitsOut);
			if (!loaded)
				break;
			count -= loaded;
			data += loaded;
			spiWrite((const uint8_t *)gSPITxBuffer, ((uint32_t)bitsOut + 7) >> 3);
		}
		return;
	}

	gSPILoader = loader;
	gSPIData = data;
	gSPIDataCount = count;
	gSlotBytes[0] = gSlotBytes[1] = 0;
	loadSlot(0);
	loadSlot(1);
	if (!gSlotBytes[0])
		return;

	gDMABusy = 1;
	gTxPending = 1;
	startSlot(0);

	if (config->sync)
		modSPIFlush();
}

void modSPITx(modSPIConfiguration config, uint8_t *data, uint16_t count)
{
	modSPITxCommon(config, data, count, modSpiLoadBufferAsIs);
}

void modSPITxSwap16(modSPIConfiguration config, uint8_t *data, uint16_t count)
{
	modSPITxCommon(config, data, count, modSpiLoadBufferSwap16);
}

void modSPITxRGB565LEtoRGB444(modSPIConfiguration config, uint8_t *data, uint16_t count)
{
	modSPITxCommon(config, data, count, modSpiLoadBufferRGB565LEtoRGB444);
}

void modSPITxRGB332To16BE(modSPIConfiguration config, uint8_t *data, uint16_t count)
{
	modSPITxCommon(config, data, count, modSpiLoadBufferRGB332To16BE);
}

void modSPITxGray256To16BE(modSPIConfiguration config, uint8_t *data, uint16_t count)
{
	modSPITxCommon(config, data, count, modSpiLoadBufferGray256To16BE);
}

void modSPITxGray16To16BE(modSPIConfiguration config, uint8_t *data, uint16_t count)
{
	modSPITxCommon(config, data, count, modSpiLoadBufferGray16To16BE);
}

void modSPITxCLUT16To16BE(modSPIConfiguration config, uint8_t *data, uint16_t count, uint16_t *colors)
{
	(void)config;
	(void)data;
	(void)count;
	(void)colors;
}

void modSPITxRx(modSPIConfiguration config, uint8_t *data, uint16_t count)
{
	if (!gEusart)
		return;
	modSPIActivateConfiguration(config);		// waits for the previous transfer
	spiRead(data, count);
}

uint16_t modSpiLoadBufferAsIs(uint8_t *data, uint16_t bytes, uint16_t *bitsOut)
{
	uint32_t *from = (uint32_t *)data, *to = gSPILoad;
	uint16_t result = bytes;
	uint8_t longs;

	*bitsOut = bytes << 3;
	while (bytes >= 64) {
		*to++ = *from++;
		*to++ = *from++;
		*to++ = *from++;
		*to++ = *from++;
		*to++ = *from++;
		*to++ = *from++;
		*to++ = *from++;
		*to++ = *from++;
		*to++ = *from++;
		*to++ = *from++;
		*to++ = *from++;
		*to++ = *from++;
		*to++ = *from++;
		*to++ = *from++;
		*to++ = *from++;
		*to++ = *from++;
		bytes -= 64;
	}
	longs = (bytes + 3) >> 2;
	while (longs--)
		*to++ = *from++;
	return result;
}

uint16_t modSpiLoadBufferSwap16(uint8_t *data, uint16_t bytes, uint16_t *bitsOut)
{
	uint32_t *from = (uint32_t *)data;
	uint32_t *to = gSPILoad;
	const uint32_t mask = 0x00ff00ff;
	uint32_t twoPixels;
	uint16_t result = bytes;
	uint8_t longs;

	*bitsOut = bytes << 3;
	while (bytes >= 64) {
		twoPixels = *from++; *to++ = ((twoPixels & mask) << 8) | ((twoPixels >> 8) & mask);
		twoPixels = *from++; *to++ = ((twoPixels & mask) << 8) | ((twoPixels >> 8) & mask);
		twoPixels = *from++; *to++ = ((twoPixels & mask) << 8) | ((twoPixels >> 8) & mask);
		twoPixels = *from++; *to++ = ((twoPixels & mask) << 8) | ((twoPixels >> 8) & mask);
		twoPixels = *from++; *to++ = ((twoPixels & mask) << 8) | ((twoPixels >> 8) & mask);
		twoPixels = *from++; *to++ = ((twoPixels & mask) << 8) | ((twoPixels >> 8) & mask);
		twoPixels = *from++; *to++ = ((twoPixels & mask) << 8) | ((twoPixels >> 8) & mask);
		twoPixels = *from++; *to++ = ((twoPixels & mask) << 8) | ((twoPixels >> 8) & mask);
		twoPixels = *from++; *to++ = ((twoPixels & mask) << 8) | ((twoPixels >> 8) & mask);
		twoPixels = *from++; *to++ = ((twoPixels & mask) << 8) | ((twoPixels >> 8) & mask);
		twoPixels = *from++; *to++ = ((twoPixels & mask) << 8) | ((twoPixels >> 8) & mask);
		twoPixels = *from++; *to++ = ((twoPixels & mask) << 8) | ((twoPixels >> 8) & mask);
		twoPixels = *from++; *to++ = ((twoPixels & mask) << 8) | ((twoPixels >> 8) & mask);
		twoPixels = *from++; *to++ = ((twoPixels & mask) << 8) | ((twoPixels >> 8) & mask);
		twoPixels = *from++; *to++ = ((twoPixels & mask) << 8) | ((twoPixels >> 8) & mask);
		twoPixels = *from++; *to++ = ((twoPixels & mask) << 8) | ((twoPixels >> 8) & mask);
		bytes -= 64;
	}
	longs = (bytes + 3) >> 2;
	while (longs--) {
		twoPixels = *from++;
		*to++ = ((twoPixels & mask) << 8) | ((twoPixels >> 8) & mask);
	}
	return result;
}

uint16_t modSpiLoadBufferRGB565LEtoRGB444(uint8_t *data, uint16_t bytes, uint16_t *bitsOut)
{
	uint16_t *from = (uint16_t *)data;
	uint8_t *to = (uint8_t *)gSPILoad;
	uint16_t remain;

	if (bytes > MODDEF_SPI_BUFFERSIZE)
		bytes = MODDEF_SPI_BUFFERSIZE;
	*bitsOut = (bytes >> 1) * 12;
	remain = bytes >> 2;
	while (remain--) {
		uint8_t r, g, b;
		uint16_t rgb565 = *from++;
		r = rgb565 >> 12, g = (rgb565 >> 7) & 0x0F, b = (rgb565 >> 1) & 0x0F;
		*to++ = (r << 4) | g;
		rgb565 = *from++;
		r = rgb565 >> 12;
		*to++ = (b << 4) | r;
		g = (rgb565 >> 7) & 0x0F, b = (rgb565 >> 1) & 0x0F;
		*to++ = (g << 4) | b;
	}
	if (bytes & 2) {
		uint8_t r, g, b;
		uint16_t rgb565 = *from;
		r = rgb565 >> 12, g = (rgb565 >> 7) & 0x0F, b = (rgb565 >> 1) & 0x0F;
		*to++ = (r << 4) | g;
		*to = b << 4;
	}
	return bytes;
}

uint16_t modSpiLoadBufferRGB332To16BE(uint8_t *data, uint16_t bytes, uint16_t *bitsOut)
{
	uint8_t *from = data;
	uint32_t *to = gSPILoad;
	uint16_t remain;

	if (bytes > (MODDEF_SPI_BUFFERSIZE >> 1))
		bytes = MODDEF_SPI_BUFFERSIZE >> 1;
	*bitsOut = bytes << 4;
	remain = bytes;
	while (remain >= 2) {
		uint8_t rgb332, r, g, b;
		uint16_t pixela, pixelb;

		rgb332 = *from++;
		r = rgb332 >> 5, g = (rgb332 >> 2) & 0x07, b = rgb332 & 0x03;
		r = (r << 2) | (r >> 2), g |= g << 3, b = (b << 3) | (b << 1) | (b >> 1);
		pixela = (r << 11) | (g << 5) | b;
		pixela = (pixela >> 8) | (pixela << 8);
		rgb332 = *from++;
		r = rgb332 >> 5, g = (rgb332 >> 2) & 0x07, b = rgb332 & 0x03;
		r = (r << 2) | (r >> 2), g |= g << 3, b = (b << 3) | (b << 1) | (b >> 1);
		pixelb = (r << 11) | (g << 5) | b;
		pixelb = (pixelb >> 8) | (pixelb << 8);
		*to++ = (pixelb << 16) | pixela;
		remain -= 2;
	}
	if (remain) {
		uint16_t pixela;
		uint8_t rgb332 = *from++, r, g, b;
		r = rgb332 >> 5, g = (rgb332 >> 2) & 0x07, b = rgb332 & 0x03;
		r = (r << 2) | (r >> 2), g |= g << 3, b = (b << 3) | (b << 1) | (b >> 1);
		pixela = (r << 11) | (g << 5) | b;
		pixela = (pixela >> 8) | (pixela << 8);
		*to++ = pixela;
	}
	return bytes;
}

uint16_t modSpiLoadBufferGray256To16BE(uint8_t *data, uint16_t bytes, uint16_t *bitsOut)
{
	uint8_t *from = data;
	uint32_t *to = gSPILoad;
	uint16_t remain;

	if (bytes > (MODDEF_SPI_BUFFERSIZE >> 1))
		bytes = MODDEF_SPI_BUFFERSIZE >> 1;
	*bitsOut = bytes << 4;
	remain = bytes;
	while (remain >= 2) {
		uint8_t gray;
		uint16_t pixela, pixelb;

		gray = *from++;
		pixela = ((gray >> 3) << 11) | ((gray >> 2) << 5) | (gray >> 3);
		pixela = (pixela >> 8) | (pixela << 8);
		gray = *from++;
		pixelb = ((gray >> 3) << 11) | ((gray >> 2) << 5) | (gray >> 3);
		pixelb = (pixelb >> 8) | (pixelb << 8);
		*to++ = (pixelb << 16) | pixela;
		remain -= 2;
	}
	if (remain) {
		uint8_t gray = *from++;
		uint16_t pixela = ((gray >> 3) << 11) | ((gray >> 2) << 5) | (gray >> 3);
		pixela = (pixela >> 8) | (pixela << 8);
		*to++ = pixela;
	}
	return bytes;
}

uint16_t modSpiLoadBufferGray16To16BE(uint8_t *data, uint16_t bytes, uint16_t *bitsOut)
{
	uint8_t *from = data;
	uint32_t *to = gSPILoad;
	uint16_t i;

	if (bytes > (MODDEF_SPI_BUFFERSIZE >> 2))
		bytes = MODDEF_SPI_BUFFERSIZE >> 2;
	*bitsOut = bytes << 5;
	for (i = 0; i < bytes; i++) {
		uint8_t gray;
		uint8_t twoPixels = *from++;
		uint16_t pixela, pixelb;

		gray = (twoPixels >> 2) & 0x3C;
		gray |= gray >> 4;
		pixela = gray >> 1;
		pixela |= (pixela << 11) | (gray << 5);
		pixela = (pixela >> 8) | (pixela << 8);
		gray = (twoPixels << 2) & 0x3C;
		gray |= gray >> 4;
		pixelb = gray >> 1;
		pixelb |= (pixelb << 11) | (gray << 5);
		pixelb = (pixelb >> 8) | (pixelb << 8);
		*to++ = (pixelb << 16) | pixela;
	}
	return bytes;
}
