/*
 * Copyright (c) 2016-2026  Moddable Tech, Inc.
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
 * This file incorporates work covered by the following copyright and  
 * permission notice:  
 *
 *       Copyright (C) 2010-2016 Marvell International Ltd.
 *       Copyright (C) 2002-2010 Kinoma, Inc.
 *
 *       Licensed under the Apache License, Version 2.0 (the "License");
 *       you may not use this file except in compliance with the License.
 *       You may obtain a copy of the License at
 *
 *        http://www.apache.org/licenses/LICENSE-2.0
 *
 *       Unless required by applicable law or agreed to in writing, software
 *       distributed under the License is distributed on an "AS IS" BASIS,
 *       WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 *       See the License for the specific language governing permissions and
 *       limitations under the License.
 */

#include "xsAll.h"
#include "xs.h"
#include "xsScript.h"
#include "xsHost.h"
#include "xsHosts.h"
#include "mc.defines.h"

#include <stdio.h>
#include "em_msc.h"

#ifdef mxInstrument
	#include "modTimer.h"
	#include "modInstrumentation.h"
	static void espInitInstrumentation(txMachine *the);
	static void espSampleInstrumentation(modTimer timer, void *refcon, int refconSize);

	#define espInstrumentCount kModInstrumentationSystemFreeMemory - kModInstrumentationPixelsDrawn + 1
	static char* espInstrumentNames[espInstrumentCount] ICACHE_XS6RO_ATTR = {
		(char *)"Pixels drawn",
		(char *)"Frames drawn",
		(char *)"Network bytes read",
		(char *)"Network bytes written",
		(char *)"Network sockets",
		(char *)"Timers",
		(char *)"Files",
		(char *)"Poco display list used",
		(char *)"Piu command List used",
	#if ESP32
		(char *)"SPI flash erases",
	#endif
		(char *)"Turns",
		(char *)"System bytes free",
	};

	static char* espInstrumentUnits[espInstrumentCount] ICACHE_XS6RO_ATTR = {
		(char *)" pixels",
		(char *)" frames",
		(char *)" bytes",
		(char *)" bytes",
		(char *)" sockets",
		(char *)" timers",
		(char *)" files",
		(char *)" bytes",
		(char *)" bytes",
	#if ESP32
		(char *)" sectors",
	#endif
		(char *)" turns",
		(char *)" bytes",
	};
#endif

extern void* xsPreparationAndCreation(xsCreation **creation);

extern uint32_t gDeviceUnique;
int modMessagePostToMachine(xsMachine *the, uint8_t *message, uint16_t messageLength, modMessageDeliver callback, void *refcon);

/*
	Time is milliseconds since boot plus an offset, same as nRF52 and Pico.
	There is no battery-backed clock in this image.
 */
static int32_t gTimeZoneOffset = -8 * 60 * 60;      // Menlo Park
static int16_t gDaylightSavings = 60 * 60;          // summer time
static uint32_t gTimeOfDayOffset = 0;				// seconds added to gecko_milliseconds

static modTm gTM;

static const uint8_t gDaysInMonth[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};

#define isLeapYear(YEAR) (!(YEAR % 4) && ((YEAR % 100) || !(YEAR % 400)))

static int geckoDayOfYear(int year, int month, int day)
{
	static const int dayCount[] = {0, 31, 59, 90, 120, 151, 181, 212, 243, 273, 304, 334};
	int dayOfYear = dayCount[month] + day;

	if ((month > 1) && isLeapYear(year))
		dayOfYear++;
	return dayOfYear - 1;
}

struct modTm *modGmTime(const modTime_t *timep)
{
	uint32_t t = *timep;
	int days = 0;

	gTM.tm_sec = t % 60;
	t /= 60;
	gTM.tm_min = t % 60;
	t /= 60;
	gTM.tm_hour = t % 24;
	t /= 24;
	gTM.tm_wday = (t + 4) % 7;
	gTM.tm_year = 1970;
	while (true) {
		int daysInYear = 365;

		if (isLeapYear(gTM.tm_year))
			daysInYear += 1;
		if ((days + daysInYear) > (int)t)
			break;
		gTM.tm_year += 1;
		days += daysInYear;
	}
	t -= days;
	gTM.tm_yday = t;
	for (gTM.tm_mon = 0; gTM.tm_mon < 12; gTM.tm_mon++) {
		uint8_t daysInMonth = c_read8(gDaysInMonth + gTM.tm_mon);

		if ((1 == gTM.tm_mon) && isLeapYear(gTM.tm_year))
			daysInMonth = 29;
		if (t < daysInMonth)
			break;
		t -= daysInMonth;
	}
	gTM.tm_mday = t + 1;
	gTM.tm_year -= 1900;
	gTM.tm_isdst = 0;

