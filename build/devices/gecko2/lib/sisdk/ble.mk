#
# Generated from the Simplicity SDK 2026.6.2 .slcc closure for gecko2/xg26.
# device_sdid_225, GCC, external bonding database, single-protocol RAIL,
# legacy advertiser and scanner, dynamic GATT, PSA crypto, no kernel, no NVM3.
# Phase 1 already builds em_cmu, em_emu, em_gpio, em_system, and sl_core_cortexm.
#

BLE_EMLIB_OBJ = \
	$(LIB_DIR)/em_prs.c.o

BLE_SRC = \
	bluetooth_le_host/src/sl_bt_stack_init.c \
	bluetooth_le_host/src/sli_bt_hci_event_table.c \
	bluetooth_le_controller/src/sl_btctrl_init.c \
	bluetooth_le_controller/src/sl_btctrl_init_tasklets.c \
	bluetooth_le_host/src/sli_bt_advertiser_config.c \
	bluetooth_le_host/src/sli_bt_connection_config.c \
	bluetooth_le_host/src/sli_bt_dynamic_gattdb_config.c \
	bluetooth_le_host/src/sli_bt_l2cap_config.c \
	bluetooth_le_host/src/sli_bt_sync_config.c \
	bluetooth_le_host/src/sli_bt_accept_list_config.c \
	bluetooth_le_host/src/sli_bt_external_bondingdb_config.c \
	platform_core/platform/service/sleeptimer/src/sl_sleeptimer.c \
	platform_core/platform/common/src/sl_slist.c \
	platform_core/platform/common/src/sl_assert.c \
	platform_core/platform/service/memory_manager/src/sl_memory_manager.c \
	platform_core/platform/service/memory_manager/src/sl_memory_manager_dynamic_reservation.c \
	platform_core/platform/service/memory_manager/src/sli_memory_manager_common.c \
	platform_core/platform/service/memory_manager/src/sl_memory_manager_retarget.c \
	platform_core/platform/service/memory_manager/profiler/src/sli_memory_profiler_stubs.c \
	bluetooth_common/src/sli_bgcommon_debug_efr32.c \
	bluetooth_common/src/sli_bluetooth_common_config.c \
	platform_core/platform/peripheral/src/sl_hal_system.c \
	platform_core/platform/driver/gpio/src/sl_gpio.c \
	rail_library/plugin/sl_rail_util_built_in_phys/sl_rail_util_built_in_phys.c \
	rail_library/plugin/sl_rail_util_built_in_phys/efr32$(GECKO2_RADIO)/sl_rail_ble_config_38M4Hz.c \
	rail_library/plugin/sl_rail_util_built_in_phys/efr32$(GECKO2_RADIO)/sl_rail_ieee802154_config_38M4Hz.c \
	rail_library/plugin/sl_rail_util_built_in_phys/efr32$(GECKO2_RADIO)/sl_rail_rfsense_ook_config_38M4Hz.c \
	rail_library/plugin/sl_rail_util_built_in_phys/efr32$(GECKO2_RADIO)/sl_rail_ble_config_39MHz.c \
	rail_library/plugin/sl_rail_util_built_in_phys/efr32$(GECKO2_RADIO)/sl_rail_ieee802154_config_39MHz.c \
	rail_library/plugin/sl_rail_util_built_in_phys/efr32$(GECKO2_RADIO)/sl_rail_rfsense_ook_config_39MHz.c \
	rail_library/plugin/sl_rail_util_built_in_phys/efr32$(GECKO2_RADIO)/sl_rail_ble_config_40MHz.c \
	rail_library/plugin/sl_rail_util_built_in_phys/efr32$(GECKO2_RADIO)/sl_rail_ieee802154_config_40MHz.c \
	rail_library/plugin/sl_rail_util_built_in_phys/efr32$(GECKO2_RADIO)/sl_rail_rfsense_ook_config_40MHz.c \
	rail_library/plugin/sl_rail_util_sequencer/sl_rail_util_sequencer.c \
	rail_library/plugin/sl_rail_util_power_manager_init/sl_rail_util_power_manager_init.c \
	platform_core/platform/peripheral/src/sl_hal_ldma.c \
	platform_core/platform/service/power_manager/src/common/sl_power_manager_em4.c \
	platform_core/platform/service/memory_manager/src/sl_memory_manager_region.c \
	platform_core/platform/service/memory_manager/src/sl_memory_manager_pool.c \
	platform_core/platform/security/sl_component/sl_mbedtls_support/src/sl_psa_crypto.c \
	platform_core/platform/security/sl_component/sl_mbedtls_support/src/sli_psa_crypto.c \
	platform_core/platform/peripheral/src/sl_hal_syscfg.c \
	platform_core/platform/peripheral/src/sl_hal_gpio.c \
	platform_core/platform/service/clock_manager/src/sl_clock_manager.c \
	platform_core/platform/service/device_manager/src/sl_device_gpio.c \
	platform_core/platform/service/device_init/src/sl_device_init_hfxo_s2.c \
	platform_core/platform/service/power_manager/src/sleep_loop/sl_power_manager_hal_s2.c \
	platform_core/platform/service/power_manager/src/common/sl_power_manager_common.c \
	platform_core/platform/service/memory_manager/src/sl_memory_manager_pool_common.c \
	platform_core/platform/security/sl_component/sl_psa_driver/src/sli_psa_trng.c \
	mbedtls/library/cipher.c \
	mbedtls/library/cipher_wrap.c \
	mbedtls/library/psa_crypto.c \
	mbedtls/library/psa_crypto_aead.c \
	mbedtls/library/psa_crypto_cipher.c \
	mbedtls/library/psa_crypto_driver_wrappers_no_static.c \
	mbedtls/library/psa_crypto_slot_management.c \
	mbedtls/library/psa_crypto_storage.c \
	mbedtls/library/psa_crypto_ecp.c \
	mbedtls/library/psa_crypto_ffdh.c \
	mbedtls/library/psa_crypto_hash.c \
	mbedtls/library/psa_crypto_mac.c \
	mbedtls/library/psa_crypto_pake.c \
	mbedtls/library/psa_crypto_rsa.c \
	mbedtls/library/psa_crypto_se.c \
	rail_library/plugin/sl_rail_util_pa_conversions/sl_rail_util_pa_conversions.c \
	rail_library/plugin/sl_rail_util_pa_conversions/sl_rail_util_pa_tables.c \
	platform_core/platform/security/sl_component/sli_crypto/src/sl_crypto_s2.c \
	platform_core/platform/service/interrupt_manager/src/sl_interrupt_manager_cortexm.c \
	platform_core/platform/service/clock_manager/src/sl_clock_manager_hal_s2.c \
	platform_core/platform/service/device_manager/src/sl_device_clock.c \
	platform_core/platform/service/udelay/src/sl_udelay.c \
	platform_core/platform/service/power_manager/src/sleep_loop/sl_power_manager.c \
	platform_core/platform/service/power_manager/src/sleep_loop/sl_power_manager_debug.c \
	mbedtls/library/constant_time.c \
	mbedtls/library/memory_buffer_alloc.c \
	mbedtls/library/platform.c \
	mbedtls/library/platform_util.c \
	mbedtls/library/psa_util.c \
	mbedtls/library/threading.c \
	platform_core/platform/security/sl_component/sl_mbedtls_support/src/sl_mbedtls.c \
	mbedtls/library/psa_crypto_client.c \
	platform_core/platform/security/sl_component/sl_psa_driver/src/sli_psa_driver_init.c \
	platform_core/platform/security/sl_component/sl_psa_driver/src/sli_psa_driver_common.c \
	platform_core/platform/security/sl_component/sl_psa_driver/src/sli_se_version_dependencies.c \
	platform_core/platform/service/device_manager/clocks/sl_device_clock_efr32$(GECKO2_RADIO).c \
	mbedtls/library/sha3.c \
	platform_core/platform/service/device_manager/src/sl_device_dma.c \
	platform_core/platform/service/device_manager/dma/sl_device_dma_s2.c \
	platform_core/platform/service/device_manager/src/sl_device_peripheral.c \
	platform_core/platform/service/device_manager/devices/sl_device_peripheral_hal_efr32$(GECKO2_RADIO).c \
	platform_core/platform/peripheral/src/sl_hal_sysrtc_subsystem.c \
	platform_core/platform/peripheral/src/sl_hal_sysrtc.c \
	platform_core/platform/security/sl_component/sl_psa_driver/src/sli_se_driver_aead.c \
	platform_core/platform/security/sl_component/sl_psa_driver/src/sli_se_driver_builtin_keys.c \
	platform_core/platform/security/sl_component/sl_psa_driver/src/sli_se_driver_cipher.c \
	platform_core/platform/security/sl_component/sl_psa_driver/src/sli_se_driver_key_derivation.c \
	platform_core/platform/security/sl_component/sl_psa_driver/src/sli_se_driver_key_management.c \
	platform_core/platform/security/sl_component/sl_psa_driver/src/sli_se_driver_mac.c \
	platform_core/platform/security/sl_component/sl_psa_driver/src/sli_se_driver_signature.c \
	platform_core/platform/security/sl_component/sl_psa_driver/src/sli_se_opaque_driver_aead.c \
	platform_core/platform/security/sl_component/sl_psa_driver/src/sli_se_opaque_driver_cipher.c \
	platform_core/platform/security/sl_component/sl_psa_driver/src/sli_se_opaque_driver_mac.c \
	platform_core/platform/security/sl_component/sl_psa_driver/src/sli_se_opaque_key_derivation.c \
	platform_core/platform/security/sl_component/sl_psa_driver/src/sli_se_transparent_driver_aead.c \
	platform_core/platform/security/sl_component/sl_psa_driver/src/sli_se_transparent_driver_cipher.c \
	platform_core/platform/security/sl_component/sl_psa_driver/src/sli_se_transparent_driver_hash.c \
	platform_core/platform/security/sl_component/sl_psa_driver/src/sli_se_transparent_driver_mac.c \
	platform_core/platform/security/sl_component/sl_psa_driver/src/sli_se_transparent_key_derivation.c \
	platform_core/platform/security/sl_component/se_manager/src/sl_se_manager.c \
	platform_core/platform/security/sl_component/se_manager/src/sl_se_manager_util.c \
	platform_core/platform/security/sl_component/se_manager/src/sl_se_manager_attestation.c \
	platform_core/platform/security/sl_component/se_manager/src/sl_se_manager_cipher.c \
	platform_core/platform/security/sl_component/se_manager/src/sl_se_manager_entropy.c \
	platform_core/platform/security/sl_component/se_manager/src/sl_se_manager_hash.c \
	platform_core/platform/security/sl_component/se_manager/src/sl_se_manager_key_derivation.c \
	platform_core/platform/security/sl_component/se_manager/src/sl_se_manager_key_handling.c \
	platform_core/platform/security/sl_component/se_manager/src/sl_se_manager_signature.c \
	platform_core/platform/security/sl_component/se_manager/src/sli_se_manager_mailbox.c \
	platform_core/platform/service/sleeptimer/src/sl_sleeptimer_hal_sysrtc.c \
	platform_core/platform/security/sl_component/sl_protocol_crypto/src/sli_protocol_crypto_radioaes.c \
	platform_core/platform/security/sl_component/sl_protocol_crypto/src/sli_radioaes_management.c

