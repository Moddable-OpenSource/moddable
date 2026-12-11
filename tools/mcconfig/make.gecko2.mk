#
# Copyright (c) 2026  Moddable Tech, Inc.
#
#   This file is part of the Moddable SDK Tools.
#
#   The Moddable SDK Tools is free software: you can redistribute it and/or modify
#   it under the terms of the GNU General Public License as published by
#   the Free Software Foundation, either version 3 of the License, or
#   (at your option) any later version.
#
#   The Moddable SDK Tools is distributed in the hope that it will be useful,
#   but WITHOUT ANY WARRANTY; without even the implied warranty of
#   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
#   GNU General Public License for more details.
#
#   You should have received a copy of the GNU General Public License
#   along with the Moddable SDK Tools.  If not, see <http://www.gnu.org/licenses/>.
#

# Series 2. Studio 5 and Gecko SDK stay on the gecko platform.
# Simplicity Studio 6 records the SDK in ~/.silabs/sdks.json and the
# toolchain and Commander in ~/.silabs/tools.json. The conan directory
# name changes when the SDK is reinstalled, so the makefile reads those
# files instead of hard-coding a hash. Override with SIMPLICITY_SDK_DIR,
# GECKO2_GCC, or GECKO_COMMANDER.

ifndef GECKO2_READY
$(error gecko2 subplatform required (e.g. -p gecko2/xg26))
endif

HOST_OS := $(shell uname)

SIMPLICITY_SDK_VERSION ?= 2026.6.2

ifndef SIMPLICITY_SDK_DIR
SIMPLICITY_SDK_DIR := $(shell python3 -c "import json,os; d=json.load(open(os.path.expanduser('~/.silabs/sdks.json'))); print(next(e['path'] for s in d for e in s.get('extensions',[]) if e.get('id')=='simplicity-sdk' and e.get('version')=='$(SIMPLICITY_SDK_VERSION)'))")
endif

ifeq ($(wildcard $(SIMPLICITY_SDK_DIR)/simplicity_sdk.slcs),)
$(error Simplicity SDK $(SIMPLICITY_SDK_VERSION) not found. Install it with Simplicity Studio 6, or set SIMPLICITY_SDK_DIR. Looked at: $(SIMPLICITY_SDK_DIR))
endif

SIMPLICITY_SDK_FOUND := $(shell awk '/^sdk_version:/ {print $$2; exit}' "$(SIMPLICITY_SDK_DIR)/simplicity_sdk.slcs")
ifneq ($(SIMPLICITY_SDK_FOUND),$(SIMPLICITY_SDK_VERSION))
$(error Simplicity SDK $(SIMPLICITY_SDK_VERSION) required, found "$(SIMPLICITY_SDK_FOUND)" at $(SIMPLICITY_SDK_DIR))
endif

GECKO2_PART ?= EFR32MG26B510F3200IM68
GECKO2_FAMILY := $(if $(findstring MG24,$(GECKO2_PART)),MG24,MG26)
GECKO2_FAMILY_LC := $(shell printf '%s' '$(GECKO2_FAMILY)' | tr A-Z a-z)
GECKO2_PART_LC := $(shell printf '%s' '$(GECKO2_PART)' | tr A-Z a-z)
GECKO2_DEVICE_DIR = $(SIMPLICITY_SDK_DIR)/platform_core/platform/Device/SiliconLabs/EFR32$(GECKO2_FAMILY)
GECKO2_HEADER = $(GECKO2_DEVICE_DIR)/Include/$(GECKO2_PART_LC).h

ifeq ($(wildcard $(GECKO2_HEADER)),)
$(error $(GECKO2_PART) device header not found: $(GECKO2_HEADER))
endif
ifeq ($(GECKO2_FAMILY),MG24)
GECKO2_RADIO := xg24
GECKO2_SDID := 215
GECKO2_PA := 20dbm
else
GECKO2_RADIO := xg26
GECKO2_SDID := 225
GECKO2_PA := 10dbm
endif
ifeq ($(GECKO2_BLE),1)
GECKO2_CONTROLLER = $(SIMPLICITY_SDK_DIR)/bluetooth_le_controller/build/gcc/$(GECKO2_RADIO)/release/liblinklayer.a
ifeq ($(wildcard $(GECKO2_CONTROLLER)),)
$(error $(GECKO2_RADIO) Bluetooth controller archive not found: $(GECKO2_CONTROLLER))
endif
endif

