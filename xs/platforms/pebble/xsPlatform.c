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
#include "stdio.h"

#include "xsPlatform.h"

#include "mc.defines.h"
#include "moddableAppState.h"
#include <pebble/applib/moddable/moddable.h>

#include <pebble/applib/moddable/moddable_syscalls.h>

#include "xs.h"
#include "xsHosts.h"
#include "modTimer.h"

#include <pebble/applib/app_logging.h>

extern void modMachineTaskInit(txMachine *the);
extern void modMachineTaskUninit(txMachine *the);

static void doDebugCommand(modTimer timer, void *refcon, int refconSize);

void fxCreateMachinePlatform(txMachine* the)
{
	modMachineTaskInit(the);
#ifdef mxDebug
	the->debugNotifyTimer = modTimerAdd(100, 100, doDebugCommand, &the, sizeof(the));
	the->state = app_state_get_js_memory_api_context();
#endif
}

void fxDeleteMachinePlatform(txMachine* the)
{
#ifdef mxDebug
	 if (the->debugNotifyTimer)
	 	modTimerRemove(the->debugNotifyTimer);
#endif

#ifdef mxInstrument
	modInstrumentMachineEnd(the);
#endif

	modMachineTaskUninit(the);
}

void fxAbort(txMachine* the, int status)
{
	char *msg = (char *)fxAbortString(status);
	char *reason = getModdableAppState(abortReason);
	if (!reason)
		reason = "";
#ifdef mxDebug
	if (XS_DEBUGGER_EXIT == status)
		return;
#endif
	if (XS_UNHANDLED_EXCEPTION_EXIT == status) {
		xsSlot errorStack = xsGet(xsException, mxID(_stack));
		xsStringValue stackStr = xsToString(errorStack);
		APP_LOG(APP_LOG_LEVEL_ERROR, "%s", stackStr);

		reason = fxToString(the, &mxException);
		char *r = c_malloc(c_strlen(reason) + 1);
		if (r) {
			c_strcpy(r, reason);
			setModdableAppState(abortReason, r);
		}
	}

	APP_LOG(APP_LOG_LEVEL_ERROR, "fxAbort %s: %s", msg, reason);

	the->exitStatus = status;
	fxExitToHost(the);
}

void modFatal(const char *reason)
{
	if (!getModdableAppState(abortReason)) {
		char *r = c_malloc(c_strlen(reason) + 1);
		if (r) {
			c_strcpy(r, reason);
			setModdableAppState(abortReason, r);
		}
	}

	txMachine *the = getModdableAppState(the);
	fxAbort(the, XS_FATAL_CHECK_EXIT);
	fxExitToHost(the);
}

#ifdef mxDebug

void fxConnect(txMachine* the)
{
	if (getModdableAppState(creationFlags) & kModdableCreationFlagDebug)
		the->connected = sys_moddable_debug_connect();
}

void fxDisconnect(txMachine* the)
{
	the->echoBuffer[0] = 0;
	the->echoOffset = 1;
	fxSend(the, 0);
	sys_moddable_debug_disconnect();

	the->connected = false;
	if (the->debugNotifyTimer) {
		modTimerRemove(the->debugNotifyTimer);
		the->debugNotifyTimer = C_NULL;
	}
}

txBoolean fxIsConnected(txMachine* the)
{
	return the->connected;
}

txBoolean fxIsReadable(txMachine* the)
{
	return sys_moddable_debug_is_readable();
}

void fxReceive(txMachine* the)
{
	if (!the->debugConnectionVerified) {
		uint32_t start = modMilliseconds();

		while (!the->debugOffset && !sys_moddable_debug_is_readable()) {
			if (((int)(modMilliseconds() - start)) >= 2000) {
				fxDisconnect(the);
				break;
			}
			modDelayMilliseconds(10);
		}
		the->debugConnectionVerified = 1;
	}

	int length = sys_moddable_debug_receive(the->debugBuffer + the->debugOffset, sizeof(the->debugBuffer) - the->debugOffset);
	if (length > 0)
		the->debugOffset += length;
	else if ((length < 0) && the->connected)
		fxDisconnect(the);
}

void doDebugCommand(modTimer timer, void *refcon, int refconSize)
{
	txMachine* the = *(txMachine **)refcon;

	if (!fxIsReadable(the))
		return;

	fxDebugCommand(the);
	if (the->breakOnStartFlag) {
		fxBeginHost(the);
		fxDebugger(the, (char *)__FILE__, __LINE__);
		fxEndHost(the);
	}
}

void fxSend(txMachine* the, txBoolean flags)
{
	if (!the->connected)
		return;

	if (sys_moddable_debug_send(the->echoBuffer, the->echoOffset, 0 != (flags & 1)) < 0) {
		the->connected = false;		// nothing more to send
		fxDisconnect(the);
	}
}

#endif /* mxDebug */
