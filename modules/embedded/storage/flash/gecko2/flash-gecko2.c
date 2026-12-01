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
#include "flash-gecko2.h"
#include "geckoPins.h"

/*
	Internal flash tail, set by efr32mg26b510.ld. xs_test is the ECMA-419
	flash partition. storage is the littlefs volume. key-value stays private.
*/

extern uint8_t _XSTEST_start;
extern uint8_t _STORAGE_start;
extern uint8_t _MODPREF_start;
extern uint8_t _OTA_SLOT_A __attribute__((weak));
extern uint8_t _OTA_SLOT_B __attribute__((weak));
extern uint8_t _OTA_SLOT_SIZE __attribute__((weak));

static const char *gPartitionNames[kGecko2FlashPartitionCount] = {
	"running", "nextota", "xs_test", "storage", "external"
};

struct xsFlashIteratorRecord {
	uint8_t		index;
};
typedef struct xsFlashIteratorRecord xsFlashIteratorRecord;
typedef struct xsFlashIteratorRecord *xsFlashIterator;

struct xsFlashRecord {
	uint32_t	offset;
	uint32_t	byteLength;
	uint32_t	blockLength;
	uint8_t		partition;
	uint8_t		readOnly;
	uint8_t		external;
};
typedef struct xsFlashRecord xsFlashRecord;
typedef struct xsFlashRecord *xsFlash;

static uint8_t getPartitionRange(int partition, uint32_t *offset, uint32_t *byteLength)
{
	uintptr_t start, end;
	uintptr_t slotA = (uintptr_t)&_OTA_SLOT_A;
	uintptr_t slotB = (uintptr_t)&_OTA_SLOT_B;
	uintptr_t slotSize = (uintptr_t)&_OTA_SLOT_SIZE;

	switch (partition) {
		case kGecko2FlashPartitionRunning:
			if (!slotA)
				return 0;
			*offset = (uint32_t)(slotA - kFlashStart);
			*byteLength = (uint32_t)slotSize;
			return 0 != *byteLength;
		case kGecko2FlashPartitionNextOTA:
			if (!slotA || (slotSize <= kFlashSectorSize))
				return 0;
			*offset = (uint32_t)(slotB - kFlashStart);
			*byteLength = (uint32_t)slotSize - kFlashSectorSize;
			return 1;
		case kGecko2FlashPartitionXSTest:
			start = (uintptr_t)&_XSTEST_start;
			end = (uintptr_t)&_STORAGE_start;
			break;
		case kGecko2FlashPartitionStorage:
			start = (uintptr_t)&_STORAGE_start;
			end = (uintptr_t)&_MODPREF_start;
			break;
		case kGecko2FlashPartitionExternal:
			if (!gecko2ExternalFlashPresent())
				return 0;
			*offset = 0;
			*byteLength = gecko2ExternalFlashSize();
			return 0 != *byteLength;
		default:
			return 0;
	}

	*offset = (uint32_t)(start - kFlashStart);
	*byteLength = (uint32_t)(end - start);
	return 0 != *byteLength;
}

void xs_flashIterator_(xsMachine *the)
{
	xsFlashIteratorRecord fi = {0};

	xsmcSetHostChunk(xsThis, &fi, sizeof(fi));
}

void xs_flashIterator_destructor(void *data)
{
}

void xs_flashIterator_next(xsMachine *the)
{
	xsFlashIterator fi = xsmcGetHostChunkValidate(xsThis, xs_flashIterator_destructor);
	uint32_t offset, byteLength;

	while ((fi->index < kGecko2FlashPartitionCount) && !getPartitionRange(fi->index, &offset, &byteLength))
		fi->index += 1;

	xsmcVars(2);
	if (fi->index < kGecko2FlashPartitionCount) {
		xsmcSetFalse(xsVar(0));
		xsmcSetString(xsVar(1), (char *)gPartitionNames[fi->index]);
		fi->index += 1;
	}
	else
		xsmcSetTrue(xsVar(0));

	xsResult = xsNewObject();
	xsmcDefine(xsResult, xsID_done, xsVar(0), xsDefault);
	xsmcDefine(xsResult, xsID_value, xsVar(1), xsDefault);
}

