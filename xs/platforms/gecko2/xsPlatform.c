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
#include "xsHost.h"
#include "mc.defines.h"

/* xsHost.h declares these only when __XS__ is already defined. This file
   includes xsHost.h from xsPlatform.h first, so the prototypes are skipped. */
extern void modMachineTaskInit(txMachine *the);
extern void modMachineTaskUninit(txMachine *the);
extern int modMessagePostToMachine(txMachine *the, uint8_t *message, uint16_t messageLength, modMessageDeliver callback, void *refcon);

#define isSerialIP(ip) ((127 == ip[0]) && (0 == ip[1]) && (0 == ip[2]) && (7 == ip[3]))
#define kSerialConnection ((void*)0x87654321)

static void fx_putpi(txMachine *the, char separator, txBoolean trailingcrlf);
void fxReceiveLoop(void);

#define mxDebugMutexTake()
#define mxDebugMutexGive()

void fxCreateMachinePlatform(txMachine* the)
{
	modMachineTaskInit(the);
#ifdef mxDebug
	the->connection = (txSocket)mxNoSocket;
	the->debugOnReceive = true;
	the->debugConnectionVerified = 0;
#endif
}

void fxDeleteMachinePlatform(txMachine* the)
{
#ifdef mxInstrument
	extern void modInstrumentMachineEnd(txMachine *the);
	modInstrumentMachineEnd(the);		// the sampling timer must not outlive the VM (workers)
#endif

	while (the->debugFragments) {
		DebugFragment next = the->debugFragments->next;
		c_free(the->debugFragments);
		the->debugFragments = next;
	}

	modMachineTaskUninit(the);
}

void fx_putc(void *refcon, char c)
{
	txMachine* the = refcon;

	if (the->inPrintf) {
		if (0 == c) {
			if ((txSocket)kSerialConnection == the->connection) {
				// write xsbug log trailer
				const static const char *xsbugTrailer = "&#10;</log></xsbug>\r\n";
				const char *cp = xsbugTrailer;
				while (true) {
					char c = c_read8(cp++);
					if (!c) break;
					ESP_putc(c);
				}
			}
			the->inPrintf = false;
			return;
		}
	}
	else {
		if (0 == c)
			return;

		the->inPrintf = true;
		if ((txSocket)kSerialConnection == the->connection) {
			// write xsbug log header
			static const char *xsbugHeader = "<xsbug><log>";
			const char *cp = xsbugHeader;
			fx_putpi(the, '.', true);
			while (true) {
				char c = c_read8(cp++);
				if (!c) break;
				ESP_putc(c);
			}
		}
	}

	ESP_putc(c);
}

void fx_putpi(txMachine *the, char separator, txBoolean trailingcrlf)
{
	static const char *xsbugHeaderStart = "\r\n<?xs";
	static const char *xsbugHeaderEnd = "?>";
	static const char *gHex = "0123456789ABCDEF";
	signed char i;
	const char *cp = xsbugHeaderStart;
	while (true) {
		char c = c_read8(cp++);
		if (!c) break;
		ESP_putc(c);
	}

	ESP_putc(separator);

	for (i = 7; i >= 0; i--)
		ESP_putc(c_read8(gHex + ((((uintptr_t)the) >> (i << 2)) & 0x0F)));

	cp = xsbugHeaderEnd;
	while (true) {
		char c = c_read8(cp++);
		if (!c) break;
		ESP_putc(c);
	}

	if (trailingcrlf) {
		ESP_putc('\r');
		ESP_putc('\n');
	}
}

void fxAbort(txMachine* the, int status)
{
#if MODDEF_XS_TEST && MODDEF_SOFTRESET
	if (XS_DEBUGGER_EXIT == status) {
		modSoftReset();
		return;
	}

	if (XS_NOT_ENOUGH_MEMORY_EXIT == status)
		mxUnknownError("fxAbort: out of memory");
#endif

#ifdef mxDebug
	if ((XS_DEAD_STRIP_EXIT == status) && the->debugEval)
		mxUnknownError("dead strip");
#endif

#if defined(mxDebug) || defined(mxInstrument) || defined(MODDEF_XS_ABORTHOOK)
	{
		const char *msg = fxAbortString(status);

	#if MODDEF_XS_ABORTHOOK
		// globalThis.abort(msg, exception) returning false continues execution (not on a stack overflow, where it isn't safe)
		if ((XS_JAVASCRIPT_STACK_OVERFLOW_EXIT != status) && (XS_NATIVE_STACK_OVERFLOW_EXIT != status) && (XS_DEBUGGER_EXIT != status)) {
			txBoolean ignore = false;

			fxBeginHost(the);
			{
				mxPush(mxException);
				txSlot *exception = the->stack;
				mxException = mxUndefined;
				mxTry(the) {
					txID abortID = fxFindName(the, "abort");
					mxOverflow(-8);
					mxPush(mxGlobal);
					if (fxHasID(the, abortID)) {
						mxPush(mxGlobal);
						fxCallID(the, abortID);
						mxPushStringC((char *)msg);
						mxPushSlot(exception);
						fxRunCount(the, 2);
						ignore = (XS_BOOLEAN_KIND == the->stack->kind) && !the->stack->value.boolean;
						mxPop();
					}
				}
				mxCatch(the) {
				}
			}
			fxEndHost(the);
			if (ignore)
				return;
		}
	#endif

		char *reason = "";
		if (XS_UNHANDLED_EXCEPTION_EXIT == status) {
			mxPush(mxException);
			mxGetID(mxID(_message));
			if ((the->stack->kind == XS_STRING_KIND) || (the->stack->kind == XS_STRING_X_KIND))
				reason = the->stack->value.string;
		}
		fxReport(the, "XS abort: %s %s\n", msg, reason);
	}
#endif
	c_exit(status);
}

