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
	To do:

		- consolidate path concatenation and checking
		- openFile can create a file with the name of an existing directory (to avoid it is a full scan of the file system)
 */

#include <errno.h>

#include "xsmc.h"
#include "xsHost.h"
#include "mc.xs.h"      // for xsID_ values
#include "modInstrumentation.h"

#include "moddableAppState.h"

#include <pebble/applib/moddable/moddable_syscalls.h>

/*
	helpers
*/

#define throwIf(a) \
	{ \
		int __err = a; \
		if (__err < 0) \
			xsUnknownError("operation failed %d", __err); \
	}

#define getPath(s) _getPath(the, &s)

// paths are relative to the directory of the app's files, which the kernel adds
#define kMaxPathLength MODDABLE_FILE_PATH_MAX_LEN

enum {
	kPathStateAny,
	kPathStateSlash,
	kPathStateDot,
	kPathStateDotDot,
};

static char *_getPath(xsMachine *the, xsSlot *slot)
{
	char *path = xsmcToString(*slot);
	char *p = path;
	int state = kPathStateSlash;

	// the empty path is the directory itself

	while (true) {
		switch (c_read8(p++)) {
			case '.': 
				if (kPathStateSlash == state)
					state = kPathStateDot;
				else if (kPathStateDot == state)
					state = kPathStateDotDot;
				else
					state = 0;
				break;
			case '/':
				if ((kPathStateSlash == state) || (kPathStateDot == state) || (kPathStateDotDot == state))
					xsUnknownError("bad path");
				state = kPathStateSlash;
				break;
			case 0:
				if ((kPathStateDot == state) || (kPathStateDotDot == state))
					xsUnknownError("bad path");
				return path;
			default:
				state = kPathStateAny;
				break;
		}
	}

	return NULL;		// can never reach here
}

typedef void (*scanEntry)(xsMachine *the, const char *name, const char *root, void *refcon);

// PFS is flat: list every file of the app and let the callback filter by root
static void scanFiles(xsMachine *the, const char *root, scanEntry callback, void *refcon)
{
	char *name = c_malloc(kMaxPathLength + 1);		// too big for the stack
	if (!name)
		xsUnknownError("no memory");

	int err = sys_moddable_dir_open();
	if (err < 0) {
		c_free(name);
		throwIf(err);
	}

	xsTry {
		while (sys_moddable_dir_read(name, kMaxPathLength + 1) > 0)
			callback(the, name, root, refcon);
	}
	xsCatch {
		sys_moddable_dir_close();
		c_free(name);
		xsThrow(xsException);
	}

	sys_moddable_dir_close();
	c_free(name);
}

static void pfsStatus(xsMachine *the, const char *name, const char *root, void *refcon)
{
	if (xsUndefinedType != xsmcTypeOf(xsVar(0)))
		return;

	size_t rootLen = c_strlen(root);
	if (0 == c_strncmp(name, root, rootLen)) {
		if (!rootLen || ('/' == name[rootLen]) || ('/' == root[rootLen - 1]))
			xsmcSetInteger(xsVar(0), 2);		// directory
	}
}

/*
	File
*/

struct xsFileRecord {
	int					file;		// handle
	uint8_t				writeOnly;
};
typedef struct xsFileRecord xsFileRecord;
typedef struct xsFileRecord *xsFile;

void xs_filepfs_destructor(void *data)
{
	xsFile f = data;
	if (f) {
		sys_moddable_file_close(f->file);
		modInstrumentationAdjust(Files, -1);
	}
}

// the host chunk can move on allocation, so get the file right before using it
#define getFile(slot) (((xsFile)xsmcGetHostChunkValidate(slot, xs_filepfs_destructor))->file)

void xs_filepfs(xsMachine *the)
{
	xsUnknownError("use openFile");
}

void xs_filepfs_close(xsMachine *the)
{
	if (!xsGetHostChunkIf(xsThis)) 
		return;

	sys_moddable_file_close(getFile(xsThis));
	xsmcSetHostData(xsThis, NULL);
	modInstrumentationAdjust(Files, -1);
}

void xs_filepfs_read(xsMachine *the)
{
	void *buffer;
	xsUnsignedValue length;
	int position = xsmcToInteger(xsArg(1));
	uint8_t returnLength = 0;

	if (((xsFile)xsmcGetHostChunkValidate(xsThis, xs_filepfs_destructor))->writeOnly)
		xsUnknownError("write-only");

	int type = xsmcTypeOf(xsArg(0));
	if ((xsIntegerType == type) || (xsNumberType == type)) {
 		length = xsmcToInteger(xsArg(0));
		xsmcSetArrayBufferResizable(xsResult, NULL, length, length);
		xsArg(0) = xsResult;
		buffer = xsmcToArrayBuffer(xsResult);
	}
	else {
		xsResult = xsArg(0);
		xsmcGetBufferWritable(xsResult, &buffer, &length);
		returnLength = 1;
	}

	uint8_t none;
	int result = sys_moddable_file_read(getFile(xsThis), position, length ? buffer : &none, length);
	throwIf(result);

	if (returnLength)
		xsmcSetInteger(xsResult, result);
	else if ((xsUnsignedValue)result != length)
		xsmcSetArrayBufferLength(xsResult, result);
}

