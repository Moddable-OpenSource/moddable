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
	XIAO MG24 FM8625H. PB5 powers the switch. PB4 low is the ceramic
	antenna (RF1). PB4 high is the U.FL (RF2).

	defines.ble.antenna.external selects the U.FL. When that define is
	absent, or false, the ceramic antenna is used. This file is built
	per application. sl_bluetooth.c is shared, so the choice cannot live there.
 */

#include <stdbool.h>
#include "mc.defines.h"
#include "em_device.h"
#include "em_gpio.h"

#ifndef MODDEF_BLE_ANTENNA_EXTERNAL
	#define MODDEF_BLE_ANTENNA_EXTERNAL 0
#endif

void gecko2_select_antenna(void)
{
#if defined(_SILICON_LABS_GECKO_INTERNAL_SDID) && (_SILICON_LABS_GECKO_INTERNAL_SDID == 215)
	GPIO_PinModeSet(gpioPortB, 5, gpioModePushPull, 1);
	GPIO_PinModeSet(gpioPortB, 4, gpioModePushPull, MODDEF_BLE_ANTENNA_EXTERNAL ? 1 : 0);
#endif
}
