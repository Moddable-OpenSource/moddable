/***************************************************************************//**
 * @file
 * @brief Power Manager API implementation
 *******************************************************************************
 * # License
 * <b>Copyright 2019 Silicon Laboratories Inc. www.silabs.com</b>
 *******************************************************************************
 *
 * SPDX-License-Identifier: Zlib
 *
 * The licensor of this software is Silicon Laboratories Inc.
 *
 * This software is provided 'as-is', without any express or implied warranty.
 * In no event will the authors be held liable for any damages arising from the
 * use of this software.
 *
 * Permission is granted to anyone to use this software for any purpose,
 * including commercial applications, and to alter it and redistribute it
 * freely, subject to the following restrictions:
 *
 * 1. The origin of this software must not be misrepresented; you must not
 *    claim that you wrote the original software. If you use this software in a
 *    product, an acknowledgment in the product documentation would be
 *    appreciated but is not required.
 * 2. Altered source versions must be plainly marked as such, and must not be
 *    misrepresented as being the original software.
 * 3. This notice may not be removed or altered from any source distribution.
 *
 ******************************************************************************/

/* Altered for the Moddable gecko2 host. The only registered handler is the
 * Bluetooth stack. The run loop stays in EM1 and does not call
 * sl_power_manager_sleep.
 */

#include <stdbool.h>
#include "sl_power_manager.h"
#include "sl_bluetooth.h"

SL_WEAK bool app_is_ok_to_sleep(void)
{
	return true;
}

SL_WEAK sl_power_manager_on_isr_exit_t app_sleep_on_isr_exit(void)
{
	return SL_POWER_MANAGER_IGNORE;
}

bool sl_power_manager_is_ok_to_sleep(void)
{
	bool ok = true;

	if (!sli_bt_is_ok_to_sleep())
		ok = false;
	if (!app_is_ok_to_sleep())
		ok = false;
	return ok;
}

bool sl_power_manager_sleep_on_isr_exit(void)
{
	sl_power_manager_on_isr_exit_t answer;
	bool sleep;
	bool forceWake = false;

	sleep = sl_power_manager_is_latest_wakeup_internal();
	answer = sli_bt_sleep_on_isr_exit();
	if (SL_POWER_MANAGER_WAKEUP == answer)
		forceWake = true;
	else if (SL_POWER_MANAGER_SLEEP == answer)
		sleep = true;

	answer = app_sleep_on_isr_exit();
	if (SL_POWER_MANAGER_WAKEUP == answer)
		forceWake = true;
	else if (SL_POWER_MANAGER_SLEEP == answer)
		sleep = true;

	if (forceWake)
		sleep = false;
	return sleep;
}
