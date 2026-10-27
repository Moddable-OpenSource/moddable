#
# Copyright (c) 2016-2026  Moddable Tech, Inc.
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

# Pin skeletons parse-fail before any recipe, so they cannot emit an image for another part.
ifdef GECKO_SKELETON
$(error gecko/$(GECKO_SKELETON) is a pin skeleton only. The command-line images are gecko/mighty, gecko/thunderboard2, and gecko/blue)
endif
ifndef GECKO_READY
$(error gecko subplatform required (e.g. -p gecko/mighty))
endif

HOST_OS := $(shell uname)

GECKO_SDK_DIR ?= $(HOME)/SimplicityStudio/SDKs/gecko_sdk
GECKO_PART ?= EFR32MG12P332F1024GL125

ifeq ($(wildcard $(GECKO_SDK_DIR)/gecko_sdk.slcs),)
$(error Gecko SDK not found at $$GECKO_SDK_DIR: $(GECKO_SDK_DIR). Install Simplicity Studio 5 and Gecko SDK 4.4.x.)
endif

GECKO_SDK_VERSION := $(shell awk -F'"' '/sdk_version:/ {print $$2; exit}' "$(GECKO_SDK_DIR)/gecko_sdk.slcs")
ifeq ($(filter 4.4.%,$(GECKO_SDK_VERSION)),)
$(error Gecko SDK 4.4.x required, found "$(GECKO_SDK_VERSION)" at $(GECKO_SDK_DIR))
endif

ifeq ($(GECKO_GCC),)
GECKO_GCC := $(shell command -v arm-none-eabi-gcc 2>/dev/null)
endif
ifeq ($(GECKO_GCC),)
ifneq ($(wildcard /opt/homebrew/bin/arm-none-eabi-gcc),)
GECKO_GCC := /opt/homebrew/bin/arm-none-eabi-gcc
endif
endif
ifeq ($(GECKO_GCC),)
ifneq ($(wildcard /usr/local/bin/arm-none-eabi-gcc),)
GECKO_GCC := /usr/local/bin/arm-none-eabi-gcc
endif
endif
ifeq ($(GECKO_GCC),)
$(error arm-none-eabi-gcc not found. Install the GNU Arm embedded toolchain and put it on PATH.)
endif

CC = $(GECKO_GCC)
OBJCOPY = $(GECKO_GCC:gcc=objcopy)
OBJDUMP = $(GECKO_GCC:gcc=objdump)

ifeq ($(HOST_OS),Darwin)
MODDABLE_TOOLS_DIR = $(BUILD_DIR)/bin/mac/release
else
MODDABLE_TOOLS_DIR = $(BUILD_DIR)/bin/lin/release
endif

XSL = $(MODDABLE_TOOLS_DIR)/xsl
MCREZ = $(MODDABLE_TOOLS_DIR)/mcrez
SERIAL2XSBUG = $(MODDABLE_TOOLS_DIR)/serial2xsbug

XSBUG_HOST ?= localhost
XSBUG_PORT ?= 5002
XSBUG_LOG_PORT ?= 5002

GECKO_COMMANDER ?= /Applications/Simplicity Studio.app/Contents/Eclipse/developer/adapter_packs/commander/Commander.app/Contents/MacOS/commander
COMMANDER ?= $(GECKO_COMMANDER)

# WSTK VCOM is cu.usbmodem plus the zero-padded J-Link serial. Prefer that over other usbmodem devices.
GECKO_SERIAL ?= $(firstword $(wildcard /dev/cu.usbmodem000* /dev/cu.usbmodem* /dev/cu.JLink*))

# MG12 is the default. Blue Gecko sets GECKO_DEVICE and the file names in its manifest.
GECKO_DEVICE ?= EFR32MG12P
GECKO_LD_NAME ?= efr32mg12p.ld
GECKO_STARTUP_NAME ?= startup_efr32mg12p.S
GECKO_SYSTEM_NAME ?= system_efr32mg12p.c
GECKO_HEAP_SIZE ?= 0x30000
GECKO_STACK_SIZE ?= 0x2000

GECKO_BASE = $(BUILD_DIR)/devices/gecko/base
GECKO_DEVICE_DIR = $(GECKO_SDK_DIR)/platform/Device/SiliconLabs/$(GECKO_DEVICE)
GECKO_LD = $(GECKO_DEVICE_DIR)/Source/GCC/$(GECKO_LD_NAME)
GECKO_STARTUP = $(GECKO_DEVICE_DIR)/Source/GCC/$(GECKO_STARTUP_NAME)
GECKO_SYSTEM = $(GECKO_DEVICE_DIR)/Source/$(GECKO_SYSTEM_NAME)
GECKO_EMLIB = $(GECKO_SDK_DIR)/platform/emlib/src
GECKO_GPIOINT = $(GECKO_SDK_DIR)/platform/emdrv/gpiointerrupt/src/gpiointerrupt.c