BLE_OBJ = \
	$(BLE_EMLIB_OBJ) \
	$(LIB_DIR)/sl_bluetooth.c.o \
	$(LIB_DIR)/sl_power_manager_handler.c.o \
	$(LIB_DIR)/gpiointerrupt_sl.c.o \
	$(addprefix $(LIB_DIR)/ble/,$(BLE_SRC:.c=.o)) \
	$(LIB_DIR)/ble/bluetooth_le_host/src/sli_bt_host_adaptation.o \
	$(LIB_DIR)/ble/platform_core/platform/service/udelay/src/sl_udelay_armv6m_gcc.o

BLE_LIBS = \
	$(SIMPLICITY_SDK_DIR)/bluetooth_le_host/build/gcc/cortex-m33/ble_bgapi/release/libble_bgapi_gatt_client.a \
	$(SIMPLICITY_SDK_DIR)/bluetooth_le_host/build/gcc/cortex-m33/ble_bgapi/release/libble_bgapi_gatt_server.a \
	$(SIMPLICITY_SDK_DIR)/bluetooth_le_host/build/gcc/cortex-m33/accept_list/release/libble_host_accept_list_stub.a \
	$(SIMPLICITY_SDK_DIR)/bluetooth_le_host/build/gcc/cortex-m33/advertiser/periodic_advertiser/release/libble_host_periodic_advertiser_stub.a \
	$(SIMPLICITY_SDK_DIR)/bluetooth_le_host/build/gcc/cortex-m33/bgstack/release/libble_host.a \
	$(SIMPLICITY_SDK_DIR)/bluetooth_le_host/build/gcc/cortex-m33/bgstack/release/libbondingdb_stub.a \
	$(SIMPLICITY_SDK_DIR)/bluetooth_le_host/build/gcc/cortex-m33/ble_bgapi/release/libble_bgapi.a \
	$(SIMPLICITY_SDK_DIR)/bluetooth_le_host/build/gcc/cortex-m33/ble_system/release/libble_system.a \
	$(SIMPLICITY_SDK_DIR)/bluetooth_le_host/build/gcc/cortex-m33/connection_subrating/release/libble_host_connection_subrating_stub.a \
	$(SIMPLICITY_SDK_DIR)/bluetooth_le_host/build/gcc/cortex-m33/core/release/libble_host_core.a \
	$(SIMPLICITY_SDK_DIR)/bluetooth_le_host/build/gcc/cortex-m33/hal/release/libble_host_hal_series2.a \
	$(SIMPLICITY_SDK_DIR)/bluetooth_le_host/build/gcc/cortex-m33/hci/release/libble_host_hci.a \
	$(SIMPLICITY_SDK_DIR)/bluetooth_le_host/build/gcc/cortex-m33/privacy/resolving_list/release/libble_host_resolving_list_stub.a \
	$(SIMPLICITY_SDK_DIR)/bluetooth_le_host/build/gcc/cortex-m33/system/release/libble_host_system.a \
	$(SIMPLICITY_SDK_DIR)/bluetooth_le_host/build/gcc/cortex-m33/crypto/crypto_lib/crypto_lib_psa/release/libble_host_crypto_lib_psa.a \
	$(SIMPLICITY_SDK_DIR)/bluetooth_le_host/build/gcc/cortex-m33/crypto/release/libble_host_crypto.a \
	$(SIMPLICITY_SDK_DIR)/bluetooth_le_host/build/gcc/cortex-m33/privacy/local_privacy/release/libble_host_local_privacy.a \
	$(SIMPLICITY_SDK_DIR)/bluetooth_le_host/build/gcc/cortex-m33/privacy/rpa_resolution/release/libble_host_rpa_resolution.a \
	$(SIMPLICITY_SDK_DIR)/bluetooth_le_controller/build/gcc/$(GECKO2_RADIO)/release/liblinklayer.a \
	$(SIMPLICITY_SDK_DIR)/bgapi_protocol/build/gcc/cortex-m33/bgapi_trace/release/libbgapi_trace_stub.a \
	$(SIMPLICITY_SDK_DIR)/bgapi_protocol/build/gcc/cortex-m33/protocol/command/release/libbgapi_command.a \
	$(SIMPLICITY_SDK_DIR)/bgapi_protocol/build/gcc/cortex-m33/protocol/core/release/libbgapi_core.a \
	$(SIMPLICITY_SDK_DIR)/bgapi_protocol/build/gcc/cortex-m33/protocol/device/release/libbgapi_device.a \
	$(SIMPLICITY_SDK_DIR)/bgapi_protocol/build/gcc/cortex-m33/protocol/event/release/libbgapi_event.a \
	$(SIMPLICITY_SDK_DIR)/bgapi_protocol/build/gcc/cortex-m33/protocol/release/libbgapi_protocol.a \
	$(SIMPLICITY_SDK_DIR)/bgapi_protocol/build/gcc/cortex-m33/rtos_adaptation/release/libbgapi_protocol_rtos_adaptation_stub.a \
	$(SIMPLICITY_SDK_DIR)/rail_library/autogen/librail_release/librail_efr32$(GECKO2_RADIO)_gcc_release.a \
	$(SIMPLICITY_SDK_DIR)/bluetooth_common/lib/build/gcc/cortex-m33/bgcommon/release/libbgcommon.a

