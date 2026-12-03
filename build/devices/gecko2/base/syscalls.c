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

/* Strong replacements for the libnosys stubs. Those objects carry a
   .gnu.warning section, so leaving them undefined prints a warning for
   every link even when the call is never made. */

#include <errno.h>
#include <sys/stat.h>

extern void ESP_putc(int c);

int _close(int file)
{
	(void)file;
	errno = ENOSYS;
	return -1;
}

int _fstat(int file, struct stat *st)
{
	(void)file;
	st->st_mode = S_IFCHR;
	return 0;
}

int _getpid(void)
{
	return 1;
}

int _isatty(int file)
{
	(void)file;
	return 1;
}

int _kill(int pid, int sig)
{
	(void)pid;
	(void)sig;
	errno = EINVAL;
	return -1;
}

int _lseek(int file, int ptr, int dir)
{
	(void)file;
	(void)ptr;
	(void)dir;
	errno = ESPIPE;
	return -1;
}

int _read(int file, char *ptr, int len)
{
	(void)file;
	(void)ptr;
	(void)len;
	return 0;
}

/* An instrument-only image defines _write in debugger.c. A debug image
   takes the xsbug branch there and does not. */
#if !defined(mxInstrument) || defined(mxDebug)
int _write(int file, char *ptr, int len)
{
	int i;

	(void)file;
	for (i = 0; i < len; i++)
		ESP_putc((unsigned char)ptr[i]);
	return len;
}
#endif
