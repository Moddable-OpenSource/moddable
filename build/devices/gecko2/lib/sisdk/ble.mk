#
# Generated from the Simplicity SDK 2026.6.2 .slcc closure for gecko2/xg26.
# device_sdid_225, GCC, external bonding database, single-protocol RAIL,
# legacy advertiser and scanner, dynamic GATT, PSA crypto, no kernel, no NVM3.
# Phase 1 already builds em_cmu, em_emu, em_gpio, em_system, and sl_core_cortexm.
#

BLE_EMLIB_OBJ = \
	$(LIB_DIR)/em_prs.c.o \

BLE_OBJ = \
	$(BLE_EMLIB_OBJ) \
	$(LIB_DIR)/sl_bluetooth.c.o \
	$(LIB_DIR)/sl_power_manager_handler.c.o \
	$(LIB_DIR)/gpiointerrupt_sl.c.o \
	$(LIB_DIR)/ble_000.o \
	$(LIB_DIR)/ble_001.o \
	$(LIB_DIR)/ble_002.o \
	$(LIB_DIR)/ble_003.o \
	$(LIB_DIR)/ble_004.o \
	$(LIB_DIR)/ble_005.o \
	$(LIB_DIR)/ble_006.o \
	$(LIB_DIR)/ble_007.o \
	$(LIB_DIR)/ble_008.o \
	$(LIB_DIR)/ble_009.o \
	$(LIB_DIR)/ble_010.o \
	$(LIB_DIR)/ble_011.o \
	$(LIB_DIR)/ble_012.o \
	$(LIB_DIR)/ble_013.o \
	$(LIB_DIR)/ble_014.o \
	$(LIB_DIR)/ble_015.o \
	$(LIB_DIR)/ble_016.o \
	$(LIB_DIR)/ble_017.o \
	$(LIB_DIR)/ble_018.o \
	$(LIB_DIR)/ble_019.o \
	$(LIB_DIR)/ble_020.o \
	$(LIB_DIR)/ble_021.o \
	$(LIB_DIR)/ble_022.o \
	$(LIB_DIR)/ble_023.o \
	$(LIB_DIR)/ble_024.o \
	$(LIB_DIR)/ble_025.o \
	$(LIB_DIR)/ble_026.o \
	$(LIB_DIR)/ble_027.o \
	$(LIB_DIR)/ble_028.o \
	$(LIB_DIR)/ble_029.o \
	$(LIB_DIR)/ble_030.o \
	$(LIB_DIR)/ble_031.o \
	$(LIB_DIR)/ble_032.o \
	$(LIB_DIR)/ble_033.o \
	$(LIB_DIR)/ble_034.o \
	$(LIB_DIR)/ble_035.o \
	$(LIB_DIR)/ble_036.o \
	$(LIB_DIR)/ble_037.o \
	$(LIB_DIR)/ble_038.o \
	$(LIB_DIR)/ble_039.o \
	$(LIB_DIR)/ble_040.o \
	$(LIB_DIR)/ble_041.o \
	$(LIB_DIR)/ble_042.o \
	$(LIB_DIR)/ble_043.o \
	$(LIB_DIR)/ble_044.o \
	$(LIB_DIR)/ble_045.o \
	$(LIB_DIR)/ble_046.o \
	$(LIB_DIR)/ble_047.o \
	$(LIB_DIR)/ble_048.o \
	$(LIB_DIR)/ble_049.o \
	$(LIB_DIR)/ble_050.o \
	$(LIB_DIR)/ble_051.o \
	$(LIB_DIR)/ble_052.o \
	$(LIB_DIR)/ble_053.o \
	$(LIB_DIR)/ble_054.o \
	$(LIB_DIR)/ble_055.o \
	$(LIB_DIR)/ble_056.o \
	$(LIB_DIR)/ble_057.o \
	$(LIB_DIR)/ble_058.o \
	$(LIB_DIR)/ble_059.o \
	$(LIB_DIR)/ble_060.o \
	$(LIB_DIR)/ble_061.o \
	$(LIB_DIR)/ble_062.o \
	$(LIB_DIR)/ble_063.o \
	$(LIB_DIR)/ble_064.o \
	$(LIB_DIR)/ble_065.o \
	$(LIB_DIR)/ble_066.o \
	$(LIB_DIR)/ble_067.o \
	$(LIB_DIR)/ble_068.o \
	$(LIB_DIR)/ble_069.o \
	$(LIB_DIR)/ble_070.o \
	$(LIB_DIR)/ble_071.o \
	$(LIB_DIR)/ble_072.o \
	$(LIB_DIR)/ble_073.o \
	$(LIB_DIR)/ble_074.o \
	$(LIB_DIR)/ble_075.o \
	$(LIB_DIR)/ble_076.o \
	$(LIB_DIR)/ble_077.o \
	$(LIB_DIR)/ble_078.o \
	$(LIB_DIR)/ble_079.o \
	$(LIB_DIR)/ble_080.o \
	$(LIB_DIR)/ble_081.o \
	$(LIB_DIR)/ble_082.o \
	$(LIB_DIR)/ble_083.o \
	$(LIB_DIR)/ble_084.o \
	$(LIB_DIR)/ble_085.o \
	$(LIB_DIR)/ble_086.o \
	$(LIB_DIR)/ble_087.o \
	$(LIB_DIR)/ble_088.o \
	$(LIB_DIR)/ble_089.o \
	$(LIB_DIR)/ble_090.o \
	$(LIB_DIR)/ble_091.o \
	$(LIB_DIR)/ble_092.o \
	$(LIB_DIR)/ble_093.o \
	$(LIB_DIR)/ble_094.o \
	$(LIB_DIR)/ble_095.o \
	$(LIB_DIR)/ble_096.o \
	$(LIB_DIR)/ble_097.o \
	$(LIB_DIR)/ble_098.o \
	$(LIB_DIR)/ble_099.o \
	$(LIB_DIR)/ble_100.o \
	$(LIB_DIR)/ble_101.o \
	$(LIB_DIR)/ble_102.o \
	$(LIB_DIR)/ble_103.o \
	$(LIB_DIR)/ble_104.o \
	$(LIB_DIR)/ble_105.o \
	$(LIB_DIR)/ble_106.o \
	$(LIB_DIR)/ble_107.o \
	$(LIB_DIR)/ble_108.o \
	$(LIB_DIR)/ble_109.o \
	$(LIB_DIR)/ble_110.o \
	$(LIB_DIR)/ble_111.o \
	$(LIB_DIR)/ble_112.o \
	$(LIB_DIR)/ble_113.o \
	$(LIB_DIR)/ble_114.o \
	$(LIB_DIR)/ble_115.o \
	$(LIB_DIR)/ble_116.o \
	$(LIB_DIR)/ble_117.o \
	$(LIB_DIR)/ble_118.o \
	$(LIB_DIR)/ble_119.o \
	$(LIB_DIR)/ble_120.o \
	$(LIB_DIR)/ble_121.o \
	$(LIB_DIR)/ble_122.o \
	$(LIB_DIR)/ble_s_000.o \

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

