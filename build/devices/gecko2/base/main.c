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

#include "xs.h"
#include "xsHost.h"
#include "xsHosts.h"
#include "mc.defines.h"
#include "em_device.h"
#include "geckoPins.h"

#ifndef MODDEF_XS_TEST
	#define MODDEF_XS_TEST 0
#endif

#ifdef mxInstrument
	#include "modInstrumentation.h"
#endif

xsMachine *gThe;
uint32_t gDeviceUnique;

#if MODDEF_SOFTRESET
	uint8_t gSoftReset;
#endif


/* The BLE image supplies the real functions. A digital-only image keeps these. */
__attribute__((weak)) void sl_bt_step(void)
{
}

__attribute__((weak)) uint32_t sl_memory_init(void)
{
	return 0;
}

xsCallback xsHostModuleAt(xsIndex i)
{
	(void)i;
	return NULL;
}

static void xs_setup(void)
{
	/* Series 2 em_system.h has no SYSTEM_GetUnique. EUI64 low is the unique id. */
	gDeviceUnique = DEVINFO->EUI64L;
	geckoSetupClocks();
	gecko2ExternalFlashShutdown();
	sl_memory_init();
	setupDebugger();
	gThe = modCloneMachine(NULL, NULL);
	modRunMachineSetup(gThe);
}

static void xs_loop(void)
{
	if (!gThe)
		return;

#if mxDebug
	fxReceiveLoop();
#endif
	sl_bt_step();
	modTimersExecute();
	if (0 == modMessageService()) {
		int delay = modTimersNext();
		if (delay)
			gecko_pause((uint32_t)delay);
	}
#ifdef mxInstrument
	modInstrumentationAdjust(Turns, +1);
#endif
}

int main(void)
{
#if MODDEF_SOFTRESET
	gDeviceUnique = DEVINFO->EUI64L;
	geckoSetupClocks();
	gecko2ExternalFlashShutdown();
	sl_memory_init();
	setupDebugger();
	for (;;) {
		xsMachine *the;

		gSoftReset = 0;
		gThe = modCloneMachine(NULL, NULL);
		if (!gThe)
			continue;
		modRunMachineSetup(gThe);
		the = gThe;
		while (!gSoftReset)
			xs_loop();
		gThe = NULL;
		xsDeleteMachine(the);
		gThe = NULL;
	}
#else
	xs_setup();
	for (;;)
		xs_loop();
#endif
}