ifndef GECKO2_GCC
GECKO2_GCC := $(shell python3 -c "import json,os; d=json.load(open(os.path.expanduser('~/.silabs/tools.json'))); print(d['gcc-arm-none-eabi'][0]['path']+'/bin/arm-none-eabi-gcc')")
endif
ifeq ($(wildcard $(GECKO2_GCC)),)
GECKO2_GCC := $(shell command -v arm-none-eabi-gcc 2>/dev/null)
endif
ifeq ($(wildcard $(GECKO2_GCC)),)
$(error arm-none-eabi-gcc 14.2.rel1 not found. Install it with Simplicity Studio 6, or set GECKO2_GCC.)
endif

CC = $(GECKO2_GCC)
OBJCOPY = $(GECKO2_GCC:gcc=objcopy)
OBJDUMP = $(GECKO2_GCC:gcc=objdump)
NM = $(GECKO2_GCC:gcc=nm)

ifeq ($(HOST_OS),Darwin)
MODDABLE_TOOLS_DIR = $(BUILD_DIR)/bin/mac/release
else
MODDABLE_TOOLS_DIR = $(BUILD_DIR)/bin/lin/release
endif

XSL = $(MODDABLE_TOOLS_DIR)/xsl
MCREZ = $(MODDABLE_TOOLS_DIR)/mcrez
SERIAL2XSBUG = $(MODDABLE_TOOLS_DIR)/serial2xsbug

# Set by the target manifest build section. serial2xsbug reads it from the environment.
ifdef SERIAL2XSBUG_MAXWRITE
export SERIAL2XSBUG_MAXWRITE
endif

XSBUG_HOST ?= localhost
XSBUG_PORT ?= 5002
XSBUG_LOG_PORT ?= 5002

ifndef GECKO_COMMANDER
GECKO_COMMANDER := $(shell python3 -c "import json,os; d=json.load(open(os.path.expanduser('~/.silabs/tools.json'))); print(d['commander'][0]['path']+'/Contents/MacOS/commander')")
endif
ifeq ($(wildcard $(GECKO_COMMANDER)),)
GECKO_COMMANDER := /Applications/Simplicity Studio.app/Contents/Eclipse/developer/adapter_packs/commander/Commander.app/Contents/MacOS/commander
endif
COMMANDER ?= $(GECKO_COMMANDER)

# J-Link VCOM is cu.usbmodem plus the zero-padded serial. The XIAO MG24
# Sense is a Seeed CMSIS-DAP; its console is cu.usbmodem plus that serial.
ifeq ($(GECKO2_DEBUGGER),cmsis-dap)
GECKO2_DAP_SERIAL := $(shell python3 -c 'import subprocess; t=subprocess.check_output(["ioreg","-p","IOUSB","-l","-w","0"], text=True, errors="replace");\
chunks=t.split("+-o ");\
[print(line.split(chr(34))[3]) or exit() for c in chunks if "XIAO MG24" in c for line in c.splitlines() if "USB Serial Number" in line]')
ifndef GECKO_SERIAL
GECKO_SERIAL := $(firstword $(wildcard /dev/cu.usbmodem$(GECKO2_DAP_SERIAL)*))
endif
endif
ifndef GECKO_SERIAL
GECKO_SERIAL := $(firstword $(wildcard /dev/cu.usbmodem000* /dev/cu.usbmodem* /dev/cu.JLink*))
endif

# 494 KB. Leaves about 1 KB above the heap on the largest debug BLE image
# (scan-client). creation.static is 398 KB, so 96 KB of this heap stays free.
GECKO2_HEAP_SIZE ?= 0x7B800
GECKO2_STACK_SIZE ?= 0x2000

GECKO2_BASE = $(BUILD_DIR)/devices/gecko2/base
GECKO2_LIB = $(BUILD_DIR)/devices/gecko2/lib
GECKO2_STARTUP = $(GECKO2_DEVICE_DIR)/Source/startup_efr32$(GECKO2_FAMILY_LC).c
GECKO2_SYSTEM = $(GECKO2_DEVICE_DIR)/Source/system_efr32$(GECKO2_FAMILY_LC).c
GECKO2_LD ?= $(GECKO2_BASE)/efr32mg26b510.ld
ifeq ($(GECKO2_OTA),1)
GECKO2_LD := $(patsubst %.ld,%-ota.ld,$(GECKO2_LD))
endif
GECKO2_EMLIB = $(SIMPLICITY_SDK_DIR)/platform_core/platform/emlib/src
GECKO2_CORE = $(SIMPLICITY_SDK_DIR)/platform_core/platform/common/src/sl_core_cortexm.c

# Cortex-M33 + FPv5, hard float, matching the SiSDK 2026.6 GCC libraries.
# -mcmse lets the MG26 startup mark the SAU all-non-secure. This is one image, not a TrustZone pair.
GECKO2_CPU = \
	-mcpu=cortex-m33 \
	-mthumb \
	-mfpu=fpv5-sp-d16 \
	-mfloat-abi=hard \
	-mcmse