#ifdef mxDebug

void fxConnect(txMachine* the)
{
	extern unsigned char gXSBUG[4];

	if (isSerialIP(gXSBUG)) {
		static txBoolean once = false;

		if (!once) {
			static const char *piReset = "<?xs-00000000?>\r\n";
			const char *cp = piReset;

			/* serial2xsbug is already reading when it raises DTR, which
			   resets the chip. One hello is the disconnect marker. Sending
			   it again later closes the session that just opened. */
			modDelayMilliseconds(250);
			while (true) {
				char c = c_read8(cp++);
				if (!c) break;
				ESP_putc(c);
			}

			once = true;
		}

		the->connection = (txSocket)kSerialConnection;

		return;
	}

}

void fxDisconnect(txMachine* the)
{
	if (the->connection) {
		fx_putpi(the, '-', true);
		the->debugConnectionVerified = 0;
	}
	the->connection = (txSocket)NULL;
}

txBoolean fxIsConnected(txMachine* the)
{
	return the->connection ? 1 : 0;
}

txBoolean fxIsReadable(txMachine* the)
{
	if ((txSocket)kSerialConnection == the->connection) {
		fxReceiveLoop();
		return NULL != the->debugFragments;
	}

	return 0;
}

static void doRemoteCommand(txMachine *the, uint8_t *cmd, uint32_t cmdLen)
{
	uint8_t cmdID;

	(void)the;
	if (!cmdLen)
		return;

	cmdID = *cmd++;
	cmdLen -= 1;
	if (cmdLen >= 2) {
		cmd += 2;
		cmdLen -= 2;
	}

	/* serial2xsbug sends this immediately after login, before <go/>. */
	if ((9 == cmdID) && (cmdLen >= 12)) {
		modSetTime(c_read32be(cmd));
		modSetTimeZone((int32_t)c_read32be(cmd + 4));
		modSetDaylightSavingsOffset((int32_t)c_read32be(cmd + 8));
	}
}

void fxReceive(txMachine* the)
{
	the->debugOffset = 0;

	if ((txSocket)kSerialConnection == the->connection) {
		/* Same 2 second give-up as the ESP8266, without the close marker.
		   fxDisconnect sends <?xs-addr?>, which is what xsdb reports as
		   "disconnected". A cold boot, or a <go/> that has not been
		   parsed yet, should run the app and leave the session up.
		   Once a command has been accepted, later reads wait. */
		uint32_t start = the->debugConnectionVerified ? 0 : modMilliseconds();

		while (!the->debugOffset) {
			DebugFragment f;

			if (!the->debugConnectionVerified && ((int)(modMilliseconds() - start) >= 2000)) {
				/* XS_LF_STATE is 2. fxDebugCommand returns only when both
				   this and debugExit are set. Leave the connection open. */
				the->debugConnectionVerified = 1;
				the->debugState = 2;
				the->debugExit = 1;
				break;
			}

			fxReceiveLoop();
			if (!the->debugFragments)
				continue;

			mxDebugMutexTake();
			f = the->debugFragments;
			the->debugFragments = f->next;
			mxDebugMutexGive();

			if (f->binary)
				doRemoteCommand(the, f->bytes, f->count);
			else {
				c_memcpy(the->debugBuffer, f->bytes, f->count);
				the->debugOffset = f->count;
			}
			c_free(f);
		}
		if (the->debugOffset)
			the->debugConnectionVerified = 1;
	}

	the->debugBuffer[the->debugOffset] = 0;

	xmodLog("  fxReceive - EXIT with:");
	if (the->debugOffset)
		xmodLogVar(the->debugBuffer);
}

