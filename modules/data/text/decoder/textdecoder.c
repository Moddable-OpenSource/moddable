/*
* Copyright (c) 2021-2026  Moddable Tech, Inc.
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
#ifdef kPocoRotation
	// Moddable SDK
	#include "mc.xs.h"			// for xsID_ values

	#define VALIDATE 1
#else
	// xst, xsnap, etc
	#include <stdbool.h>

	#define xsID_ignoreBOM (xsID("ignoreBOM"))
	#define xsID_fatal (xsID("fatal"))
	#define xsID_stream (xsID("stream"))
#endif

typedef struct {
	uint8_t		ignoreBOM;
	uint8_t		fatal;
	uint8_t		bomSeen;		// when streaming, first code point already output

	// left over when streaming: lead & continuation bytes of partial sequence
	uint8_t		bufferLength;
	uint8_t		buffer[12];
} modTextDecoderRecord, *modTextDecoder;

static uint8_t utf8Lead(uint8_t first, uint8_t *lower, uint8_t *upper);

void xs_textdecoder_destructor(void *data)
{
}

void xs_textdecoder(xsMachine *the)
{
	modTextDecoderRecord decoder;
	int argc = xsmcArgc;

	if (argc && c_strcmp(xsmcToString(xsArg(0)), "utf-8"))
		xsRangeError("unsupported encoding");

#if !VALIDATE
	xsmcGet(xsResult, xsTarget, xsID("prototype"));
	xsResult = xsNewHostInstance(xsResult);
	xsThis = xsResult;
	xsmcSetHostDestructor(xsThis, NULL);
	c_memset(&decoder, 0, sizeof(decoder));
#endif

	decoder.ignoreBOM = false;
	decoder.fatal = false;
	decoder.bomSeen = false;
	decoder.bufferLength = 0;
	if (argc >= 2) {
		xsmcVars(1);

		if (xsmcGet(xsVar(0), xsArg(1), xsID_ignoreBOM))
            decoder.ignoreBOM = xsmcTest(xsVar(0));

		if (xsmcGet(xsVar(0), xsArg(1), xsID_fatal))
            decoder.fatal = xsmcTest(xsVar(0));
	}

	xsmcSetHostChunk(xsThis, &decoder, sizeof(decoder));
}

/*
	UTF-8 BOM is sequence 0xEF,0xBB,0xBF
	Replacement character sequence in UTF-8 is 0xEF 0xBF 0xBD
	null character maps to 0xC0, 0x80
	
	implementation overallocates by 3 bytes if BOM is present and ignoreBOM is false
*/