C_INCLUDES = \
	-I$(SIMPLICITY_SDK_DIR)/platform_core/platform/emlib/inc \
	-I$(SIMPLICITY_SDK_DIR)/platform_core/platform/common/inc \
	-I$(SIMPLICITY_SDK_DIR)/platform_core/platform/common/config \
	-I$(SIMPLICITY_SDK_DIR)/cmsis/Core/Include \
	-I$(GECKO2_DEVICE_DIR)/Include \
	-I$(SIMPLICITY_SDK_DIR)/platform_core/platform/emdrv/gpiointerrupt/inc \
	-I$(GECKO2_BASE) \
	-I$(XS_DIR)/includes \
	-I$(XS_DIR)/sources \
	-I$(XS_DIR)/platforms/gecko2 \
	-I$(XS_DIR)/platforms/mc \
	-I$(TMP_DIR) \
	-I$(LIB_DIR) \
	$(DIRECTORIES)

C_DEFINES = \
	-Dgecko2=1 \
	-D$(GECKO2_PART) \
	-DmxUseDefaultSharedChunks=1 \
	-DkCommodettoBitmapFormat=$(COMMODETTOBITMAPFORMAT) \
	-DkPocoRotation=$(POCOROTATION) \
	$(GECKO2_CPU) \
	-std=gnu11 \
	-ffunction-sections \
	-fdata-sections \
	-Wall \
	-Wno-unused-parameter \
	-Wno-missing-field-initializers \
	-Wno-unused-function \
	-Wno-unknown-pragmas

ifeq ($(DEBUG),1)
C_DEFINES += -DmxDebug=1 -g3 -gdwarf-2 -Os -DDEBUG_EFM_USER
else
C_DEFINES += -Os
endif
ifeq ($(INSTRUMENT),1)
# DEBUG_EFM_USER, not DEBUG_EFM: the SDK handler is a silent loop.
# assertEFM in base/assert.c prints file:line on the VCOM UART.
C_DEFINES += -DmxInstrument=1 -DMODINSTRUMENTATION=1 -DDEBUG_EFM_USER
endif

C_FLAGS = -c

LD_FLAGS = \
	$(GECKO2_CPU) \
	-T$(GECKO2_LD) \
	-Wl,--defsym=__HEAP_SIZE=$(GECKO2_HEAP_SIZE) \
	-Wl,--defsym=__STACK_SIZE=$(GECKO2_STACK_SIZE) \
	-Wl,--gc-sections \
	-Wl,-Map,$(BIN_DIR)/xs_gecko2.map \
	--specs=nano.specs \
	--specs=nosys.specs

XS_OBJ = \
	$(TMP_DIR)/xsHost.c.o \
	$(TMP_DIR)/xsHosts.c.o \
	$(TMP_DIR)/xsPlatform.c.o \
	$(LIB_DIR)/xsAll.c.o \
	$(LIB_DIR)/xsAPI.c.o \
	$(LIB_DIR)/xsArguments.c.o \
	$(LIB_DIR)/xsArray.c.o \
	$(LIB_DIR)/xsAtomics.c.o \
	$(LIB_DIR)/xsBigInt.c.o \
	$(LIB_DIR)/xsBoolean.c.o \
	$(LIB_DIR)/xsCode.c.o \
	$(LIB_DIR)/xsCommon.c.o \
	$(LIB_DIR)/xsDataView.c.o \
	$(LIB_DIR)/xsDate.c.o \
	$(TMP_DIR)/xsDebug.c.o \
	$(LIB_DIR)/xsError.c.o \
	$(LIB_DIR)/xsFunction.c.o \
	$(LIB_DIR)/xsGenerator.c.o \
	$(LIB_DIR)/xsGlobal.c.o \
	$(LIB_DIR)/xsJSON.c.o \
	$(LIB_DIR)/xsLexical.c.o \
	$(LIB_DIR)/xsMapSet.c.o \
	$(LIB_DIR)/xsMarshall.c.o \
	$(LIB_DIR)/xsMath.c.o \
	$(LIB_DIR)/xsMemory.c.o \
	$(LIB_DIR)/xsModule.c.o \
	$(LIB_DIR)/xsNumber.c.o \
	$(LIB_DIR)/xsObject.c.o \
	$(LIB_DIR)/xsPromise.c.o \
	$(LIB_DIR)/xsProperty.c.o \
	$(LIB_DIR)/xsProxy.c.o \
	$(LIB_DIR)/xsRegExp.c.o \
	$(LIB_DIR)/xsRun.c.o \
	$(LIB_DIR)/xsScope.c.o \
	$(LIB_DIR)/xsScript.c.o \
	$(LIB_DIR)/xsSourceMap.c.o \
	$(LIB_DIR)/xsString.c.o \
	$(LIB_DIR)/xsSymbol.c.o \
	$(LIB_DIR)/xsSyntaxical.c.o \
	$(LIB_DIR)/xsTree.c.o \
	$(LIB_DIR)/xsType.c.o \
	$(LIB_DIR)/xsdtoa.c.o \
	$(LIB_DIR)/xsmc.c.o \
	$(LIB_DIR)/xsre.c.o