C_INCLUDES = \
	-I$(GECKO_SDK_DIR)/platform/emlib/inc \
	-I$(GECKO_SDK_DIR)/platform/common/inc \
	-I$(GECKO_SDK_DIR)/platform/CMSIS/Core/Include \
	-I$(GECKO_DEVICE_DIR)/Include \
	-I$(GECKO_SDK_DIR)/platform/emdrv/gpiointerrupt/inc \
	-I$(GECKO_BASE) \
	-I$(XS_DIR)/includes \
	-I$(XS_DIR)/sources \
	-I$(XS_DIR)/platforms/gecko \
	-I$(XS_DIR)/platforms/mc \
	-I$(TMP_DIR) \
	-I$(LIB_DIR) \
	$(DIRECTORIES)

C_DEFINES = \
	-Dgecko=1 \
	-D$(GECKO_PART) \
	-DmxUseDefaultSharedChunks=1 \
	-std=gnu11 \
	-mcpu=cortex-m4 \
	-mthumb \
	-mfpu=fpv4-sp-d16 \
	-mfloat-abi=softfp \
	-ffunction-sections \
	-fdata-sections \
	-Wall \
	-Wno-unused-parameter \
	-Wno-missing-field-initializers \
	-Wno-unused-function

ifeq ($(DEBUG),1)
C_DEFINES += -DmxDebug=1 -g3 -gdwarf-2 -Os
else
C_DEFINES += -Os
endif
ifeq ($(INSTRUMENT),1)
C_DEFINES += -DmxInstrument=1 -DMODINSTRUMENTATION=1
endif

C_FLAGS = -c

# creation.static is malloc'd from this heap. MG12 uses 192KB for a 128KB block.
# Blue Gecko sets a smaller heap and static block in its manifest.
ASM_FLAGS = \
	-x assembler-with-cpp \
	-mcpu=cortex-m4 \
	-mthumb \
	-mfpu=fpv4-sp-d16 \
	-mfloat-abi=softfp \
	-D__STACK_SIZE=$(GECKO_STACK_SIZE) \
	-D__HEAP_SIZE=$(GECKO_HEAP_SIZE) \
	-D$(GECKO_PART)

LD_FLAGS = \
	-mcpu=cortex-m4 \
	-mthumb \
	-mfpu=fpv4-sp-d16 \
	-mfloat-abi=softfp \
	-T$(GECKO_LD) \
	-Wl,--gc-sections \
	-Wl,-Map,$(BIN_DIR)/xs_gecko.map \
	--specs=nano.specs \
	--specs=nosys.specs

XS_OBJ = \
	$(LIB_DIR)/xsHost.c.o \
	$(LIB_DIR)/xsPlatform.c.o \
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
	$(LIB_DIR)/xsDebug.c.o \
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

GECKO_STARTUP_OBJ = $(LIB_DIR)/$(GECKO_STARTUP_NAME).o
GECKO_SYSTEM_OBJ = $(LIB_DIR)/$(GECKO_SYSTEM_NAME).o

SDK_OBJ = \
	$(GECKO_STARTUP_OBJ) \
	$(GECKO_SYSTEM_OBJ) \
	$(LIB_DIR)/em_cmu.c.o \
	$(LIB_DIR)/em_core.c.o \
	$(LIB_DIR)/em_emu.c.o \
	$(LIB_DIR)/em_gpio.c.o \
	$(LIB_DIR)/em_rmu.c.o \
	$(LIB_DIR)/em_system.c.o \
	$(LIB_DIR)/em_usart.c.o \
	$(LIB_DIR)/em_i2c.c.o \
	$(LIB_DIR)/em_adc.c.o \
	$(LIB_DIR)/em_timer.c.o \
	$(LIB_DIR)/gpiointerrupt.c.o

BASE_OBJ = \
	$(LIB_DIR)/main.c.o \
	$(LIB_DIR)/clock.c.o \
	$(LIB_DIR)/debugger.c.o \
	$(LIB_DIR)/geckoRoute.c.o

LINK_OBJ = \
	$(SDK_OBJ) \
	$(BASE_OBJ) \
	$(XS_OBJ) \
	$(TMP_DIR)/mc.xs.c.o \
	$(TMP_DIR)/mc.resources.c.o \
	$(OBJECTS)

KILL_SERIAL2XSBUG = $(shell pkill -f serial2xsbug >/dev/null 2>&1 || true)