void xs_flashIterator_return(xsMachine *the)
{
	xsFlashIterator fi = xsmcGetHostChunkValidate(xsThis, xs_flashIterator_destructor);

	fi->index = kGecko2FlashPartitionCount;
	xs_flashIterator_next(the);
}

static void releaseExternal(xsFlash flash)
{
	if (!flash || !flash->external)
		return;
	flash->external = 0;
	gecko2ExternalFlashClose();
}

void xs_flashstorage_destructor(void *data)
{
	releaseExternal(data);
}

void xs_flashstorage_close(xsMachine *the)
{
	if (!xsmcGetHostChunk(xsThis))
		return;

	xsFlash flash = xsmcGetHostChunkValidate(xsThis, xs_flashstorage_destructor);
	releaseExternal(flash);

	xsmcSetHostChunk(xsThis, NULL, 0);
	xsmcSetHostDestructor(xsThis, NULL);
}

void xs_flashstorage_open(xsMachine *the)
{
	xsFlashRecord flash = {0};
	int partition;

	if (!xsmcGet(xsResult, xsArg(0), xsID_path))
		xsUnknownError("no path");
	char *partitionName = xsmcToString(xsResult);
	for (partition = 0; partition < kGecko2FlashPartitionCount; partition++) {
		if (0 == c_strcmp(partitionName, gPartitionNames[partition]))
			break;
	}
	if ((kGecko2FlashPartitionCount == partition) || !getPartitionRange(partition, &flash.offset, &flash.byteLength))
		xsUnknownError("can't find partition");
	flash.partition = (uint8_t)partition;
	flash.blockLength = (kGecko2FlashPartitionExternal == partition) ? gecko2ExternalFlashBlock() : kFlashSectorSize;
	flash.external = (kGecko2FlashPartitionExternal == partition);
	flash.readOnly = (kGecko2FlashPartitionRunning == partition);

	if (xsmcGet(xsResult, xsArg(0), xsID_mode)) {
		char *modeStr = xsmcToString(xsResult);
		if (0 == c_strcmp(modeStr, "r"))
			flash.readOnly = 1;
		else if (0 == c_strcmp(modeStr, "r+")) {
			if (flash.readOnly)
				xsUnknownError("read-only partition");
		}
		else
			xsUnknownError("invalid mode");		// as ESP32
	}

	if (kIOFormatBuffer != builtinInitializeFormat(the, kIOFormatBuffer))
		xsRangeError("unsupported");
	if (flash.external && !gecko2ExternalFlashOpen())
		xsUnknownError("in use");

	xsResult = xsNewHostInstance(xsArg(1));
	xsmcSetHostChunk(xsResult, (void *)&flash, sizeof(flash));
}

static uint32_t checkRange(xsMachine *the, xsFlash flash, xsNumberValue position, uint32_t byteLength)
{
	if ((byteLength > flash->byteLength) || !(position >= 0) || (position > (flash->byteLength - byteLength)) || (position != (uint32_t)position))
		xsRangeError("out of range");

	return (uint32_t)position;
}

void xs_flashstorage_eraseBlock(xsMachine *the)
{
	int start = xsmcToInteger(xsArg(0));
	int stop = start + 1;
	if ((xsmcArgc > 1) && (xsUndefinedType != xsmcTypeOf(xsArg(1))))
		stop = xsmcToInteger(xsArg(1));

	xsFlash flash = xsmcGetHostChunkValidate(xsThis, xs_flashstorage_destructor);
	if (flash->readOnly)
		xsUnknownError("read-only");
	if ((start < 0) || (stop < start) || ((uint32_t)stop > (flash->byteLength / flash->blockLength)))
		xsRangeError("invalid block");

	if (flash->external) {
		if (!gecko2ExternalFlashErase(flash->offset + ((uint32_t)start * flash->blockLength), (uint32_t)(stop - start) * flash->blockLength))
			xsUnknownError("erase failed");
		return;
	}
	if (!modSPIErase(flash->offset + (start * flash->blockLength), (stop - start) * flash->blockLength))
		xsUnknownError("erase failed");
}

