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
	Writes the nextota partition. complete() stores a boot mark in the page
	after that partition and returns. The reset stub copies slot B onto slot A
	when the mark is valid. Mode "a" erases pages as the write reaches them.
	Mode "w" erases the slot at open. Opening either mode erases the mark, so
	a reset in the middle of an update stays on the running image.
*/

#include "xsmc.h"
#include "xsHost.h"
#include "mc.xs.h"
#include "builtinCommon.h"
#include "flash-gecko2.h"
#include "ota_mark.h"

extern uint8_t _OTA_SLOT_A __attribute__((weak));
extern uint8_t _OTA_SLOT_SIZE __attribute__((weak));

struct xsUpdateRecord {
	uint32_t	offset;
	uint32_t	capacity;
	uint32_t	byteLength;
	uint32_t	written;
	uint32_t	position;
	uint32_t	erased;
	uint8_t		append;
	uint8_t		bankErased;
	uint8_t		checkLength;
	uint8_t		complete;
};
typedef struct xsUpdateRecord xsUpdateRecord;
typedef struct xsUpdateRecord *xsUpdate;

void xs_update_destructor(void *data)
{
}

void xs_update_close(xsMachine *the)
{
	if (!xsmcGetHostChunk(xsThis))
		return;

	xsmcGetHostChunkValidate(xsThis, xs_update_destructor);
	xsmcSetHostChunk(xsThis, NULL, 0);
	xsmcSetHostDestructor(xsThis, NULL);
}

static void erasePages(xsMachine *the, uint32_t offset, uint32_t byteLength)
{
	if (!byteLength)
		return;
	if (!modSPIErase(offset, byteLength))
		xsUnknownError("erase failed");
}

void xs_update_open(xsMachine *the)
{
	xsUpdateRecord update;
	uint32_t offset, capacity, byteLength = 0;
	uint8_t writable, append = 1, checkLength = 0;
	int partition;

	if (!xsmcGet(xsResult, xsArg(0), xsID_partition))
		xsUnknownError("no partition");
	partition = gecko2GetFlashPartition(the, &xsResult, &offset, &capacity, &writable);
	if (kGecko2FlashPartitionNextOTA != partition)
		xsUnknownError("not an update partition");
	if (!writable)
		xsUnknownError("read-only partition");

	if (xsmcGet(xsResult, xsArg(0), xsID_mode)) {
		char *modeStr = xsmcToString(xsResult);
		if (0 == c_strcmp(modeStr, "a"))
			;
		else if (0 == c_strcmp(modeStr, "w"))
			append = 0;
		else
			xsRangeError("invalid mode");
	}

	if (kIOFormatBuffer != builtinInitializeFormat(the, kIOFormatBuffer))
		xsRangeError("unsupported");

	if (xsmcGet(xsResult, xsArg(0), xsID_byteLength)) {
		xsNumberValue n = xsmcToNumber(xsResult);
		if (!(n >= 0) || (n > capacity) || (n != (uint32_t)n))
			xsRangeError("invalid byteLength");
		byteLength = (uint32_t)n;
		checkLength = 1;
	}

	c_memset(&update, 0, sizeof(update));
	update.offset = offset;
	update.capacity = capacity;
	update.byteLength = byteLength;
	update.append = append;
	update.checkLength = checkLength;

	erasePages(the, offset + capacity, kGecko2OTAPage);
	if (!append) {
		erasePages(the, offset, capacity);
		update.bankErased = 1;
		update.erased = capacity;
	}

	xsResult = xsNewHostInstance(xsArg(1));
	xsmcSetHostChunk(xsResult, &update, sizeof(update));
}

void xs_update_write(xsMachine *the)
{
	xsUpdate update = xsmcGetHostChunkValidate(xsThis, xs_update_destructor);
	void *data;
	xsUnsignedValue size;
	uint32_t offset;

	if (update->complete)
		xsUnknownError("already complete");
	if (xsmcArgc < 1)
		xsSyntaxError("no buffer");

	if (update->append) {
		if (xsmcArgc > 1)
			xsUnknownError("offset not allowed");
		offset = update->position;
	}
	else {
		if (xsmcArgc < 2)
			xsSyntaxError("offset required");
		offset = xsmcToUnsigned(xsArg(1));
	}

	xsmcGetBufferReadable(xsArg(0), &data, &size);
	if ((size > update->capacity) || (offset > (update->capacity - (uint32_t)size)))
		xsRangeError("out of range");
	if (!size)
		return;

	if (update->append) {
		uint32_t end = offset + (uint32_t)size;
		uint32_t need = (end + (kGecko2OTAPage - 1)) & ~(kGecko2OTAPage - 1);
		if (need > update->erased) {
			erasePages(the, update->offset + update->erased, need - update->erased);
			update->erased = need;
		}
	}

	if (!modSPIWrite(update->offset + offset, (uint32_t)size, data))
		xsUnknownError("write failed");

	if (update->append) {
		update->position = offset + (uint32_t)size;
		update->written = update->position;
	}
	else if ((offset + (uint32_t)size) > update->written)
		update->written = offset + (uint32_t)size;
}

static uint32_t imageCrc(xsMachine *the, uint32_t offset, uint32_t length)
{
	uint8_t buffer[256];
	uint32_t crc = 0xFFFFFFFFu;
	uint32_t done = 0;

	while (done < length) {
		uint32_t n = length - done;
		if (n > sizeof(buffer))
			n = sizeof(buffer);
		if (!modSPIRead(offset + done, n, buffer))
			xsUnknownError("read failed");
		crc = gecko2OTACrc32Update(crc, buffer, n);
		done += n;
	}
	return ~crc;
}

void xs_update_complete(xsMachine *the)
{
	xsUpdate update = xsmcGetHostChunkValidate(xsThis, xs_update_destructor);
	uint32_t header[2];
	uint32_t sp, reset, target, crc, markAt;
	uint32_t slotA = (uint32_t)&_OTA_SLOT_A;
	uint32_t slotSize = (uint32_t)&_OTA_SLOT_SIZE;
	uint32_t mark[4];

	if (!slotA)
		xsUnknownError("no update slot");
	if (update->complete)
		xsUnknownError("already complete");
	update->complete = 1;

	if (update->checkLength && (update->byteLength != update->written))
		xsUnknownError("incomplete");
	if (update->written < 8)
		xsUnknownError("invalid image");

	if (!modSPIRead(update->offset, sizeof(header), (uint8_t *)header))
		xsUnknownError("read failed");
	sp = header[0];
	reset = header[1];
	if ((sp < 0x20000000u) || (sp > 0x20080000u) || (sp & 3u) || ((reset & 1u) == 0))
		xsUnknownError("invalid image");
	target = reset & ~1u;
	if ((target < slotA) || (target >= (slotA + slotSize)))
		xsUnknownError("invalid image");

	crc = imageCrc(the, update->offset, update->written);
	mark[0] = kGecko2OTAMagic;
	mark[1] = update->written;
	mark[2] = crc;
	mark[3] = ~crc;
	markAt = update->offset + update->capacity;
	erasePages(the, markAt, kGecko2OTAPage);
	if (!modSPIWrite(markAt, sizeof(mark), (const uint8_t *)mark))
		xsUnknownError("write failed");
}
