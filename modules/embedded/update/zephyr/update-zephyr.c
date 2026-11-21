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
#include "mc.xs.h"      // for xsID_ values
#include "builtinCommon.h"
#include "flash-zephyr.h"

#include <zephyr/dfu/flash_img.h>
#include <zephyr/dfu/mcuboot.h>

struct xsUpdateRecord {
	struct flash_img_context	context;
	const struct flash_area		*fa;
	uint32_t							start;
	uint32_t							written;
	uint32_t							byteLength;
	uint8_t							id;
	uint8_t							append;
	uint8_t							complete;
};
typedef struct xsUpdateRecord xsUpdateRecord;
typedef struct xsUpdateRecord *xsUpdate;

void xs_update_destructor(void *data)
{
	xsUpdate update = data;

	if (update) {
		if (update->context.flash_area)
			flash_area_close(update->context.flash_area);
		if (update->fa)
			flash_area_close(update->fa);
		c_free(update);
	}
}

void xs_update_close(xsMachine *the)
{
	xsUpdate update = xsmcGetHostData(xsThis);
	if (update && xsmcGetHostDataValidate(xsThis, xs_update_destructor)) {
		xsmcSetHostData(xsThis, NULL);
		xsmcSetHostDestructor(xsThis, NULL);
		xs_update_destructor(update);
	}
}

void xs_update_open(xsMachine *the)
{
	if (!xsmcGet(xsResult, xsArg(0), xsID_partition))
		xsUnknownError("no partition");
	uint8_t writable;
	const struct flash_area *fa = getZephyrFlashPartition(the, &xsResult, &writable);
	if (!writable)
		xsUnknownError("read-only partition");
	if (fa->fa_id != flash_img_get_upload_slot())		// MCUboot installs updates from this partition only
		xsUnknownError("not an update partition");

	uint8_t append = 1;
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

	uint32_t byteLength = 0;
	if (xsmcGet(xsResult, xsArg(0), xsID_byteLength))
		byteLength = xsmcToUnsigned(xsResult);

	xsUpdate update = c_calloc(1, sizeof(xsUpdateRecord));
	if (!update)
		xsUnknownError("no memory");
	update->id = fa->fa_id;
	update->byteLength = byteLength;
	update->append = append;
	update->start = boot_get_image_start_offset(update->id);
	if (append ? flash_img_init_id(&update->context, update->id) :
			(boot_erase_img_bank(update->id) || flash_area_open(update->id, &update->fa))) {
		c_free(update);
		xsUnknownError("begin failed");
	}

	xsResult = xsNewHostInstance(xsArg(1));
	xsmcSetHostData(xsResult, update);
}

void xs_update_write(xsMachine *the)
{
	xsUpdate update = xsmcGetHostDataValidate(xsThis, xs_update_destructor);

	if (update->complete)
		xsUnknownError("already complete");

	void *data;
	xsUnsignedValue size;
	if (update->append) {
		if (xsmcArgc > 1)
			xsUnknownError("offset not allowed");

		xsmcGetBufferReadable(xsArg(0), &data, &size);
		if (flash_img_buffered_write(&update->context, data, size, false))
			xsUnknownError("write failed");
		return;
	}

	uint32_t offset = xsmcToUnsigned(xsArg(1));
	xsmcGetBufferReadable(xsArg(0), &data, &size);
	if (flash_area_write(update->fa, update->start + offset, data, size))
		xsUnknownError("write failed");

	if ((offset + size) > update->written)
		update->written = offset + size;
}

void xs_update_complete(xsMachine *the)
{
	xsUpdate update = xsmcGetHostDataValidate(xsThis, xs_update_destructor);

	if (update->complete)
		xsUnknownError("already complete");
	update->complete = 1;

	size_t written = update->written;
	if (update->append) {
		if (flash_img_buffered_write(&update->context, NULL, 0, true))
			xsUnknownError("write failed");
		written = flash_img_bytes_written(&update->context);
	}
	if (update->byteLength && (update->byteLength != written))
		xsUnknownError("incomplete");

	struct mcuboot_img_header header;
	if (boot_read_bank_header(update->id, &header, sizeof(header)) || (header.h.v1.image_size > written))
		xsUnknownError("invalid image");

	if (boot_request_upgrade(BOOT_UPGRADE_PERMANENT))
		xsUnknownError("can't request upgrade");
}
