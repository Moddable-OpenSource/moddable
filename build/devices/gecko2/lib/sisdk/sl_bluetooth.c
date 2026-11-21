/***************************************************************************//**
 * @file
 * @brief Bluetooth initialization and event processing
 *******************************************************************************
 * # License
 * <b>Copyright 2024 Silicon Laboratories Inc. www.silabs.com</b>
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

/* Altered for the Moddable gecko2 host. The run loop calls sl_bt_step.
 * Bonding records stay in RAM for this image; there is no NVM3.
 */

#include <string.h>
#include "em_cmu.h"
#include "em_emu.h"
#include "sl_bluetooth.h"
#include "sli_bt_api.h"
#include "sli_bgapi.h"
#include "sl_common.h"
#include "sl_sleeptimer.h"
#include "sl_power_manager.h"
#include "psa/crypto.h"
#include "sl_rail_util_compatible_pa.h"
#include "sl_rail_util_power_manager_init.h"
#include "sli_bt_host_adaptation.h"

/* The mask must exist before an IRQ uses RADIOAES. */
extern void sli_aes_seed_mask(void);

/* Per application. defines.ble.antenna.external selects the XIAO MG24 U.FL. */
void gecko2_select_antenna(void);
extern uint32_t sli_radioaes_mask;
extern uint32_t gecko_milliseconds(void);
extern void gecko_schedule(void);
extern void modLog_transmit(const char *msg);

/* USERDATA manufacturing token. Same address sl_device_init_lfxo reads. */
#define kLfxoMfgCtune 0x0FE0009CUL
#define kLfxoBoardCtune 63
#define kLfxoPrecisionPpm 50
#define kLfxoReadyMs 1500u
/* Radio is 4, link layer is 5. The sleep timer stays below both. */
#define kSleeptimerIrqPriority 7
/* SDID 215 is the MG24 B220, +20 dBm. SDID 225 is the xG26 kit, +10 dBm. */
#if defined(_SILICON_LABS_GECKO_INTERNAL_SDID) && (_SILICON_LABS_GECKO_INTERNAL_SDID == 215)
#define kDcdcPfmPeakCurrent 9u
#else
#define kDcdcPfmPeakCurrent 12u
#endif

/* BRD2608A 32.768 kHz crystal. SYSRTC is the sleeptimer on this part.
 * CMU_LFXOInit clears FORCEEN and waits until the oscillator is off.
 * Setting forceEn in that same call races the disable, so ready never
 * arrives and the constructor stops the machine before the run loop.
 */
static sl_status_t gecko2_start_lfxo(void)
{
	CMU_LFXOInit_TypeDef init = CMU_LFXOINIT_DEFAULT;
	int ctune = -1;
	uint32_t start;

#if defined(_DEVINFO_MODXOCAL_LFXOCAPTUNE_MASK)
	if ((DEVINFO->MODULEINFO & _DEVINFO_MODULEINFO_LFXOCALVAL_MASK) == _DEVINFO_MODULEINFO_LFXOCALVAL_VALID)
		ctune = (int)(DEVINFO->MODXOCAL & _DEVINFO_MODXOCAL_LFXOCAPTUNE_MASK);
#endif
	if ((ctune < 0) && (*(volatile uint8_t *)kLfxoMfgCtune != 0xFF))
		ctune = *(volatile uint8_t *)kLfxoMfgCtune;
	if (ctune < 0)
		ctune = kLfxoBoardCtune;

	init.mode = cmuLfxoOscMode_Crystal;
	init.timeout = cmuLfxoStartupDelay_4KCycles;
	init.capTune = (uint8_t)ctune;
	CMU_LFXOInit(&init);
	CMU_LFXOPrecisionSet(kLfxoPrecisionPpm);

	LFXO->CTRL_SET = LFXO_CTRL_FORCEEN;
	start = gecko_milliseconds();
	while ((gecko_milliseconds() - start) < kLfxoReadyMs) {
		if (LFXO->STATUS & LFXO_STATUS_RDY)
			break;
	}
	if ((LFXO->STATUS & LFXO_STATUS_RDY) == 0)
		return SL_STATUS_INVALID_CONFIGURATION;

	CMU_ClockSelectSet(cmuClock_SYSRTC, cmuSelect_LFXO);
	return SL_STATUS_OK;
}

