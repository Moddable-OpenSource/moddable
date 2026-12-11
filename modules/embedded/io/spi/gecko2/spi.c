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

#include "xsmc.h"
#include "xsHost.h"
#include "mc.xs.h"
#include "builtinCommon.h"

#include "em_cmu.h"
#include "em_gpio.h"
#include "em_eusart.h"
#include "geckoPins.h"

/*
	Series 2 routes SPI through GPIO->EUSARTROUTE. There is no ROUTELOC.
	A pin set takes the first free non-EM2 EUSART. EUSART0 is the EM2-capable
	instance: EUSART_SpiInit waits on its low-frequency synchronizer and does
	not return for an HF SPI clock, so it is never used here. EUSART1 and
	later run from EM01GRPCCLK. Serial claims EUSART1 when it is open.
	That branch is selected to HFRCODPLL, which is already SYSCLK. USART0
	stays the debugger and is not used here. EUSART0CLK and EM01GRPCCLK are
	branches, not CLKEN bits. CMU_ClockEnable on a branch writes address
	0x1000 and hardfaults. Select the branch, then enable cmuClock_EUSARTn.
	Chip select is a GPIO.
*/

#define kNoPin (-1)
#define kMaxHz 20000000

typedef struct {
	xsSlot				obj;
	EUSART_TypeDef		*eusart;
	int					clock;
	int					mosi;
	int					miso;
	int					select;
	uint8_t				index;
	uint8_t				active;
	uint8_t				selected;
} SPIRecord, *SPI;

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

static void eusartClockOn(uint8_t index)
{
	CMU_ClockSelectSet(cmuClock_EM01GRPCCLK, cmuSelect_HFRCODPLL);
	if (0 == index)
		CMU_ClockSelectSet(cmuClock_EUSART0CLK, cmuSelect_EM01GRPCCLK);
	CMU_ClockEnable(gEusartClock[index], true);
	CMU_ClockEnable(cmuClock_GPIO, true);
}

static void eusartClockOff(uint8_t index)
{
	CMU_ClockEnable(gEusartClock[index], false);
}

static int eusartFindFree(void)
{
	uint8_t index;

	for (index = 0; index < EUSART_COUNT; index++) {
		if (EUSART_EM2_CAPABLE(index))
			continue;
		if (!geckoEusartClaimed(index))
			return (int)index;
	}
	return -1;
}

static uint32_t eusartRoute(int pin, uint32_t portShift, uint32_t pinShift)
{
	return ((uint32_t)geckoPort(pin) << portShift) | ((uint32_t)geckoIndex(pin) << pinShift);
}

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
		uint8_t in = (uint8_t)EUSART_Spi_TxRx(spi->eusart, *data);
		if (replace)
			*data = in;
		data++;
	}
}

static void spiUnroute(SPI spi)
{
	uint8_t index = spi->index;

	GPIO->EUSARTROUTE[index].ROUTEEN = _GPIO_EUSART_ROUTEEN_RESETVALUE;
	GPIO->EUSARTROUTE[index].TXROUTE = _GPIO_EUSART_TXROUTE_RESETVALUE;
	GPIO->EUSARTROUTE[index].RXROUTE = _GPIO_EUSART_RXROUTE_RESETVALUE;
	GPIO->EUSARTROUTE[index].SCLKROUTE = _GPIO_EUSART_SCLKROUTE_RESETVALUE;
}