void xs_textdecoder_decode(xsMachine *the)
{
	uint8_t *src, *srcEnd, *dst, *dst3, *dstEnd;
	uint8_t *buffer;
	xsUnsignedValue srcLength, bufferLength;
	modTextDecoder td;
	uint8_t srcOffset = 0;
	uint32_t outLength = 0;
	uint8_t stream = 0;
	int argc = xsmcArgc;

	if (argc > 1) {
		xsmcVars(1);

		xsmcGet(xsVar(0), xsArg(1), xsID_stream);
		stream = xsmcToBoolean(xsVar(0));
	}

	if (argc) {
		xsmcGetBufferReadable(xsArg(0), (void **)&src, &srcLength);
		srcEnd = src + srcLength;
	}
	else
		src = srcEnd = NULL;

#if VALIDATE
	td = xsmcGetHostChunkValidate(xsThis, xs_textdecoder_destructor);
#else
	td = xsmcGetHostChunk(xsThis);
#endif
	buffer = td->buffer;
	bufferLength = td->bufferLength;

	while ((src < srcEnd) || bufferLength) {
		unsigned char first, clen, i;
		uint8_t lower, upper;

		if (bufferLength) {
			bufferLength--;
			first = *buffer++;
		}
		else
			first = c_read8(src++);
		if (first < 0x80) {
			outLength += (0 == first) ? 2 : 1;
			continue;
		}

		clen = utf8Lead(first, &lower, &upper);

		// count value continuation
        size_t available = (srcEnd - src) + bufferLength;
		for (i = 0; (i < clen) && (i < available); i++) {
			uint8_t c = (i < bufferLength) ? buffer[i] : c_read8(src + i - bufferLength);
			if ((c < lower) || (c > upper))
				break;
			lower = 0x80;
			upper = 0xBF;
		}

		if (clen && (i == clen)) {
#if mxCESU8
			outLength += (3 == clen) ? 6 : (clen + 1);
#else
			outLength += clen + 1;
#endif
		}
		else {
			if (stream && clen && (i == available))
				break;	// incomplete, but valid so far. decode to here. remainder saved below

			if (td->fatal)
				goto fatal;

			outLength += 3;
		}

		// consume continuation bytes
		if (i <= bufferLength) {
			bufferLength -= i;
			buffer += i;
		}
		else {
			src += i - bufferLength;
			bufferLength = 0;
		}
	}

	xsmcSetStringBuffer(xsResult, NULL, outLength + 1);

	if (argc) {
		xsmcGetBufferReadable(xsArg(0), (void **)&src, &srcLength);
		srcEnd = src + srcLength;
		src += srcOffset;
	}
	else
		src = srcEnd = NULL;

#if VALIDATE
	td = xsmcGetHostChunkValidate(xsThis, xs_textdecoder_destructor);
#else
	td = xsmcGetHostChunk(xsThis);
#endif
	buffer = td->buffer;
	bufferLength = td->bufferLength;

	// The input is read a second time. If it changed since the first pass (shared memory, host buffer),
	// the output may need more room than was allocated. Each write is checked against dstEnd.
	dst = (uint8_t *)xsmcToString(xsResult);
	dstEnd = dst + outLength;
	dst3 = (td->ignoreBOM || td->bomSeen) ? NULL : (dst + 3);

	while ((src < srcEnd) || bufferLength) {
		unsigned char first, clen, i, j, firstFromBuffer;
		uint8_t utf8[4], lower, upper;
		size_t available;

		if (bufferLength) {
			bufferLength--;
			first = *buffer++;
			firstFromBuffer = 1;
		}
		else {
			first = c_read8(src++);
			firstFromBuffer = 0;
		}
		if (first < 0x80) {
			if ((dstEnd - dst) < (first ? 1 : 2))
				goto overflow;

			if (first)
				*dst++ = first;
			else {
				*dst++ = 0xC0;
				*dst++ = 0x80;
			}
			continue;
		}

		clen = utf8Lead(first, &lower, &upper);

		// collect continuation bytes in range
		available = (srcEnd - src) + bufferLength;
		utf8[0] = first;
		for (i = 0; (i < clen) && (i < available); i++) {
			uint8_t c = (i < bufferLength) ? buffer[i] : c_read8(src + i - bufferLength);
			if ((c < lower) || (c > upper))
				break;
			utf8[i + 1] = c;
			lower = 0x80;
			upper = 0xBF;
		}

		if (clen && (i == clen)) {
#if mxCESU8
			if ((dstEnd - dst) < ((3 == clen) ? 6 : (clen + 1)))
				goto overflow;

			if (3 != clen) {
				for (j = 0; j <= clen; j++)
					*dst++ = utf8[j];
			}
			else {
				xsIntegerValue c;
				fxUTF8Decode((xsStringValue)utf8, &c);
				c -= 0x10000;
				fxUTF8Encode((xsStringValue)dst, 0xD800 + (c >> 10));
				dst += 3;
				fxUTF8Encode((xsStringValue)dst, 0xDC00 + (c & 0x3FF));
				dst += 3;
			}
#else
			if ((dstEnd - dst) < (clen + 1))
				goto overflow;

			for (j = 0; j <= clen; j++)
				*dst++ = utf8[j];
#endif

			if ((0xEF == first) && (dst == dst3)) {
				if ((0xBF == dst[-1]) && (0xBB == dst[-2])) {
					dst -= 3;
					dst3 = NULL;		// only the first
				}
			}
		}
		else {
			if (stream && clen && (i == available)) {
				// incomplete, but valid so far. put back "first". remainder saved below.
				if (firstFromBuffer) {
					buffer--;
					bufferLength++;
				}
				else
					src--;
				break;
			}

			if ((dstEnd - dst) < 3)
				goto overflow;

			*dst++ = 0xEF;
			*dst++ = 0xBF;
			*dst++ = 0xBD;
		}

		// consume continuation bytes
		if (i <= bufferLength) {
			bufferLength -= i;
			buffer += i;
		}
		else {
			src += i - bufferLength;
			bufferLength = 0;
		}
	}
	*dst++ = 0;

	if (src) {
		c_memmove(td->buffer, buffer, bufferLength);
		c_memcpy(td->buffer + bufferLength, src, srcEnd - src);
		td->bufferLength = bufferLength + (srcEnd - src);
	}
	else
		td->bufferLength =  0;		// flush

	if (!stream)
		td->bomSeen = false;
	else if (outLength)
		td->bomSeen = true;

	return;

overflow:
	*dst = 0;
	td->bufferLength = 0;
	td->bomSeen = false;
	xsUnknownError("input changed");

fatal:
	td->bufferLength = 0;
	if (!stream)
		td->bomSeen = false;
	xsTypeError("invalid utf-8");
}

