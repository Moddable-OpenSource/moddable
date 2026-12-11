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
	Optional SPI NOR. A target that defines flash.external (the xG26 Dev Kit's
	MX25R6435F) gets the bus and the deep-power-down command. A target that
	does not define it compiles the same calls as empty, so the image still links.
	The kit wires the chip to EUSART1: SCLK PC1, MISO PC2, MOSI PC3, CS PA7.
	8 MHz stays inside the MX25R limit at 1.8 V. The chip is left in deep
	power-down until a partition is opened, and returned there when the last
	open closes. EUSART1 is claimed for the whole open so the IMU, which
	shares these data pins, cannot use the bus at the same time.
*/

#include <stddef.h>
#include "em_cmu.h"
#include "em_eusart.h"
#include "em_gpio.h"
#include "geckoPins.h"
#include "mc.defines.h"

#define kExternalIndex 1

#if defined(MODDEF_FLASH_EXTERNAL_CS)

#define kCsPin		MODDEF_FLASH_EXTERNAL_CS
#define kClockPin	MODDEF_FLASH_EXTERNAL_CLOCK
#define kMosiPin	MODDEF_FLASH_EXTERNAL_MOSI
#define kMisoPin	MODDEF_FLASH_EXTERNAL_MISO
#define kByteLength	MODDEF_FLASH_EXTERNAL_SIZE
#define kBlock		(4096u)
#define kPage		(256u)
#define kHz			(8000000u)

#define kCmdRead	(0x03u)
#define kCmdProgram	(0x02u)
#define kCmdErase	(0x20u)
#define kCmdWren	(0x06u)
#define kCmdRdsr	(0x05u)
#define kCmdRdid	(0x9Fu)
#define kCmdDp		(0xB9u)
#define kCmdRdp		(0xABu)
#define kStatusBusy	(0x01u)

static uint8_t gOpen;

static void selectFlash(void)
{
	GPIO_PinOutClear((GPIO_Port_TypeDef)geckoPort(kCsPin), geckoIndex(kCsPin));
}

static void deselectFlash(void)
{
	GPIO_PinOutSet((GPIO_Port_TypeDef)geckoPort(kCsPin), geckoIndex(kCsPin));
}

static uint8_t transfer(uint8_t byte)
{
	return (uint8_t)EUSART_Spi_TxRx(EUSART1, byte);
}

static void busConfigure(void)
{
	EUSART_SpiAdvancedInit_TypeDef advanced = EUSART_SPI_ADVANCED_INIT_DEFAULT;
	EUSART_SpiInit_TypeDef init = EUSART_SPI_MASTER_INIT_DEFAULT_HF;

	CMU_ClockSelectSet(cmuClock_EM01GRPCCLK, cmuSelect_HFRCODPLL);
	CMU_ClockEnable(cmuClock_EUSART1, true);
	CMU_ClockEnable(cmuClock_GPIO, true);

	GPIO_PinModeSet((GPIO_Port_TypeDef)geckoPort(kCsPin), geckoIndex(kCsPin), gpioModePushPull, 1);
	GPIO_PinModeSet((GPIO_Port_TypeDef)geckoPort(kClockPin), geckoIndex(kClockPin), gpioModePushPull, 0);
	GPIO_PinModeSet((GPIO_Port_TypeDef)geckoPort(kMosiPin), geckoIndex(kMosiPin), gpioModePushPull, 0);
	GPIO_PinModeSet((GPIO_Port_TypeDef)geckoPort(kMisoPin), geckoIndex(kMisoPin), gpioModeInput, 0);

	advanced.msbFirst = true;
	advanced.autoCsEnable = false;
	init.bitRate = kHz;
	init.clockMode = eusartClockMode0;
	init.advancedSettings = &advanced;
	EUSART_SpiInit(EUSART1, &init);

	GPIO->EUSARTROUTE[kExternalIndex].SCLKROUTE =
		((uint32_t)geckoPort(kClockPin) << _GPIO_EUSART_SCLKROUTE_PORT_SHIFT) |
		((uint32_t)geckoIndex(kClockPin) << _GPIO_EUSART_SCLKROUTE_PIN_SHIFT);
	GPIO->EUSARTROUTE[kExternalIndex].TXROUTE =
		((uint32_t)geckoPort(kMosiPin) << _GPIO_EUSART_TXROUTE_PORT_SHIFT) |
		((uint32_t)geckoIndex(kMosiPin) << _GPIO_EUSART_TXROUTE_PIN_SHIFT);
	GPIO->EUSARTROUTE[kExternalIndex].RXROUTE =
		((uint32_t)geckoPort(kMisoPin) << _GPIO_EUSART_RXROUTE_PORT_SHIFT) |
		((uint32_t)geckoIndex(kMisoPin) << _GPIO_EUSART_RXROUTE_PIN_SHIFT);
	GPIO->EUSARTROUTE[kExternalIndex].ROUTEEN =
		GPIO_EUSART_ROUTEEN_SCLKPEN | GPIO_EUSART_ROUTEEN_TXPEN | GPIO_EUSART_ROUTEEN_RXPEN;
}

