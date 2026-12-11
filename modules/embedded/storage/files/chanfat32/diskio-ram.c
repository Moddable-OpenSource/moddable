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
	FatFs block device in RAM, for bringing up and testing the FAT binding.
	Contents are lost when the process exits.
*/

#include "ff.h"
#include "diskio.h"

#include "xsmc.h"
#include "xsHost.h"
#include "mc.defines.h"

#ifndef MODDEF_FILE_FAT_RAMDISK_SIZE
	#define MODDEF_FILE_FAT_RAMDISK_SIZE (1024 * 1024)
#endif

#define kSectorSize (512)
#define kSectorCount (MODDEF_FILE_FAT_RAMDISK_SIZE / kSectorSize)

static uint8_t gRAMDisk[kSectorCount * kSectorSize];

DSTATUS disk_initialize(BYTE pdrv)
{
	return pdrv ? STA_NOINIT : 0;
}

DSTATUS disk_status(BYTE pdrv)
{
	return pdrv ? STA_NOINIT : 0;
}

DRESULT disk_read(BYTE pdrv, BYTE *buff, LBA_t sector, UINT count)
{
	if (pdrv || ((sector + count) > kSectorCount))
		return RES_PARERR;
	c_memcpy(buff, &gRAMDisk[sector * kSectorSize], count * kSectorSize);
	return RES_OK;
}

DRESULT disk_write(BYTE pdrv, const BYTE *buff, LBA_t sector, UINT count)
{
	if (pdrv || ((sector + count) > kSectorCount))
		return RES_PARERR;
	c_memcpy(&gRAMDisk[sector * kSectorSize], buff, count * kSectorSize);
	return RES_OK;
}

DRESULT disk_ioctl(BYTE pdrv, BYTE cmd, void *buff)
{
	if (pdrv)
		return RES_PARERR;

	switch (cmd) {
		case CTRL_SYNC:
			return RES_OK;
		case GET_SECTOR_COUNT:
			*(LBA_t *)buff = kSectorCount;
			return RES_OK;
		case GET_SECTOR_SIZE:
			*(WORD *)buff = kSectorSize;
			return RES_OK;
		case GET_BLOCK_SIZE:
			*(DWORD *)buff = 1;
			return RES_OK;
	}
	return RES_PARERR;
}