SDK_OBJ = \
	$(LIB_DIR)/startup_gecko2.c.o \
	$(LIB_DIR)/system_gecko2.c.o \
	$(LIB_DIR)/em_cmu.c.o \
	$(LIB_DIR)/em_emu.c.o \
	$(LIB_DIR)/em_gpio.c.o \
	$(LIB_DIR)/em_i2c.c.o \
	$(LIB_DIR)/em_rmu.c.o \
	$(LIB_DIR)/em_system.c.o \
	$(LIB_DIR)/em_usart.c.o \
	$(LIB_DIR)/em_eusart.c.o \
	$(LIB_DIR)/em_ldma.c.o \
	$(LIB_DIR)/em_timer.c.o \
	$(LIB_DIR)/em_iadc.c.o \
	$(LIB_DIR)/em_msc.c.o \
	$(LIB_DIR)/sl_core_cortexm.c.o \
	$(LIB_DIR)/gpiointerrupt.c.o

BASE_OBJ = \
	$(TMP_DIR)/main.c.o \
	$(LIB_DIR)/clock.c.o \
	$(TMP_DIR)/debugger.c.o \
	$(TMP_DIR)/externalFlash.c.o \
	$(LIB_DIR)/geckoRoute.c.o \
	$(LIB_DIR)/assert.c.o \
	$(LIB_DIR)/syscalls.c.o

ifeq ($(GECKO2_OTA),1)
BASE_OBJ += $(LIB_DIR)/ota_stub.c.o
endif

LINK_OBJ = \
	$(SDK_OBJ) \
	$(BASE_OBJ) \
	$(XS_OBJ) \
	$(TMP_DIR)/mc.xs.c.o \
	$(TMP_DIR)/mc.resources.c.o \
	$(OBJECTS)

# Shared $(LIB_DIR) objects are reused by every gecko2 app of this
# configuration. Snapshot the flags before a Bluetooth build adds
# CMSIS_NVIC_VIRTUAL. That define turns NVIC calls in system_efr32mg26.c
# and clock.c into sl_interrupt_manager_*, which a sensor image does not link.
C_DEFINES_LIB := $(C_DEFINES)
C_INCLUDES_LIB := $(C_INCLUDES)

# GECKO2_BLE is set by the ECMA-419 peripheral or central manifest.
# helloworld does not include those, so it stays a digital-only image.
# mcconfig runs make with no goal. A rule above `all` would otherwise become the goal.
.DEFAULT_GOAL := all

# PSA Crypto, in one of two configurations (generated with their headers in $(GECKO2_LIB)/sisdk):
#   psa_crypt.mk: the psa backend of embedded:crypt (GECKO2_PSA, set by $(EMBEDDED)/crypt/psa), with or without Bluetooth
#   psa_ble.mk: the Bluetooth stack's crypto only, the smallest; also embedded:crypt/random alone (GECKO2_PSA_RNG)
# Each builds into its own PSA_LIB_DIR, as do the Bluetooth objects that compile against it.
# Before ble.mk, which builds its objects against the same configuration (PSA_CFG).
ifeq ($(GECKO2_PSA),1)
PSA_CONFIG = crypt
else ifeq ($(GECKO2_BLE),1)
PSA_CONFIG = ble
else ifeq ($(GECKO2_PSA_RNG),1)
PSA_CONFIG = ble
endif
# NVM3: PSA Internal Trusted Storage (persistent keys, the Bluetooth bonding database) and
# embedded:storage/key-value (GECKO2_NVM3, set by its manifest) use the default instance
ifneq ($(PSA_CONFIG)$(GECKO2_NVM3),)
include $(GECKO2_LIB)/sisdk/nvm3.mk
LINK_OBJ += $(NVM3_OBJ)
C_INCLUDES += $(NVM3_INCLUDES)
endif
ifdef PSA_CONFIG
include $(GECKO2_LIB)/sisdk/psa_$(PSA_CONFIG).mk
C_INCLUDES += $(PSA_INCLUDES)
C_DEFINES += $(PSA_DEFINES)
LINK_OBJ += $(PSA_OBJ)
ifneq ($(GECKO2_BLE),1)
LINK_OBJ += $(PSA_SUPPORT_OBJ)
endif
endif
ifeq ($(PSA_CONFIG),crypt)
# the Secure Engine signature driver declines RSA keys so mbedTLS signs them (psa_fixups.c)
LINK_OBJ += $(PSA_LIB_DIR)/psa_fixups.o
LD_FLAGS += -Wl,--wrap=sli_se_transparent_sign_hash -Wl,--wrap=sli_se_transparent_verify_hash
$(PSA_LIB_DIR)/psa_fixups.o: $(GECKO2_LIB)/sisdk/psa_fixups.c $(PSA_CFG) | $(PSA_LIB_DIR)
	@echo "# cc" $(<F)
	$(CC) $(C_DEFINES_LIB) $(PSA_DEFINES) $(PSA_INCLUDES) $(C_INCLUDES_LIB) $(C_FLAGS) $< -o $@
