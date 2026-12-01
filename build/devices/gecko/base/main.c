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
 */

#include "xs.h"
#include "xsHost.h"
#include "em_system.h"
#include "geckoPins.h"

#ifdef mxInstrument
	#include "modInstrumentation.h"
#endif

xsMachine *gThe;
uint32_t gDeviceUnique;

extern void mc_setup(xsMachine *the);

xsCallback xsHostModuleAt(xsIndex i)
{
	(void)i;
	return NULL;
}

static void xs_setup(void)
{
	gDeviceUnique = SYSTEM_GetUnique() & 0xFFFFFFFF;
	geckoSetupClocks();
	setupDebugger();
	gThe = ESP_cloneMachine(0, 0, 0, 0);
	mc_setup(gThe);
}

static void xs_loop(void)
{
	if (!gThe)
		return;

#if mxDebug
	fxReceiveLoop();
#endif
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
	xs_setup();
	for (;;)
		xs_loop();
}
