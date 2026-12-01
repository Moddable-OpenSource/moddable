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
	ECMA-419 Files on ChaN FatFs (FAT12/16/32 and exFAT).

	The structure follows files-littlefs.c. The block device is FatFs's
	disk_* interface, implemented by a separate diskio-*.c file.
*/

#include "ff.h"
#include "diskio.h"

#include "xsmc.h"
#include "xsHost.h"
#include "mc.xs.h"			// for xsID_ values
#include "mc.defines.h"

#ifndef MODDEF_FILE_FAT_FORMAT
	#define MODDEF_FILE_FAT_FORMAT (0)		// format an unformatted volume at mount. Never set for removable media.
#endif

enum {
	kTypeNone = 0,
	kTypeFile = 1,
	kTypeDirectory = 2
};

#define kZeroChunk (64)

typedef struct {
	FATFS		fs;
	uint32_t	useCount;
} xsChanFATRecord, *xsChanFAT;

static void startChanFAT(xsMachine *the);
static void stopChanFAT(void);
static void fat_error(xsMachine *the, FRESULT code);

static xsChanFAT gFAT;

/*
	helpers
*/

#define throwIf(a) _throwIf(the, a)

static void _throwIf(xsMachine *the, FRESULT result)
{
	if (FR_OK != result)
		fat_error(the, result);
}

enum {
	kPathStateAny,
	kPathStateSlash,
	kPathStateDot,
	kPathStateDotDot,
};

static void checkPath(xsMachine *the, const char *p)
{
	int state = kPathStateSlash;

	while (true) {
		switch (c_read8(p++)) {
			case '.':
				if (kPathStateSlash == state)
					state = kPathStateDot;
				else if (kPathStateDot == state)
					state = kPathStateDotDot;
				else
					state = kPathStateAny;
				break;
			case '/':
				if ((kPathStateSlash == state) || (kPathStateDot == state) || (kPathStateDotDot == state))
					xsUnknownError("bad path");
				state = kPathStateSlash;
				break;
			case 0:
				if ((kPathStateDot == state) || (kPathStateDotDot == state))
					xsUnknownError("bad path");
				return;
			default:
				state = kPathStateAny;
				break;
		}
	}
}

// dirPath always ends with "/". The result never does, except for the root "/".
#define appendPath(dirPath, slot) _appendPath(the, dirPath, &slot)

static char *_appendPath(xsMachine *the, char *dirPath, xsSlot *slot)
{
	char *path = xsmcToString(*slot);
	checkPath(the, path);

	size_t dirLen = c_strlen(dirPath), pathLen = c_strlen(path);
	char *result = fxNewChunk(the, dirLen + pathLen + 1);
	path = xsmcToString(*slot);		// refresh after allocation
	c_strcpy(result, dirPath);
	c_strcat(result, path);
	size_t resultLen = c_strlen(result);
	if ((resultLen > 1) && ('/' == result[resultLen - 1]))
		result[resultLen - 1] = 0;
	return result;
}

static int isRoot(const char *path)
{
	return !c_strcmp(path, "/");
}

// f_stat does not accept the root directory
static int pathType(xsMachine *the, const char *path, FSIZE_t *size)
{
	FILINFO info;

	if (size)
		*size = 0;
	if (isRoot(path))
		return kTypeDirectory;

	FRESULT result = f_stat(path, &info);
	if ((FR_NO_FILE == result) || (FR_NO_PATH == result))
		return kTypeNone;
	throwIf(result);

	if (info.fattrib & AM_DIR)
		return kTypeDirectory;
	if (size)
		*size = info.fsize;
	return kTypeFile;
}

#define toFileSize(slot, name) _toFileSize(the, &slot, name)
static FSIZE_t _toFileSize(xsMachine *the, xsSlot *slot, const char *name)
{
	xsNumberValue value = xsmcToNumber(*slot);
	if (!(value >= 0) || (value > (xsNumberValue)(FSIZE_t)~(FSIZE_t)0))		// also NaN
		xsRangeError("invalid %s", name);
	return (FSIZE_t)value;
}

