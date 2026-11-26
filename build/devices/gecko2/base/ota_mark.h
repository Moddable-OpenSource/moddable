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
	Boot mark at the last flash page of slot B. The stub and the update
	module both use this header. The CRC is the reflected IEEE CRC-32 of
	the image bytes (init 0xFFFFFFFF, xor out 0xFFFFFFFF).
*/

#ifndef __OTA_MARK_H__
#define __OTA_MARK_H__

#include <stdint.h>

#define kGecko2OTAMagic 0x3141544Fu		/* 'OTA1' little-endian */
#define kGecko2OTAPage 0x2000u

__attribute__((always_inline))
static inline uint32_t gecko2OTACrc32Update(uint32_t crc, const uint8_t *bytes, uint32_t length)
{
	while (length--) {
		unsigned bit = 8;
		crc ^= *bytes++;
		while (bit--)
			crc = (crc >> 1) ^ (0xEDB88320u & (0u - (crc & 1u)));
	}
	return crc;
}

#endif