	return &gTM;
}

struct modTm *modLocalTime(const modTime_t *timep)
{
	modTime_t t = *timep + gTimeZoneOffset + gDaylightSavings;

	return modGmTime(&t);
}

modTime_t modMkTime(struct modTm *tm)
{
	modTime_t t;
	uint16_t yday;

	yday = geckoDayOfYear(tm->tm_year + 1900, tm->tm_mon, tm->tm_mday);
	t = tm->tm_sec
		+ (tm->tm_min * 60)
		+ (tm->tm_hour * 3600)
		+ (yday * 86400)
		+ ((tm->tm_year - 70) * 31536000)
		+ (((tm->tm_year - 69) / 4) * 86400)
		- (((tm->tm_year - 1) / 100) * 86400)
		+ (((tm->tm_year + 299) / 400) * 86400);
	t = t - (gTimeZoneOffset + gDaylightSavings);

	return t;
}

void modGetTimeOfDay(struct modTimeVal *tv, struct modTimeZone *tz)
{
	uint32_t ms = gecko_milliseconds();
	modTime_t theTime = (ms / 1000) + gTimeOfDayOffset;

	if (tv) {
		tv->tv_sec = theTime;
		tv->tv_usec = (ms % 1000) * 1000;
	}
	(void)tz;
}

void modSetTime(uint32_t seconds)
{
	uint32_t ms = gecko_milliseconds();

	gTimeOfDayOffset = seconds - (ms / 1000);
}

void modSetTimeZone(int32_t timeZoneOffset)
{
    gTimeZoneOffset = timeZoneOffset;
}

int32_t modGetTimeZone(void)
{
    return gTimeZoneOffset;
}

void modSetDaylightSavingsOffset(int32_t daylightSavings)
{
    gDaylightSavings = daylightSavings;
}

int32_t modGetDaylightSavingsOffset(void)
{
    return gDaylightSavings;
}

/*
	VM creation and setup, VM memory, and module loading are shared: xs/platforms/mc/xsHosts.c
*/

static void doRunPromiseJobs(void *machine, void *refcon, uint8_t *message, uint16_t messageLength)
{
	fxRunPromiseJobs((txMachine *)machine);
}

void fxQueuePromiseJobs(txMachine* the)
{
	modMessagePostToMachine(the, NULL, 0, doRunPromiseJobs, NULL);
}

/*
	Instrumentation
*/

#ifdef mxInstrument

void modInstrumentationSetup(xsMachine *the)
{
	espInitInstrumentation(the);
	modInstrumentMachineBegin(the, espSampleInstrumentation, espInstrumentCount, espInstrumentNames, espInstrumentUnits);
}

static int32_t modInstrumentationSystemFreeMemory(void *theIn)
{
	(void)theIn;
	return (int32_t)gecko_memory_remaining();
}

void espInitInstrumentation(txMachine *the)
{
#if MODDEF_XS_TEST
	static uint8_t initialized = 0;
	if (initialized)
		return;
	initialized = 1;
#endif

	modInstrumentationInit();
	modInstrumentationSetCallback(SystemFreeMemory, (ModInstrumentationGetter)modInstrumentationSystemFreeMemory);

	modInstrumentationSetCallback(SlotHeapSize, (ModInstrumentationGetter)modInstrumentationSlotHeapSize);
	modInstrumentationSetCallback(ChunkHeapSize, (ModInstrumentationGetter)modInstrumentationChunkHeapSize);
	modInstrumentationSetCallback(KeysUsed, (ModInstrumentationGetter)modInstrumentationKeysUsed);
	modInstrumentationSetCallback(GarbageCollectionCount, (ModInstrumentationGetter)modInstrumentationGarbageCollectionCount);
	modInstrumentationSetCallback(ModulesLoaded, (ModInstrumentationGetter)modInstrumentationModulesLoaded);
	modInstrumentationSetCallback(StackRemain, (ModInstrumentationGetter)modInstrumentationStackRemain);
	modInstrumentationSetCallback(PromisesSettledCount, (ModInstrumentationGetter)modInstrumentationPromisesSettledCount);
}