static void zeroFill(xsMachine *the, FIL *file, FSIZE_t from, FSIZE_t to)
{
	static const uint8_t zeros[kZeroChunk] = {0};

	throwIf(f_lseek(file, from));
	while (from < to) {
		UINT use = ((to - from) > kZeroChunk) ? kZeroChunk : (UINT)(to - from), wrote;
		throwIf(f_write(file, zeros, use, &wrote));
		if (wrote != use)
			xsUnknownError("partial write");
		from += use;
	}
}

/*
	File
*/

void xs_filechanfat_destructor(void *data)
{
	FIL *f = data;
	if (f) {
		f_close(f);
		c_free(f);
		stopChanFAT();
	}
}

#define getFile(slot) ((FIL *)xsmcGetHostDataValidate(slot, xs_filechanfat_destructor))

void xs_filechanfat(xsMachine *the)
{
	xsUnknownError("use openFile");
}

void xs_filechanfat_close(xsMachine *the)
{
	if (!xsGetHostDataIf(xsThis))
		return;

	xs_filechanfat_destructor(getFile(xsThis));
	xsmcSetHostData(xsThis, NULL);
	xsmcSetHostDestructor(xsThis, NULL);
}

void xs_filechanfat_read(xsMachine *the)
{
	FIL *file = getFile(xsThis);
	FSIZE_t position = toFileSize(xsArg(1), "offset");
	void *buffer;
	xsUnsignedValue length;
	uint8_t returnLength = 0;
	UINT count;

	if (!(FA_READ & file->flag))
		xsUnknownError("write-only");

	int type = xsmcTypeOf(xsArg(0));
	if ((xsIntegerType == type) || (xsNumberType == type)) {
		FSIZE_t requested = toFileSize(xsArg(0), "count");
		if (requested > 0x7FFFFFFF)
			xsRangeError("invalid count");
		length = (xsUnsignedValue)requested;
		xsmcSetArrayBufferResizable(xsResult, NULL, length, length);
		xsArg(0) = xsResult;
		buffer = xsmcToArrayBuffer(xsResult);
	}
	else {
		xsResult = xsArg(0);
		xsmcGetBufferWritable(xsResult, &buffer, &length);
		returnLength = 1;
	}

	if (position > f_size(file))
		count = 0;
	else {
		throwIf(f_lseek(file, position));
		throwIf(f_read(file, buffer, length, &count));
	}

	if (returnLength)
		xsmcSetInteger(xsResult, count);
	else if (count != length)
		xsmcSetArrayBufferLength(xsResult, count);
}

void xs_filechanfat_write(xsMachine *the)
{
	FIL *file = getFile(xsThis);
	if (!(FA_WRITE & file->flag))
		xsUnknownError("read-only");

	FSIZE_t position = toFileSize(xsArg(1), "offset");
	void *buffer;
	xsUnsignedValue length;
	UINT count;
	xsmcGetBufferReadable(xsArg(0), &buffer, &length);

	if (position > f_size(file))
		zeroFill(the, file, f_size(file), position);		// f_lseek past the end leaves the gap undefined
	throwIf(f_lseek(file, position));
	xsmcGetBufferReadable(xsArg(0), &buffer, &length);		// refresh: zeroFill can't move it, but be safe
	throwIf(f_write(file, buffer, length, &count));
	if (count != length)
		xsUnknownError("partial write");
}

void xs_filechanfat_status(xsMachine *the)
{
	FIL *file = getFile(xsThis);

	xsResult = xsArg(0);

	xsmcVars(1);
	xsmcSetNumber(xsVar(0), (double)f_size(file));
	xsmcSet(xsResult, xsID_size, xsVar(0));

	xsmcSetInteger(xsVar(0), kTypeFile);
	xsmcSet(xsResult, xsID_mode, xsVar(0));
}