/* The startup file aliases LDMA_IRQHandler to Default_Handler, which never
 * returns. Radio startup can raise LDMA. Clear the flags and leave.
 * Weak: the gecko2 SPI driver (modules/pins/spi/gecko2/modSPI.c) defines the
 * handler when it is in the build, and clears the flags it does not own.
 */
__attribute__((weak)) void LDMA_IRQHandler(void)
{
	uint32_t pending = LDMA->IF;

	LDMA->IF_CLR = pending;
}

static void gecko2_start_dcdc(void)
{
	EMU_DCDCInit_TypeDef init = EMU_DCDCINIT_DEFAULT;

	EMU_DCDCInit(&init);
	EMU_DCDCSetPFMXModePeakCurrent(kDcdcPfmPeakCurrent);
	gecko2_select_antenna();
}

static uint8_t gReady;

/* sl_memory_manager_retarget and the stack init order wrap these two. */
extern sl_status_t __real_sli_bt_register_bgapi_device(const struct sl_bt_configuration *config,
		const sli_bgapi_device_info_t *device_info);
extern sl_status_t __real_sli_bt_init_bgapi_device(void);

sl_status_t __wrap_sli_bt_register_bgapi_device(const struct sl_bt_configuration *config,
		const sli_bgapi_device_info_t *device_info)
{
	return __real_sli_bt_register_bgapi_device(config, device_info);
}

sl_status_t __wrap_sli_bt_init_bgapi_device(void)
{
	return __real_sli_bt_init_bgapi_device();
}

#define kBondSlots 8
#define kBondBytes 48

typedef struct {
	uint8_t used;
	uint8_t connection;
	uint8_t type;
	uint8_t length;
	uint8_t data[kBondBytes];
} BondSlot;

static BondSlot gBonds[kBondSlots];
static uint8_t gHaveIrk;
static uint8_t gIrk[16];

static BondSlot *bondFind(uint8_t connection, uint8_t type, uint8_t create)
{
	BondSlot *freeSlot = NULL;
	int i;

	for (i = 0; i < kBondSlots; i++) {
		if (gBonds[i].used && (gBonds[i].connection == connection) && (gBonds[i].type == type))
			return &gBonds[i];
		if (!gBonds[i].used && !freeSlot)
			freeSlot = &gBonds[i];
	}
	if (!create || !freeSlot)
		return NULL;
	memset(freeSlot, 0, sizeof(*freeSlot));
	freeSlot->used = 1;
	freeSlot->connection = connection;
	freeSlot->type = type;
	return freeSlot;
}

static void bondAnswer(sl_bt_msg_t *evt)
{
	uint32_t id = SL_BT_MSG_ID(evt->header);
	const uint8array *bytes;
	BondSlot *slot;

	if (sl_bt_evt_external_bondingdb_local_irk_request_id == id) {
		if (gHaveIrk)
			sl_bt_external_bondingdb_set_local_irk(sizeof(gIrk), gIrk);
		else
			sl_bt_external_bondingdb_set_local_irk(0, NULL);
		return;
	}
	if (sl_bt_evt_external_bondingdb_local_irk_id == id) {
		bytes = &evt->data.evt_external_bondingdb_local_irk.data;
		if (16 == bytes->len) {
			memcpy(gIrk, bytes->data, 16);
			gHaveIrk = 1;
		}
		return;
	}
	if (sl_bt_evt_external_bondingdb_data_request_id == id) {
		uint8_t connection = evt->data.evt_external_bondingdb_data_request.connection;
		uint8_t type = evt->data.evt_external_bondingdb_data_request.type;
		slot = bondFind(connection, type, 0);
		if (slot)
			sl_bt_external_bondingdb_set_data(connection, type, slot->length, slot->data);
		else
			sl_bt_external_bondingdb_set_data(connection, type, 0, NULL);
		return;
	}
	if (sl_bt_evt_external_bondingdb_data_id == id) {
		uint8_t connection = evt->data.evt_external_bondingdb_data.connection;
		uint8_t type = evt->data.evt_external_bondingdb_data.type;
		bytes = &evt->data.evt_external_bondingdb_data.data;
		slot = bondFind(connection, type, 1);
		if (!slot)
			return;
		slot->length = bytes->len;
		if (slot->length > kBondBytes)
			slot->length = kBondBytes;
		if (slot->length)
			memcpy(slot->data, bytes->data, slot->length);
	}
}