void xs_flashstorage_read(xsMachine *the)
{
	xsNumberValue byteOffset = xsmcToNumber(xsArg(1));
	uint32_t offset;
	void *buffer;
	xsUnsignedValue byteLength;
	xsFlash flash;

	int type = xsmcTypeOf(xsArg(0));
	if ((xsIntegerType == type) || (xsNumberType == type)) {
		int count = xsmcToInteger(xsArg(0));
		if (count < 0)
			xsRangeError("invalid byteLength");
		byteLength = count;
		flash = xsmcGetHostChunkValidate(xsThis, xs_flashstorage_destructor);
		offset = flash->offset + checkRange(the, flash, byteOffset, byteLength);
		xsmcSetArrayBuffer(xsResult, NULL, byteLength);
		buffer = xsmcToArrayBuffer(xsResult);
	}
	else {
		flash = xsmcGetHostChunkValidate(xsThis, xs_flashstorage_destructor);
		xsmcGetBufferWritable(xsArg(0), &buffer, &byteLength);
		offset = flash->offset + checkRange(the, flash, byteOffset, byteLength);
		xsmcSetInteger(xsResult, byteLength);
	}

	if (flash->external) {
		if (!gecko2ExternalFlashRead(offset, byteLength, buffer))
			xsUnknownError("read failed");
		return;
	}
	if (!modSPIRead(offset, byteLength, buffer))
		xsUnknownError("read failed");
}

void xs_flashstorage_write(xsMachine *the)
{
	xsNumberValue byteOffset = xsmcToNumber(xsArg(1));
	xsFlash flash = xsmcGetHostChunkValidate(xsThis, xs_flashstorage_destructor);
	if (flash->readOnly)
		xsUnknownError("read-only");

	void *buffer;
	xsUnsignedValue byteLength;
	xsmcGetBufferReadable(xsArg(0), &buffer, &byteLength);
	uint32_t offset = flash->offset + checkRange(the, flash, byteOffset, byteLength);

	if (flash->external) {
		if (!gecko2ExternalFlashWrite(offset, byteLength, buffer))
			xsUnknownError("write failed");
		return;
	}
	if (!modSPIWrite(offset, byteLength, buffer))
		xsUnknownError("write failed");
}

void xs_flashstorage_status(xsMachine *the)
{
	xsFlash flash = xsmcGetHostChunkValidate(xsThis, xs_flashstorage_destructor);
	uint32_t byteLength = flash->byteLength;

	xsmcSetNewObject(xsResult);
	xsSlot tmp;

	xsmcSetInteger(tmp, byteLength);
	xsmcSet(xsResult, xsID_size, tmp);

	xsmcSetInteger(tmp, flash->blockLength);
	xsmcSet(xsResult, xsID_blockLength, tmp);

	xsmcSetInteger(tmp, byteLength / flash->blockLength);
	xsmcSet(xsResult, xsID_blocks, tmp);

	xsmcSetInteger(tmp, 0xFF);
	xsmcSet(xsResult, xsID_eraseValue, tmp);

	xsmcSetInteger(tmp, flash->external ? 1 : kFlashWriteAlign);
	xsmcSet(xsResult, xsID_writeAlign, tmp);
}

int gecko2GetFlashPartition(xsMachine *the, xsSlot *from, uint32_t *offset, uint32_t *byteLength, uint8_t *writable)
{
	xsFlash flash = xsmcGetHostChunkValidate(*from, xs_flashstorage_destructor);
	*offset = flash->offset;
	*byteLength = flash->byteLength;
	*writable = !flash->readOnly;
	return flash->partition;
}