void xs_filechanfat_setSize(xsMachine *the)
{
	FIL *file = getFile(xsThis);
	if (!(FA_WRITE & file->flag))
		xsUnknownError("read-only");

	FSIZE_t length = toFileSize(xsArg(0), "size"), size = f_size(file);
	if (length < size) {
		throwIf(f_lseek(file, length));
		throwIf(f_truncate(file));
	}
	else if (length > size)
		zeroFill(the, file, size, length);
}

void xs_filechanfat_flush(xsMachine *the)
{
	FIL *file = getFile(xsThis);
	throwIf(f_sync(file));
}

/*
	Directory
*/

void xs_directorychanfat_destructor(void *data)
{
	if (data) {
		c_free(data);
		stopChanFAT();
	}
}

// directory storage is the directory path, always with a trailing "/" for concatenation with relative paths
#define getDirectory(slot) ((char *)xsmcGetHostDataValidate(slot, xs_directorychanfat_destructor))

void xs_directorychanfat(xsMachine *the)
{
	xsUnknownError("use openDirectory");
}

static char *copyDirectoryPath(const char *path)
{
	size_t len = c_strlen(path);
	int needsSlash = (0 == len) || ('/' != path[len - 1]);
	char *p = c_malloc(len + 1 + needsSlash);
	if (!p)
		return NULL;
	c_memcpy(p, path, len + 1);
	if (needsSlash) {
		p[len] = '/';
		p[len + 1] = 0;
	}
	return p;
}

void xs_directorychanfat_bootstrap(xsMachine *the)
{
	char *path = "/";

	if (xsmcTest(xsArg(1)))
		path = xsmcToString(xsArg(1));

	startChanFAT(the);

	xsTry {
		if (kTypeDirectory != pathType(the, path, NULL))
			xsUnknownError("not directory");
	}
	xsCatch {
		stopChanFAT();
		xsThrow(xsException);
	}

	char *p = copyDirectoryPath(path);
	if (!p) {
		stopChanFAT();
		xsUnknownError("no memory");
	}
	xsmcSetHostData(xsArg(0), p);
}

void xs_directorychanfat_close(xsMachine *the)
{
	if (!xsGetHostDataIf(xsThis))
		return;

	xs_directorychanfat_destructor(getDirectory(xsThis));
	xsmcSetHostData(xsThis, NULL);
	xsmcSetHostDestructor(xsThis, NULL);
}

void xs_directorychanfat_openFile(xsMachine *the)
{
	char *dirPath = getDirectory(xsThis);

	xsResult = xsNewHostInstance(xsArg(1));

	xsmcVars(1);
	xsmcGet(xsVar(0), xsArg(0), xsID_mode);
	char *modestr;
	BYTE mode;
	if (xsUndefinedType == xsmcTypeOf(xsVar(0)))
		modestr = "r";
	else
		modestr = xsmcToString(xsVar(0));
	if (!c_strcmp(modestr, "r"))
		mode = FA_READ | FA_OPEN_EXISTING;
	else if (!c_strcmp(modestr, "r+"))
		mode = FA_READ | FA_WRITE | FA_OPEN_EXISTING;
	else if (!c_strcmp(modestr, "w"))
		mode = FA_WRITE | FA_CREATE_ALWAYS;
	else if (!c_strcmp(modestr, "w+"))
		mode = FA_READ | FA_WRITE | FA_CREATE_ALWAYS;
	else
		xsUnknownError("invalid mode");

	xsmcGet(xsVar(0), xsArg(0), xsID_path);
	char *path = appendPath(dirPath, xsVar(0));

	int type = pathType(the, path, NULL);
	if (kTypeNone == type) {
		if (!(mode & FA_CREATE_ALWAYS))
			fat_error(the, FR_NO_FILE);
	}
	else if (kTypeFile != type)
		xsUnknownError("not file");

	FIL *f = c_calloc(sizeof(FIL), 1);
	if (!f)
		xsUnknownError("no memory");

	FRESULT result = f_open(f, path, mode);
	if (FR_OK != result) {
		c_free(f);
		throwIf(result);
	}

	xsmcSetHostData(xsResult, f);
	startChanFAT(the);
}