$(LIB_DIR)/ble_000.o: $(SIMPLICITY_SDK_DIR)/bluetooth_le_host/src/sl_bt_stack_init.c $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/ble_001.o: $(SIMPLICITY_SDK_DIR)/bluetooth_le_host/src/sli_bt_hci_event_table.c $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/ble_002.o: $(SIMPLICITY_SDK_DIR)/bluetooth_le_controller/src/sl_btctrl_init.c $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/ble_003.o: $(SIMPLICITY_SDK_DIR)/bluetooth_le_controller/src/sl_btctrl_init_tasklets.c $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/ble_004.o: $(SIMPLICITY_SDK_DIR)/bluetooth_le_host/src/sli_bt_advertiser_config.c $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/ble_005.o: $(SIMPLICITY_SDK_DIR)/bluetooth_le_host/src/sli_bt_connection_config.c $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/ble_006.o: $(SIMPLICITY_SDK_DIR)/bluetooth_le_host/src/sli_bt_dynamic_gattdb_config.c $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/ble_007.o: $(SIMPLICITY_SDK_DIR)/bluetooth_le_host/src/sli_bt_l2cap_config.c $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/ble_008.o: $(SIMPLICITY_SDK_DIR)/bluetooth_le_host/src/sli_bt_sync_config.c $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/ble_009.o: $(SIMPLICITY_SDK_DIR)/bluetooth_le_host/src/sli_bt_accept_list_config.c $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/ble_010.o: $(SIMPLICITY_SDK_DIR)/bluetooth_le_host/src/sli_bt_external_bondingdb_config.c $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