static void busRelease(void)
{
	EUSART_Reset(EUSART1);
	CMU_ClockEnable(cmuClock_EUSART1, false);
	geckoReleaseEusart(kExternalIndex);
	deselectFlash();
}

static void command(uint8_t opcode)
{
	selectFlash();
	transfer(opcode);
	deselectFlash();
}

static void commandAddress(uint8_t opcode, uint32_t address)
{
	selectFlash();
	transfer(opcode);
	transfer((uint8_t)(address >> 16));
	transfer((uint8_t)(address >> 8));
	transfer((uint8_t)address);
}

static int waitReady(void)
{
	int i;

	for (i = 0; i < 3000; i++) {
		uint8_t status;

		selectFlash();
		transfer(kCmdRdsr);
		status = transfer(0);
		deselectFlash();
		if (0 == (status & kStatusBusy))
			return 1;
		gecko_delay(1);
	}
	return 0;
}

static int wake(void)
{
	uint8_t maker, kind, density;

	command(kCmdRdp);
	gecko_delay(1);

	selectFlash();
	transfer(kCmdRdid);
	maker = transfer(0);
	kind = transfer(0);
	density = transfer(0);
	deselectFlash();
	(void)kind;
	return (0xC2 == maker) && density && (0xFF != density);
}

void gecko2ExternalFlashShutdown(void)
{
	if (geckoEusartClaimed(kExternalIndex))
		return;
	geckoClaimEusart(kExternalIndex);
	busConfigure();
	command(kCmdDp);
	gecko_delay(1);
	busRelease();
}

uint8_t gecko2ExternalFlashPresent(void)
{
	return 1;
}

uint32_t gecko2ExternalFlashSize(void)
{
	return (uint32_t)kByteLength;
}

uint32_t gecko2ExternalFlashBlock(void)
{
	return kBlock;
}

uint8_t gecko2ExternalFlashOpen(void)
{
	if (gOpen) {
		gOpen += 1;
		return 1;
	}
	if (geckoEusartClaimed(kExternalIndex))
		return 0;
	geckoClaimEusart(kExternalIndex);
	busConfigure();
	if (!wake() || !waitReady()) {
		command(kCmdDp);
		busRelease();
		return 0;
	}
	gOpen = 1;
	return 1;
}

void gecko2ExternalFlashClose(void)
{
	if (!gOpen)
		return;
	gOpen -= 1;
	if (gOpen)
		return;
	command(kCmdDp);
	gecko_delay(1);
	busRelease();
}

uint8_t gecko2ExternalFlashRead(uint32_t offset, uint32_t size, uint8_t *dst)
{
	if (!gOpen || ((offset + size) > (uint32_t)kByteLength))
		return 0;
	commandAddress(kCmdRead, offset);
	while (size--)
		*dst++ = transfer(0);
	deselectFlash();
	return 1;
}

uint8_t gecko2ExternalFlashWrite(uint32_t offset, uint32_t size, const uint8_t *src)
{
	if (!gOpen || ((offset + size) > (uint32_t)kByteLength))
		return 0;
	while (size) {
		uint32_t n = kPage - (offset & (kPage - 1));
		uint32_t i;

		if (n > size)
			n = size;
		command(kCmdWren);
		commandAddress(kCmdProgram, offset);
		for (i = 0; i < n; i++)
			transfer(src[i]);
		deselectFlash();
		if (!waitReady())
			return 0;
		offset += n;
		src += n;
		size -= n;
	}
	return 1;
}

uint8_t gecko2ExternalFlashErase(uint32_t offset, uint32_t size)
{
	if (!gOpen || (offset & (kBlock - 1)) || (size & (kBlock - 1)) || ((offset + size) > (uint32_t)kByteLength))
		return 0;
	while (size) {
		command(kCmdWren);
		commandAddress(kCmdErase, offset);
		deselectFlash();
		if (!waitReady())
			return 0;
		offset += kBlock;
		size -= kBlock;
	}
	return 1;
}

#else

void gecko2ExternalFlashShutdown(void) {}
uint8_t gecko2ExternalFlashPresent(void) { return 0; }
uint32_t gecko2ExternalFlashSize(void) { return 0; }
uint32_t gecko2ExternalFlashBlock(void) { return 0; }
uint8_t gecko2ExternalFlashOpen(void) { return 0; }
void gecko2ExternalFlashClose(void) {}
uint8_t gecko2ExternalFlashRead(uint32_t offset, uint32_t size, uint8_t *dst)
{
	(void)offset; (void)size; (void)dst;
	return 0;
}
uint8_t gecko2ExternalFlashWrite(uint32_t offset, uint32_t size, const uint8_t *src)
{
	(void)offset; (void)size; (void)src;
	return 0;
}
uint8_t gecko2ExternalFlashErase(uint32_t offset, uint32_t size)
{
	(void)offset; (void)size;
	return 0;
}

#endif
