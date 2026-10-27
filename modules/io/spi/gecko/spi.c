/*
 * Copyright (c) 2019-2026  Moddable Tech, Inc.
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

#include "xsmc.h"
#include "xsHost.h"
#include "mc.xs.h"
#include "builtinCommon.h"

#include "em_cmu.h"
#include "em_gpio.h"
#include "em_usart.h"
#include "geckoPins.h"

#define kNoPin (-1)

typedef struct {
	xsSlot			obj;
	USART_TypeDef	*usart;
	int				clock;
	int				mosi;
	int				miso;
	int				select;
	uint8_t			index;
	uint8_t			active;
	uint8_t			selected;
} SPIRecord, *SPI;

static void spiLevel(SPI spi, uint8_t asserted)
{
	unsigned int level = asserted ? spi->active : (spi->active ^ 1);
	if (level)
		GPIO_PinOutSet((GPIO_Port_TypeDef)geckoPort(spi->select), geckoIndex(spi->select));
	else
		GPIO_PinOutClear((GPIO_Port_TypeDef)geckoPort(spi->select), geckoIndex(spi->select));
}

static void spiSelect(SPI spi)
{
	if ((kNoPin == spi->select) || spi->selected)
		return;
	spiLevel(spi, 1);
	spi->selected = 1;
}

static void spiBytes(SPI spi, uint8_t *data, xsUnsignedValue count, uint8_t replace)
{
	spiSelect(spi);
	while (count--) {
		uint8_t in = USART_SpiTransfer(spi->usart, *data);
		if (replace)
			*data = in;
		data++;
	}
}

void xs_spi_constructor(xsMachine *the)
{
	SPI spi;
	int clock, mosi = kNoPin, miso = kNoPin, select = kNoPin, hz;
	uint8_t active = 0, mode = 0;
	GeckoUsartRoute route;
	int result;
	static const USART_ClockMode_TypeDef modes[4] = {
		usartClockMode0, usartClockMode1, usartClockMode2, usartClockMode3
	};

	xsmcVars(1);

	if (!xsmcGet(xsVar(0), xsArg(0), xsID_clock))
		xsUnknownError("clock required");
	clock = (int)builtinGetPin(the, &xsVar(0));
	if (!builtinIsPinFree(clock))
		xsUnknownError("in use");

	if (!xsmcGet(xsVar(0), xsArg(0), xsID_hz))
		xsUnknownError("hz required");
	hz = xsmcToInteger(xsVar(0));
	if (hz <= 0)
		xsRangeError("invalid hz");

	if (xsmcGet(xsVar(0), xsArg(0), xsID_out)) {
		mosi = (int)builtinGetPin(the, &xsVar(0));
		if (!builtinIsPinFree(mosi))
			xsUnknownError("in use");
	}
	if (xsmcGet(xsVar(0), xsArg(0), xsID_in)) {
		miso = (int)builtinGetPin(the, &xsVar(0));
		if (!builtinIsPinFree(miso))
			xsUnknownError("in use");
	}
	if ((kNoPin == mosi) && (kNoPin == miso))
		xsUnknownError("invalid");
	if (xsmcGet(xsVar(0), xsArg(0), xsID_select)) {
		select = (int)builtinGetPin(the, &xsVar(0));
		if (!builtinIsPinFree(select))
			xsUnknownError("in use");
	}
	if (xsmcGet(xsVar(0), xsArg(0), xsID_active)) {
		int value = xsmcToInteger(xsVar(0));
		if ((0 != value) && (1 != value))
			xsRangeError("invalid active");
		active = (uint8_t)value;
	}
	if (xsmcGet(xsVar(0), xsArg(0), xsID_mode)) {
		int value = xsmcToInteger(xsVar(0));
		if ((value < 0) || (value > 3))
			xsRangeError("invalid mode");
		mode = (uint8_t)value;
	}

	builtinInitializeTarget(the);
	if (kIOFormatBuffer != builtinInitializeFormat(the, kIOFormatBuffer))
		xsRangeError("invalid format");

	result = geckoRouteUsart(mosi, miso, clock, &route);
	if (-2 == result)
		xsUnknownError("in use");
	if (result)
		xsUnknownError("no route");

	CMU_ClockEnable(route.clock, true);
	if (hz > (int)(CMU_ClockFreqGet(route.clock) / 2))
		xsRangeError("invalid hz");

	spi = c_calloc(1, sizeof(SPIRecord));
	if (!spi)
		xsUnknownError("no memory");
	spi->obj = xsThis;
	spi->usart = route.regs;
	spi->clock = clock;
	spi->mosi = mosi;
	spi->miso = miso;
	spi->select = select;
	spi->index = route.index;
	spi->active = active;
	xsRemember(spi->obj);
	xsmcSetHostData(xsThis, spi);

	{
		USART_InitSync_TypeDef init = USART_INITSYNC_DEFAULT;
		init.enable = usartEnable;
		init.baudrate = (uint32_t)hz;
		init.clockMode = modes[mode];
		init.msbf = true;
		USART_InitSync(route.regs, &init);
	}

	route.regs->ROUTEPEN = USART_ROUTEPEN_CLKPEN;
	route.regs->ROUTELOC0 &= ~(_USART_ROUTELOC0_CLKLOC_MASK | _USART_ROUTELOC0_TXLOC_MASK | _USART_ROUTELOC0_RXLOC_MASK);
	route.regs->ROUTELOC0 |= (uint32_t)route.clkLoc << _USART_ROUTELOC0_CLKLOC_SHIFT;
	GPIO_PinModeSet((GPIO_Port_TypeDef)geckoPort(clock), geckoIndex(clock), gpioModePushPull, 0);
	builtinUsePin(clock);

	if (kNoPin != mosi) {
		route.regs->ROUTEPEN |= USART_ROUTEPEN_TXPEN;
		route.regs->ROUTELOC0 |= (uint32_t)route.txLoc << _USART_ROUTELOC0_TXLOC_SHIFT;
		GPIO_PinModeSet((GPIO_Port_TypeDef)geckoPort(mosi), geckoIndex(mosi), gpioModePushPull, 0);
		builtinUsePin(mosi);
	}
	if (kNoPin != miso) {
		route.regs->ROUTEPEN |= USART_ROUTEPEN_RXPEN;
		route.regs->ROUTELOC0 |= (uint32_t)route.rxLoc << _USART_ROUTELOC0_RXLOC_SHIFT;
		GPIO_PinModeSet((GPIO_Port_TypeDef)geckoPort(miso), geckoIndex(miso), gpioModeInput, 0);
		builtinUsePin(miso);
	}
	if (kNoPin != select) {
		builtinUsePin(select);
		GPIO_PinModeSet((GPIO_Port_TypeDef)geckoPort(select), geckoIndex(select), gpioModePushPull, active ^ 1);
	}
	geckoClaimUsart(route.index);
}

void xs_spi_destructor(void *data)
{
	SPI spi = data;
	if (!spi)
		return;
	if (spi->usart) {
		USART_Reset(spi->usart);
		geckoReleaseUsart(spi->index);
	}
	builtinFreePin(spi->clock);
	if (kNoPin != spi->mosi)
		builtinFreePin(spi->mosi);
	if (kNoPin != spi->miso)
		builtinFreePin(spi->miso);
	if (kNoPin != spi->select)
		builtinFreePin(spi->select);
	c_free(spi);
}

void xs_spi_close(xsMachine *the)
{
	SPI spi = xsmcGetHostData(xsThis);
	if (spi && xsmcGetHostDataValidate(xsThis, xs_spi_destructor)) {
		xsForget(spi->obj);
		xs_spi_destructor(spi);
		xsmcSetHostData(xsThis, NULL);
		xsmcSetHostDestructor(xsThis, NULL);
	}
}

void xs_spi_read(xsMachine *the)
{
	SPI spi = xsmcGetHostDataValidate(xsThis, xs_spi_destructor);
	uint8_t *data;
	xsUnsignedValue count;

	if (xsReferenceType == xsmcTypeOf(xsArg(0))) {
		xsResult = xsArg(0);
		xsmcGetBufferWritable(xsResult, (void **)&data, &count);
	}
	else {
		int requested = xsmcToInteger(xsArg(0));
		if ((requested <= 0) || (requested > 65535))
			xsRangeError("unsupported byteLength");
		count = (xsUnsignedValue)requested;
		data = xsmcSetArrayBuffer(xsResult, NULL, count);
	}
	spiBytes(spi, data, count, 1);
}

void xs_spi_write(xsMachine *the)
{
	SPI spi = xsmcGetHostDataValidate(xsThis, xs_spi_destructor);
	uint8_t *data;
	xsUnsignedValue count;

	xsmcGetBufferReadable(xsArg(0), (void **)&data, &count);
	spiBytes(spi, data, count, 0);
}

void xs_spi_transfer(xsMachine *the)
{
	SPI spi = xsmcGetHostDataValidate(xsThis, xs_spi_destructor);
	uint8_t *data;
	xsUnsignedValue count;

	xsmcGetBufferWritable(xsArg(0), (void **)&data, &count);
	spiBytes(spi, data, count, 1);
}

void xs_spi_flush(xsMachine *the)
{
	SPI spi = xsmcGetHostDataValidate(xsThis, xs_spi_destructor);
	if ((kNoPin != spi->select) && xsmcArgc && xsmcTest(xsArg(0))) {
		spiLevel(spi, 0);
		spi->selected = 0;
	}
}

void xs_spi_set_transform(xsMachine *the)
{
	xsmcGetHostDataValidate(xsThis, xs_spi_destructor);
	xsUnknownError("unimplemented");
}