void espSampleInstrumentation(modTimer timer, void *refcon, int refconSize)
{
	txInteger values[espInstrumentCount];
	int what;
	xsMachine *the = *(xsMachine **)refcon;

	for (what = kModInstrumentationPixelsDrawn; what <= kModInstrumentationSystemFreeMemory; what++)
		values[what - kModInstrumentationPixelsDrawn] = modInstrumentationGet_(the, what);

	if (values[kModInstrumentationTurns - kModInstrumentationPixelsDrawn])
		values[kModInstrumentationTurns - kModInstrumentationPixelsDrawn] -= 1;		// ignore the turn that generates instrumentation

	fxSampleInstrumentation(the, espInstrumentCount, values);

	modInstrumentationSet(PixelsDrawn, 0);
	modInstrumentationSet(FramesDrawn, 0);
	modInstrumentationSet(PocoDisplayListUsed, 0);
	modInstrumentationSet(PiuCommandListUsed, 0);
	modInstrumentationSet(NetworkBytesRead, 0);
	modInstrumentationSet(NetworkBytesWritten, 0);
	modInstrumentationSet(Turns, 0);
	modInstrumentMachineReset(the);
}
#endif

/*
	messages
*/
typedef struct modMessageRecord modMessageRecord;
typedef modMessageRecord *modMessage;

struct modMessageRecord {
	modMessage          next;
	xsMachine           *the;
	modMessageDeliver   callback;
	void                *refcon;
	uint16_t            length;
	uint8_t             marked;
	uint8_t				isStatic;		// this doubles as a flag to indicate entry is use gMessagePool
	uint8_t				message[1];
};

static modMessage gMessageQueue;

static void appendMessage(modMessage msg)
{
	modCriticalSectionDeclare;
	msg->next = NULL;
	msg->marked = 0;

	modCriticalSectionBegin();
	if (NULL == gMessageQueue) {
		gMessageQueue = msg;
		gecko_schedule();
	}
	else {
		modMessage walker;

		for (walker = gMessageQueue; NULL != walker->next; walker = walker->next)
			;
		walker->next = msg;
	}
	modCriticalSectionEnd();
}

int modMessagePostToMachine(xsMachine *the, uint8_t *message, uint16_t messageLength, modMessageDeliver callback, void *refcon)
{
	modMessage msg = c_malloc(sizeof(modMessageRecord) + messageLength);
	if (!msg) return -1;

	msg->the = the;
	msg->callback = callback;
	msg->refcon = refcon;
	msg->isStatic = 0;

	if (message && messageLength)
		c_memmove(msg->message, message, messageLength);
	msg->length = messageLength;

	appendMessage(msg);

	return 0;
}

/* Messages for interrupt handlers, which cannot malloc. defines.task.messagePool sets the count. */
#ifndef MODDEF_TASK_MESSAGEPOOL
	#define MODDEF_TASK_MESSAGEPOOL (2)
#endif
#define kMessagePoolCount (MODDEF_TASK_MESSAGEPOOL)
static modMessageRecord gMessagePool[kMessagePoolCount];

int modMessagePostToMachineFromPool(xsMachine *the, modMessageDeliver callback, void *refcon)
{
	modCriticalSectionDeclare;
	modMessage msg;
	uint8_t i;

	modCriticalSectionBegin();

	for (i = 0, msg = gMessagePool; i < kMessagePoolCount; i++, msg++) {
		if (!msg->isStatic) {
			msg->isStatic = 1;
			break;
		}
	}

	modCriticalSectionEnd();

	if ((gMessagePool + kMessagePoolCount) == msg) {
		modLog("message pool full");
		return -1;
	}

	msg->the = the;
	msg->callback = callback;
	msg->refcon = refcon;
	msg->length = 0;

	appendMessage(msg);

	return 0;
}

int modMessageService(void)
{
	modCriticalSectionDeclare;
	modMessage msg = gMessageQueue;
	while (msg) {
		msg->marked = 1;
		msg = msg->next;
	}

	msg = gMessageQueue;
	while (msg && msg->marked) {
		modMessage next;

		if (msg->callback)
			(msg->callback)(msg->the, msg->refcon, msg->message, msg->length);

		modCriticalSectionBegin();
		next = msg->next;
		gMessageQueue = next;
		modCriticalSectionEnd();

		if (msg->isStatic)
			msg->isStatic = 0;		// return to pool
		else
			c_free(msg);
		msg = next;
	}

	return gMessageQueue ? 1 : 0;
}

void modMachineTaskInit(xsMachine *the) {}
void modMachineTaskUninit(xsMachine *the)
{
	modMessage msg = gMessageQueue;

	while (msg) {
		if (msg->the == the)
			msg->callback = NULL;
		msg = msg->next;
	}
}

/*
	reset
*/

/* c_exit. USART_Tx returns while the last bytes, such as the debugger's
   "XS abort" message, are still in the FIFO. */
void gecko_reset(void)
{
	gecko_delay_us(2000);
	NVIC_SystemReset();
}