BLE_INCLUDES = \
	-I$(TMP_DIR)/blecfg \
	-I$(GECKO2_LIB)/sisdk \
	-I$(SIMPLICITY_SDK_DIR)/bluetooth_le_host/inc \
	-I$(SIMPLICITY_SDK_DIR)/bluetooth_le_controller/inc \
	-I$(SIMPLICITY_SDK_DIR)/bgapi_protocol/protocol/inc \
	-I$(SIMPLICITY_SDK_DIR)/platform_core/platform/peripheral/inc \
	-I$(SIMPLICITY_SDK_DIR)/platform_core/platform/service/sleeptimer/inc \
	-I$(SIMPLICITY_SDK_DIR)/platform_core/platform/service/sleeptimer/src \
	-I$(SIMPLICITY_SDK_DIR)/platform_core/platform/common/inc \
	-I$(SIMPLICITY_SDK_DIR)/rail_library/common \
	-I$(SIMPLICITY_SDK_DIR)/rail_library/protocol/ble \
	-I$(SIMPLICITY_SDK_DIR)/rail_library/protocol/ieee802154 \
	-I$(SIMPLICITY_SDK_DIR)/rail_library/protocol/wmbus \
	-I$(SIMPLICITY_SDK_DIR)/rail_library/protocol/zwave \
	-I$(SIMPLICITY_SDK_DIR)/rail_library/chip/efr32/efr32xg2x \
	-I$(SIMPLICITY_SDK_DIR)/rail_library/protocol/sidewalk \
	-I$(SIMPLICITY_SDK_DIR)/platform_core/platform/service/memory_manager/inc \
	-I$(SIMPLICITY_SDK_DIR)/platform_core/platform/service/memory_manager/src \
	-I$(SIMPLICITY_SDK_DIR)/platform_core/platform/service/memory_manager/profiler/inc \
	-I$(SIMPLICITY_SDK_DIR)/bluetooth_common/inc \
	-I$(SIMPLICITY_SDK_DIR)/cmsis/Core/Include \
	-I$(SIMPLICITY_SDK_DIR)/cmsis/Core/Include/m-profile \
	-I$(SIMPLICITY_SDK_DIR)/cmsis/Core/Include/a-profile \
	-I$(SIMPLICITY_SDK_DIR)/platform_core/platform/emlib/inc \
	-I$(SIMPLICITY_SDK_DIR)/platform_core/platform/driver/gpio/inc \
	-I$(SIMPLICITY_SDK_DIR)/rail_library/plugin/sl_rail_util_built_in_phys/efr32$(GECKO2_RADIO) \
	-I$(SIMPLICITY_SDK_DIR)/rail_library/plugin/sl_rail_util_power_manager_init \
	-I$(SIMPLICITY_SDK_DIR)/platform_core/platform/common/errno_error_codes/inc \
	-I$(SIMPLICITY_SDK_DIR)/platform_core/platform/security/sl_component/sl_mbedtls_support/inc \
	-I$(SIMPLICITY_SDK_DIR)/rail_library/plugin/sl_rail_util_compatible_pa \
	-I$(SIMPLICITY_SDK_DIR)/platform_core/platform/service/interrupt_manager/inc \
	-I$(SIMPLICITY_SDK_DIR)/platform_core/platform/service/interrupt_manager/src \
	-I$(SIMPLICITY_SDK_DIR)/platform_core/platform/service/clock_manager/inc \
	-I$(SIMPLICITY_SDK_DIR)/platform_core/platform/service/clock_manager/src \
	-I$(SIMPLICITY_SDK_DIR)/platform_core/platform/service/device_manager/inc \
	-I$(SIMPLICITY_SDK_DIR)/platform_core/platform/service/device_init/inc \
	-I$(SIMPLICITY_SDK_DIR)/platform_core/platform/service/power_manager/inc \
	-I$(SIMPLICITY_SDK_DIR)/platform_core/platform/service/power_manager/src/common \
	-I$(SIMPLICITY_SDK_DIR)/platform_core/platform/security/sl_component/sl_mbedtls_support/config \
	-I$(SIMPLICITY_SDK_DIR)/platform_core/platform/security/sl_component/sl_mbedtls_support/config/preset \
	-I$(SIMPLICITY_SDK_DIR)/platform_core/platform/security/sl_component/sl_psa_driver/inc \
	-I$(SIMPLICITY_SDK_DIR)/platform_core/platform/security/sl_component/se_manager/inc \
	-I$(SIMPLICITY_SDK_DIR)/mbedtls/library \
	-I$(SIMPLICITY_SDK_DIR)/rail_library/plugin/sl_rail_util_pa_conversions \
	-I$(SIMPLICITY_SDK_DIR)/platform_core/platform/security/sl_component/sli_crypto/inc \
	-I$(SIMPLICITY_SDK_DIR)/platform_core/platform/service/interrupt_manager/inc/arm \
	-I$(SIMPLICITY_SDK_DIR)/platform_core/platform/service/udelay/inc \
	-I$(SIMPLICITY_SDK_DIR)/platform_core/platform/service/power_manager/src/sleep_loop \
	-I$(SIMPLICITY_SDK_DIR)/mbedtls/include \
	-I$(SIMPLICITY_SDK_DIR)/rail_library/plugin/sl_rail_util_pa_tables/efr32$(GECKO2_RADIO) \
	-I$(SIMPLICITY_SDK_DIR)/rail_library/plugin/sl_rail_util_pa_tables/efr32$(GECKO2_RADIO)/config/$(GECKO2_PA) \
	-I$(SIMPLICITY_SDK_DIR)/rail_library/plugin/sl_rail_util_sequencer/config/efr32$(GECKO2_RADIO)/pa_$(GECKO2_PA) \
	-I$(SIMPLICITY_SDK_DIR)/platform_core/platform/security/sl_component/sl_protocol_crypto/src \
	-I$(SIMPLICITY_SDK_DIR)/mbedtls \
	-I$(SIMPLICITY_SDK_DIR)/platform_core/platform/security/sl_component/sli_psec_common/inc \
	-I$(SIMPLICITY_SDK_DIR)/platform_core/platform/security/sl_component/sli_psec_osal/inc \
	-I$(SIMPLICITY_SDK_DIR)/bluetooth_le_host/config \
	-I$(SIMPLICITY_SDK_DIR)/bluetooth_le_controller/config \
	-I$(SIMPLICITY_SDK_DIR)/bgapi_protocol/config \
	-I$(SIMPLICITY_SDK_DIR)/platform_core/platform/service/sleeptimer/config \
	-I$(SIMPLICITY_SDK_DIR)/platform_core/platform/service/power_manager/config \
	-I$(SIMPLICITY_SDK_DIR)/platform_core/platform/service/memory_manager/config \
	-I$(SIMPLICITY_SDK_DIR)/platform_core/platform/common/config \
	-I$(SIMPLICITY_SDK_DIR)/bluetooth_common/config \
	-I$(SIMPLICITY_SDK_DIR)/rail_library/plugin/sl_rail_util_power_manager_init/config \
	-I$(SIMPLICITY_SDK_DIR)/platform_core/platform/service/memory_manager/config/legacy \
	-I$(SIMPLICITY_SDK_DIR)/platform_core/platform/service/device_init/config/s2/sdid$(GECKO2_SDID) \
	-I$(SIMPLICITY_SDK_DIR)/platform_core/platform/security/sl_component/sl_mbedtls_support/config/template \
	-I$(SIMPLICITY_SDK_DIR)/rail_library/plugin/sl_rail_util_pa_conversions/efr32$(GECKO2_RADIO)/config

