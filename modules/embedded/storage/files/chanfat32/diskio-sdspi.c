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
	FatFs block device for an SD card in SPI mode, on the shared modSPI bus.

	Physical Layer Simplified Specification, SPI mode: CMD0, CMD8, ACMD41
	(with HCS), CMD58 for the OCR, CMD16 to set 512 byte blocks on byte
	addressed (SDSC) cards. Single block CMD17 / CMD24. CRC is off in SPI
	mode except for CMD0 and CMD8, which carry fixed CRCs.

	Chip select is driven here rather than by modSPI so the 74 start-up
	clocks can run with it deasserted.
*/

#include "ff.h"
#include "diskio.h"

#include "xsmc.h"
#include "xsHost.h"
#include "mc.defines.h"
#include "modSPI.h"
#include "modGPIO.h"

#ifndef MODDEF_FILE_FAT_SD_CS_PIN
	#error "chanfat32 SD: define file.fat.sd.cs_pin"
#endif
#ifndef MODDEF_FILE_FAT_SD_CS_PORT
	#define MODDEF_FILE_FAT_SD_CS_PORT NULL
#endif
#ifndef MODDEF_FILE_FAT_SD_HZ
	#define MODDEF_FILE_FAT_SD_HZ (10000000)
#endif
#ifndef MODDEF_FILE_FAT_SD_SPI_PORT
	#define MODDEF_FILE_FAT_SD_SPI_PORT 0
#endif

#define kInitHz			(400000)
#define kSectorSize		(512)

#define CMD0	(0)			// GO_IDLE_STATE
#define CMD8	(8)			// SEND_IF_COND
#define CMD9	(9)			// SEND_CSD
#define CMD12	(12)		// STOP_TRANSMISSION
#define CMD16	(16)		// SET_BLOCKLEN
#define CMD17	(17)		// READ_SINGLE_BLOCK
#define CMD24	(24)		// WRITE_BLOCK
#define CMD55	(55)		// APP_CMD
#define CMD58	(58)		// READ_OCR
#define ACMD41	(0x80 | 41)	// SD_SEND_OP_COND

#define R1_IDLE		(0x01)

static modSPIConfigurationRecord gSPIConfig;
static modGPIOConfigurationRecord gCS;
static DSTATUS gStatus = STA_NOINIT;
static uint8_t gBlockAddressing;		// SDHC/SDXC: block addresses. SDSC: byte addresses.
static uint8_t gSPIReady;

static void sdChipSelect(uint8_t active, modSPIConfiguration config)
{
	(void)active, (void)config;		// chip select is managed by select()/deselect()
}

static void exchange(uint8_t *data, uint16_t count)
{
	modSPITxRx(&gSPIConfig, data, count);
}

static uint8_t exchangeByte(uint8_t value)
{
	modSPITxRx(&gSPIConfig, &value, 1);
	return value;
}

static void clockIdle(int count)
{
	uint8_t ones[10];

	c_memset(ones, 0xFF, sizeof(ones));
	while (count > 0) {
		int use = (count > (int)sizeof(ones)) ? (int)sizeof(ones) : count;
		c_memset(ones, 0xFF, use);
		exchange(ones, use);
		count -= use;
	}
}

static int waitReady(uint32_t timeout)
{
	uint32_t start = modMilliseconds();
	do {
		if (0xFF == exchangeByte(0xFF))
			return 1;
	} while ((modMilliseconds() - start) < timeout);
	return 0;
}

static void deselect(void)
{
	modGPIOWrite(&gCS, 1);
	exchangeByte(0xFF);			// one more clock so the card releases its data out
}

static int select(void)
{
	modSPIActivateConfiguration(&gSPIConfig);
	modGPIOWrite(&gCS, 0);
	exchangeByte(0xFF);
	if (waitReady(500))
		return 1;
	deselect();
	return 0;
}