endif

ifeq ($(GECKO2_BLE),1)
BLE_CFG_DIR = $(TMP_DIR)/blecfg
BLE_CFG = \
	$(BLE_CFG_DIR)/sl_bluetooth_config.h \
	$(BLE_CFG_DIR)/sl_bluetooth_connection_config.h \
	$(BLE_CFG_DIR)/sl_bt_dynamic_gattdb_config.h \
	$(GECKO2_LIB)/sisdk/sl_component_catalog.h \
	$(GECKO2_LIB)/sisdk/nvm3/nvm3_default_config.h \
	$(PSA_CFG)

$(BLE_CFG_DIR):
	mkdir -p $(BLE_CFG_DIR)

# Stack buffer memory. With the SDK's 3150 the pool is 2553 bytes, and about
# 1650 are free once a central is connected. Four back-to-back notifications
# (MTU 247) then exhaust it while JavaScript handles the first, and the stack
# discards one (system_resource_exhausted). 8192 gives a 6693 byte pool.
GECKO2_BT_BUFFER_SIZE ?= 8192

$(BLE_CFG_DIR)/sl_bluetooth_config.h: $(SIMPLICITY_SDK_DIR)/bluetooth_le_host/config/sl_bluetooth_config.h | $(BLE_CFG_DIR)
	sed -e 's/SL_BT_CONFIG_SET_CUSTOM_ADDRESS_FROM_NVM3  (1)/SL_BT_CONFIG_SET_CUSTOM_ADDRESS_FROM_NVM3  (0)/' \
		-e 's/SL_BT_CONFIG_MAX_TX_POWER     (80)/SL_BT_CONFIG_MAX_TX_POWER     (100)/' \
		-e 's/SL_BT_CONFIG_BUFFER_SIZE    (3150)/SL_BT_CONFIG_BUFFER_SIZE    ($(GECKO2_BT_BUFFER_SIZE))/' $< > $@

$(BLE_CFG_DIR)/sl_bluetooth_connection_config.h: $(SIMPLICITY_SDK_DIR)/bluetooth_le_controller/config/sl_bluetooth_connection_config.h | $(BLE_CFG_DIR)
	sed -e 's/SL_BT_CONFIG_MAX_CONNECTIONS     (4)/SL_BT_CONFIG_MAX_CONNECTIONS     (1)/' $< > $@

$(BLE_CFG_DIR)/sl_bt_dynamic_gattdb_config.h: $(SIMPLICITY_SDK_DIR)/bluetooth_le_host/config/sl_bt_dynamic_gattdb_config.h | $(BLE_CFG_DIR)
	sed -e 's/SL_BT_GATTDB_INCLUDE_STATIC_DATABASE     (1)/SL_BT_GATTDB_INCLUDE_STATIC_DATABASE     (0)/' \
		-e 's/SL_BT_GATTDB_ENABLE_GATT_CACHING        (1)/SL_BT_GATTDB_ENABLE_GATT_CACHING        (0)/' $< > $@

include $(GECKO2_LIB)/sisdk/ble.mk
C_INCLUDES := $(BLE_INCLUDES) $(C_INCLUDES)
C_DEFINES += $(BLE_DEFINES)
LINK_OBJ += $(BLE_OBJ)
# sl_gpio.c owns GPIO_EVEN/ODD_IRQHandler. The SDK gpiointerrupt registers
# through sl_gpio. The local gpiointerrupt.c is the digital-only image.
LINK_OBJ := $(filter-out $(LIB_DIR)/gpiointerrupt.c.o,$(LINK_OBJ))

# sl_bluetooth.c is shared by every BLE app of this target. The antenna
# choice comes from defines.ble, so this object is built per application.
LINK_OBJ += $(TMP_DIR)/antenna.c.o

