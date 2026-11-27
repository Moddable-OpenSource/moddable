/*
 * Copyright (c) 2024-2026  Moddable Tech, Inc.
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
	embedded:storage/key-value on the default NVM3 instance (Silicon Labs), which
	the Bluetooth bonding database and PSA Internal Trusted Storage also use.

	Each value is one NVM3 data object with a key from kKeyFirst to
	kKeyFirst + kKeyCount - 1, in the upper half of the NVM3 user key domain;
	the lower half stays free for other native code. kKeyCount caps the number
	of values in all domains together. The cap keeps NVM3 fast: a deleted object
	keeps its NVM3 cache entry until a repack erases its page, and once the cache
	overflows every lookup scans the flash. Reusing a bounded set of keys bounds
	those entries (see NVM3_DEFAULT_CACHE_SIZE). An object holds its names and
	its value:

		format (1), domain length (1), key length (1), domain, key, value

	The domain and key hash to a home NVM3 key. Names are placed by linear
	probing: a name goes in the first free key at or after its home. A lookup
	probes from the home until it finds the name or a free key. A delete closes
	the gap by moving later names in the run back (backward-shift deletion), so
	no deleted markers are needed. Each operation touches only the run of used
	keys at the home, usually just the home itself; only iteration visits every
	object.
*/

#include "xsmc.h"
#include "xsHost.h"
#include "mc.xs.h"      // for xsID_ values
#include "builtinCommon.h"

#include "nvm3_default.h"
#include "nvm3_default_config.h"

#define kKeyFirst (0x08000)
#define kKeyCount (128)
#define kHeaderSize (3)
#define kMaxDomain (31)
#define kMaxKey (63)
#define kMaxObject (NVM3_DEFAULT_MAX_OBJECT_SIZE)

struct xsStorageIteratorRecord {
	uint32_t	offset;
	char		keys[];		// each key nul terminated, then an empty key
};
typedef struct xsStorageIteratorRecord xsStorageIteratorRecord;
typedef struct xsStorageIteratorRecord *xsStorageIterator;

struct xsDirectoryRecord {
	uint8_t		format;
	uint8_t		readOnly;
	uint8_t		domainLength;
	char		domain[];
};
typedef struct xsDirectoryRecord xsDirectoryRecord;
typedef struct xsDirectoryRecord *xsDirectory;

typedef struct {
	uint8_t		domainLength;
	uint8_t		keyLength;
	char		domain[kMaxDomain + 1];
	char		key[kMaxKey + 1];
} NameRecord;

void xs_directorystorage_destructor(void *data);

/*
	helpers
*/

static void storageOpen(xsMachine *the)
{
	if (!nvm3_defaultHandle->hasBeenOpened && (SL_STATUS_OK != nvm3_initDefault()))
		xsUnknownError("NVM3 unavailable");
}

static void getName(xsMachine *the, NameRecord *name)
{
	xsDirectory d = (xsDirectory)xsmcGetHostChunkValidate(xsThis, xs_directorystorage_destructor);
	c_memcpy(name->domain, d->domain, d->domainLength + 1);
	name->domainLength = d->domainLength;
	xsmcToStringBuffer(xsArg(0), name->key, sizeof(name->key));
	name->keyLength = (uint8_t)c_strlen(name->key);
}

static nvm3_ObjectKey_t homeKey(const char *domain, uint8_t domainLength, const char *key, uint8_t keyLength)
{
	uint32_t hash = 2166136261u;		// FNV-1a over domain, nul, key
	int i;

	for (i = 0; i < domainLength; i++)
		hash = (hash ^ (uint8_t)domain[i]) * 16777619u;
	hash *= 16777619u;
	for (i = 0; i < keyLength; i++)
		hash = (hash ^ (uint8_t)key[i]) * 16777619u;
	return kKeyFirst + (hash % kKeyCount);
}

static uint8_t keyUsed(nvm3_ObjectKey_t key, size_t *length)
{
	uint32_t type;
	size_t ignore;

	if (SL_STATUS_OK != nvm3_getObjectInfo(nvm3_defaultHandle, key, &type, length ? length : &ignore))
		return 0;
	return NVM3_OBJECTTYPE_DATA == type;
}