void xs_directorychanfat_openDirectory(xsMachine *the)
{
	char *dirPath = getDirectory(xsThis);

	xsResult = xsNewHostInstance(xsArg(1));

	xsmcVars(1);
	xsmcGet(xsVar(0), xsArg(0), xsID_path);
	char *path = appendPath(dirPath, xsVar(0));

	int type = pathType(the, path, NULL);
	if (kTypeNone == type)
		fat_error(the, FR_NO_PATH);
	if (kTypeDirectory != type)
		xsUnknownError("not directory");

	char *p = copyDirectoryPath(path);
	if (!p)
		xsUnknownError("no memory");

	xsmcSetHostData(xsResult, p);
	startChanFAT(the);
}

void xs_directorychanfat_delete(xsMachine *the)
{
	char *dirPath = getDirectory(xsThis);
	char *path = appendPath(dirPath, xsArg(0));

	if (kTypeNone == pathType(the, path, NULL)) {
		xsmcSetFalse(xsResult);
		return;
	}
	if (isRoot(path))
		xsUnknownError("can't delete root");

	throwIf(f_unlink(path));
	xsmcSetTrue(xsResult);
}

void xs_directorychanfat_move(xsMachine *the)
{
	char *fromPath = C_NULL;

	xsTry {
		char *t = getDirectory(xsThis);
		t = appendPath(t, xsArg(0));
		fromPath = c_malloc(c_strlen(t) + 1);
		if (!fromPath)
			xsUnknownError("no memory");
		c_strcpy(fromPath, t);

		t = (xsmcArgc > 2) ? getDirectory(xsArg(2)) : getDirectory(xsThis);
		t = appendPath(t, xsArg(1));

		FRESULT result = f_rename(fromPath, t);
		if (FR_EXIST == result) {
			// POSIX rename semantics: replace a file with a file, or an empty directory with a directory
			int fromType = pathType(the, fromPath, NULL), toType = pathType(the, t, NULL);
			if (c_strcmp(fromPath, t) && (fromType == toType) && (kTypeNone != fromType)) {
				result = f_unlink(t);			// FR_DENIED if the target directory is not empty
				if (FR_OK == result)
					result = f_rename(fromPath, t);
			}
			else if (!c_strcmp(fromPath, t))
				result = FR_OK;
		}
		throwIf(result);

		c_free(fromPath);
	}
	xsCatch {
		if (fromPath) c_free(fromPath);
		xsThrow(xsException);
	}
}

void xs_directorychanfat_status(xsMachine *the)
{
	char *dirPath = getDirectory(xsThis);
	char *path = appendPath(dirPath, xsArg(0));
	FSIZE_t size;

	int type = pathType(the, path, &size);

	xsResult = xsArg(1);
	xsmcVars(1);

	xsmcSetNumber(xsVar(0), (double)size);
	xsmcSet(xsResult, xsID_size, xsVar(0));

	xsmcSetInteger(xsVar(0), type);
	xsmcSet(xsResult, xsID_mode, xsVar(0));
}

void xs_directorychanfat_createDirectory(xsMachine *the)
{
	char *dirPath = getDirectory(xsThis);
	char *path = appendPath(dirPath, xsArg(0));

	if (isRoot(path)) {
		xsmcSetFalse(xsResult);
		return;
	}

	FRESULT result = f_mkdir(path);
	if (FR_EXIST == result) {
		if (kTypeDirectory == pathType(the, path, NULL)) {
			xsmcSetFalse(xsResult);
			return;
		}
	}
	throwIf(result);
	xsmcSetTrue(xsResult);
}

/*
	Scan
*/