static void doDebugCommand(void *machine, void *refcon, uint8_t *message, uint16_t messageLength)
{
	txMachine* the = machine;

	the->debugNotifyOutstanding = false;

	if (!the->debugFragments || !the->debugOnReceive)
		return;

	fxDebugCommand(the);
	if (the->breakOnStartFlag) {
		fxBeginHost(the);
		fxDebugger(the, (char *)__FILE__, __LINE__);
		fxEndHost(the);
	}
}

void fxReceiveLoop(void)
{
	static const char *piBegin = "\r\n<?xs.";
	static const char *tagEnd = ">\r\n";
	static txMachine* current = NULL;
	static uint8_t state = 0;
	static uint16_t binary = 0;
	static uint32_t value = 0;
	static uint8_t buffered[28];		/* must be smaller than debugBuffer */
	static uint8_t bufferedBytes = 0;
	static DebugFragment fragment = NULL;

	mxDebugMutexTake();

	while (true) {
		int c = ESP_getc();
		if (-1 == c)
			break;

		if ((state >= 0) && (state <= 6)) {
			if (0 == state) {
				current = NULL;
				value = 0;
				binary = 0;
			}
			if (c == c_read8(piBegin + state))
				state++;
			else if ((6 == state) && ('#' == c)) {
				binary = 1;
				state++;
			}
			else
				state = 0;
		}
		else if ((state >= 7) && (state <= 14)) {
			if (('0' <= c) && (c <= '9')) {
				state++;
				value = (value * 16) + (c - '0');
			}
			else if (('a' <= c) && (c <= 'f')) {
				state++;
				value = (value * 16) + (10 + c - 'a');
			}
			else if (('A' <= c) && (c <= 'F')) {
				state++;
				value = (value * 16) + (10 + c - 'A');
			}
			else
				state = 0;
		}
		else if (state == 15) {
			if (c == '?')
				state++; 
			else
				state = 0;
		}
		else if (state == 16) {
			if (c == '>') {
				current = (txMachine*)value;
				if (binary)
					state = 20;
				else {
					state++;
					bufferedBytes = 0;
				}
			}
			else
				state = 0;
		}
		else if ((state >= 17) && (state <= 19)) {
			txBoolean enqueue;
			buffered[bufferedBytes++] = c;
			enqueue = bufferedBytes == sizeof(buffered);
			if (c == c_read8(tagEnd + state - 17)) {
				if (state == 19) {
					state = 0;
					enqueue = true;
				}
				else
					state++;
			}
			else
				state = 17;

			if (enqueue) {
				if (NULL == current) {
					bufferedBytes = 0;
					state = 0;
					continue;
				}
				fragment = c_malloc(sizeof(DebugFragmentRecord) + bufferedBytes);
				if (NULL == fragment) {
					modLog("no fragment memory");
					break;
				}
				fragment->next = NULL;
				fragment->count = bufferedBytes;
				fragment->binary = 0;
				c_memcpy(fragment->bytes, buffered, bufferedBytes);
enqueue:
				if (NULL == current) {
					c_free(fragment);
					fragment = NULL;
				}
				else {
					if (NULL == current->debugFragments)
						current->debugFragments = fragment;
					else {
						DebugFragment walker = current->debugFragments;
						while (walker->next)
							walker = walker->next;
						walker->next = fragment;
					}
					if (!current->debugNotifyOutstanding) {
						current->debugNotifyOutstanding = true;
						modMessagePostToMachine(current, NULL, 0, doDebugCommand, current);
					}
				}
				bufferedBytes = 0;
			}
		}
		else if (20 == state) {
			binary = (uint16_t)c << 8;
			state = 21;
		}
		else if (21 == state) {
			binary += (uint16_t)c;
			state = 22;
			fragment = c_malloc(sizeof(DebugFragmentRecord) + binary);
			if (NULL == fragment) {
				state = 0;
				continue;
			}
			fragment->next = NULL;
			fragment->count = binary;
			fragment->binary = 1;
			binary = 0;
		}
		else if (22 == state) {
			fragment->bytes[binary++] = c;
			if (fragment->count == binary) {
				state = 0;
				goto enqueue;
			}
		}
	}
	mxDebugMutexGive();
}

void fxSend(txMachine* the, txBoolean more)
{
	if ((txSocket)kSerialConnection == the->connection) {
		char *c = the->echoBuffer;
		txInteger count = the->echoOffset;
		if (!the->inPrintf) {
			mxDebugMutexTake();
			fx_putpi(the, '.', false);
		}
		the->inPrintf = more;
		while (count--)
			ESP_putc(*c++);

		if (!more)
			mxDebugMutexGive();
	}
}

#endif /* mxDebug */

#define XSDEBUG_NONE	0,0,0,0
#define XSDEBUG_SERIAL	127,0,0,7

#ifndef DEBUG_IP
	#define DEBUG_IP XSDEBUG_SERIAL
#endif

unsigned char gXSBUG[4] = {DEBUG_IP};