// returns R1, or 0xFF if the card does not respond
static uint8_t sendCommand(uint8_t command, uint32_t argument)
{
	uint8_t frame[6], r1;
	int i;

	if (command & 0x80) {		// application command
		command &= 0x7F;
		r1 = sendCommand(CMD55, 0);
		if (r1 > R1_IDLE)
			return r1;
	}

	deselect();
	if (!select())
		return 0xFF;

	frame[0] = 0x40 | command;
	frame[1] = (uint8_t)(argument >> 24);
	frame[2] = (uint8_t)(argument >> 16);
	frame[3] = (uint8_t)(argument >> 8);
	frame[4] = (uint8_t)argument;
	frame[5] = (CMD0 == command) ? 0x95 : ((CMD8 == command) ? 0x87 : 0x01);
	exchange(frame, sizeof(frame));

	if (CMD12 == command)
		exchangeByte(0xFF);		// skip the stuff byte

	for (i = 0; i < 10; i++) {
		r1 = exchangeByte(0xFF);
		if (!(r1 & 0x80))
			return r1;
	}
	return 0xFF;
}

static int receiveBlock(uint8_t *buffer, uint16_t count)
{
	uint32_t start = modMilliseconds();
	uint8_t token;

	do {
		token = exchangeByte(0xFF);
	} while ((0xFF == token) && ((modMilliseconds() - start) < 200));
	if (0xFE != token)
		return 0;

	c_memset(buffer, 0xFF, count);
	exchange(buffer, count);
	exchangeByte(0xFF);			// CRC, ignored
	exchangeByte(0xFF);
	return 1;
}

static int transmitBlock(const uint8_t *buffer, uint8_t token)
{
	uint8_t crc[2] = {0xFF, 0xFF};

	if (!waitReady(500))
		return 0;

	exchangeByte(token);
	modSPITx(&gSPIConfig, (uint8_t *)buffer, kSectorSize);
	modSPIFlush();
	exchange(crc, 2);
	if (0x05 != (exchangeByte(0xFF) & 0x1F))		// data response: accepted
		return 0;
	return waitReady(500);			// card is busy (data out low) while it programs
}

static void setHz(uint32_t hz)
{
	modSPIActivateConfiguration(NULL);
	gSPIConfig.hz = hz;
}

DSTATUS disk_initialize(BYTE pdrv)
{
	uint8_t ocr[4];
	uint32_t start;
	int i;

	if (pdrv)
		return STA_NOINIT;

	if (!gSPIReady) {
		modSPIConfig(gSPIConfig, kInitHz, MODDEF_FILE_FAT_SD_SPI_PORT, MODDEF_FILE_FAT_SD_CS_PORT, -1, sdChipSelect);
		modSPIInit(&gSPIConfig);
		if (modGPIOInit(&gCS, MODDEF_FILE_FAT_SD_CS_PORT, MODDEF_FILE_FAT_SD_CS_PIN, kModGPIOOutput))
			return gStatus;
		modGPIOWrite(&gCS, 1);
		gSPIReady = 1;
	}

	gStatus = STA_NOINIT;
	setHz(kInitHz);

	// at least 74 clocks with chip select deasserted
	modSPIActivateConfiguration(&gSPIConfig);
	modGPIOWrite(&gCS, 1);
	clockIdle(10);

	for (i = 0; i < 10; i++) {
		if (R1_IDLE == sendCommand(CMD0, 0))
			break;
	}
	if (10 == i)
		goto done;

	if (R1_IDLE == sendCommand(CMD8, 0x1AA)) {		// SD version 2: 2.7-3.6 V, check pattern 0xAA
		c_memset(ocr, 0xFF, 4);
		exchange(ocr, 4);
		if ((0x01 != ocr[2]) || (0xAA != ocr[3]))
			goto done;

		start = modMilliseconds();
		while (sendCommand(ACMD41, 1UL << 30)) {		// HCS: host supports high capacity
			if ((modMilliseconds() - start) > 1000)
				goto done;
		}

		if (sendCommand(CMD58, 0))
			goto done;
		c_memset(ocr, 0xFF, 4);
		exchange(ocr, 4);
		gBlockAddressing = (ocr[0] & 0x40) ? 1 : 0;		// CCS
	}
	else {		// SD version 1 (SDSC)
		start = modMilliseconds();
		while (sendCommand(ACMD41, 0)) {
			if ((modMilliseconds() - start) > 1000)
				goto done;
		}
		gBlockAddressing = 0;
	}

	if (!gBlockAddressing && sendCommand(CMD16, kSectorSize))
		goto done;

	gStatus = 0;

done:
	deselect();
	if (0 == gStatus)
		setHz(MODDEF_FILE_FAT_SD_HZ);
	return gStatus;
}

