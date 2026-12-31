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

#include "xsAll.h"
#include "xs.h"
#include "mc.xs.h"

#include "xsffi.h"
#include "moddableAppState.h"

// The app's functions and the machine run in the same unprivileged task, so
// the app's mc.ffi.c calls the engine through the functions of gxAPI directly.
extern const txAPI gxAPI;

void FFI_constructor(xsMachine* the)
{
	txBuildFFI fxBuildFFI = (txBuildFFI)getModdableAppState(fxBuildFFI);
	if (!fxBuildFFI) {
		xsResult = xsUndefined;
		return;
	}

	(fxBuildFFI)(the, (txAPI *)&gxAPI);
}

void FFI_destructor(void* /* it */)
{
}