// reads the header and names of the object at key. header must hold kHeaderSize + kMaxDomain + kMaxKey bytes.
static uint8_t readNames(nvm3_ObjectKey_t key, uint8_t *header, size_t *length)
{
	size_t objectLength, namesLength;

	if (!keyUsed(key, &objectLength) || (objectLength < kHeaderSize))
		return 0;
	if (SL_STATUS_OK != nvm3_readPartialData(nvm3_defaultHandle, key, header, 0, kHeaderSize))
		return 0;
	namesLength = header[1] + header[2];
	if ((header[1] > kMaxDomain) || (header[2] > kMaxKey) || (objectLength < (kHeaderSize + namesLength)))
		return 0;
	if (namesLength && (SL_STATUS_OK != nvm3_readPartialData(nvm3_defaultHandle, key, header + kHeaderSize, kHeaderSize, namesLength)))
		return 0;
	if (length)
		*length = objectLength;
	return 1;
}

static uint8_t namesMatch(const uint8_t *header, const NameRecord *name)
{
	return (header[1] == name->domainLength) && (header[2] == name->keyLength) &&
		!c_memcmp(header + kHeaderSize, name->domain, name->domainLength) &&
		!c_memcmp(header + kHeaderSize + name->domainLength, name->key, name->keyLength);
}

// the keys of all objects in the range, or NULL when there are none. The caller frees the list.
static nvm3_ObjectKey_t *rangeKeys(xsMachine *the, size_t *count)
{
	nvm3_ObjectKey_t *keys;

	*count = nvm3_enumObjects(nvm3_defaultHandle, NULL, 0, kKeyFirst, kKeyFirst + kKeyCount - 1);
	if (!*count)
		return NULL;
	keys = c_malloc(*count * sizeof(nvm3_ObjectKey_t));
	if (!keys)
		xsUnknownError("no memory");
	*count = nvm3_enumObjects(nvm3_defaultHandle, keys, *count, kKeyFirst, kKeyFirst + kKeyCount - 1);
	return keys;
}

// reads length bytes of the object at key, from offset, into a buffer that stays put (nothing here allocates)
static void readValue(xsMachine *the, nvm3_ObjectKey_t key, void *buffer, size_t offset, size_t length)
{
	if (length && (SL_STATUS_OK != nvm3_readPartialData(nvm3_defaultHandle, key, buffer, offset, length)))
		xsUnknownError("read failed");
}

#define nextKey(key)(((key) == (kKeyFirst + kKeyCount - 1)) ? kKeyFirst : ((key) + 1))
#define keyDistance(from, to) (((to) - (from) + kKeyCount) % kKeyCount)

// the NVM3 key holding name, or 0 (outside the range) when it is not stored. freeKey receives the free key where the probe stopped.
static nvm3_ObjectKey_t findName(const NameRecord *name, uint8_t *header, size_t *length, nvm3_ObjectKey_t *freeKey)
{
	nvm3_ObjectKey_t key = homeKey(name->domain, name->domainLength, name->key, name->keyLength);
	uint32_t i;

	for (i = 0; i < kKeyCount; i++, key = nextKey(key)) {
		if (!keyUsed(key, NULL)) {
			if (freeKey)
				*freeKey = key;
			return 0;
		}
		if (readNames(key, header, length) && namesMatch(header, name))
			return key;
	}
	if (freeKey)
		*freeKey = 0;
	return 0;
}

// delete the object at key, then close the gap: move each later name in the run whose home is not between the gap and its key.
// a moved object passes through a temporary ArrayBuffer in xsVar(0), which the caller provides.
static void removeKey(xsMachine *the, nvm3_ObjectKey_t gap)
{
	uint8_t header[kHeaderSize + kMaxDomain + kMaxKey];
	nvm3_ObjectKey_t key = gap;
	size_t length;

	if (SL_STATUS_OK != nvm3_deleteObject(nvm3_defaultHandle, gap))
		xsUnknownError("delete failed");

	while (1) {
		nvm3_ObjectKey_t home;
		void *object;

		key = nextKey(key);
		if ((key == gap) || !keyUsed(key, NULL))
			return;
		if (!readNames(key, header, &length))
			continue;
		home = homeKey((char *)header + kHeaderSize, header[1], (char *)header + kHeaderSize + header[1], header[2]);
		if (keyDistance(home, key) < keyDistance(gap, key))
			continue;		// its home is after the gap: a probe for it never passes the gap

		object = xsmcSetArrayBuffer(xsVar(0), NULL, length);
		if ((SL_STATUS_OK != nvm3_readData(nvm3_defaultHandle, key, object, length)) ||
			(SL_STATUS_OK != nvm3_writeData(nvm3_defaultHandle, gap, object, length)) ||
			(SL_STATUS_OK != nvm3_deleteObject(nvm3_defaultHandle, key)))
			xsUnknownError("NVM3 failed");
		gap = key;
	}
}

