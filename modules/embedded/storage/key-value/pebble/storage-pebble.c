/*
 * Copyright (c) 2025-2026  Moddable Tech, Inc.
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

#include <errno.h>

#include <pbl/settings/settings.h>

#include "moddableAppState.h"

struct xsStorageIteratorRecord {
	struct xsStorageIteratorRecord *next;
	char key[];
};
typedef struct xsStorageIteratorRecord xsStorageIteratorRecord;
typedef struct xsStorageIteratorRecord *xsStorageIterator;

/*
	PebbleOS allows a settings file to be open once. Instances that open the same
	path share one open file, counted here and listed from the app state.
*/
struct xsSharedStoreRecord {
	struct xsSharedStoreRecord	*next;
	uint32_t					count;
	struct pbl_settings_file	file;
	char						path[];
};
typedef struct xsSharedStoreRecord xsSharedStoreRecord;
typedef struct xsSharedStoreRecord *xsSharedStore;

struct xsDirectoryRecord {
	xsSharedStore	store;
	uint8_t			format;
	uint8_t			readOnly:1;
	uint8_t			isPebbleNative:1;		// no type information saved in entries
};
typedef struct xsDirectoryRecord xsDirectoryRecord;
typedef struct xsDirectoryRecord *xsDirectory;

/*
	helpers
*/

#define throwIf(a) _throwIf(the, a)

static void _throwIf(xsMachine *the, int err)
{
	if (err)
		xsUnknownError("key-value error");
}

/*
	Storage Iterator
*/

static bool addOne(struct pbl_settings_file *file, struct pbl_settings_record *info, void *context)
{
	xsStorageIterator *head = context;
	xsStorageIterator item = c_malloc(sizeof(xsStorageIteratorRecord) + info->key_len + 1);
	item->next = *head;
	pbl_settings_read_key(file, item->key, info->key_len);
	item->key[info->key_len] = 0;
	*head = item;
	return true;
}

void xs_storageIterator_constructor(xsMachine *the)
{
	xsDirectory d = xsmcGetHostChunkValidate(xsArg(0), xs_directorystorage_destructor);
	xsStorageIterator iterator = C_NULL;

	pbl_settings_each(&d->store->file, addOne, &iterator);

	xsmcSetHostData(xsThis, iterator);
}

void xs_storageIterator_destructor(void *data)
{
	xsStorageIterator iterator = data;
	while (iterator) {
		xsStorageIterator next = iterator->next;
		c_free(iterator);
		iterator = next;
	}
}

void xs_storageIterator_next(xsMachine *the)
{
	xsStorageIterator iterator = xsmcGetHostData(xsThis);
	if (iterator)
		xsmcGetHostDataValidate(xsThis, xs_storageIterator_destructor);

	xsmcVars(2);
	if (iterator) {
		xsStorageIterator next = iterator->next;

		xsmcSetFalse(xsVar(0));
		xsmcSetString(xsVar(1), iterator->key);

		xsmcSetHostData(xsThis, next);
		c_free(iterator);		
	}
	else {
		xsmcSetTrue(xsVar(0));
	}

	xsResult = xsNewObject();
	xsmcDefine(xsResult, xsID_done, xsVar(0), xsDefault);
	xsmcDefine(xsResult, xsID_value, xsVar(1), xsDefault);
}

void xs_storageIterator_return(xsMachine *the)
{
	xsStorageIterator iterator = xsmcGetHostData(xsThis);
	if (iterator)
		xsmcGetHostDataValidate(xsThis, xs_storageIterator_destructor);
	xs_storageIterator_destructor(iterator);
	xsmcSetHostData(xsThis, NULL);
	xs_storageIterator_next(the);
}

/*
	Directory
*/

void xs_directorystorage_destructor(void *data)
{
	xsDirectory d = data;
	if (!d || !d->store)
		return;

	xsSharedStore store = d->store;
	store->count -= 1;
	if (store->count)
		return;

	// the last instance closed: unlist and close the file
	xsSharedStore walker = getModdableAppState(keyValueStores), prev = C_NULL;
	while (walker && (walker != store)) {
		prev = walker;
		walker = walker->next;
	}
	if (prev)
		prev->next = store->next;
	else if (walker)
		setModdableAppState(keyValueStores, store->next);

	pbl_settings_close(&store->file);
	c_free(store);
}

