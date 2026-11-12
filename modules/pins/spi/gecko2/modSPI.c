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

static modSPIConfiguration gConfig;
static EUSART_TypeDef *gEusart;
static uint8_t gEusartIndex;
static uint8_t gSPIInited;
static uint32_t *gSPITxBuffer;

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

static void spiWrite(const uint8_t *data, uint32_t count)
{
	while (count--)
		EUSART_Spi_TxRx(gEusart, *data++);
}

static void spiRead(uint8_t *data, uint32_t count)
{
	while (count--) {
		uint8_t out = *data;
		*data++ = (uint8_t)EUSART_Spi_TxRx(gEusart, out);
	}
}

void modSPIFlush(void)
{
}

void modSPIActivateConfiguration(modSPIConfiguration config)
{
	if (config == gConfig)
		return;

	if (gConfig)
		(gConfig->doChipSelect)(0, gConfig);

	gConfig = config;
	if (gConfig)
		(gConfig->doChipSelect)(1, gConfig);
}

void modSPIInit(modSPIConfiguration config)
{
	int index, sck, mosi, miso;
	uint32_t hz, freq, clkdiv;
	EUSART_SpiAdvancedInit_TypeDef advanced = EUSART_SPI_ADVANCED_INIT_DEFAULT;
	EUSART_SpiInit_TypeDef init = EUSART_SPI_MASTER_INIT_DEFAULT_HF;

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
		GPIO_PinModeSet((GPIO_Port_TypeDef)geckoPort(miso), geckoIndex(miso), gpioModeInput, 0);
		GPIO->EUSARTROUTE[index].RXROUTE = routePin(miso, _GPIO_EUSART_RXROUTE_PORT_SHIFT, _GPIO_EUSART_RXROUTE_PIN_SHIFT);
		GPIO->EUSARTROUTE[index].ROUTEEN |= GPIO_EUSART_ROUTEEN_RXPEN;
	}

	advanced.msbFirst = true;
	advanced.autoCsEnable = false;
	init.bitRate = hz;
	init.clockMode = eusartClockMode0;
	init.advancedSettings = &advanced;
	EUSART_SpiInit(gEusart, &init);
	geckoClaimEusart((uint8_t)index);

	gSPITxBuffer = c_malloc(MODDEF_SPI_BUFFERSIZE);
	gSPIInited = 1;
	gConfig = config;
	if (config->doChipSelect)
		(config->doChipSelect)(0, config);
}

void modSPIUninit(modSPIConfiguration config)
{
	if (!gSPIInited)
		return;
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
	gSPIInited = 0;
}

static void modSPITxCommon(modSPIConfiguration config, uint8_t *data, uint16_t count, modSPIBufferLoader loader)
{
	uint16_t bitsOut;

	if (!gEusart || !gSPITxBuffer)
		return;

	modSPIActivateConfiguration(config);
	while (count > 0) {
		uint16_t loaded = (loader)(data, (count <= SPI_CHUNKSIZE) ? count : SPI_CHUNKSIZE, &bitsOut);
		uint32_t outBytes = ((uint32_t)bitsOut + 7) >> 3;

		if (!loaded)
			break;
		count -= loaded;
		data += loaded;
		spiWrite((const uint8_t *)gSPITxBuffer, outBytes);
	}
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
	modSPIActivateConfiguration(config);
	spiRead(data, count);
}

uint16_t modSpiLoadBufferAsIs(uint8_t *data, uint16_t bytes, uint16_t *bitsOut)
{
	uint32_t *from = (uint32_t *)data, *to = (uint32_t *)gSPITxBuffer;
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
	uint32_t *to = (uint32_t *)gSPITxBuffer;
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
	uint8_t *to = (uint8_t *)gSPITxBuffer;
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
	uint32_t *to = gSPITxBuffer;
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
	uint32_t *to = gSPITxBuffer;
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
	uint32_t *to = gSPITxBuffer;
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