/*
	Storage Iterator
*/

void xs_storageIterator_destructor(void *data)
{
}

void xs_storageIterator_constructor(xsMachine *the)
{
	xsDirectory d = (xsDirectory)xsmcGetHostChunkValidate(xsArg(0), xs_directorystorage_destructor);
	uint8_t header[kHeaderSize + kMaxDomain + kMaxKey];
	char domain[kMaxDomain + 1];
	uint8_t domainLength = d->domainLength;
	nvm3_ObjectKey_t *keys;
	size_t count, i, bytes = 1, offset = 0;
	xsStorageIterator iterator;

	c_memcpy(domain, d->domain, domainLength + 1);
	storageOpen(the);

	keys = rangeKeys(the, &count);
	for (i = 0; i < count; i++) {
		if (readNames(keys[i], header, NULL) && (header[1] == domainLength) && !c_memcmp(header + kHeaderSize, domain, domainLength))
			bytes += header[2] + 1;
	}

	iterator = xsmcSetHostChunk(xsThis, C_NULL, sizeof(xsStorageIteratorRecord) + bytes);
	for (i = 0; i < count; i++) {
		if (readNames(keys[i], header, NULL) && (header[1] == domainLength) && !c_memcmp(header + kHeaderSize, domain, domainLength) && ((offset + header[2] + 1) < bytes)) {
			c_memcpy(iterator->keys + offset, header + kHeaderSize + domainLength, header[2]);
			offset += header[2];
			iterator->keys[offset++] = 0;
		}
	}
	iterator->keys[offset] = 0;
	c_free(keys);
}

void xs_storageIterator_next(xsMachine *the)
{
	xsStorageIterator iterator = xsmcGetHostChunkValidate(xsThis, xs_storageIterator_destructor);
	char *key = iterator->keys + iterator->offset;

	xsmcVars(2);
	if (*key) {
		int keyLength = c_strlen(key);
		xsmcSetFalse(xsVar(0));
		xsmcSetStringBuffer(xsVar(1), C_NULL, keyLength);
		iterator = xsmcGetHostChunkValidate(xsThis, xs_storageIterator_destructor);
		key = iterator->keys + iterator->offset;
		c_strcpy(xsmcToString(xsVar(1)), key);
		iterator->offset += keyLength + 1;
	}
	else
		xsmcSetTrue(xsVar(0));

	xsResult = xsNewObject();
	xsmcDefine(xsResult, xsID_done, xsVar(0), xsDefault);
	xsmcDefine(xsResult, xsID_value, xsVar(1), xsDefault);
}

void xs_storageIterator_return(xsMachine *the)
{
	xsStorageIterator iterator = xsmcGetHostChunkValidate(xsThis, xs_storageIterator_destructor);

	iterator->offset = 0;
	iterator->keys[0] = 0;
	xs_storageIterator_next(the);
	xsmcSetHostChunk(xsThis, NULL, 0);
}

/*
	Directory
*/

void xs_directorystorage_destructor(void *data)
{
}

void xs_directorystorage_close(xsMachine *the)
{
	if (!xsmcGetHostChunk(xsThis))
		return;

	xsmcGetHostChunkValidate(xsThis, xs_directorystorage_destructor);

	xsmcSetHostChunk(xsThis, NULL, 0);
	xsmcSetHostDestructor(xsThis, NULL);
}

void xs_directorystorage_open(xsMachine *the)
{
	uint8_t readOnly = 0;
	char domain[64];

	xsmcVars(1);
	if (!xsmcGet(xsVar(0), xsArg(0), xsID_path))
		xsUnknownError("no path");
	xsmcToStringBuffer(xsVar(0), domain, sizeof(domain));
	size_t length = c_strlen(domain);
	if (0 == length) xsUnknownError("invalid");
	if ('/' == domain[length - 1])
		domain[--length] = 0;
	if (length > kMaxDomain) xsUnknownError("too long");

	if (xsmcGet(xsVar(0), xsArg(0), xsID_mode)) {
		char *modeStr = xsmcToString(xsVar(0));
		if (0 == c_strcmp(modeStr, "r"))
			readOnly = 1;
		else if (0 == c_strcmp(modeStr, "r+"))
			;
		else
			xsUnknownError("invalid mode");
	}

	xsDirectoryRecord d = {0};
	d.format = builtinInitializeFormat(the, kIOFormatBuffer);
	d.readOnly = readOnly;
	if (kIOFormatInvalid == d.format)
		xsRangeError("unsupported");
	d.domainLength = (uint8_t)length;

	storageOpen(the);

	xsResult = xsNewHostInstance(xsArg(1));
	xsDirectory dp = xsmcSetHostChunk(xsResult, &d, sizeof(xsDirectoryRecord) + length + 1);
	c_strcpy(dp->domain, domain);
}