void xs_directorystorage_close(xsMachine *the)
{
	if (!xsmcGetHostChunk(xsThis)) 
		return;

	xsDirectory d = xsmcGetHostChunkValidate(xsThis, xs_directorystorage_destructor);
	xs_directorystorage_destructor(d);

	xsmcSetHostChunk(xsThis, NULL, 0);
	xsmcSetHostDestructor(xsThis, NULL);
}

void xs_directorystorage_open(xsMachine *the)
{
	char path[sizeof("/") + 64] = "/";
	char *domain = path + sizeof("/") - 1;
	xsDirectoryRecord d = {0};

	xsmcVars(1);
	if (!xsmcGet(xsVar(0), xsArg(0), xsID_path))
		xsUnknownError("no path");
	xsmcToStringBuffer(xsVar(0), domain, 64);
	size_t length = c_strlen(domain);
	if (0 == length) xsUnknownError("invalid");
	if ('/' == domain[length - 1])
		domain[length - 1] = 0;

	if (xsmcGet(xsVar(0), xsArg(0), xsID_mode)) {
		char *modeStr = xsmcToString(xsVar(0));
		if (0 == c_strcmp(modeStr, "r"))
			d.readOnly = true;
		else if (0 == c_strcmp(modeStr, "r+"))
			;
		else
			xsUnknownError("invalid mode");
	}

	if (xsmcGet(xsVar(0), xsArg(0), xsID_pebble))
		d.isPebbleNative = xsmcTest(xsVar(0));

	d.format = builtinInitializeFormat(the, kIOFormatBuffer);
	if ((kIOFormatInvalid == d.format) || ((kIOFormatBuffer != d.format) && d.isPebbleNative))
		xsRangeError("unsupported");

	xsResult = xsNewHostInstance(xsArg(1));

	// share the open file with the other instances for this path, or open it
	xsSharedStore store;
	for (store = getModdableAppState(keyValueStores); store; store = store->next) {
		if (0 == c_strcmp(store->path, path))
			break;
	}
	if (store)
		store->count += 1;
	else {
		store = c_calloc(1, sizeof(xsSharedStoreRecord) + c_strlen(path) + 1);
		if (!store)
			xsUnknownError("no memory");

		int err = pbl_settings_open(&store->file, path, 8192);
		if (err) {
			c_free(store);
			throwIf(err);
		}

		c_strcpy(store->path, path);
		store->count = 1;
		store->next = getModdableAppState(keyValueStores);
		setModdableAppState(keyValueStores, store);
	}
	d.store = store;

	xsmcSetHostChunk(xsResult, &d, sizeof(d));
}

void xs_directorystorage_delete(xsMachine *the)
{
	char key[64];
	xsmcToStringBuffer(xsArg(0), key, sizeof(key));

	xsDirectory d = (xsDirectory)xsmcGetHostChunkValidate(xsThis, xs_directorystorage_destructor);
	if (d->readOnly)
		xsUnknownError("read-only");

	int err = pbl_settings_delete(&d->store->file, key, c_strlen(key));
	if (-ENOENT == err) err = 0;
	throwIf(err);
}