uint8_t modSPIFlashInit(void)
{
	static uint8_t ready;

	if (ready)
		return 1;
	MSC_Init();
	ready = 1;
	return 1;
}

uint8_t modSPIRead(uint32_t offset, uint32_t size, uint8_t *dst)
{
	if (!modSPIFlashInit())
		return 0;
	c_memcpy(dst, (void *)(kFlashStart + offset), size);
	return 1;
}

uint8_t modSPIWrite(uint32_t offset, uint32_t size, const uint8_t *src)
{
	if (!modSPIFlashInit())
		return 0;

	// One 8-byte MSC_WriteWord is one burst: it programs the double-word once. Two 4-byte calls would program it twice.
	while (size) {
		uint32_t addr = (uint32_t)(kFlashStart + offset);
		uint32_t aligned = addr & ~7u;
		uint32_t shift = addr & 7u;
		uint32_t chunk = 8u - shift;
		uint32_t words[2] = {0xffffffffu, 0xffffffffu};
		uint8_t *bytes = (uint8_t *)words;
		unsigned int i;

		if (chunk > size)
			chunk = size;
		for (i = 0; i < chunk; i++)
			bytes[shift + i] = src[i];
		words[0] &= ((uint32_t *)aligned)[0];
		words[1] &= ((uint32_t *)aligned)[1];
		if (mscReturnOk != MSC_WriteWord((uint32_t *)aligned, words, 8))
			return 0;
		src += chunk;
		offset += chunk;
		size -= chunk;
	}
	return 1;
}

uint8_t modSPIErase(uint32_t offset, uint32_t size)
{
	if (!modSPIFlashInit())
		return 0;
	if ((offset & (kFlashSectorSize - 1)) || (size & (kFlashSectorSize - 1)))
		return 0;

	while (size) {
		if (mscReturnOk != MSC_ErasePage((uint32_t *)(kFlashStart + offset)))
			return 0;
		offset += kFlashSectorSize;
		size -= kFlashSectorSize;
	}
	return 1;
}

/*
	Bluetooth UUID
*/

static int hexNibble(int c)
{
	if ((c >= '0') && (c <= '9'))
		return c - '0';
	if ((c >= 'a') && (c <= 'f'))
		return c - 'a' + 10;
	if ((c >= 'A') && (c <= 'F'))
		return c - 'A' + 10;
	return -1;
}

/* 4 hex digits → 2 LE bytes. 8 → 4 LE. 32 → 16 LE. A 32-bit UUID stays 4 bytes. */
int modParseUUID(const char *text, uint8_t *bytes, uint8_t *length)
{
	char compact[33];
	int n = 0;
	int i;
	const char *p = text;

	if (('0' == p[0]) && (('x' == p[1]) || ('X' == p[1])))
		p += 2;
	for (; *p && (n < 32); p++) {
		if ('-' == *p)
			continue;
		if (hexNibble(*p) < 0)
			return -1;
		compact[n++] = *p;
	}
	if (*p || ((4 != n) && (8 != n) && (32 != n)))
		return -1;
	c_memset(bytes, 0, 16);
	*length = (uint8_t)(n / 2);
	for (i = 0; i < *length; i++)
		bytes[*length - 1 - i] = (uint8_t)((hexNibble(compact[i * 2]) << 4) | hexNibble(compact[i * 2 + 1]));
	return 0;
}

void modFormatUUID(const uint8_t *bytes, uint8_t length, char *out)
{
	static const char hex[] = "0123456789abcdef";
	int i;

	if (length > 16)
		length = 16;
	for (i = length - 1; i >= 0; i--) {
		*out++ = hex[bytes[i] >> 4];
		*out++ = hex[bytes[i] & 0x0F];
		if ((16 == length) && ((12 == i) || (10 == i) || (8 == i) || (6 == i)))
			*out++ = '-';
	}
	*out = 0;
}

#if MY_MALLOC
char _debugStrBuffer[256];
void *my_calloc(size_t nitems, size_t size) {
	void *ret;
	ret = calloc(nitems, size);
	if (NULL == ret) {
		sprintf(_debugStrBuffer, "# calloc failed %ld\n", size);
	}
	return ret;
}

void *my_realloc(void *ptr, size_t size) {
	void *ret;
	ret = realloc(ptr, size);
	if (NULL == ret) {
		sprintf(_debugStrBuffer, "# realloc failed %ld\n", size);
	}
	return ret;
}

void *my_malloc(size_t size) {
	void *ret;
	ret = malloc(size);
	if (NULL == ret) {
		sprintf(_debugStrBuffer, "# malloc failed %ld\n", size);
	}
	return ret;
}
#endif