void xs_textdecoder_get_encoding(xsMachine *the)
{
	xsmcSetString(xsResult, "utf-8");
}

void xs_textdecoder_get_ignoreBOM(xsMachine *the)
{
#if VALIDATE
	modTextDecoder td = xsmcGetHostChunkValidate(xsThis, xs_textdecoder_destructor);
#else
	modTextDecoder td = xsmcGetHostChunk(xsThis);
#endif
	xsmcSetBoolean(xsResult, td->ignoreBOM);
}

void xs_textdecoder_get_fatal(xsMachine *the)
{
#if VALIDATE
	modTextDecoder td = xsmcGetHostChunkValidate(xsThis, xs_textdecoder_destructor);
#else
	modTextDecoder td = xsmcGetHostChunk(xsThis);
#endif
	xsmcSetBoolean(xsResult, td->fatal);
}

#if !VALIDATE
void modInstallTextDecoder(xsMachine *the)
{
	#define kPrototype (0)
	#define kConstructor (1)
	#define kScratch (2)

	xsBeginHost(the);
	xsmcVars(3);

	xsVar(kPrototype) = xsNewHostObject(NULL);
	xsVar(kConstructor) = xsNewHostConstructor(xs_textdecoder, 2, xsVar(kPrototype));
	xsmcDefine(xsGlobal, xsID("TextDecoder"), xsVar(kConstructor), xsDontEnum);

	xsVar(kScratch) = xsNewHostFunction(xs_textdecoder_decode, 1);
	xsmcDefine(xsVar(kPrototype), xsID("decode"), xsVar(kScratch), xsDontEnum);
	xsVar(kScratch) = xsNewHostFunction(xs_textdecoder_get_encoding, 0);
	xsmcDefine(xsVar(kPrototype), xsID("encoding"), xsVar(kScratch), xsIsGetter | xsDontEnum);
	xsVar(kScratch) = xsNewHostFunction(xs_textdecoder_get_ignoreBOM, 0);
	xsmcDefine(xsVar(kPrototype), xsID("ignoreBOM"), xsVar(kScratch), xsIsGetter | xsDontEnum);
	xsVar(kScratch) = xsNewHostFunction(xs_textdecoder_get_fatal, 0);
	xsmcDefine(xsVar(kPrototype), xsID("fatal"), xsVar(kScratch), xsIsGetter | xsDontEnum);

	xsEndHost(the);
}
#endif

/*
	Return number of continuation bytes that follow lead byte "first", or 0 if it cannot begin a sequence.
	lower and upper are the range of the first continuation byte; others are 0x80 to 0xBF.
	https://encoding.spec.whatwg.org/#utf-8-decoder
*/

uint8_t utf8Lead(uint8_t first, uint8_t *lower, uint8_t *upper)
{
	*lower = 0x80;
	*upper = 0xBF;

	if ((0xC2 <= first) && (first <= 0xDF))
		return 1;

	if (0xE0 == (first & 0xF0)) {
		if (0xE0 == first)
			*lower = 0xA0;
		else if (0xED == first)
			*upper = 0x9F;
		return 2;
	}

	if ((0xF0 <= first) && (first <= 0xF4)) {
		if (0xF0 == first)
			*lower = 0x90;
		else if (0xF4 == first)
			*upper = 0x8F;
		return 3;
	}

	return 0;
}