void xs_directorystorage_delete(xsMachine *the)
{
	uint8_t header[kHeaderSize + kMaxDomain + kMaxKey];
	NameRecord name;
	nvm3_ObjectKey_t key;

	getName(the, &name);
	if (((xsDirectory)xsmcGetHostChunkValidate(xsThis, xs_directorystorage_destructor))->readOnly)
		xsUnknownError("read-only");

	key = findName(&name, header, NULL, NULL);
	if (key) {
		xsmcVars(1);
		removeKey(the, key);
	}
}

void xs_directorystorage_read(xsMachine *the)
{
	uint8_t header[kHeaderSize + kMaxDomain + kMaxKey];
	NameRecord name;
	nvm3_ObjectKey_t key;
	size_t length, valueLength, valueOffset;
	uint8_t value[8] = {0}, format;		// integer formats read into value; buffer and string read directly into the result

	getName(the, &name);
	format = ((xsDirectory)xsmcGetHostChunkValidate(xsThis, xs_directorystorage_destructor))->format;

	key = findName(&name, header, &length, NULL);
	if (!key)
		return;
	if (header[0] != format)
		xsTypeError("mismatch");
	valueOffset = kHeaderSize + name.domainLength + name.keyLength;
	valueLength = length - valueOffset;

	if ((kIOFormatBuffer != format) && (kIOFormatString != format)) {
		if (valueLength > sizeof(value))
			xsUnknownError("unexpected");
		readValue(the, key, value, valueOffset, valueLength);
	}

	switch (format) {
		case kIOFormatBuffer:
			if (xsmcArgc > 1) {
				void *data;
				xsUnsignedValue dataLength;

				xsmcGetBufferWritable(xsArg(1), &data, &dataLength);
				if (dataLength < valueLength)
					xsRangeError("buffer too small");
				readValue(the, key, data, valueOffset, valueLength);
				xsmcSetInteger(xsResult, valueLength);
			}
			else {
				readValue(the, key, xsmcSetArrayBuffer(xsResult, NULL, valueLength), valueOffset, valueLength);
			}
			break;

		case kIOFormatString:
			xsmcSetStringBuffer(xsResult, NULL, valueLength);
			readValue(the, key, xsmcToString(xsResult), valueOffset, valueLength);
			break;

		case kIOFormatUint8:
			xsmcSetInteger(xsResult, c_read8(value));
			break;

		case kIOFormatInt8:
			xsmcSetInteger(xsResult, (int8_t)c_read8(value));
			break;

		case kIOFormatUint16: {
			uint16_t v;
			c_memcpy(&v, value, sizeof(v));
			xsmcSetInteger(xsResult, v);
			} break;

		case kIOFormatInt16: {
			int16_t v;
			c_memcpy(&v, value, sizeof(v));
			xsmcSetInteger(xsResult, v);
			} break;

		case kIOFormatUint32: {
			uint32_t v;
			c_memcpy(&v, value, sizeof(v));
			xsmcSetUnsigned(xsResult, v);
			} break;

		case kIOFormatInt32: {
			int32_t v;
			c_memcpy(&v, value, sizeof(v));
			xsmcSetInteger(xsResult, v);
			} break;

		case kIOFormatInt64: {
			int64_t v;
			c_memcpy(&v, value, sizeof(v));
			fxFromBigInt64(the, &xsResult, v);
			} break;

		case kIOFormatUint64: {
			uint64_t v;
			c_memcpy(&v, value, sizeof(v));
			fxFromBigUint64(the, &xsResult, v);
			} break;

		default:
			xsUnknownError("unexpected");
			break;
	}
}

