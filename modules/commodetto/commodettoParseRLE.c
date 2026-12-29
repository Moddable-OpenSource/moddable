/*
 * Copyright (c) 2016-2017  Moddable Tech, Inc.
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


#include "xsPlatform.h"
#include "commodettoBitmap.h"

#include "xsmc.h"

void xs_parseRLE(xsMachine *the)
{
	unsigned char *bytes;
	CommodettoBitmap bitmap;
	xsUnsignedValue dataSize;

	if (xsBufferRelocatable == xsmcGetBufferReadable(xsArg(0), (void **)&bytes, &dataSize))
		xsUnknownError("invaild");

	if (dataSize < 8)
		xsUnknownError("invalid commodetto rle");

	if ((109 != c_read8(bytes + 0)) || (100 != c_read8(bytes + 1)))		// "md"
		xsUnknownError("invalid commodetto rle");

	if (0 != c_read8(bytes + 2))
		xsUnknownError("unsupported version");

//	if ((kCommodettoBitmapGray16 | kCommodettoBitmapPacked) != c_read8(bytes + 3))
//		xsUnknownError("unsupported pixel format");

	// the header is not trusted: the pixels it describes must be in the data, as in xs_Bitmap
	CommodettoBitmapFormat format = c_read8(bytes + 3);
	xsUnsignedValue w = (c_read8(bytes + 4) << 8) | c_read8(bytes + 5);
	xsUnsignedValue h = (c_read8(bytes + 6) << 8) | c_read8(bytes + 7);
	xsUnsignedValue rowBytes;
	if (kCommodettoBitmapPebble == format)
		xsUnknownError("unsupported pixel format");
	if (kCommodettoBitmapPacked & format)
		rowBytes = 0;
	else if (kCommodettoBitmapMonochromeAligned == format)
		rowBytes = ((w + 31) >> 5) << 2;
	else
		rowBytes = (((xsUnsignedValue)CommodettoBitmapGetDepth(format) * w) + 7) >> 3;
	if (rowBytes && (h > ((dataSize - 8) / rowBytes)))
		xsUnknownError("invalid commodetto rle");

	bitmap = xsmcGetHostChunk(xsArg(1));
	bitmap->w = w;
	bitmap->h = h;
	bitmap->format = format;
	bitmap->havePointer = 1;
	bitmap->bits.data = bytes + 8;		//@@ only valid if from Resource

	xsResult = xsArg(1);
}