$(TMP_DIR)/antenna.c.o: $(GECKO2_BASE)/antenna.c $(TMP_DIR)/mc.defines.h | $(TMP_DIR)
	@echo "# cc" $(<F)
	$(CC) $(C_DEFINES) $(C_INCLUDES) $(C_FLAGS) $< -o $@
else
BLE_LINK =
endif

# miniz packs several statements on one line. GCC 14 reports that as
# misleading indentation. The source is third-party.
$(TMP_DIR)/miniz.c.o $(TMP_DIR)/inflate.c.o $(TMP_DIR)/deflate.c.o: C_FLAGS += -Wno-misleading-indentation

# The XIAO SAMD11 forwards the console only while DTR is asserted.
# serial2xsbug leaves DTR clear unless -dtr is passed.
ifeq ($(GECKO2_DEBUGGER),cmsis-dap)
GECKO2_SERIAL_FLAGS = -dtr -rts
else
GECKO2_SERIAL_FLAGS =
endif

# Only the instance on this board's port, so other boards can share one xsdb session.
KILL_SERIAL2XSBUG = $(shell pkill -f "serial2xsbug $(GECKO_SERIAL)" >/dev/null 2>&1 || true)

CONNECT_XSBUG =
START_XSBUG =
ifeq ($(DEBUG),1)
ifeq ($(GECKO_SERIAL),)
CONNECT_XSBUG = @echo "\# No board serial port. Set GECKO_SERIAL to the VCOM device (cu.usbmodem or cu.JLink)."
else ifeq ("$(XSBUG_LAUNCH)","log")
CONNECT_XSBUG = @echo "\# Connect xsdb @ $(GECKO_SERIAL)" ; export XSBUG_LOG_PORT=$(XSBUG_LOG_PORT) ; export XSBUG_PORT=$(XSBUG_PORT) ; export XSBUG_HOST=$(XSBUG_HOST) ; export XSBUG_PROJECT=$(MAIN_DIR) ; cd $(MODDABLE)/tools/xsbug-log && node xsbug-log $(SERIAL2XSBUG) $(GECKO_SERIAL) 115200 8N1 $(GECKO2_SERIAL_FLAGS)
else ifneq ("$(XSBUG_LAUNCH)","none")
CONNECT_XSBUG = @echo "\# Connect xsbug @ $(GECKO_SERIAL)" ; export XSBUG_PORT=$(XSBUG_PORT) ; export XSBUG_HOST=$(XSBUG_HOST) ; $(SERIAL2XSBUG) $(GECKO_SERIAL) 115200 8N1 $(GECKO2_SERIAL_FLAGS)
ifeq ("$(XSBUG_LAUNCH)","app")
ifeq ($(HOST_OS),Darwin)
START_XSBUG = open -a $(MODDABLE_TOOLS_DIR)/xsbug.app -g
else
START_XSBUG = $(shell nohup $(MODDABLE_TOOLS_DIR)/xsbug > /dev/null 2>&1 &)
endif
endif
endif
endif

ifeq ($(DEBUG),)
ifeq ($(INSTRUMENT),1)
ifeq ($(GECKO_SERIAL),)
CONNECT_XSBUG = @echo "\# No board serial port. Instrument text is 115200 8N1 on the VCOM."
else
CONNECT_XSBUG = @echo "\# VCOM text console @ $(GECKO_SERIAL) 115200 8N1"
endif
endif
endif

.PHONY: all deploy build xsbug clean
.SUFFIXES:

all: $(BIN_DIR)/xs_gecko2.hex
	$(KILL_SERIAL2XSBUG)
	$(START_XSBUG)
	$(DO_FLASH)
	$(CONNECT_XSBUG)

deploy: $(BIN_DIR)/xs_gecko2.hex
	$(KILL_SERIAL2XSBUG)
	$(DO_FLASH)

build: $(BIN_DIR)/xs_gecko2.hex
	@echo "# Target built: $(BIN_DIR)/xs_gecko2.hex"

xsbug:
	$(KILL_SERIAL2XSBUG)
	$(START_XSBUG)
	$(CONNECT_XSBUG)

ifeq ($(GECKO2_DEBUGGER),cmsis-dap)
OPENOCD ?= openocd
DO_FLASH = @command -v "$(OPENOCD)" >/dev/null 2>&1 || (echo "openocd not found. The XIAO MG24 Sense flashes through its CMSIS-DAP." && exit 1) ; \
	"$(OPENOCD)" -f interface/cmsis-dap.cfg $(if $(GECKO2_DAP_SERIAL),-c "adapter serial $(GECKO2_DAP_SERIAL)",) -c "transport select swd" -f target/silabs/xg24.cfg -c "program \"$(BIN_DIR)/xs_gecko2.hex\" verify reset exit"
