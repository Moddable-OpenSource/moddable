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

#include <pebble/process_state/app_state/app_state.h>
#include <pebble/applib/app_timer.h>

#include "xs.h"

#define kModdableInstrumentationCount (32)

typedef struct {
	xsMachine				*the;

	// creation flags from ModdableCreationRecord
	uint32_t				creationFlags;

	// pebblebutton
	void					*buttons;

	// pebble-accelerometer
	void					*accelerometer;

	// pebble-battery
	void					*battery;

	// timer
	void					*timers;
	AppTimer				*eventedTimer;

	// pebble-compass
	void					*compass;

	// pebble-appmessage
	void					*appMessage;
	uint8_t				pkjsReady;
	uint8_t				notFirst;

	// pebble-files
	char					*root;

	// key-value storage
	void					*keyValueStores;

	// app-focus service
	uint8_t				willFocus:1;
	uint8_t				didFocus:1;

	// XS FFI
	void					*fxBuildFFI;

	char					*abortReason;

	// xsHosts
	uint16_t				setupPending;

	// xsAtomics
	struct sxSharedCluster	*sharedCluster;

	// modLog
	uint8_t				transmitLength;
	char					transmitBuffer[90];		// there is a maximum size enforced by Pebble so don't grow this without checking that...

	// instrumentation
	uintptr_t				instrumentationValues[kModdableInstrumentationCount];

	// commodetto
	struct CommodettoFontEngineRecord	*cfe;
	int16_t				cfeUseCount;
} ModdablePebbleAppStateRecord, *ModdablePebbleAppState;

#define getModdableAppState(FIELD) (((ModdablePebbleAppState)app_state_get_js_memory_api_context())->FIELD)
#define setModdableAppState(FIELD, VALUE) ((ModdablePebbleAppState)app_state_get_js_memory_api_context())->FIELD = VALUE

// the timer must not have fired: app_timer_cancel complains about those
static inline void modAppTimerCancel(AppTimer **timer)
{
	if (*timer) {
		app_timer_cancel(*timer);
		*timer = NULL;
	}
}

extern void modFatal(const char *reason) XS_FUNCTION_NORETURN;
#define MODDABLE_FATAL(reason) modFatal(reason)
