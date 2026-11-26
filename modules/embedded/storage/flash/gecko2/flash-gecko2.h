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

#ifndef __FLASH_GECKO2_H__
#define __FLASH_GECKO2_H__

enum {
	kGecko2FlashPartitionRunning = 0,
	kGecko2FlashPartitionNextOTA,
	kGecko2FlashPartitionXSTest,
	kGecko2FlashPartitionStorage,
	kGecko2FlashPartitionExternal,
	kGecko2FlashPartitionCount
};

/* Partition id of an open embedded:storage/flash instance. */
extern int gecko2GetFlashPartition(xsMachine *the, xsSlot *from, uint32_t *offset, uint32_t *byteLength, uint8_t *writable);

#endif