void xs_filepfs_write(xsMachine *the)
{
	int position = xsmcToInteger(xsArg(1));
	void *buffer;
	xsUnsignedValue length;
	xsmcGetBufferWritable(xsArg(0), &buffer, &length);

	int file = getFile(xsThis);

	// verify the write can succeed
	uint8_t bytes[256];
	uint32_t offset = 0, remain = length;
	while (remain) {
		uint32_t use = remain;
		if (use > sizeof(bytes))
			use = sizeof(bytes);
		int result = sys_moddable_file_read(file, position + offset, bytes, use);
		throwIf(result);
		if ((uint32_t)result != use)
			xsUnknownError("write past end of file");
		
		for (uint32_t j = 0; j < use; j++) {
			uint8_t byte = ((uint8_t *)buffer)[offset + j];
			if (byte != (byte & bytes[j]))
				xsUnknownError("NOR write would fail");
		}

		offset += use;
		remain -= use;
	}

	// write, from RAM: the kernel does not take a buffer in flash
	for (offset = 0; offset < length; ) {
		uint32_t use = length - offset;
		if (use > sizeof(bytes))
			use = sizeof(bytes);
		c_memcpy(bytes, (uint8_t *)buffer + offset, use);
		int result = sys_moddable_file_write(file, position + offset, bytes, use);
		throwIf(result);
		if ((uint32_t)result != use)
			xsUnknownError("partial write");
		offset += use;
	}
}

void xs_filepfs_status(xsMachine *the)
{
	int size = sys_moddable_file_get_size(getFile(xsThis));

	xsResult = xsArg(0);

	xsmcVars(1);
	xsmcSetInteger(xsVar(0), size);
	xsmcSet(xsResult, xsID_size, xsVar(0));

	xsmcSetInteger(xsVar(0), (int)1);
	xsmcSet(xsResult, xsID_mode, xsVar(0));
}

/*
	Directory
*/

struct xsDirectoryRecord {
	char path[1];
};
typedef struct xsDirectoryRecord xsDirectoryRecord;
typedef struct xsDirectoryRecord *xsDirectory;

void xs_directorypfs_destructor(void *data)
{
}

#define getDirectoryPath(slot) ((xsDirectory)xsmcGetHostChunkValidate(slot, xs_directorypfs_destructor))->path

static void buildFullPath(xsMachine *the, char *fullPath, const char *filePath)
{
	const char *dirPath = getDirectoryPath(xsThis);
	size_t len = c_strlen(dirPath) + (filePath ? c_strlen(filePath) : 0);
	if (len > kMaxPathLength)
		xsUnknownError("path too long");
	c_strcpy(fullPath, dirPath);
	if (filePath)
		c_strcat(fullPath, filePath);
}

void xs_directorypfs(xsMachine *the)
{
	xsUnknownError("use openDirectory");
}

void xs_directorypfs_bootstrap(xsMachine *the)
{	
	char path[1] = "";
	xsmcSetHostChunk(xsArg(0), path, sizeof(path));
}

void xs_directorypfs_close(xsMachine *the)
{
	xsmcSetHostData(xsThis, NULL);
}

