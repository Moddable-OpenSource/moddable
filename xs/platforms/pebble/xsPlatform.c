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

#include <pbl/pp/protocol.h>
#include <pbl/pp/session.h>
#include <pbl/pp/endpoint.h>
#include <pbl/pp/send.h>
#include <pbl/task_wdt/task_wdt.h>

#include "xs.h"
#include "xsHosts.h"
#include "modTimer.h"
#include <pbl/kernel/mutex.h>
#include <pbl/kernel/thread.h>

#include <pebble/applib/app_logging.h>
#include <pbl/logging/logging.h>

static PBL_MUTEX_DEFINE(gDebugMutex);
#define mxDebugMutexTake() pbl_mutex_lock(&gDebugMutex, PBL_FOREVER)
#define mxDebugMutexGive() pbl_mutex_unlock(&gDebugMutex)
#define mxDebugMutexAllocated() (1)

extern void modMachineTaskInit(txMachine *the);
extern void modMachineTaskUninit(txMachine *the);

static void doDebugCommand(modTimer timer, void *refcon, int refconSize);


#include <pebble/system/reboot_reason.h>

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
		the->connected = C_NULL != pbl_pp_session_get_system();
}

void fxDisconnect(txMachine* the)
{
	the->echoBuffer[0] = 0;
	the->echoOffset = 1;
	fxSend(the, 0);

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
	return ((ModdablePebbleAppState)((ModdablePebbleAppState)the->state))->debugFragments ? 1 : 0;
}

void fxReceive(txMachine* the)
{
	ModdablePebbleAppState state = the->state;
	if (!the->debugConnectionVerified) {
		uint32_t start = modMilliseconds();

		while (!the->debugOffset && !state->debugFragments) {
			if (((int)(modMilliseconds() - start)) >= 2000) {
				fxDisconnect(the);
				break;
			}
			pbl_thread_sleep(PBL_MSEC(10));
		}
		the->debugConnectionVerified = 1;
	}

	DebugFragment f = state->debugFragments;
	if (C_NULL == f) {
		pbl_task_wdt_suspend(5000);
		pbl_thread_sleep(PBL_MSEC(10));					// 10 ms
		return;
	}

	int space = sizeof(the->debugBuffer) - the->debugOffset;
	if (f->remaining <= space) {
		c_memmove(the->debugBuffer + the->debugOffset, f->bytes + f->offset, f->remaining);
		the->debugOffset += f->remaining;
		mxDebugMutexTake();
		state->debugFragments = f->next;
		pbl_free(f);
		mxDebugMutexGive();
	}
	else {
		c_memmove(the->debugBuffer + the->debugOffset, f->bytes + f->offset, space);
		the->debugOffset += space;
		f->offset += space;
		f->remaining -= space;
	}
}

void doDebugCommand(modTimer timer, void *refcon, int refconSize)
{
	txMachine* the = *(txMachine **)refcon;

	if (!((ModdablePebbleAppState)the->state)->debugFragments)
		return;

	fxDebugCommand(the);
	if (the->breakOnStartFlag) {
		fxBeginHost(the);
		fxDebugger(the, (char *)__FILE__, __LINE__);
		fxEndHost(the);
	}
}

void xsbug_protocol_msg_callback(struct pbl_pp_session *session, const uint8_t* msg, size_t length)
{
	ModdablePebbleAppState state = (ModdablePebbleAppState)app_state_get_js_memory_api_context();
	if (!state || !mxDebugMutexAllocated())
		return;

	mxDebugMutexTake();

	DebugFragment fragment = pbl_malloc(sizeof(DebugFragmentRecord) + length);
	if (C_NULL == fragment) {
		if (state->the)
			fxDisconnect(state->the);
		mxDebugMutexGive();
		return;
	}

	fragment->next = C_NULL;
	fragment->remaining = length;
	fragment->offset = 0;
	c_memmove(fragment->bytes, msg, length);

	if (NULL == state->debugFragments)
		state->debugFragments = fragment;
	else {
		DebugFragment walker = state->debugFragments;
		while (walker->next)
			walker = walker->next;
		walker->next = fragment;
	}

	mxDebugMutexGive();
}

void fxSend(txMachine* the, txBoolean flags)
{
	struct pbl_pp_session *session = pbl_pp_session_get_system();
	if (!session)
		return;

	int remaining = the->echoOffset;
	uint8_t *src = (uint8_t *)the->echoBuffer;
	do {
		if (!the->send_buffer) {
			the->send_buffer_remain = pbl_pp_send_buffer_max_payload(session) - 128;
			the->send_buffer = pbl_pp_send_buffer_begin(session, PBL_PP_ENDPOINT_XSBUG, the->send_buffer_remain, PBL_PP_DEFAULT_TIMEOUT_MS);
			if (!the->send_buffer) {
				fxDisconnect(the);
				return;
			}
		}

		int use = (remaining > the->send_buffer_remain) ? the->send_buffer_remain : remaining;
		if (false == pbl_pp_send_buffer_write(the->send_buffer, src, use)) 
			the->send_buffer_remain = 0;
		else  {
			the->send_buffer_remain -= use;
			remaining -= use;
			src += use;
		}

		if (0 == the->send_buffer_remain) {
			pbl_pp_send_buffer_end(the->send_buffer);
			the->send_buffer = C_NULL;
			continue;
		}
	} while (remaining);

	txBoolean more = 0 != (flags & 1);
	if (the->send_buffer && !more) {
		pbl_pp_send_buffer_end(the->send_buffer);
		the->send_buffer = C_NULL;
	}
}

#endif /* mxDebug */
