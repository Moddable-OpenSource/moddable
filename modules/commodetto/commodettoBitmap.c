/*
 * Copyright (c) 2016-2025  Moddable Tech, Inc.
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


#include "commodettoBitmap.h"

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

#include "xsmc.h"
#include "mc.xs.h"			// for xsID_ values
#include "xsHost.h"

#if pebble
	#include "applib/graphics/gtypes.h"
#endif

#if COMMODETTO_BITMAP_ID
	static uint32_t gBitmapID;
#endif

static void xs_bitmap_mark(xsMachine *the, void *it, xsMarkRoot markRoot);

static const xsHostHooks ICACHE_RODATA_ATTR xsBitmapHooks = {
	xs_Bitmap_destructor,
	xs_bitmap_mark,
	NULL
};

void xs_Bitmap_destructor(void *data)
{
#if pebble
	CommodettoBitmap cb = data;
	if (cb &&
			(kCommodettoBitmapPebble == cb->format) &&
			cb->bits.data) {
			gbitmap_destroy(cb->bits.data);
	}
#endif
}

void xs_Bitmap(xsMachine *the)
{
	int offset;
	int32_t byteLength = (xsmcArgc > 5) ? xsmcToInteger(xsArg(5)) : 0;
	CommodettoBitmapRecord cb;
	void *data;
	xsUnsignedValue dataSize, rowBytes;

	cb.w = (CommodettoDimension)xsmcToInteger(xsArg(0));
	cb.h = (CommodettoDimension)xsmcToInteger(xsArg(1));
	cb.format = (CommodettoBitmapFormat)xsmcToInteger(xsArg(2));
	if (kCommodettoBitmapPebble == cb.format) {
		cb.havePointer = true;
		cb.bufferSlot = C_NULL;
		cb.bits.data = C_NULL;		// no GBitmap yet: nothing for the destructor to free
		cb.byteLength = 0;
		goto done;
	}
	if (kCommodettoBitmapDefault == cb.format)
		cb.format = kCommodettoBitmapFormat;
	else if (0 == cb.format)
		xsErrorPrintf("invalid format");
	offset = xsmcToInteger(xsArg(4));

	if (xsBufferRelocatable == xsmcGetBufferReadable(xsArg(3), (void **)&data, &dataSize)) {
		cb.havePointer = false;
		cb.bits.offset = offset;
	}
	else {
		cb.havePointer = true;
		cb.bits.data = offset + (char *)data;
	}

	if (((xsUnsignedValue)byteLength) > dataSize)
		xsRangeError("invalid byteLength");

	cb.byteLength = byteLength ?  (xsUnsignedValue)byteLength : dataSize;

	if (kCommodettoBitmapPacked & cb.format)
		rowBytes = 0;
	else if (kCommodettoBitmapMonochromeAligned == cb.format)
		rowBytes = ((cb.w + 31) >> 5) << 2;		// rows are 32-bit aligned, as the blitters read them
	else
		rowBytes = (((xsUnsignedValue)CommodettoBitmapGetDepth(cb.format) * cb.w) + 7) >> 3;
	if ((offset < 0) || ((xsUnsignedValue)offset > cb.byteLength) ||
		(rowBytes && (cb.h > ((cb.byteLength - (xsUnsignedValue)offset) / rowBytes))))
		xsRangeError("invalid");

	#if COMMODETTO_BITMAP_ID
		cb.id = ++gBitmapID;
	#endif

	cb.bufferSlot = xsmcToReference(xsArg(3));

done:
	xsmcSetHostChunk(xsThis, &cb, sizeof(CommodettoBitmapRecord));
	xsSetHostHooks(xsThis, (xsHostHooks *)&xsBitmapHooks);
}

void xs_bitmap_mark(xsMachine *the, void *it, xsMarkRoot markRoot)
{
	CommodettoBitmap cb = it;

	if (cb->bufferSlot)
		(*markRoot)(the, cb->bufferSlot);
}

void xs_bitmap_get_width(xsMachine *the)
{
	CommodettoBitmap cb = xsmcGetHostChunkValidate(xsThis, (void *)&xsBitmapHooks);
	xsmcSetInteger(xsResult, cb->w);
}

void xs_bitmap_get_height(xsMachine *the)
{
	CommodettoBitmap cb = xsmcGetHostChunkValidate(xsThis, (void *)&xsBitmapHooks);
	xsmcSetInteger(xsResult, cb->h);
}

void xs_bitmap_get_pixelFormat(xsMachine *the)
{
	CommodettoBitmap cb = xsmcGetHostChunkValidate(xsThis, (void *)&xsBitmapHooks);
	xsmcSetInteger(xsResult, cb->format);
}

void xs_bitmap_get_offset(xsMachine *the)
{
	CommodettoBitmap cb = xsmcGetHostChunkValidate(xsThis, (void *)&xsBitmapHooks);
	int32_t offset;

	if (!cb->bufferSlot)
		offset = 0;
	else if (cb->havePointer) {
		void *data;
		xsUnsignedValue dataSize;

		xsResult = xsReference(cb->bufferSlot);
		xsmcGetBufferReadable(xsResult, &data, &dataSize);
		if (!data)
			return;		// no offset if no data (detached)
		offset = (char *)cb->bits.data - (char *)data;
			
	}
	else
		offset = cb->bits.offset;

	xsmcSetInteger(xsResult, offset);
}

void xs_bitmap_get_depth(xsMachine *the)
{
	int format = xsmcToInteger(xsArg(0));
	int depth = CommodettoBitmapGetDepth((CommodettoBitmapFormat)format);

	if (0 == depth)
		xsErrorPrintf("unrecognized bitmap format");

	xsmcSetInteger(xsResult, depth);
}

void xs_bitmap_set_buffer(xsMachine *the)
{
	CommodettoBitmap cb = xsmcGetHostChunkValidate(xsThis, (void *)&xsBitmapHooks);
	void *data;
	xsUnsignedValue dataSize;
	int bufferKind = xsmcGetBufferReadable(xsArg(0), (void **)&data, &dataSize);

	if (kCommodettoBitmapPebble == cb->format)
		xsUnknownError("no buffer");		// its bits are a GBitmap, never app memory

	if (dataSize < cb->byteLength)
		xsRangeError("too small");

	if (xsBufferRelocatable == bufferKind) {
		cb->havePointer = false;
		cb->bits.offset = 0;
	}
	else {
		cb->havePointer = true;
		cb->bits.data = (char *)data;
	}

	cb->bufferSlot = xsmcToReference(xsArg(0));
}

void xs_bitmap_get_buffer(xsMachine *the)
{
	CommodettoBitmap cb = xsmcGetHostChunkValidate(xsThis, (void *)&xsBitmapHooks);

	xsResult = xsReference(cb->bufferSlot);
}

uint8_t CommodettoBitmapGetDepth(CommodettoBitmapFormat format)
{
	int depth = 0;

	format &= ~kCommodettoBitmapPacked;

	if ((kCommodettoBitmapMonochrome == format) || (kCommodettoBitmapMonochromeAligned == format))
		depth = 1;
	else if ((kCommodettoBitmapGray16 == format) || (kCommodettoBitmapCLUT16 == format))
		depth = 4;
	else if ((kCommodettoBitmapGray256 == format) || (kCommodettoBitmapRGB332 == format) || (kCommodettoBitmapCLUT256 == format) || (kCommodettoBitmapARGB2222 == format))
		depth = 8;
	else if ((kCommodettoBitmapRGB565LE == format) || (kCommodettoBitmapRGB565BE == format) || (kCommodettoBitmapARGB4444 == format) || (kCommodettoBitmapYUV422 == format))
		depth = 16;
	else if (kCommodettoBitmap24RGB == format)
		depth = 24;
	else if ((kCommodettoBitmap32RGBA == format) || (kCommodettoBitmapBGRA32 == format))
		depth = 32;
	else if (kCommodettoBitmapRGB444 == format)
		depth = 12;
	else if (kCommodettoBitmapCLUT32 == format)
		depth = 5;
	else if (kCommodettoBitmapGray4 == format)
		depth = 2;

	return depth;
}