void xs_directorypfs_openFile(xsMachine *the)
{
	(void)getDirectoryPath(xsThis);

	xsResult = xsNewHostInstance(xsArg(1));

	xsmcVars(1);
	xsmcGet(xsVar(0), xsArg(0), xsID_mode);
	uint32_t flags;
	uint8_t writeOnly = 0, empty = 0;
	if (xsUndefinedType == xsmcTypeOf(xsVar(0)))
		flags = PBL_FS_O_READ;
	else {
		char *modestr = xsmcToString(xsVar(0));
		if (!c_strcmp(modestr, "r"))
			flags = PBL_FS_O_READ;
		else if (!c_strcmp(modestr, "r+"))
			flags = PBL_FS_O_RDWR;
		else if (!c_strcmp(modestr, "w")) {
			flags = PBL_FS_O_RDWR | PBL_FS_O_CREATE;		// write reads first, to check that NOR flash can take the new bytes
			writeOnly = 1;
			empty = 1;
		}
		else if (!c_strcmp(modestr, "w+")) {
			flags = PBL_FS_O_RDWR | PBL_FS_O_CREATE;
			empty = 1;
		}
		else if (!c_strcmp(modestr, "overwrite"))
			flags = PBL_FS_O_REPLACE;
		else
			xsUnknownError("invalid mode");
	}

	xsmcGet(xsVar(0), xsArg(0), xsID_size);
	int size = xsmcToInteger(xsVar(0));		// if not present, this will be zero which is fine for existing files and will throw for new files... all correct
	if (size < 0)
		xsUnknownError("invalid size");

	xsmcGet(xsVar(0), xsArg(0), xsID_path);
	char *filePath = getPath(xsVar(0));
	char fullPath[kMaxPathLength + 1];
	buildFullPath(the, fullPath, filePath);
	size_t len = c_strlen(fullPath);
	if (!len || ('/' == fullPath[len - 1]))
		xsUnknownError("not a file");		// the directory itself, or a path that ends with a slash

	xsmcGet(xsVar(0), xsArg(0), xsID_round);
	if (xsmcTest(xsVar(0))) {
		size = sys_moddable_file_optimal_size(fullPath, size);
		throwIf(size);
	}

	//@@ check for a directory with this name

	xsFileRecord f;
	f.writeOnly = writeOnly;

	// "w" and "w+" empty a file that exists. A PFS file cannot change size, so delete it and create it again, at its old size if none is given.
	if (empty) {
		if (!size) {
			int err = sys_moddable_file_stat(fullPath);
			if (-ENOENT != err)
				throwIf(err);
			if (err > 0)
				size = err;
		}
		int err = sys_moddable_file_unlink(fullPath);
		if (-ENOENT != err)
			throwIf(err);		// -EBUSY: the file is open
	}

	f.file = sys_moddable_file_open(fullPath, flags);
	throwIf(f.file);

	// PFS files have a fixed size, set when they are created: a file that does not exist yet gets its size here
	if (0 == sys_moddable_file_get_size(f.file)) {
		int err = size ? sys_moddable_file_set_size(f.file, size) : -EINVAL;
		if (err < 0) {
			sys_moddable_file_close(f.file);
			throwIf(err);
		}
	}

	xsmcSetHostChunk(xsResult, &f, sizeof(f));

	modInstrumentationAdjust(Files, +1);
}

void xs_directorypfs_openDirectory(xsMachine *the)
{
	xsResult = xsNewHostInstance(xsArg(1));

	xsmcVars(1);
	xsmcGet(xsVar(0), xsArg(0), xsID_path);
	char *filePath = getPath(xsVar(0));
	char fullPath[kMaxPathLength + 1];
	buildFullPath(the, fullPath, filePath);

	// a directory's path ends with a slash, so that names in it are separated from its own
	size_t len = c_strlen(fullPath);
	if (len && ('/' != fullPath[len - 1])) {
		if (sys_moddable_file_stat(fullPath) >= 0)
			xsUnknownError("not a directory");
		if (len >= kMaxPathLength)
			xsUnknownError("path too long");
		fullPath[len++] = '/';
		fullPath[len] = 0;
	}

	xsmcSetHostChunk(xsResult, fullPath, len + 1);
}

void xs_directorypfs_delete(xsMachine *the)
{
	char *filePath = getPath(xsArg(0));
	char fullPath[kMaxPathLength + 1];
	buildFullPath(the, fullPath, filePath);

	int result = *fullPath ? sys_moddable_file_unlink(fullPath) : -ENOENT;		// empty: the directory itself
	if (-EBUSY == result)
		xsUnknownError("file is open");
	if (-ENOENT == result) {
		xsmcSetFalse(xsResult);

		xsmcVars(1);
		scanFiles(the, fullPath, pfsStatus, C_NULL);
		if (xsUndefinedType != xsmcTypeOf(xsVar(0)))
			xsUnknownError("non-empty directory");
	}
	else {
		throwIf(result);
		xsmcSetTrue(xsResult);
	}
}

void xs_directorypfs_status(xsMachine *the)
{
	char *filePath = getPath(xsArg(0));
	char fullPath[kMaxPathLength + 1];
	buildFullPath(the, fullPath, filePath);

	xsmcVars(1);
	xsResult = xsArg(2);

	int size = *filePath ? sys_moddable_file_stat(fullPath) : -1;
	if (size >= 0) {
		xsmcSetInteger(xsVar(0), size);
		xsmcSet(xsResult, xsID_size, xsVar(0));

		xsmcSetInteger(xsVar(0), 1);		// file
	}
	else if (!*filePath)
		xsmcSetInteger(xsVar(0), 2);		// the directory itself
	else {	// could be a directory. 
		scanFiles(the, fullPath, pfsStatus, C_NULL);

		if (xsUndefinedType == xsmcTypeOf(xsVar(0)))
			xsmcSetInteger(xsVar(0), 0);		// not file, directory, or link
	}

	xsmcSet(xsResult, xsID_mode, xsVar(0));
}