void xs_directorystorage_read(xsMachine *the)
{
	char key[64];
	xsmcToStringBuffer(xsArg(0), key, sizeof(key));

	xsDirectory d = (xsDirectory)xsmcGetHostChunkValidate(xsThis, xs_directorystorage_destructor);
	uint8_t format = d->format;

	int size = pbl_settings_get_len(&d->store->file, key, c_strlen(key));
	if (0 == size)
		return;

	if (d->isPebbleNative) {
		void *buffer = xsmcSetArrayBuffer(xsResult, NULL, size);
		d = (xsDirectory)xsmcGetHostChunk(xsThis);
		throwIf(pbl_settings_get(&d->store->file, key, c_strlen(key), buffer, size));
		return;
	}

	uint8_t *buffer = c_malloc(size + 1);		// xsTry / xsCatch to clean 
	throwIf(pbl_settings_get(&d->store->file, key, c_strlen(key), buffer, size));
	if (format != buffer[0]) {
		c_free(buffer);
		xsTypeError("mismatch");
	}
	buffer[size] = 0;		// for convenience in string case

	switch (format) {
		case kIOFormatBuffer:
			if (xsmcArgc > 1) {
				void *data;
				xsUnsignedValue dataLength;

				xsmcGetBufferWritable(xsArg(1), &data, &dataLength);
				if ((int)dataLength < (size - 1))
					xsRangeError("buffer too small");
				c_memmove(data, buffer + 1, size - 1);
				xsmcSetInteger(xsResult, size - 1);
			}
			else {
				xsmcSetArrayBuffer(xsResult, buffer + 1, size - 1);
			}
			break;

		case kIOFormatString:
			xsmcSetString(xsResult, (char *)(buffer + 1));
			break;

			default:
			xsUnknownError("unexpected");
			break;
	}

	if (buffer)
		c_free(buffer);
}

void xs_directorystorage_write(xsMachine *the)
{
	char key[64];
	xsmcToStringBuffer(xsArg(0), key, sizeof(key));

	xsDirectory d = (xsDirectory)xsmcGetHostChunkValidate(xsThis, xs_directorystorage_destructor);
	uint8_t format = d->format;

	if (d->readOnly)
		xsUnknownError("read-only");

	if (d->isPebbleNative) {
		void *data;
		xsUnsignedValue dataSize;
		xsmcGetBufferReadable(xsArg(1), &data, &dataSize);
		throwIf(pbl_settings_set(&d->store->file, key, c_strlen(key), data, dataSize));
		return;
	}

	uint8_t *buf = C_NULL;
	int err = 0;

	switch (format) {
		case kIOFormatBuffer: {
			void *data;
			xsUnsignedValue length;

			xsmcGetBufferReadable(xsArg(1), &data, &length);
			buf = c_malloc(length + 1);
			if (!buf) {
				err = -1;
				goto bail;
			}
			buf[0] = kIOFormatBuffer;
			c_memmove(&buf[1], data, length);
			err = pbl_settings_set(&d->store->file, key, c_strlen(key), buf, length + 1);
		} break;

		case kIOFormatString: {
			void *data;
			xsUnsignedValue length;

			data = xsmcToString(xsArg(1));
			length = c_strlen(data);
			buf = c_malloc(length + 1);
			if (!buf) {
				err = -1;
				goto bail;
			}
			buf[0] = kIOFormatString;
			c_memmove(&buf[1], data, length);
			d = (xsDirectory)xsmcGetHostChunkValidate(xsThis, xs_directorystorage_destructor);		// refresh as xsmcToString could move / close
			err = pbl_settings_set(&d->store->file, key, c_strlen(key), buf, length + 1);
		} break;

		default:
			xsUnknownError("unexpected");
			break;
	}

bail:
	if (buf)
		c_free(buf);

	throwIf(err);
}

void xs_directorystorage_format_get(xsMachine *the)
{
	xsDirectory d = (xsDirectory)xsmcGetHostChunkValidate(xsThis, xs_directorystorage_destructor);
	builtinGetFormat(the, d->format);
}

void xs_directorystorage_format_set(xsMachine *the)
{
	static const uint8_t formats[] = {kIOFormatBuffer, kIOFormatString, kIOFormatInvalid};
	uint8_t format = builtinSetFormat(the), i = 0;

	while (kIOFormatInvalid != formats[i]) {
		if (formats[i++] == format) {
			xsDirectory d = (xsDirectory)xsmcGetHostChunkValidate(xsThis, xs_directorystorage_destructor);
			if (d->isPebbleNative && (kIOFormatBuffer != format))
				xsRangeError("format must be buffer");
			d->format = format;
			return;
		}
	}

	xsRangeError("unsupported");
}