void xs_directorystorage_write(xsMachine *the)
{
	NameRecord name;
	nvm3_ObjectKey_t key;
	uint8_t format, namesLength, scalar[8], *object;
	const void *value = scalar;		// integer formats are encoded in scalar
	size_t valueLength, objectLength;
	sl_status_t status;

	xsmcVars(1);
	getName(the, &name);
	xsDirectory d = (xsDirectory)xsmcGetHostChunkValidate(xsThis, xs_directorystorage_destructor);
	if (d->readOnly)
		xsUnknownError("read-only");
	format = d->format;
	namesLength = name.domainLength + name.keyLength;

	switch (format) {
		case kIOFormatBuffer: {
			void *data;
			xsUnsignedValue length;

			xsmcGetBufferReadable(xsArg(1), &data, &length);
			valueLength = length;
			} break;

		case kIOFormatString:
			valueLength = c_strlen(xsmcToString(xsArg(1)));
			break;

		case kIOFormatUint8:
		case kIOFormatInt8:
			scalar[0] = (uint8_t)xsmcToInteger(xsArg(1));
			valueLength = 1;
			break;

		case kIOFormatUint16:
		case kIOFormatInt16: {
			uint16_t v = (uint16_t)xsmcToInteger(xsArg(1));
			c_memcpy(scalar, &v, sizeof(v));
			valueLength = sizeof(v);
			} break;

		case kIOFormatUint32: {
			uint32_t v = xsmcToUnsigned(xsArg(1));
			c_memcpy(scalar, &v, sizeof(v));
			valueLength = sizeof(v);
			} break;

		case kIOFormatInt32: {
			int32_t v = (int32_t)xsmcToInteger(xsArg(1));
			c_memcpy(scalar, &v, sizeof(v));
			valueLength = sizeof(v);
			} break;

		case kIOFormatInt64: {
			int64_t v = (int64_t)fxToBigInt64(the, &xsArg(1));
			c_memcpy(scalar, &v, sizeof(v));
			valueLength = sizeof(v);
			} break;

		case kIOFormatUint64: {
			uint64_t v = (uint64_t)fxToBigUint64(the, &xsArg(1));
			c_memcpy(scalar, &v, sizeof(v));
			valueLength = sizeof(v);
			} break;

		default:
			xsUnknownError("unexpected");
			return;
	}
	objectLength = kHeaderSize + namesLength + valueLength;
	if (objectLength > kMaxObject)
		xsRangeError("too big");

	// find the NVM3 key
	{
		uint8_t header[kHeaderSize + kMaxDomain + kMaxKey];
		nvm3_ObjectKey_t freeKey;

		key = findName(&name, header, NULL, &freeKey);
		if (!key)
			key = freeKey;
		if (!key)
			xsUnknownError("full");
	}

	// assemble the object in a temporary ArrayBuffer, as NVM3 writes an object from one buffer. The allocation may move a buffer or string value, so get its address after.
	object = xsmcSetArrayBuffer(xsVar(0), NULL, objectLength);
	if (kIOFormatBuffer == format) {
		void *data;
		xsUnsignedValue length;

		xsmcGetBufferReadable(xsArg(1), &data, &length);
		value = data;
	}
	else if (kIOFormatString == format)
		value = xsmcToString(xsArg(1));

	object[0] = format;
	object[1] = name.domainLength;
	object[2] = name.keyLength;
	c_memcpy(object + kHeaderSize, name.domain, name.domainLength);
	c_memcpy(object + kHeaderSize + name.domainLength, name.key, name.keyLength);
	c_memcpy(object + kHeaderSize + namesLength, value, valueLength);
	status = nvm3_writeData(nvm3_defaultHandle, key, object, objectLength);
	if (SL_STATUS_FULL == status)
		xsUnknownError("full");
	if (SL_STATUS_OK != status)
		xsUnknownError("write failed");
}

void xs_directorystorage_format_get(xsMachine *the)
{
	xsDirectory d = (xsDirectory)xsmcGetHostChunkValidate(xsThis, xs_directorystorage_destructor);
	builtinGetFormat(the, d->format);
}

void xs_directorystorage_format_set(xsMachine *the)
{
	static const uint8_t formats[] = {kIOFormatBuffer, kIOFormatString, kIOFormatUint8, kIOFormatInt8, kIOFormatUint16, kIOFormatInt16, kIOFormatUint32, kIOFormatInt32, kIOFormatUint64, kIOFormatInt64, kIOFormatInvalid};
	uint8_t format = builtinSetFormat(the), i = 0;

	while (kIOFormatInvalid != formats[i]) {
		if (formats[i++] == format) {
			xsDirectory d = (xsDirectory)xsmcGetHostChunkValidate(xsThis, xs_directorystorage_destructor);
			d->format = format;
			return;
		}
	}

	xsRangeError("unsupported");
}