sl_status_t gecko2_bt_ensure(void)
{
	sl_status_t status;

	if (gReady)
		return SL_STATUS_OK;

	status = gecko2_start_lfxo();
	if (SL_STATUS_OK != status)
		return status;

	NVIC_SetPriority(SYSRTC_APP_IRQn, kSleeptimerIrqPriority);
	status = sl_sleeptimer_init();
	if (SL_STATUS_OK != status)
		return status;

	/* Buck mode is what the +10 dBm radio expects. The CPU is already running. */
	gecko2_start_dcdc();

	status = sl_power_manager_init();
	if (SL_STATUS_OK != status)
		return status;

	sl_rail_util_pa_init();
	sl_rail_util_power_manager_init();

	/* Turn the radio clock on before PSA. sli_radioaes_acquire also seeds
	 * the AES mask, and that seed calls psa_generate_random. PSA is not
	 * initialized yet, so a zero mask asserts in sli_radioaes_management.c.
	 * A non-zero placeholder skips that call. The real mask is seeded
	 * once PSA can draw from the Secure Engine.
	 */
#if defined(_CMU_CLKEN0_RADIOAES_MASK)
	CMU->CLKEN0 |= CMU_CLKEN0_RADIOAES;
#endif
#if defined(_CMU_RADIOCLKCTRL_EN_MASK)
	CMU->RADIOCLKCTRL |= CMU_RADIOCLKCTRL_EN;
#endif
	if (0 == sli_radioaes_mask)
		sli_radioaes_mask = 0x13579BDFu;

	if (PSA_SUCCESS != psa_crypto_init())
		return SL_STATUS_FAIL;
	sli_aes_seed_mask();

	/* Same two stages as sl_bt_stack_init. */
	sli_bt_stack_permanent_allocation();
	sli_bt_stack_functional_init();

	gReady = 1;
	return SL_STATUS_OK;
}

void sl_bt_init(void)
{
	(void)gecko2_bt_ensure();
}

SL_WEAK void sl_bt_on_event(sl_bt_msg_t *evt)
{
	(void)evt;
}

void sl_bt_process_event(sl_bt_msg_t *evt)
{
	bondAnswer(evt);
	sl_bt_on_event(evt);
}

SL_WEAK bool sl_bt_can_process_event(uint32_t len)
{
	(void)len;
	return true;
}

/* Events handled per run loop turn. One per turn made GATT discovery slow:
 * each request waited for a full turn (timers, messages) before its event ran.
 */
#define kEventsPerStep (8)

void sl_bt_step(void)
{
	sl_bt_msg_t evt;
	size_t eventLen;
	sl_status_t status;
	int count;

	if (!gReady)
		return;

	sl_bt_run();
	for (count = 0; count < kEventsPerStep; count++) {
		eventLen = sli_bgapi_device_peek_event_len(sli_bt_bgapi_device);
		if ((0 == eventLen) || !sl_bt_can_process_event((uint32_t)eventLen))
			return;

		status = sli_bgapi_device_pop_event(sli_bt_bgapi_device, sizeof(evt), &evt);
		if (SL_STATUS_OK != status)
			return;
		sl_bt_process_event(&evt);
		sl_bt_run();
	}

	// events left for the next turn: the stack does not signal again for these
	if (sli_bgapi_device_peek_event_len(sli_bt_bgapi_device))
		gecko_schedule();
}

/* The stack calls the host wakeup, from thread or interrupt context, when
 * sl_bt_run has work. The SDK's bare-metal value is NULL (it assumes a run
 * loop that never sleeps). ble.mk weakens that definition so this one wakes
 * gecko_pause, as the RTOS adaptation wakes its Bluetooth thread.
 */
static void gecko2HostWakeup(void)
{
	gecko_schedule();
}

sli_bt_host_wakeup_t *const sli_bt_host_adaptation_host_wakeup = gecko2HostWakeup;