void xs_directory_iterator_chanfat(xsMachine *the)
{
	char *dirPath = getDirectory(xsArg(0)), *path = dirPath;
	if (xsmcArgc > 1)
		path = appendPath(dirPath, xsArg(1));

	int type = pathType(the, path, NULL);
	if (kTypeNone == type)
		fat_error(the, FR_NO_PATH);
	if (kTypeDirectory != type)
		xsUnknownError("not directory");

	DIR *d = c_calloc(1, sizeof(DIR));
	if (!d)
		xsUnknownError("no memory");

	FRESULT result = f_opendir(d, path);
	if (FR_OK != result) {
		c_free(d);
		throwIf(result);
	}

	xsmcSetHostData(xsThis, d);
	startChanFAT(the);
}

void xs_directory_iterator_chanfat_destructor(void *data)
{
	if (!data)
		return;
	f_closedir((DIR *)data);
	c_free(data);
	stopChanFAT();
}

void xs_directory_iterator_chanfat_next(xsMachine *the)
{
	xsmcVars(2);
	xsmcSetTrue(xsVar(0));
	xsmcSetUndefined(xsVar(1));

	DIR *d = xsmcGetHostDataValidate(xsThis, xs_directory_iterator_chanfat_destructor);
	while (d) {
		FILINFO info;
		if ((FR_OK != f_readdir(d, &info)) || (0 == info.fname[0])) {
			xs_directory_iterator_chanfat_destructor(d);
			xsmcSetHostData(xsThis, C_NULL);
			break;
		}

		if (!c_strcmp(info.fname, ".") || !c_strcmp(info.fname, ".."))
			continue;

		xsmcSetString(xsVar(1), info.fname);
		xsmcSetFalse(xsVar(0));
		break;
	}

	xsResult = xsNewObject();
	xsmcDefine(xsResult, xsID_done, xsVar(0), xsDefault);
	xsmcDefine(xsResult, xsID_value, xsVar(1), xsDefault);
}

void xs_directory_iterator_chanfat_return(xsMachine *the)
{
	xsmcVars(2);
	xsmcSetTrue(xsVar(0));
	xsmcSetUndefined(xsVar(1));

	DIR *d = xsmcGetHostDataValidate(xsThis, xs_directory_iterator_chanfat_destructor);
	xs_directory_iterator_chanfat_destructor(d);
	xsmcSetHostData(xsThis, C_NULL);

	xsResult = xsNewObject();
	xsmcDefine(xsResult, xsID_done, xsVar(0), xsDefault);
	xsmcDefine(xsResult, xsID_value, xsVar(1), xsDefault);
}

/*
	Stat
*/

void xs_chanfat_stat_isFile(xsMachine *the)
{
	xsmcGet(xsResult, xsThis, xsID_mode);
	xsmcSetBoolean(xsResult, kTypeFile == xsmcToInteger(xsResult));
}

void xs_chanfat_stat_isDirectory(xsMachine *the)
{
	xsmcGet(xsResult, xsThis, xsID_mode);
	xsmcSetBoolean(xsResult, kTypeDirectory == xsmcToInteger(xsResult));
}

/*
	Errors
*/

#ifdef mxDebug

static const char *gFATErrors[] ICACHE_RODATA_ATTR = {
	NULL,							// FR_OK
	"Error during device operation",	// FR_DISK_ERR
	"Internal error",				// FR_INT_ERR
	"Drive not ready",				// FR_NOT_READY
	"No directory entry",			// FR_NO_FILE
	"No path",						// FR_NO_PATH
	"Invalid name",					// FR_INVALID_NAME
	"Access denied",				// FR_DENIED (also: directory not empty)
	"Entry already exists",			// FR_EXIST
	"Invalid object",				// FR_INVALID_OBJECT
	"Write protected",				// FR_WRITE_PROTECTED
	"Invalid drive",				// FR_INVALID_DRIVE
	"Not mounted",					// FR_NOT_ENABLED
	"No FAT volume",				// FR_NO_FILESYSTEM
	"Format aborted",				// FR_MKFS_ABORTED
	"Timeout",						// FR_TIMEOUT
	"In use (open)",				// FR_LOCKED (FF_FS_LOCK)
	"No more memory available",		// FR_NOT_ENOUGH_CORE
	"Too many open files",			// FR_TOO_MANY_OPEN_FILES
	"Invalid parameter",			// FR_INVALID_PARAMETER
};