else
DO_FLASH = @test -x "$(COMMANDER)" || (echo "commander not found at $(COMMANDER)" && exit 1) ; "$(COMMANDER)" flash "$(BIN_DIR)/xs_gecko2.hex" --device $(GECKO2_PART)
endif

clean:
	@echo "# Clean project"
	-rm -rf $(BIN_DIR) $(TMP_DIR) $(LIB_DIR)

# Sizes from the linker script's symbols, so they follow GECKO2_LD. Each
# region is listed in address order. Flash: the image, unused, then the
# reserved pages at the top (xs_test, littlefs storage, key-value). RAM:
# .data and .bss, the heap, unused, then the main stack at the top.
MEM_USAGE = \
  'while (<>) { $$s{$$2} = hex($$1) if /^([0-9a-fA-F]+) \S (\w+)/; } \
	$$fi = $$s{__zero_table_end__} - $$s{__Vectors}; \
	$$fa = $$s{_XSTEST_start} - $$s{__Vectors}; \
	print "\# Memory usage\n"; \
	printf("\#  Flash:     %7d bytes\n", $$s{__FlashTop} - $$s{__Vectors}); \
	printf("\#   image     %7d bytes (%d%% of %d available)\n", $$fi, 100 * $$fi / $$fa, $$fa); \
	printf("\#   unused    %7d bytes\n", $$fa - $$fi); \
	printf("\#   xs_test   %7d bytes\n", $$s{_STORAGE_start} - $$s{_XSTEST_start}); \
	printf("\#   storage   %7d bytes\n", $$s{_MODPREF_start} - $$s{_STORAGE_start}); \
	printf("\#   key-value %7d bytes\n", $$s{__FlashTop} - $$s{_MODPREF_start}); \
	printf("\#  RAM:       %7d bytes\n", $$s{__StackTop} - $$s{__data_start__}); \
	printf("\#   static    %7d bytes (.data, .bss)\n", $$s{__bss_end__} - $$s{__data_start__}); \
	printf("\#   heap      %7d bytes\n", $$s{__HeapLimit} - $$s{__HeapBase}); \
	printf("\#   unused    %7d bytes\n", $$s{__StackLimit} - $$s{__HeapLimit}); \
	printf("\#   stack     %7d bytes\n", $$s{__StackTop} - $$s{__StackLimit});'

$(BIN_DIR)/xs_gecko2.hex: $(BIN_DIR)/xs_gecko2.elf
	@$(NM) $< | perl -e $(MEM_USAGE)
	@echo "#  Link map: $(BIN_DIR)/xs_gecko2.map"
	@echo "# objcopy" $@
	$(OBJCOPY) -O ihex $< $@

$(BIN_DIR)/xs_gecko2.elf: $(LINK_OBJ) | $(BIN_DIR)
	@echo "# link" $@
	$(CC) $(LD_FLAGS) -o $@ $(LINK_OBJ) $(BLE_LINK) -lgcc -lc -lm -lnosys
	$(OBJDUMP) -h $@ > $(BIN_DIR)/xs_gecko2.dis
	$(OBJDUMP) -d $@ >> $(BIN_DIR)/xs_gecko2.dis

$(BIN_DIR):
	mkdir -p $(BIN_DIR)

$(LIB_DIR):
	mkdir -p $(LIB_DIR)

$(TMP_DIR):
	mkdir -p $(TMP_DIR)

$(LIB_DIR)/startup_gecko2.c.o: $(GECKO2_STARTUP) | $(LIB_DIR)
	@echo "# cc" $(<F)
	$(CC) $(C_DEFINES_LIB) -DSL_LEGACY_LINKER $(C_INCLUDES_LIB) $(C_FLAGS) $< -o $@

$(LIB_DIR)/system_gecko2.c.o: $(GECKO2_SYSTEM) | $(LIB_DIR)
	@echo "# cc" $(<F)
	$(CC) $(C_DEFINES_LIB) $(C_INCLUDES_LIB) $(C_FLAGS) $< -o $@

$(LIB_DIR)/em_%.c.o: $(GECKO2_EMLIB)/em_%.c | $(LIB_DIR)
	@echo "# cc" $(<F)
	$(CC) $(C_DEFINES_LIB) $(C_INCLUDES_LIB) $(C_FLAGS) $< -o $@

$(LIB_DIR)/sl_core_cortexm.c.o: $(GECKO2_CORE) | $(LIB_DIR)
	@echo "# cc" $(<F)
	$(CC) $(C_DEFINES_LIB) $(C_INCLUDES_LIB) $(C_FLAGS) $< -o $@