BLE_DEFINES = \
	-DSL_CODE_COMPONENT_SLEEPTIMER=sleeptimer \
	-DSL_COMPONENT_CATALOG_PRESENT \
	-DSL_CODE_COMPONENT_MEMORY_MANAGER=memory_manager \
	-DSL_CODE_COMPONENT_CORE=core \
	-DSL_CODE_COMPONENT_HAL_COMMON=hal_common \
	-DSL_RAIL_LIB_MULTIPROTOCOL_SUPPORT=0 \
	-DSL_CODE_COMPONENT_GPIO=gpio \
	-DSL_CODE_COMPONENT_HAL_LDMA=hal_ldma \
	-DSL_CODE_COMPONENT_POWER_MANAGER=power_manager \
	-DSL_CODE_COMPONENT_SLI_CRYPTO=sli_crypto \
	-DSL_CODE_COMPONENT_HAL_GPIO=hal_gpio \
	-DSL_CODE_COMPONENT_INTERRUPT_MANAGER=interrupt_manager \
	-DSL_CODE_COMPONENT_CLOCK_MANAGER=clock_manager \
	-DMBEDTLS_PSA_CRYPTO_CONFIG_FILE='<psa_crypto_config.h>' \
	-DSL_RAIL_UTIL_PA_CONFIG_HEADER='<sl_rail_util_pa_config.h>' \
	-DSL_RAIL_UTIL_PA_PLUGIN_HEADER='<sl_rail_util_pa_conversions.h>' \
	-DCMSIS_NVIC_VIRTUAL \
	-DCMSIS_NVIC_VIRTUAL_HEADER_FILE='"cmsis_nvic_virtual.h"' \
	-DMBEDTLS_CONFIG_FILE='<sl_mbedtls_config.h>' \
	-DSL_RAIL_UTIL_PA_TABLES_CONFIG_HEADER='<sl_rail_util_pa_tables_config.h>' \
	-DSL_CODE_COMPONENT_SLI_PROTOCOL_CRYPTO=sli_protocol_crypto \
	-DSL_CODE_COMPONENT_SE_MANAGER=se_manager \
	-DSL_CODE_COMPONENT_HAL_SYSRTC=hal_sysrtc \
	-DSL_CODE_COMPONENT_PSEC_OSAL=psec_osal \
	-DSL_CODE_COMPONENT_DEVICE_PERIPHERAL=device_peripheral \
	-DSLI_RADIOAES_REQUIRES_MASKING