void xs_spi_constructor(xsMachine *the)
{
	SPI spi;
	int clock, mosi = kNoPin, miso = kNoPin, select = kNoPin, hz, index;
	uint8_t active = 0, mode = 0;
	uint32_t freq, clkdiv;
	static const EUSART_ClockMode_TypeDef modes[4] = {
		eusartClockMode0, eusartClockMode1, eusartClockMode2, eusartClockMode3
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
	if ((hz <= 0) || (hz > kMaxHz))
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

	index = eusartFindFree();
	if (index < 0)
		xsUnknownError("in use");

	eusartClockOn((uint8_t)index);
	freq = CMU_ClockFreqGet(gEusartClock[index]);
	/* CFG2.SDIV is 8 bits: divider = freq/hz - 1, and must be <= 255. */
	clkdiv = freq / (uint32_t)hz;
	if (!freq || ((uint32_t)hz > freq) || (clkdiv < 1) || ((clkdiv - 1) > 255)) {
		eusartClockOff((uint8_t)index);
		xsRangeError("invalid hz");
	}

	spi = c_calloc(1, sizeof(SPIRecord));
	if (!spi) {
		eusartClockOff((uint8_t)index);
		xsUnknownError("no memory");
	}

	spi->obj = xsThis;
	spi->eusart = gEusartRegs[index];
	spi->clock = clock;
	spi->mosi = mosi;
	spi->miso = miso;
	spi->select = select;
	spi->index = (uint8_t)index;
	spi->active = active;

	GPIO_PinModeSet((GPIO_Port_TypeDef)geckoPort(clock), geckoIndex(clock), gpioModePushPull, 0);
	builtinUsePin(clock);
	GPIO->EUSARTROUTE[index].SCLKROUTE = eusartRoute(clock, _GPIO_EUSART_SCLKROUTE_PORT_SHIFT, _GPIO_EUSART_SCLKROUTE_PIN_SHIFT);
	GPIO->EUSARTROUTE[index].ROUTEEN = GPIO_EUSART_ROUTEEN_SCLKPEN;

	if (kNoPin != mosi) {
		GPIO_PinModeSet((GPIO_Port_TypeDef)geckoPort(mosi), geckoIndex(mosi), gpioModePushPull, 0);
		builtinUsePin(mosi);
		GPIO->EUSARTROUTE[index].TXROUTE = eusartRoute(mosi, _GPIO_EUSART_TXROUTE_PORT_SHIFT, _GPIO_EUSART_TXROUTE_PIN_SHIFT);
		GPIO->EUSARTROUTE[index].ROUTEEN |= GPIO_EUSART_ROUTEEN_TXPEN;
	}
	if (kNoPin != miso) {
		GPIO_PinModeSet((GPIO_Port_TypeDef)geckoPort(miso), geckoIndex(miso), gpioModeInput, 0);
		builtinUsePin(miso);
		GPIO->EUSARTROUTE[index].RXROUTE = eusartRoute(miso, _GPIO_EUSART_RXROUTE_PORT_SHIFT, _GPIO_EUSART_RXROUTE_PIN_SHIFT);
		GPIO->EUSARTROUTE[index].ROUTEEN |= GPIO_EUSART_ROUTEEN_RXPEN;
	}
	if (kNoPin != select) {
		builtinUsePin(select);
		GPIO_PinModeSet((GPIO_Port_TypeDef)geckoPort(select), geckoIndex(select), gpioModePushPull, active ^ 1);
	}

	{
		EUSART_SpiAdvancedInit_TypeDef advanced = EUSART_SPI_ADVANCED_INIT_DEFAULT;
		EUSART_SpiInit_TypeDef init = EUSART_SPI_MASTER_INIT_DEFAULT_HF;

		/* The default advanced struct is LSB-first with hardware chip select. */
		advanced.msbFirst = true;
		advanced.autoCsEnable = false;
		init.bitRate = (uint32_t)hz;
		init.clockMode = modes[mode];
		init.advancedSettings = &advanced;
		EUSART_SpiInit(spi->eusart, &init);
	}

	geckoClaimEusart((uint8_t)index);
	xsRemember(spi->obj);
	xsmcSetHostData(xsThis, spi);
}

void xs_spi_destructor(void *data)
{
	SPI spi = data;
	if (!spi)
		return;

	if (spi->eusart) {
		if ((kNoPin != spi->select) && spi->selected)
			spiLevel(spi, 0);
		spiUnroute(spi);
		EUSART_Reset(spi->eusart);
		geckoReleaseEusart(spi->index);
		eusartClockOff(spi->index);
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
		xsmcGetBufferWritable(xsArg(0), (void **)&data, &count);
		xsmcSetInteger(xsResult, count);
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
