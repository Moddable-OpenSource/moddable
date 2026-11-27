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

/* The default NVM3 instance, used by the Bluetooth stack's built-in bonding
   database. Replaces the SDK's config/s2/nvm3_default_config.h. The region is
   placed by the linker script (linker_nvm_begin), so the instance has no
   storage array. The cache is NVM3's index from object key to flash location
   (8 bytes an entry), not a copy of the data. Without an entry for every
   object, valid or deleted, NVM3 scans the region's pages on each lookup. It
   covers embedded:storage/key-value (at most 128 keys, kKeyCount in
   storage-gecko2.c), the Bluetooth bonding database, and PSA Internal Trusted
   Storage. */

#ifndef NVM3_DEFAULT_CONFIG_H
#define NVM3_DEFAULT_CONFIG_H

#define NVM3_DEFAULT_CACHE_SIZE			256
#define NVM3_DEFAULT_MAX_OBJECT_SIZE	254
#define NVM3_DEFAULT_REPACK_HEADROOM	0
#define NVM3_DEFAULT_NVM_SIZE			(5 * 0x2000)		// the linker scripts reserve this much at linker_nvm_begin

extern char linker_nvm_begin;
#define NVM3_BASE (&linker_nvm_begin)

#endif