# The stub runs before the application is copied into RAM and must not
# call into slot A. -ffreestanding keeps memcpy and friends out of it.
$(LIB_DIR)/ota_stub.c.o: $(GECKO2_BASE)/ota_stub.c | $(LIB_DIR)
	@echo "# cc" $(<F)
	$(CC) $(C_DEFINES_LIB) $(C_INCLUDES_LIB) $(C_FLAGS) -ffreestanding -fno-builtin $< -o $@

$(LIB_DIR)/%.c.o: $(GECKO2_BASE)/%.c | $(LIB_DIR)
	@echo "# cc" $(<F)
	$(CC) $(C_DEFINES_LIB) $(C_INCLUDES_LIB) $(C_FLAGS) $< -o $@

# Date calls c_gettimeofday and c_localtime. Those are macros in xsHost.h.
XS_HEADERS = \
	$(XS_DIR)/platforms/gecko2/xsPlatform.h \
	$(XS_DIR)/platforms/gecko2/xsHost.h

$(LIB_DIR)/xsBigInt.c.o: $(XS_DIR)/sources/xsBigInt.c $(XS_HEADERS) | $(LIB_DIR)
	@echo "# cc" $(<F)
	$(CC) -Wno-incompatible-pointer-types $(C_DEFINES_LIB) $(C_INCLUDES_LIB) $(C_FLAGS) $< -o $@

$(LIB_DIR)/xs%.c.o: $(XS_DIR)/sources/xs%.c $(XS_HEADERS) | $(LIB_DIR)
	@echo "# cc" $(<F)
	$(CC) $(C_DEFINES_LIB) $(C_INCLUDES_LIB) $(C_FLAGS) $< -o $@

# xsDebug.c builds the xsbug test hooks when mc.defines.h sets MODDEF_XS_TEST, so it is per application.
$(TMP_DIR)/xsDebug.c.o: $(XS_DIR)/sources/xsDebug.c $(XS_HEADERS) $(TMP_DIR)/mc.defines.h | $(TMP_DIR)
	@echo "# cc" $(<F)
	$(CC) $(C_DEFINES_LIB) $(C_INCLUDES_LIB) $(C_FLAGS) $< -o $@

$(TMP_DIR)/xsHost.c.o: $(XS_DIR)/platforms/gecko2/xsHost.c $(XS_HEADERS) $(TMP_DIR)/mc.defines.h | $(TMP_DIR)
	@echo "# cc" $(<F)
	$(CC) $(C_DEFINES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(TMP_DIR)/xsHosts.c.o: $(XS_DIR)/platforms/mc/xsHosts.c $(XS_HEADERS) $(TMP_DIR)/mc.defines.h | $(TMP_DIR)
	@echo "# cc" $(<F)
	$(CC) $(C_DEFINES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(TMP_DIR)/xsPlatform.c.o: $(XS_DIR)/platforms/gecko2/xsPlatform.c $(XS_HEADERS) $(TMP_DIR)/mc.defines.h | $(TMP_DIR)
	@echo "# cc" $(<F)
	$(CC) $(C_DEFINES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(TMP_DIR)/main.c.o: $(GECKO2_BASE)/main.c $(TMP_DIR)/mc.defines.h | $(TMP_DIR)
	@echo "# cc" $(<F)
	$(CC) $(C_DEFINES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(TMP_DIR)/debugger.c.o: $(GECKO2_BASE)/debugger.c $(TMP_DIR)/mc.defines.h | $(TMP_DIR)
	@echo "# cc" $(<F)
	$(CC) $(C_DEFINES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(TMP_DIR)/externalFlash.c.o: $(GECKO2_BASE)/externalFlash.c $(TMP_DIR)/mc.defines.h | $(TMP_DIR)
	@echo "# cc" $(<F)
	$(CC) $(C_DEFINES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(TMP_DIR)/mc.xs.c: $(MODULES) $(MANIFEST)
	@echo "# xsl modules"
	$(XSL) -b $(MODULES_DIR) -o $(TMP_DIR) $(PRELOADS) $(STRIPS) $(CREATION) $(MODULES)

$(TMP_DIR)/mc.xs.c.o: $(TMP_DIR)/mc.xs.c
	@echo "# cc" $(<F)
	$(CC) $(C_DEFINES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(TMP_DIR)/mc.resources.c: $(DATA) $(RESOURCES) $(MANIFEST)
	@echo "# mcrez resources"
	$(MCREZ) $(DATA) $(RESOURCES) -o $(TMP_DIR) -p gecko2 -r mc.resources.c

$(TMP_DIR)/mc.resources.c.o: $(TMP_DIR)/mc.resources.c
	@echo "# cc" $(<F)
	$(CC) $(C_DEFINES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

ifneq ($(VERBOSE),1)
MAKEFLAGS += --silent
endif