# libc malloc must use the memory manager. _sbrk in clock.c owns the same
# __HeapBase region, and both allocators on that RAM corrupt the free list.
BLE_LINK = -Wl,--start-group $(BLE_LIBS) -Wl,--end-group \
	-Wl,--wrap=_malloc_r -Wl,--wrap=_free_r -Wl,--wrap=_calloc_r -Wl,--wrap=_realloc_r \
	-Wl,--wrap=sli_bt_register_bgapi_device -Wl,--wrap=sli_bt_init_bgapi_device

# One recipe for every SDK C file. Apple's make 3.81 does not match a
# pattern stem that contains a directory, so the rule is expanded per source.
define BLE_C_RULE
$(LIB_DIR)/ble/$(1:.c=.o): $(SIMPLICITY_SDK_DIR)/$(1) $(BLE_CFG) | $(LIB_DIR)
	@mkdir -p $$(dir $$@)
	@printf '\043 cc %s\n' $$(<F)
	$$(CC) $$(C_DEFINES) $$(BLE_DEFINES) $$(BLE_INCLUDES) $$(C_INCLUDES) $$(C_FLAGS) $$< -o $$@
endef
$(foreach src,$(BLE_SRC),$(eval $(call BLE_C_RULE,$(src))))

# Bare metal sets the host wakeup to NULL. Weaken it so sl_bluetooth.c can wake the run loop.
# Depends on ble.mk so an object built before this rule existed is rebuilt weakened.
$(LIB_DIR)/ble/bluetooth_le_host/src/sli_bt_host_adaptation.o: $(SIMPLICITY_SDK_DIR)/bluetooth_le_host/src/sli_bt_host_adaptation.c $(GECKO2_LIB)/sisdk/ble.mk $(BLE_CFG) | $(LIB_DIR)
	@mkdir -p $(dir $@)
	@echo "# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@
	$(OBJCOPY) --weaken-symbol=sli_bt_host_adaptation_host_wakeup $@

$(LIB_DIR)/ble/platform_core/platform/service/udelay/src/sl_udelay_armv6m_gcc.o: $(SIMPLICITY_SDK_DIR)/platform_core/platform/service/udelay/src/sl_udelay_armv6m_gcc.S | $(LIB_DIR)
	@mkdir -p $(dir $@)
	@echo "# as" $(<F)
	$(CC) $(GECKO2_CPU) -c -x assembler-with-cpp $< -o $@

$(LIB_DIR)/sl_bluetooth.c.o: $(GECKO2_LIB)/sisdk/sl_bluetooth.c $(BLE_CFG) | $(LIB_DIR)
	@echo "# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/sl_power_manager_handler.c.o: $(GECKO2_LIB)/sisdk/sl_power_manager_handler.c $(BLE_CFG) | $(LIB_DIR)
	@echo "# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/gpiointerrupt_sl.c.o: $(SIMPLICITY_SDK_DIR)/platform_core/platform/emdrv/gpiointerrupt/src/gpiointerrupt.c $(BLE_CFG) | $(LIB_DIR)
	@echo "# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@