// mostly works as expected but doesn't "create" the directory (pebble can't) so a scan after this won't find it. But creating a file in the directory will succeed.
void xs_directorypfs_createDirectory(xsMachine *the)
{
	char *filePath = getPath(xsArg(0));
	char fullPath[kMaxPathLength + 1];
	buildFullPath(the, fullPath, filePath);

	if (sys_moddable_file_stat(fullPath) >= 0)
		xsUnknownError("file exists");

	xsmcVars(1);
	scanFiles(the, fullPath, pfsStatus, C_NULL);
	if (xsUndefinedType == xsmcTypeOf(xsVar(0)))
		xsmcSetTrue(xsResult);		// new directory
	else
		xsmcSetFalse(xsResult);		// already exists
}

/*
	Scan
*/

struct xsDirectoryIteratorRecord {
	struct xsDirectoryIteratorRecord *next;
	char name[];
};
typedef struct xsDirectoryIteratorRecord xsDirectoryIteratorRecord;
typedef struct xsDirectoryIteratorRecord *xsDirectoryIterator;

void xs_directory_iterator_pfs_destructor(void *data)
{
	xsDirectoryIterator item = data;
	while (item) {
		xsDirectoryIterator next = item->next;
		c_free(item);
		item = next;
	}
}

// adds the part of name that follows root, up to the next slash, to the list at refcon, once
static void pfsScan(xsMachine *the, const char *name, const char *root, void *refcon)
{
	xsDirectoryIterator *head = refcon, *link = head;
	size_t rootLen = c_strlen(root);

	if (0 != c_strncmp(name, root, rootLen))
		return;

	name += rootLen;
	const char *slash = c_strchr(name, '/');
	size_t length = slash ? (size_t)(slash - name) : c_strlen(name);
	if (0 == length)
		return;

	for (; *link; link = &(*link)->next) {
		if ((0 == c_strncmp((*link)->name, name, length)) && (0 == (*link)->name[length]))
			return;
	}

	xsDirectoryIterator item = c_malloc(sizeof(xsDirectoryIteratorRecord) + length + 1);
	if (!item) {
		xs_directory_iterator_pfs_destructor(*head);
		*head = C_NULL;
		xsUnknownError("no memory");
	}
	item->next = C_NULL;
	c_memcpy(item->name, name, length);
	item->name[length] = 0;
	*link = item;
}

void xs_directory_iterator_pfs(xsMachine *the)
{
	char fullPath[kMaxPathLength + 1];
	const char *dirPath = ((xsDirectory)xsmcGetHostChunkValidate(xsArg(0), xs_directorypfs_destructor))->path;

	bool isSelf = true;
	if (xsmcArgc > 1) {
		char *filePath = getPath(xsArg(1));
		isSelf = 0 == *filePath;
		dirPath = ((xsDirectory)xsmcGetHostChunkValidate(xsArg(0), xs_directorypfs_destructor))->path;		// getPath can move the chunk
		size_t len = c_strlen(dirPath) + c_strlen(filePath);
		if (len >= kMaxPathLength)
			xsUnknownError("path too long");
		c_strcpy(fullPath, dirPath);
		c_strcat(fullPath, filePath);
		if (len && ('/' != fullPath[len - 1])) {
			fullPath[len] = '/';
			fullPath[len + 1] = 0;
		}
	}
	else
		c_strcpy(fullPath, dirPath);

	xsDirectoryIterator head = C_NULL;
	scanFiles(the, fullPath, pfsScan, &head);
	if (!head && !isSelf)
		xsUnknownError("not a directory");		// on PFS a directory exists only while it holds a file
	xsmcSetHostData(xsThis, head);
}

static void iteratorResult(xsMachine *the, xsDirectoryIterator item)
{
	xsmcVars(2);
	if (item) {
		xsmcSetFalse(xsVar(0));
		xsmcSetString(xsVar(1), item->name);
	}
	else
		xsmcSetTrue(xsVar(0));

	xsResult = xsNewObject();
	xsmcDefine(xsResult, xsID_done, xsVar(0), xsDefault);
	xsmcDefine(xsResult, xsID_value, xsVar(1), xsDefault);
}

void xs_directory_iterator_pfs_next(xsMachine *the)
{
	xsDirectoryIterator item = xsmcGetHostDataValidate(xsThis, xs_directory_iterator_pfs_destructor);
	if (item)
		xsmcSetHostData(xsThis, item->next);

	iteratorResult(the, item);
	if (item)
		c_free(item);
}

void xs_directory_iterator_pfs_return(xsMachine *the)
{
	xs_directory_iterator_pfs_destructor(xsmcGetHostDataValidate(xsThis, xs_directory_iterator_pfs_destructor));
	xsmcSetHostData(xsThis, C_NULL);

	iteratorResult(the, C_NULL);
}