DSTATUS disk_status(BYTE pdrv)
{
	return pdrv ? STA_NOINIT : gStatus;
}

DRESULT disk_read(BYTE pdrv, BYTE *buff, LBA_t sector, UINT count)
{
	if (pdrv || !count)
		return RES_PARERR;
	if (gStatus & STA_NOINIT)
		return RES_NOTRDY;

	while (count--) {
		uint32_t address = gBlockAddressing ? (uint32_t)sector : (uint32_t)sector * kSectorSize;
		if (sendCommand(CMD17, address) || !receiveBlock(buff, kSectorSize)) {
			deselect();
			return RES_ERROR;
		}
		buff += kSectorSize;
		sector += 1;
	}
	deselect();
	return RES_OK;
}

DRESULT disk_write(BYTE pdrv, const BYTE *buff, LBA_t sector, UINT count)
{
	if (pdrv || !count)
		return RES_PARERR;
	if (gStatus & STA_NOINIT)
		return RES_NOTRDY;

	while (count--) {
		uint32_t address = gBlockAddressing ? (uint32_t)sector : (uint32_t)sector * kSectorSize;
		if (sendCommand(CMD24, address) || !transmitBlock(buff, 0xFE)) {
			deselect();
			return RES_ERROR;
		}
		buff += kSectorSize;
		sector += 1;
	}
	deselect();
	return RES_OK;
}

DRESULT disk_ioctl(BYTE pdrv, BYTE cmd, void *buff)
{
	uint8_t csd[16];

	if (pdrv)
		return RES_PARERR;
	if (gStatus & STA_NOINIT)
		return RES_NOTRDY;

	switch (cmd) {
		case CTRL_SYNC:
			if (!select())
				return RES_ERROR;
			deselect();
			return RES_OK;

		case GET_SECTOR_SIZE:
			*(WORD *)buff = kSectorSize;
			return RES_OK;

		case GET_BLOCK_SIZE:
			*(DWORD *)buff = 1;		// unknown
			return RES_OK;

		case GET_SECTOR_COUNT:
			if (sendCommand(CMD9, 0) || !receiveBlock(csd, 16)) {
				deselect();
				return RES_ERROR;
			}
			deselect();
			if (1 == (csd[0] >> 6)) {		// CSD version 2: C_SIZE is 22 bits, capacity (C_SIZE + 1) * 512 KB
				uint32_t size = ((uint32_t)(csd[7] & 0x3F) << 16) | ((uint32_t)csd[8] << 8) | csd[9];
				*(LBA_t *)buff = (LBA_t)(size + 1) << 10;
			}
			else {		// CSD version 1
				uint32_t readBlockLength = csd[5] & 0x0F;
				uint32_t size = ((uint32_t)(csd[6] & 0x03) << 10) | ((uint32_t)csd[7] << 2) | (csd[8] >> 6);
				uint32_t multiplier = ((csd[9] & 0x03) << 1) | (csd[10] >> 7);
				*(LBA_t *)buff = (LBA_t)(size + 1) << (multiplier + 2 + readBlockLength - 9);
			}
			return RES_OK;
	}
	return RES_PARERR;
}