# Bare metal sets the host wakeup to NULL. Weaken it so sl_bluetooth.c can wake the run loop.
# Depends on ble.mk so an object built before this rule existed is rebuilt weakened.
$(LIB_DIR)/ble_011.o: $(SIMPLICITY_SDK_DIR)/bluetooth_le_host/src/sli_bt_host_adaptation.c $(GECKO2_LIB)/sisdk/ble.mk $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@
	$(OBJCOPY) --weaken-symbol=sli_bt_host_adaptation_host_wakeup $@

$(LIB_DIR)/ble_012.o: $(SIMPLICITY_SDK_DIR)/platform_core/platform/service/sleeptimer/src/sl_sleeptimer.c $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/ble_013.o: $(SIMPLICITY_SDK_DIR)/platform_core/platform/common/src/sl_slist.c $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/ble_014.o: $(SIMPLICITY_SDK_DIR)/platform_core/platform/common/src/sl_assert.c $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/ble_015.o: $(SIMPLICITY_SDK_DIR)/platform_core/platform/service/memory_manager/src/sl_memory_manager.c $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/ble_016.o: $(SIMPLICITY_SDK_DIR)/platform_core/platform/service/memory_manager/src/sl_memory_manager_dynamic_reservation.c $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/ble_017.o: $(SIMPLICITY_SDK_DIR)/platform_core/platform/service/memory_manager/src/sli_memory_manager_common.c $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/ble_018.o: $(SIMPLICITY_SDK_DIR)/platform_core/platform/service/memory_manager/src/sl_memory_manager_retarget.c $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/ble_019.o: $(SIMPLICITY_SDK_DIR)/platform_core/platform/service/memory_manager/profiler/src/sli_memory_profiler_stubs.c $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/ble_020.o: $(SIMPLICITY_SDK_DIR)/bluetooth_common/src/sli_bgcommon_debug_efr32.c $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/ble_021.o: $(SIMPLICITY_SDK_DIR)/bluetooth_common/src/sli_bluetooth_common_config.c $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/ble_022.o: $(SIMPLICITY_SDK_DIR)/platform_core/platform/peripheral/src/sl_hal_system.c $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/ble_023.o: $(SIMPLICITY_SDK_DIR)/platform_core/platform/driver/gpio/src/sl_gpio.c $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/ble_024.o: $(SIMPLICITY_SDK_DIR)/rail_library/plugin/sl_rail_util_built_in_phys/sl_rail_util_built_in_phys.c $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/ble_025.o: $(SIMPLICITY_SDK_DIR)/rail_library/plugin/sl_rail_util_built_in_phys/efr32$(GECKO2_RADIO)/sl_rail_ble_config_38M4Hz.c $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/ble_026.o: $(SIMPLICITY_SDK_DIR)/rail_library/plugin/sl_rail_util_built_in_phys/efr32$(GECKO2_RADIO)/sl_rail_ieee802154_config_38M4Hz.c $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/ble_027.o: $(SIMPLICITY_SDK_DIR)/rail_library/plugin/sl_rail_util_built_in_phys/efr32$(GECKO2_RADIO)/sl_rail_rfsense_ook_config_38M4Hz.c $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/ble_028.o: $(SIMPLICITY_SDK_DIR)/rail_library/plugin/sl_rail_util_built_in_phys/efr32$(GECKO2_RADIO)/sl_rail_ble_config_39MHz.c $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/ble_029.o: $(SIMPLICITY_SDK_DIR)/rail_library/plugin/sl_rail_util_built_in_phys/efr32$(GECKO2_RADIO)/sl_rail_ieee802154_config_39MHz.c $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/ble_030.o: $(SIMPLICITY_SDK_DIR)/rail_library/plugin/sl_rail_util_built_in_phys/efr32$(GECKO2_RADIO)/sl_rail_rfsense_ook_config_39MHz.c $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/ble_031.o: $(SIMPLICITY_SDK_DIR)/rail_library/plugin/sl_rail_util_built_in_phys/efr32$(GECKO2_RADIO)/sl_rail_ble_config_40MHz.c $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/ble_032.o: $(SIMPLICITY_SDK_DIR)/rail_library/plugin/sl_rail_util_built_in_phys/efr32$(GECKO2_RADIO)/sl_rail_ieee802154_config_40MHz.c $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/ble_033.o: $(SIMPLICITY_SDK_DIR)/rail_library/plugin/sl_rail_util_built_in_phys/efr32$(GECKO2_RADIO)/sl_rail_rfsense_ook_config_40MHz.c $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/ble_034.o: $(SIMPLICITY_SDK_DIR)/rail_library/plugin/sl_rail_util_sequencer/sl_rail_util_sequencer.c $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/ble_035.o: $(SIMPLICITY_SDK_DIR)/rail_library/plugin/sl_rail_util_power_manager_init/sl_rail_util_power_manager_init.c $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/ble_036.o: $(SIMPLICITY_SDK_DIR)/platform_core/platform/peripheral/src/sl_hal_ldma.c $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/ble_037.o: $(SIMPLICITY_SDK_DIR)/platform_core/platform/service/power_manager/src/common/sl_power_manager_em4.c $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/ble_038.o: $(SIMPLICITY_SDK_DIR)/platform_core/platform/service/memory_manager/src/sl_memory_manager_region.c $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/ble_039.o: $(SIMPLICITY_SDK_DIR)/platform_core/platform/service/memory_manager/src/sl_memory_manager_pool.c $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/ble_040.o: $(SIMPLICITY_SDK_DIR)/platform_core/platform/security/sl_component/sl_mbedtls_support/src/sl_psa_crypto.c $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/ble_041.o: $(SIMPLICITY_SDK_DIR)/platform_core/platform/security/sl_component/sl_mbedtls_support/src/sli_psa_crypto.c $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/ble_042.o: $(SIMPLICITY_SDK_DIR)/platform_core/platform/peripheral/src/sl_hal_syscfg.c $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/ble_043.o: $(SIMPLICITY_SDK_DIR)/platform_core/platform/peripheral/src/sl_hal_gpio.c $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/ble_044.o: $(SIMPLICITY_SDK_DIR)/platform_core/platform/service/clock_manager/src/sl_clock_manager.c $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/ble_045.o: $(SIMPLICITY_SDK_DIR)/platform_core/platform/service/device_manager/src/sl_device_gpio.c $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/ble_046.o: $(SIMPLICITY_SDK_DIR)/platform_core/platform/service/device_init/src/sl_device_init_hfxo_s2.c $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/ble_047.o: $(SIMPLICITY_SDK_DIR)/platform_core/platform/service/power_manager/src/sleep_loop/sl_power_manager_hal_s2.c $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/ble_048.o: $(SIMPLICITY_SDK_DIR)/platform_core/platform/service/power_manager/src/common/sl_power_manager_common.c $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/ble_049.o: $(SIMPLICITY_SDK_DIR)/platform_core/platform/service/memory_manager/src/sl_memory_manager_pool_common.c $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/ble_050.o: $(SIMPLICITY_SDK_DIR)/platform_core/platform/security/sl_component/sl_psa_driver/src/sli_psa_trng.c $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/ble_051.o: $(SIMPLICITY_SDK_DIR)/mbedtls/library/cipher.c $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/ble_052.o: $(SIMPLICITY_SDK_DIR)/mbedtls/library/cipher_wrap.c $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/ble_053.o: $(SIMPLICITY_SDK_DIR)/mbedtls/library/psa_crypto.c $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/ble_054.o: $(SIMPLICITY_SDK_DIR)/mbedtls/library/psa_crypto_aead.c $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/ble_055.o: $(SIMPLICITY_SDK_DIR)/mbedtls/library/psa_crypto_cipher.c $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/ble_056.o: $(SIMPLICITY_SDK_DIR)/mbedtls/library/psa_crypto_driver_wrappers_no_static.c $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/ble_057.o: $(SIMPLICITY_SDK_DIR)/mbedtls/library/psa_crypto_slot_management.c $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/ble_058.o: $(SIMPLICITY_SDK_DIR)/mbedtls/library/psa_crypto_storage.c $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/ble_059.o: $(SIMPLICITY_SDK_DIR)/mbedtls/library/psa_crypto_ecp.c $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/ble_060.o: $(SIMPLICITY_SDK_DIR)/mbedtls/library/psa_crypto_ffdh.c $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/ble_061.o: $(SIMPLICITY_SDK_DIR)/mbedtls/library/psa_crypto_hash.c $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/ble_062.o: $(SIMPLICITY_SDK_DIR)/mbedtls/library/psa_crypto_mac.c $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/ble_063.o: $(SIMPLICITY_SDK_DIR)/mbedtls/library/psa_crypto_pake.c $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/ble_064.o: $(SIMPLICITY_SDK_DIR)/mbedtls/library/psa_crypto_rsa.c $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/ble_065.o: $(SIMPLICITY_SDK_DIR)/mbedtls/library/psa_crypto_se.c $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/ble_066.o: $(SIMPLICITY_SDK_DIR)/rail_library/plugin/sl_rail_util_pa_conversions/sl_rail_util_pa_conversions.c $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/ble_067.o: $(SIMPLICITY_SDK_DIR)/rail_library/plugin/sl_rail_util_pa_conversions/sl_rail_util_pa_tables.c $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/ble_068.o: $(SIMPLICITY_SDK_DIR)/platform_core/platform/security/sl_component/sli_crypto/src/sl_crypto_s2.c $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/ble_069.o: $(SIMPLICITY_SDK_DIR)/platform_core/platform/service/interrupt_manager/src/sl_interrupt_manager_cortexm.c $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/ble_070.o: $(SIMPLICITY_SDK_DIR)/platform_core/platform/service/clock_manager/src/sl_clock_manager_hal_s2.c $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/ble_071.o: $(SIMPLICITY_SDK_DIR)/platform_core/platform/service/device_manager/src/sl_device_clock.c $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/ble_072.o: $(SIMPLICITY_SDK_DIR)/platform_core/platform/service/udelay/src/sl_udelay.c $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/ble_073.o: $(SIMPLICITY_SDK_DIR)/platform_core/platform/service/power_manager/src/sleep_loop/sl_power_manager.c $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/ble_074.o: $(SIMPLICITY_SDK_DIR)/platform_core/platform/service/power_manager/src/sleep_loop/sl_power_manager_debug.c $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/ble_075.o: $(SIMPLICITY_SDK_DIR)/mbedtls/library/constant_time.c $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/ble_076.o: $(SIMPLICITY_SDK_DIR)/mbedtls/library/memory_buffer_alloc.c $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/ble_077.o: $(SIMPLICITY_SDK_DIR)/mbedtls/library/platform.c $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/ble_078.o: $(SIMPLICITY_SDK_DIR)/mbedtls/library/platform_util.c $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/ble_079.o: $(SIMPLICITY_SDK_DIR)/mbedtls/library/psa_util.c $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/ble_080.o: $(SIMPLICITY_SDK_DIR)/mbedtls/library/threading.c $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/ble_081.o: $(SIMPLICITY_SDK_DIR)/platform_core/platform/security/sl_component/sl_mbedtls_support/src/sl_mbedtls.c $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/ble_082.o: $(SIMPLICITY_SDK_DIR)/mbedtls/library/psa_crypto_client.c $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/ble_083.o: $(SIMPLICITY_SDK_DIR)/platform_core/platform/security/sl_component/sl_psa_driver/src/sli_psa_driver_init.c $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/ble_084.o: $(SIMPLICITY_SDK_DIR)/platform_core/platform/security/sl_component/sl_psa_driver/src/sli_psa_driver_common.c $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/ble_085.o: $(SIMPLICITY_SDK_DIR)/platform_core/platform/security/sl_component/sl_psa_driver/src/sli_se_version_dependencies.c $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/ble_086.o: $(SIMPLICITY_SDK_DIR)/platform_core/platform/service/device_manager/clocks/sl_device_clock_efr32$(GECKO2_RADIO).c $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/ble_087.o: $(SIMPLICITY_SDK_DIR)/mbedtls/library/sha3.c $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/ble_088.o: $(SIMPLICITY_SDK_DIR)/platform_core/platform/service/device_manager/src/sl_device_dma.c $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/ble_089.o: $(SIMPLICITY_SDK_DIR)/platform_core/platform/service/device_manager/dma/sl_device_dma_s2.c $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/ble_090.o: $(SIMPLICITY_SDK_DIR)/platform_core/platform/service/device_manager/src/sl_device_peripheral.c $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/ble_091.o: $(SIMPLICITY_SDK_DIR)/platform_core/platform/service/device_manager/devices/sl_device_peripheral_hal_efr32$(GECKO2_RADIO).c $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/ble_092.o: $(SIMPLICITY_SDK_DIR)/platform_core/platform/peripheral/src/sl_hal_sysrtc_subsystem.c $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/ble_093.o: $(SIMPLICITY_SDK_DIR)/platform_core/platform/peripheral/src/sl_hal_sysrtc.c $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/ble_094.o: $(SIMPLICITY_SDK_DIR)/platform_core/platform/security/sl_component/sl_psa_driver/src/sli_se_driver_aead.c $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/ble_095.o: $(SIMPLICITY_SDK_DIR)/platform_core/platform/security/sl_component/sl_psa_driver/src/sli_se_driver_builtin_keys.c $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/ble_096.o: $(SIMPLICITY_SDK_DIR)/platform_core/platform/security/sl_component/sl_psa_driver/src/sli_se_driver_cipher.c $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/ble_097.o: $(SIMPLICITY_SDK_DIR)/platform_core/platform/security/sl_component/sl_psa_driver/src/sli_se_driver_key_derivation.c $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/ble_098.o: $(SIMPLICITY_SDK_DIR)/platform_core/platform/security/sl_component/sl_psa_driver/src/sli_se_driver_key_management.c $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/ble_099.o: $(SIMPLICITY_SDK_DIR)/platform_core/platform/security/sl_component/sl_psa_driver/src/sli_se_driver_mac.c $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/ble_100.o: $(SIMPLICITY_SDK_DIR)/platform_core/platform/security/sl_component/sl_psa_driver/src/sli_se_driver_signature.c $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/ble_101.o: $(SIMPLICITY_SDK_DIR)/platform_core/platform/security/sl_component/sl_psa_driver/src/sli_se_opaque_driver_aead.c $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/ble_102.o: $(SIMPLICITY_SDK_DIR)/platform_core/platform/security/sl_component/sl_psa_driver/src/sli_se_opaque_driver_cipher.c $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/ble_103.o: $(SIMPLICITY_SDK_DIR)/platform_core/platform/security/sl_component/sl_psa_driver/src/sli_se_opaque_driver_mac.c $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/ble_104.o: $(SIMPLICITY_SDK_DIR)/platform_core/platform/security/sl_component/sl_psa_driver/src/sli_se_opaque_key_derivation.c $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/ble_105.o: $(SIMPLICITY_SDK_DIR)/platform_core/platform/security/sl_component/sl_psa_driver/src/sli_se_transparent_driver_aead.c $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/ble_106.o: $(SIMPLICITY_SDK_DIR)/platform_core/platform/security/sl_component/sl_psa_driver/src/sli_se_transparent_driver_cipher.c $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/ble_107.o: $(SIMPLICITY_SDK_DIR)/platform_core/platform/security/sl_component/sl_psa_driver/src/sli_se_transparent_driver_hash.c $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/ble_108.o: $(SIMPLICITY_SDK_DIR)/platform_core/platform/security/sl_component/sl_psa_driver/src/sli_se_transparent_driver_mac.c $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/ble_109.o: $(SIMPLICITY_SDK_DIR)/platform_core/platform/security/sl_component/sl_psa_driver/src/sli_se_transparent_key_derivation.c $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/ble_110.o: $(SIMPLICITY_SDK_DIR)/platform_core/platform/security/sl_component/se_manager/src/sl_se_manager.c $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/ble_111.o: $(SIMPLICITY_SDK_DIR)/platform_core/platform/security/sl_component/se_manager/src/sl_se_manager_util.c $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/ble_112.o: $(SIMPLICITY_SDK_DIR)/platform_core/platform/security/sl_component/se_manager/src/sl_se_manager_attestation.c $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/ble_113.o: $(SIMPLICITY_SDK_DIR)/platform_core/platform/security/sl_component/se_manager/src/sl_se_manager_cipher.c $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/ble_114.o: $(SIMPLICITY_SDK_DIR)/platform_core/platform/security/sl_component/se_manager/src/sl_se_manager_entropy.c $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/ble_115.o: $(SIMPLICITY_SDK_DIR)/platform_core/platform/security/sl_component/se_manager/src/sl_se_manager_hash.c $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/ble_116.o: $(SIMPLICITY_SDK_DIR)/platform_core/platform/security/sl_component/se_manager/src/sl_se_manager_key_derivation.c $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/ble_117.o: $(SIMPLICITY_SDK_DIR)/platform_core/platform/security/sl_component/se_manager/src/sl_se_manager_key_handling.c $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/ble_118.o: $(SIMPLICITY_SDK_DIR)/platform_core/platform/security/sl_component/se_manager/src/sl_se_manager_signature.c $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/ble_119.o: $(SIMPLICITY_SDK_DIR)/platform_core/platform/security/sl_component/se_manager/src/sli_se_manager_mailbox.c $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/ble_120.o: $(SIMPLICITY_SDK_DIR)/platform_core/platform/service/sleeptimer/src/sl_sleeptimer_hal_sysrtc.c $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/ble_121.o: $(SIMPLICITY_SDK_DIR)/platform_core/platform/security/sl_component/sl_protocol_crypto/src/sli_protocol_crypto_radioaes.c $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/ble_122.o: $(SIMPLICITY_SDK_DIR)/platform_core/platform/security/sl_component/sl_protocol_crypto/src/sli_radioaes_management.c $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/ble_s_000.o: $(SIMPLICITY_SDK_DIR)/platform_core/platform/service/udelay/src/sl_udelay_armv6m_gcc.S | $(LIB_DIR)
	@echo "\# as" $(<F)
	$(CC) $(GECKO2_CPU) -c -x assembler-with-cpp $< -o $@

$(LIB_DIR)/sl_bluetooth.c.o: $(GECKO2_LIB)/sisdk/sl_bluetooth.c $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/sl_power_manager_handler.c.o: $(GECKO2_LIB)/sisdk/sl_power_manager_handler.c $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/gpiointerrupt_sl.c.o: $(SIMPLICITY_SDK_DIR)/platform_core/platform/emdrv/gpiointerrupt/src/gpiointerrupt.c $(BLE_CFG) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(BLE_DEFINES) $(BLE_INCLUDES) $(C_INCLUDES) $(C_FLAGS) $< -o $@