CONNECT_XSBUG =
START_XSBUG =
ifeq ($(DEBUG),1)
ifeq ($(GECKO_SERIAL),)
CONNECT_XSBUG = @echo "\# No WSTK serial port. Set GECKO_SERIAL to the VCOM device (cu.usbmodem or cu.JLink)."
else ifeq ("$(XSBUG_LAUNCH)","log")
CONNECT_XSBUG = @echo "\# Connect xsdb @ $(GECKO_SERIAL)" ; export XSBUG_LOG_PORT=$(XSBUG_LOG_PORT) ; export XSBUG_PORT=$(XSBUG_PORT) ; export XSBUG_HOST=$(XSBUG_HOST) ; export XSBUG_PROJECT=$(MAIN_DIR) ; cd $(MODDABLE)/tools/xsbug-log && node xsbug-log $(SERIAL2XSBUG) $(GECKO_SERIAL) 115200 8N1
else ifneq ("$(XSBUG_LAUNCH)","none")
CONNECT_XSBUG = @echo "\# Connect xsbug @ $(GECKO_SERIAL)" ; export XSBUG_PORT=$(XSBUG_PORT) ; export XSBUG_HOST=$(XSBUG_HOST) ; $(SERIAL2XSBUG) $(GECKO_SERIAL) 115200 8N1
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
CONNECT_XSBUG = @echo "\# No WSTK serial port. Instrument text is 115200 8N1 on the VCOM."
else
CONNECT_XSBUG = @echo "\# VCOM text console @ $(GECKO_SERIAL) 115200 8N1"
endif
endif
endif

.PHONY: all deploy build xsbug clean
.SUFFIXES:

all: $(BIN_DIR)/xs_gecko.hex
	$(KILL_SERIAL2XSBUG)
	$(START_XSBUG)
	$(DO_FLASH)
	$(CONNECT_XSBUG)

deploy: $(BIN_DIR)/xs_gecko.hex
	$(KILL_SERIAL2XSBUG)
	$(DO_FLASH)

build: $(BIN_DIR)/xs_gecko.hex
	@echo "\# Target built: $(BIN_DIR)/xs_gecko.hex"

xsbug:
	$(KILL_SERIAL2XSBUG)
	$(START_XSBUG)
	$(CONNECT_XSBUG)

DO_FLASH = @test -x "$(COMMANDER)" || (echo "commander not found at $(COMMANDER)" && exit 1) ; "$(COMMANDER)" flash "$(BIN_DIR)/xs_gecko.hex" --device $(GECKO_PART)

clean:
	@echo "\# Clean project"
	-rm -rf $(BIN_DIR) $(TMP_DIR) $(LIB_DIR)

$(BIN_DIR)/xs_gecko.hex: $(BIN_DIR)/xs_gecko.elf
	@echo "\# objcopy" $@
	$(OBJCOPY) -O ihex $< $@

$(BIN_DIR)/xs_gecko.elf: $(LINK_OBJ) | $(BIN_DIR)
	@echo "\# link" $@
	$(CC) $(LD_FLAGS) -o $@ $(LINK_OBJ) -lgcc -lc -lm -lnosys
	$(OBJDUMP) -h $@ > $(BIN_DIR)/xs_gecko.dis
	$(OBJDUMP) -d $@ >> $(BIN_DIR)/xs_gecko.dis

$(BIN_DIR):
	mkdir -p $(BIN_DIR)

$(LIB_DIR):
	mkdir -p $(LIB_DIR)

$(TMP_DIR):
	mkdir -p $(TMP_DIR)

$(GECKO_STARTUP_OBJ): $(GECKO_STARTUP) | $(LIB_DIR)
	@echo "\# asm" $(<F)
	$(CC) -c $(ASM_FLAGS) $< -o $@

$(GECKO_SYSTEM_OBJ): $(GECKO_SYSTEM) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/em_%.c.o: $(GECKO_EMLIB)/em_%.c | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/gpiointerrupt.c.o: $(GECKO_GPIOINT) | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/%.c.o: $(GECKO_BASE)/%.c | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/xsBigInt.c.o: $(XS_DIR)/sources/xsBigInt.c | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) -Wno-incompatible-pointer-types $(C_DEFINES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/xs%.c.o: $(XS_DIR)/sources/xs%.c | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/xsHost.c.o: $(XS_DIR)/platforms/gecko/xsHost.c | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(LIB_DIR)/xsPlatform.c.o: $(XS_DIR)/platforms/gecko/xsPlatform.c | $(LIB_DIR)
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(TMP_DIR)/mc.xs.c: $(MODULES) $(MANIFEST)
	@echo "\# xsl modules"
	$(XSL) -b $(MODULES_DIR) -o $(TMP_DIR) $(PRELOADS) $(STRIPS) $(CREATION) $(MODULES)

$(TMP_DIR)/mc.xs.c.o: $(TMP_DIR)/mc.xs.c
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

$(TMP_DIR)/mc.resources.c: $(DATA) $(RESOURCES) $(MANIFEST)
	@echo "\# mcrez resources"
	$(MCREZ) $(DATA) $(RESOURCES) -o $(TMP_DIR) -p gecko -r mc.resources.c

$(TMP_DIR)/mc.resources.c.o: $(TMP_DIR)/mc.resources.c
	@echo "\# cc" $(<F)
	$(CC) $(C_DEFINES) $(C_INCLUDES) $(C_FLAGS) $< -o $@