void fat_error(xsMachine *the, FRESULT code)
{
	if ((code > 0) && (code < (sizeof(gFATErrors) / sizeof(gFATErrors[0]))))
		xsUnknownError((char *)gFATErrors[code]);
	xsUnknownError("FAT ERR %d", code);
}

#else

void fat_error(xsMachine *the, FRESULT code)
{
	if (FR_LOCKED == code)			// FF_FS_LOCK: the file or directory is open
		xsUnknownError("in use");
	if (FR_TOO_MANY_OPEN_FILES == code)
		xsUnknownError("too many open files");
	xsUnknownError("FAT ERR %d", code);
}

#endif

/*
	FatFs services
*/

void *ff_memalloc(UINT msize)
{
	return c_malloc(msize);
}

void ff_memfree(void *mblock)
{
	c_free(mblock);
}

// FAT timestamps are local time, packed as year-1980, month, day, hour, minute, second/2
DWORD get_fattime(void)
{
	c_timeval tv;
	c_gettimeofday(&tv, NULL);
	int64_t t = (int64_t)tv.tv_sec;
#if gecko2
	t += modGetTimeZone() + modGetDaylightSavingsOffset();
#else
	struct tm *local = localtime(&tv.tv_sec);
	if (local)
		t += local->tm_gmtoff;
#endif

	// civil date from days since 1970-01-01 (Howard Hinnant)
	int64_t days = t / 86400, seconds = t % 86400;
	if (seconds < 0) {
		seconds += 86400;
		days -= 1;
	}
	days += 719468;
	int64_t era = ((days >= 0) ? days : (days - 146096)) / 146097;
	unsigned doe = (unsigned)(days - era * 146097);
	unsigned yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
	int64_t year = (int64_t)yoe + era * 400;
	unsigned doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
	unsigned mp = (5 * doy + 2) / 153;
	unsigned day = doy - (153 * mp + 2) / 5 + 1;
	unsigned month = (mp < 10) ? (mp + 3) : (mp - 9);
	if (month <= 2)
		year += 1;

	if (year < 1980)		// clock not set
		return (DWORD)(1 << 21) | (1 << 16);		// 1980-01-01 00:00:00

	return ((DWORD)(year - 1980) << 25) | ((DWORD)month << 21) | ((DWORD)day << 16) |
		((DWORD)(seconds / 3600) << 11) | ((DWORD)((seconds / 60) % 60) << 5) | ((DWORD)(seconds % 60) >> 1);
}

/*
	Mount
*/

void startChanFAT(xsMachine *the)
{
	if (gFAT) {
		gFAT->useCount += 1;
		return;
	}

	xsChanFAT fat = (xsChanFAT)c_calloc(sizeof(xsChanFATRecord), 1);
	if (NULL == fat)
		xsUnknownError("no memory");

	FRESULT result = f_mount(&fat->fs, "", 1);
#if MODDEF_FILE_FAT_FORMAT
	if (FR_NO_FILESYSTEM == result) {
		void *work = c_malloc(FF_MAX_SS);
		if (work) {
			MKFS_PARM options = {FM_ANY | FM_SFD, 0, 0, 0, 0};
			result = f_mkfs("", &options, work, FF_MAX_SS);
			c_free(work);
			if (FR_OK == result)
				result = f_mount(&fat->fs, "", 1);
		}
		else
			result = FR_NOT_ENOUGH_CORE;
	}
#endif
	if (FR_OK != result) {
		f_mount(NULL, "", 0);
		c_free(fat);
		fat_error(the, result);
	}

	fat->useCount = 1;
	gFAT = fat;
}

void stopChanFAT(void)
{
	xsChanFAT fat = gFAT;
	if (!fat)
		return;

	fat->useCount -= 1;
	if (0 == fat->useCount) {
		gFAT = NULL;
		f_mount(NULL, "", 0);
		c_free(fat);
	}
}
