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


HOST_OS = win

!IF "$(IDF_PATH)"==""
!MESSAGE %IDF_PATH% not set. See set-up instructions at https://github.com/Moddable-OpenSource/moddable/blob/public/documentation/devices/esp32.md
!ERROR
!ENDIF

!IF "$(VERBOSE)"=="1"
!CMDSWITCHES -S
CMAKE_LOG_LEVEL = VERBOSE
IDF_PY_LOG_FLAG = -v
KCONFIG_REPORT_VERBOSITY = verbose
!ELSE
!CMDSWITCHES +S
CMAKE_LOG_LEVEL = ERROR
IDF_PY_LOG_FLAG = -n
KCONFIG_REPORT_VERBOSITY = quiet
!ENDIF

!IF "$(ESP32_SUBCLASS)"==""
ESP32_SUBCLASS = esp32
!ENDIF

ESP_ARCH = xtensa
GXX_PREFIX = xtensa-$(ESP32_SUBCLASS)
ESP32_BT_SUBCLASS = $(ESP32_SUBCLASS)

!IF "$(ESP32_SUBCLASS)"=="esp32c5"
ESP32_TARGET = 8
ESP_ARCH = riscv
GXX_PREFIX = riscv32-esp
MACHINE_FLAGS = -mabi=ilp32 -march=rv32imac_zicsr_zifencei
!ELSE
!IF "$(ESP32_SUBCLASS)"=="esp32p4"
ESP32_TARGET = 7
ESP_ARCH = riscv
GXX_PREFIX = riscv32-esp
MACHINE_FLAGS = -mabi=ilp32f -march=rv32imafc_zicsr_zifencei_zaamo_zalrsc_xesploop_xespv2p1 -mtune=esp-base -specs=picolibc.specs
!ELSE
!IF "$(ESP32_SUBCLASS)"=="esp32h2"
ESP32_TARGET = 6
ESP_ARCH = riscv
GXX_PREFIX = riscv32-esp
MACHINE_FLAGS = -march=rv32imac
!ELSE
!IF "$(ESP32_SUBCLASS)"=="esp32c6"
ESP32_TARGET = 5
ESP_ARCH = riscv
GXX_PREFIX = riscv32-esp
MACHINE_FLAGS = -march=rv32imac
!ELSE
!IF "$(ESP32_SUBCLASS)"=="esp32c3"
ESP32_TARGET = 4
ESP_ARCH = riscv
GXX_PREFIX = riscv32-esp
MACHINE_FLAGS = -march=rv32imc
!ELSE
!IF "$(ESP32_SUBCLASS)"=="esp32s3"
ESP32_TARGET = 3
ESP32_BT_SUBCLASS = esp32
MACHINE_FLAGS = --machine-fix-esp32-psram-cache-issue --machine-fix-esp32-psram-cache-strategy=memw
!ELSE
!IF "$(ESP32_SUBCLASS)"=="esp32s2"
ESP32_TARGET = 2
# no BT on esp32s2
MACHINE_FLAGS =
!ELSE
# regular esp32
ESP32_TARGET = 1
MACHINE_FLAGS =
!ENDIF
!ENDIF
!ENDIF
!ENDIF
!ENDIF
!ENDIF
!ENDIF

!IF "$(USE_USB)"==""
USE_USB = 0
!ENDIF

!IF "$(USE_USB)"=="1"
!IF "$(USB_VENDOR_ID)"==""
USB_VENDOR_ID = beef
!ENDIF
!IF "$(USB_PRODUCT_ID)"==""
USB_PRODUCT_ID = 1cee
!ENDIF
!ELSE
!IF "$(USB_VENDOR_ID)"==""
USB_VENDOR_ID = 303a
!ENDIF
!IF "$(USB_PRODUCT_ID)"==""
USB_PRODUCT_ID = 1001
!ENDIF
!ENDIF

!IF "$(PROGRAMMING_VID)"==""
PROGRAMMING_VID = 303a
!ENDIF
!IF "$(PROGRAMMING_PID)"==""
PROGRAMMING_PID = 1001
!ENDIF

!IF "$(UPLOAD_SPEED)"==""
UPLOAD_SPEED = 921600
!ENDIF
!IF "$(DEBUGGER_SPEED)"==""
DEBUGGER_SPEED = 460800
!ENDIF

!IFNDEF XSBUG_HOST
XSBUG_HOST = localhost
!ENDIF
!IFNDEF XSBUG_PORT
XSBUG_PORT = 5002
!ENDIF
!IFNDEF XSBUG_LOG_PORT
XSBUG_LOG_PORT = 5002
!ENDIF

!IF "$(BASE_DIR)"==""
BASE_DIR = $(USERPROFILE)
!ENDIF

# !IF [cd /D $(IDF_PATH) && git describe --always --abbrev=0 > $(TMP_DIR)\_idf_version.tmp 2> nul] == 0
!IF [cd /D $(IDF_PATH) && idf.py --version > $(TMP_DIR)\_idf_version.tmp 2> nul] == 0
IDF_VERSION = \
!INCLUDE $(TMP_DIR)\_idf_version.tmp
!IF [del $(TMP_DIR)\_idf_version.tmp] == 0
!ENDIF
!ELSE
!MESSAGE Could not detect ESP-IDF version.
!ENDIF

!IF "$(IDF_VERSION)"==""
!MESSAGE Could not detect ESP-IDF version at %IDF_PATH%: $(IDF_PATH).
!ERROR
!ENDIF

PROJ_DIR_TEMPLATE = $(BUILD_DIR)\devices\esp32\xsProj-$(ESP32_SUBCLASS)

!IF "$(UPLOAD_PORT)"==""
!IF [python $(PROJ_DIR_TEMPLATE)\getPort.py $(IDF_PATH)\tools > $(TMP_DIR)\_default_port.tmp 2> nul] == 0
DEFAULT_PORT = \
!INCLUDE $(TMP_DIR)\_default_port.tmp
!IF [del $(TMP_DIR)\_default_port.tmp] == 0
!ENDIF
!ENDIF
PORT_TO_USE = $(DEFAULT_PORT)
PORT_COMMAND = 
!ELSE
PORT_TO_USE = $(UPLOAD_PORT)
PORT_COMMAND = -p $(UPLOAD_PORT)
!ENDIF

PROJ_DIR = $(TMP_DIR)\xsProj-$(ESP32_SUBCLASS)

IDF_BUILD_OPTIONS=-D USE_USB=$(USE_USB) -D INSTRUMENT=$(INSTRUMENT) -D ESP32=$(ESP32_TARGET) -D ESP32_SUBCLASS=$(ESP32_SUBCLASS)

!IF "$(DEBUG)"=="1"
START_XSBUG= tasklist /nh /fi "imagename eq xsbug.exe" | find /i "xsbug.exe" > nul || (start $(BUILD_DIR)\bin\win\release\xsbug.exe)
BUILD_CMD = python %IDF_PATH%\tools\idf.py $(IDF_PY_LOG_FLAG) build
BUILD_MSG =
DEPLOY_CMD = python %IDF_PATH%\tools\idf.py $(IDF_PY_LOG_FLAG) $(PORT_COMMAND) -b $(UPLOAD_SPEED) flash -D mxDebug=1 -D TMP_DIR="$(TMP_DIR)" -D SDKCONFIG_HEADER="$(SDKCONFIG_H)" -D CMAKE_MESSAGE_LOG_LEVEL=$(CMAKE_LOG_LEVEL) -D DEBUGGER_SPEED=$(DEBUGGER_SPEED) $(IDF_BUILD_OPTIONS)

!IF "$(USE_USB)"=="0"
START_SERIAL2XSBUG = echo Launching app... & echo Type Ctrl-C twice after debugging app. && set "XSBUG_PORT=$(XSBUG_PORT)" && set "XSBUG_HOST=$(XSBUG_HOST)" && $(BUILD_DIR)\bin\win\release\serial2xsbug $(PORT_TO_USE) $(DEBUGGER_SPEED) 8N1
!ELSE
START_SERIAL2XSBUG = echo Launching app... & echo Type Ctrl-C twice after debugging app. && set "XSBUG_PORT=$(XSBUG_PORT)" && set "XSBUG_HOST=$(XSBUG_HOST)" && $(BUILD_DIR)\bin\win\release\serial2xsbug $(USB_VENDOR_ID):$(USB_PRODUCT_ID) $(DEBUGGER_SPEED) 8N1 -dtr
!ENDIF

!ELSE
START_XSBUG=
START_SERIAL2XSBUG = echo No debugger for a release build.
BUILD_CMD = python %IDF_PATH%\tools\idf.py $(IDF_PY_LOG_FLAG) build
DEPLOY_CMD = python %IDF_PATH%\tools\idf.py $(IDF_PY_LOG_FLAG) $(PORT_COMMAND) -b $(UPLOAD_SPEED) flash -D mxDebug=0 -D TMP_DIR="$(TMP_DIR)" -D SDKCONFIG_HEADER="$(SDKCONFIG_H)" -D CMAKE_MESSAGE_LOG_LEVEL=$(CMAKE_LOG_LEVEL) -D DEBUGGER_SPEED=$(DEBUGGER_SPEED) $(IDF_BUILD_OPTIONS)

!ENDIF

KILL_SERIAL2XSBUG= -tasklist /nh /fi "imagename eq serial2xsbug.exe" | (find /i "serial2xsbug.exe" > nul) && taskkill /f /t /im "serial2xsbug.exe" >nul 2>&1

!IF "$(XSBUG_LOG)"=="1"
!IF "$(USE_USB)"=="0"
START_SERIAL2XSBUG = echo Launching app... && set "XSBUG_LOG_PORT=$(XSBUG_LOG_PORT)" && set "XSBUG_PORT=$(XSBUG_PORT)" && set "XSBUG_HOST=$(XSBUG_HOST)" && set "XSBUG_PROJECT=$(MAIN_DIR)" && cd $(MODDABLE)\tools\xsbug-log && node xsbug-log start /B $(BUILD_DIR)\bin\win\release\serial2xsbug $(PORT_TO_USE) $(DEBUGGER_SPEED) 8N1
!ELSE
START_SERIAL2XSBUG = echo Launching app... && set "XSBUG_LOG_PORT=$(XSBUG_LOG_PORT)" && set "XSBUG_PORT=$(XSBUG_PORT)" && set "XSBUG_HOST=$(XSBUG_HOST)" && set "XSBUG_PROJECT=$(MAIN_DIR)" && cd $(MODDABLE)\tools\xsbug-log && node xsbug-log start /B $(BUILD_DIR)\bin\win\release\serial2xsbug $(USB_VENDOR_ID):$(USB_PRODUCT_ID) $(DEBUGGER_SPEED) 8N1
!ENDIF
START_XSBUG =
!ENDIF

IDF_RECONFIGURE_CMD=python %IDF_PATH%\tools\idf.py $(IDF_PY_LOG_FLAG) reconfigure -D mxDebug=$(DEBUG) -D TMP_DIR="$(TMP_DIR)" -D SDKCONFIG_DEFAULTS=$(SDKCONFIG_FILE) -D SDKCONFIG_HEADER="$(SDKCONFIG_H)" -D CMAKE_MESSAGE_LOG_LEVEL=$(CMAKE_LOG_LEVEL) -D DEBUGGER_SPEED=$(DEBUGGER_SPEED) -D IDF_TARGET=$(ESP32_SUBCLASS) $(IDF_BUILD_OPTIONS)

BLD_DIR = $(PROJ_DIR)\build

PLATFORM_DIR = $(BUILD_DIR)\devices\esp32

DRIVER_DIRS = \
 	-I$(IDF_PATH)\components\driver\i2c\include \
 	-I$(IDF_PATH)\components\esp_blockdev\include \
 	-I$(IDF_PATH)\components\esp_driver_dac\include \
 	-I$(IDF_PATH)\components\esp_driver_gpio\include \
 	-I$(IDF_PATH)\components\esp_hal_gpio\include \
 	-I$(IDF_PATH)\components\esp_hal_gpio\$(ESP32_SUBCLASS)\include \
 	-I$(IDF_PATH)\components\esp_driver_gptimer\include \
 	-I$(IDF_PATH)\components\esp_driver_i2c\include \
 	-I$(IDF_PATH)\components\esp_hal_i2c\include \
 	-I$(IDF_PATH)\components\esp_hal_regi2c\include \
 	-I$(IDF_PATH)\components\esp_hal_regi2c\$(ESP32_SUBCLASS)\include \
 	-I$(IDF_PATH)\components\esp_driver_i2s\include \
 	-I$(IDF_PATH)\components\esp_hal_i2s\include \
 	-I$(IDF_PATH)\components\esp_driver_ledc\include \
 	-I$(IDF_PATH)\components\esp_hal_ledc\include \
 	-I$(IDF_PATH)\components\esp_driver_mcpwm\include \
 	-I$(IDF_PATH)\components\esp_hal_mcpwm\include \
 	-I$(IDF_PATH)\components\esp_driver_parlio\include \
 	-I$(IDF_PATH)\components\esp_hal_parlio\include \
 	-I$(IDF_PATH)\components\esp_driver_pcnt\include \
 	-I$(IDF_PATH)\components\esp_hal_pcnt\include \
 	-I$(IDF_PATH)\components\esp_driver_rmt\include \
 	-I$(IDF_PATH)\components\esp_hal_rmt\include \
 	-I$(IDF_PATH)\components\esp_driver_sdmmc\include \
 	-I$(IDF_PATH)\components\esp_driver_spi\include \
 	-I$(IDF_PATH)\components\esp_hal_gpspi\include \
 	-I$(IDF_PATH)\components\esp_hal_timg\include \
 	-I$(IDF_PATH)\components\esp_driver_uart\include \
 	-I$(IDF_PATH)\components\esp_hal_uart\include \
 	-I$(IDF_PATH)\components\esp_hal_uart\$(ESP32_SUBCLASS)\include

INC_DIRS = \
	$(DRIVER_DIRS) \
	$(MANAGED_COMPONENT_DIRS) \
 	-I$(IDF_PATH)\components \
 	-I$(IDF_PATH)\components\bootloader_support\include \
 	-I$(IDF_PATH)\components\bt\include \
 	-I$(IDF_PATH)\components\bt\porting\include \
	-I$(IDF_PATH)\components\bt\include\$(ESP32_BT_SUBCLASS)\include \
 	-I$(IDF_PATH)\components\bt\host\bluedroid\api\include \
 	-I$(IDF_PATH)\components\bt\host\bluedroid\api\include\api \
	-I$(IDF_PATH)\components\esp_app_format\include \
	-I$(IDF_PATH)\components\esp_adc\include \
	-I$(IDF_PATH)\components\esp_adc\$(ESP32_SUBCLASS)\include \
	-I$(IDF_PATH)\components\esp_hal_ana_conv\include \
	-I$(IDF_PATH)\components\esp_bootloader_format\include \
	-I$(IDF_PATH)\components\esp_common\include \
 	-I$(IDF_PATH)\components\$(ESP32_SUBCLASS)\include \
	-I$(IDF_PATH)\components\$(ESP32_SUBCLASS) \
 	-I$(IDF_PATH)\components\esp_event\include \
	-I$(IDF_PATH)\components\esp_eth\include \
	-I$(IDF_PATH)\components\esp_hw_support\etm\include \
	-I$(IDF_PATH)\components\esp_hw_support\include \
	-I$(IDF_PATH)\components\esp_hw_support\include\soc \
	-I$(IDF_PATH)\components\esp_hw_support\port\$(ESP32_SUBCLASS)\private_include \
 	-I$(IDF_PATH)\components\esp_lcd\include \
 	-I$(IDF_PATH)\components\esp_hal_lcd\include \
 	-I$(IDF_PATH)\components\esp_libc\platform_include \
	-I$(IDF_PATH)\components\esp_mm\include \
 	-I$(IDF_PATH)\components\esp_netif\include \
 	-I$(IDF_PATH)\components\esp_partition\include \
 	-I$(IDF_PATH)\components\esp_pm\include \
 	-I$(IDF_PATH)\components\esp_ringbuf\include \
	-I$(IDF_PATH)\components\esp_rom\include \
 	-I$(IDF_PATH)\components\esp_rom\include\$(ESP32_SUBCLASS) \
 	-I$(IDF_PATH)\components\esp_rom\$(ESP32_SUBCLASS)\include \
 	-I$(IDF_PATH)\components\esp_rom\$(ESP32_SUBCLASS)\include\$(ESP32_SUBCLASS) \
 	-I$(IDF_PATH)\components\esp_system\include \
 	-I$(IDF_PATH)\components\esp_timer\include \
 	-I$(IDF_PATH)\components\esp_wifi\include \
 	-I$(IDF_PATH)\components\$(ESP_ARCH)\include \
	-I$(IDF_PATH)\components\$(ESP_ARCH)\$(ESP32_SUBCLASS)\include \
	-I$(IDF_PATH)\components\freertos\config\include \
	-I$(IDF_PATH)\components\freertos\config\include\freertos \
 	-I$(IDF_PATH)\components\freertos\config\$(ESP_ARCH)\include \
 	-I$(IDF_PATH)\components\freertos\FreeRTOS-Kernel\include \
 	-I$(IDF_PATH)\components\freertos\FreeRTOS-Kernel\include\freertos \
	-I$(IDF_PATH)\components\freertos\FreeRTOS-Kernel\portable\$(ESP_ARCH)\include\freertos \
	-I$(IDF_PATH)\components\freertos\esp_additions\include\freertos \
	-I$(IDF_PATH)\components\freertos\esp_additions\include \
	-I$(IDF_PATH)\components\freertos\esp_additions\arch\$(ESP_ARCH)\include \
	-I$(IDF_PATH)\components\hal\include \
	-I$(IDF_PATH)\components\hal\$(ESP32_SUBCLASS)\include \
	-I$(IDF_PATH)\components\hal\platform_port\include \
	-I$(IDF_PATH)\components\heap\include \
	-I$(IDF_PATH)\components\log\include \
	-I$(IDF_PATH)\components\lwip\include\apps \
	-I$(IDF_PATH)\components\lwip\include\apps\sntp \
	-I$(IDF_PATH)\components\lwip\lwip\src\include \
	-I$(IDF_PATH)\components\lwip\port\include \
	-I$(IDF_PATH)\components\lwip\port\esp32xx \
	-I$(IDF_PATH)\components\lwip\port\esp32xx\include \
	-I$(IDF_PATH)\components\lwip\port\freertos\include \
	-I$(IDF_PATH)\components\mbedtls\mbedtls\include \
	-I$(IDF_PATH)\components\mbedtls\mbedtls\tf-psa-crypto\include \
	-I$(IDF_PATH)\components\mbedtls\mbedtls\tf-psa-crypto\drivers\builtin\include \
	-I$(IDF_PATH)\components\newlib\include \
	-I$(IDF_PATH)\components\newlib\platform_include \
	-I$(IDF_PATH)\components\bt\host\nimble\esp-hci\include \
	-I$(IDF_PATH)\components\bt\host\nimble\nimble\nimble\host\include \
	-I$(IDF_PATH)\components\bt\host\nimble\nimble\nimble\host\services\gap\include \
	-I$(IDF_PATH)\components\bt\host\nimble\nimble\nimble\host\src \
	-I$(IDF_PATH)\components\bt\host\nimble\nimble\nimble\include \
	-I$(IDF_PATH)\components\bt\host\nimble\nimble\nimble\include\nimble \
	-I$(IDF_PATH)\components\bt\host\nimble\nimble\nimble\transport\nimble \
	-I$(IDF_PATH)\components\bt\host\nimble\nimble\nimble\transport\include \
	-I$(IDF_PATH)\components\bt\host\nimble\nimble\porting\nimble\include \
	-I$(IDF_PATH)\components\bt\host\nimble\nimble\porting\npl\freertos\include \
	-I$(IDF_PATH)\components\bt\host\nimble\port\include \
	-I$(IDF_PATH)\components\soc\$(ESP32_SUBCLASS)\include \
	-I$(IDF_PATH)\components\soc\$(ESP32_SUBCLASS)\include\soc \
	-I$(IDF_PATH)\components\soc\$(ESP32_SUBCLASS)\register \
	-I$(IDF_PATH)\components\soc\include \
	-I$(IDF_PATH)\components\soc\include\soc \
	-I$(IDF_PATH)\components\spiffs\include \
	-I$(IDF_PATH)\components\fatfs\src \
	-I$(IDF_PATH)\components\fatfs\vfs \
	-I$(IDF_PATH)\components\wear_levelling\include \
	-I$(IDF_PATH)\components\sdmmc\include \
	-I$(IDF_PATH)\components\spi_flash\include \
	-I$(IDF_PATH)\components\tcpip_adapter\include \
	-I$(IDF_PATH)\components\tcpip_adapter \
	-I$(IDF_PATH)\components\driver\touch_sensor\include \
	-I$(IDF_PATH)\components\driver\touch_sensor\$(ESP32_SUBCLASS)\include \
	-I$(IDF_PATH)\components\vfs\include \
	-I$(IDF_PATH)\components\tinyusb\additions\include

!IF "$(ESP32_SUBCLASS)"=="esp323p4"
INC_DIRS = $(INC_DIRS) \
	-I$(IDF_PATH)\components\soc\$(ESP32_SUBCLASS)\register\$(ESP32P4_HWVER)
!ENDIF


INC_DIRS = $(INC_DIRS) \
	-I$(IDF_PATH)\components\freertos\port\$(ESP_ARCH)\include \
	-I$(IDF_PATH)\components\freertos\FreeRTOS-Kernel\portable\$(ESP_ARCH)\include \
	-I$(IDF_PATH)\components\freertos\esp_additions\arch\$(ESP_ARCH)\include \
	-I$(IDF_PATH)\components\freertos\esp_additions\include\freertos \
	-I$(IDF_PATH)\components\freertos \
	-I$(IDF_PATH)\components\freertos\include \
	-I$(IDF_PATH)\components\freertos\include\freertos \
	-I$(IDF_PATH)\components\freertos\port \
	-I$(IDF_PATH)\components\freertos\port\$(ESP_ARCH)\include\freertos \
	-I$(IDF_PATH)\components\freertos\include\esp_additions \
	-I$(IDF_PATH)\components\freertos\include\esp_additions\freertos

XS_OBJ = \
	$(LIB_DIR)\xsHost.o \
	$(LIB_DIR)\xsHosts.o \
	$(LIB_DIR)\xsPlatform.o \
	$(LIB_DIR)\xsAll.o \
	$(LIB_DIR)\xsAPI.o \
	$(LIB_DIR)\xsArguments.o \
	$(LIB_DIR)\xsArray.o \
	$(LIB_DIR)\xsAtomics.o \
	$(LIB_DIR)\xsBigInt.o \
	$(LIB_DIR)\xsBoolean.o \
	$(LIB_DIR)\xsCode.o \
	$(LIB_DIR)\xsCommon.o \
	$(LIB_DIR)\xsDataView.o \
	$(LIB_DIR)\xsDate.o \
	$(LIB_DIR)\xsDebug.o \
	$(LIB_DIR)\xsError.o \
	$(LIB_DIR)\xsFunction.o \
	$(LIB_DIR)\xsGenerator.o \
	$(LIB_DIR)\xsGlobal.o \
	$(LIB_DIR)\xsJSON.o \
	$(LIB_DIR)\xsLexical.o \
	$(LIB_DIR)\xsMapSet.o \
	$(LIB_DIR)\xsMarshall.o \
	$(LIB_DIR)\xsMath.o \
	$(LIB_DIR)\xsMemory.o \
	$(LIB_DIR)\xsModule.o \
	$(LIB_DIR)\xsNumber.o \
	$(LIB_DIR)\xsObject.o \
	$(LIB_DIR)\xsPromise.o \
	$(LIB_DIR)\xsProperty.o \
	$(LIB_DIR)\xsProxy.o \
	$(LIB_DIR)\xsRegExp.o \
	$(LIB_DIR)\xsRun.o \
	$(LIB_DIR)\xsScope.o \
	$(LIB_DIR)\xsScript.o \
	$(LIB_DIR)\xsSourceMap.o \
	$(LIB_DIR)\xsString.o \
	$(LIB_DIR)\xsSymbol.o \
	$(LIB_DIR)\xsSyntaxical.o \
	$(LIB_DIR)\xsTree.o \
	$(LIB_DIR)\xsType.o \
	$(LIB_DIR)\xsdtoa.o \
	$(LIB_DIR)\xsre.o \
	$(LIB_DIR)\xsmc.o \
	$(LIB_DIR)\e_pow.o

SDKCONFIG_H_DIR = $(BLD_DIR)\config

XS_DIRS = \
	-I$(XS_DIR)\includes \
	-I$(XS_DIR)\sources \
	-I$(XS_DIR)\platforms\esp \
	-I$(XS_DIR)\platforms\mc \
	-I$(SDKCONFIG_H_DIR) \
	-I$(PLATFORM_DIR)\lib\pow

XS_HEADERS = \
	$(XS_DIR)\includes\xs.h \
	$(XS_DIR)\includes\xsmc.h \
	$(XS_DIR)\sources\xsAll.h \
	$(XS_DIR)\sources\xsCommon.h \
	$(XS_DIR)\platforms\esp\xsHost.h \
	$(XS_DIR)\platforms\mc\xsHosts.h \
	$(XS_DIR)\platforms\esp\xsPlatform.h

!IF "$(SDKCONFIGPATH)"==""
SDKCONFIGPATH = $(PROJ_DIR)
!ENDIF
SDKCONFIG = $(SDKCONFIGPATH)\sdkconfig.defaults
SDKCONFIGPRIOR = $(SDKCONFIGPATH)\sdkconfig.defaults.prior
SDKCONFIG_H = $(SDKCONFIG_H_DIR)\sdkconfig.h

HEADERS = $(HEADERS) $(XS_HEADERS)

TOOLS_BIN = 
CC = $(TOOLS_BIN)$(GXX_PREFIX)-elf-gcc
CPP = $(TOOLS_BIN)$(GXX_PREFIX)-elf-g++
LD = $(CPP)
AR = $(TOOLS_BIN)$(GXX_PREFIX)-elf-ar
OBJCOPY = $(TOOLS_BIN)$(GXX_PREFIX)-elf-objcopy

AR_OPTIONS = crs

C_DEFINES = \
	-D__ets__ \
	-U__STRICT_ANSI__ \
	-DESP32=$(ESP32_TARGET) \
	-DmxUseDefaultSharedChunks=1 \
	-DkCommodettoBitmapFormat=$(COMMODETTOBITMAPFORMAT) \
	-DkPocoRotation=$(POCOROTATION)

!IF "$(DEBUG)"=="1"
C_DEFINES = $(C_DEFINES) -DmxDebug=1
!ENDIF
!IF "$(INSTRUMENT)"=="1"
C_DEFINES = $(C_DEFINES) -DMODINSTRUMENTATION=1 -DmxInstrument=1
!ENDIF
C_INCLUDES = $(C_INCLUDES) $(DIRECTORIES) $(INC_DIRS) $(XS_DIRS) -I$(LIB_DIR) -I$(TMP_DIR)

C_COMMON_FLAGS = -c -Os -g \
	$(MACHINE_FLAGS) \
	-Wno-unused-variable \
	-Wpointer-arith \
	-Wl,-EL \
	-fno-inline-functions \
	-nostdlib \
	-falign-functions=4 \
	-MMD \
	-fdata-sections \
	-ffunction-sections \
	-fno-jump-tables \
	-fstrict-volatile-bitfields \
	-DWITH_POSIX \
	-DHAVE_CONFIG_H \
	-D BOOTLOADER_BUILD=1 \
	-DESP_PLATFORM \
	-MP

!IF "$(ESP_ARCH)"=="xtensa"
C_COMMON_FLAGS = $(C_COMMON_FLAGS) \
	-mlongcalls \
	-mtext-section-literals \
!ENDIF

C_FLAGS = $(C_COMMON_FLAGS) \
	-Wno-implicit-function-declaration \
	-std=gnu17 \
	$(C_FLAGS_SUBPLATFORM)

CPP_FLAGS = $(C_COMMON_FLAGS)

!IF "$(DEBUG)"=="1"
LAUNCH = debug
C_DEFINES = $(C_DEFINES) -DmxDebug=1
!ELSE
LAUNCH = release
!ENDIF

!IF "$(DEBUG)$(INSTRUMENT)"==""
DEBUGGER_SRC_FILE = $(PROJ_DIR)\main\debugger_none.c
!ELSE
!IF "$(USE_USB)"=="1"
DEBUGGER_SRC_FILE = $(PROJ_DIR)\main\debugger_tinyusb.c
!ELSE
!IF "$(ESP32_SUBCLASS)"=="esp32s3"
!IF "$(USE_USB)"=="2"
DEBUGGER_SRC_FILE = $(PROJ_DIR)\main\debugger_cdc.c
!ELSE
!IF "$(DEBUG)"=="1"
DEBUGGER_SRC_FILE = $(PROJ_DIR)\main\debugger_uart_cdc.c
!ELSE
DEBUGGER_SRC_FILE = $(PROJ_DIR)\main\debugger_uart.c
!ENDIF
!ENDIF
!ELSE
!IF "$(USE_USB)"=="2"
DEBUGGER_SRC_FILE = $(PROJ_DIR)\main\debugger_cdc.c
!ELSE
DEBUGGER_SRC_FILE = $(PROJ_DIR)\main\debugger_uart.c
!ENDIF
!ENDIF
!ENDIF
!ENDIF

PARTITIONS_BIN = partition-table.bin
PARTITIONS_PATH = $(BLD_DIR)\partition_table\$(PARTITIONS_BIN)

PROJ_DIR_FILES = \
	$(DEBUGGER_SRC_FILE) \
	$(PROJ_DIR)\main\main.c	\
	$(PROJ_DIR)\main\component.mk	\
	$(PROJ_DIR)\main\CMakeLists.txt \
	$(PROJ_DIR)\CMakeLists.txt \
	$(PROJ_DIR)\partitions.csv \
	$(PROJ_DIR)\Makefile

!IF "$(BOOTLOADERPATH)"!=""
!IF [fc $(BOOTLOADERPATH)\subproject\main\bootloader_start.c $(PROJ_DIR)\components\bootloader\subproject\main\bootloader_start.c > nul 2> nul] != 0
!IF [rmdir /S /Q $(PROJ_DIR)\bootloader > nul 2> nul] == 0
!ENDIF
!ENDIF
PROJ_DIR_FILES = $(PROJ_DIR_FILES) \
	$(PROJ_DIR)\components\bootloader\subproject\main\bootloader_start.c
!ELSE
!IF [rmdir /S /Q $(PROJ_DIR)\components > nul 2> nul && rmdir /S /Q $(PROJ_DIR)\bootloader > nul 2> nul] == 1
!ENDIF
!ENDIF

.PHONY: all dependencies

all: $(LAUNCH)

clean:
	echo # Clean project lib, bin and tmp
	echo $(BIN_DIR)
	del /s/q/f $(BIN_DIR)\*.* > NUL
	rmdir /s/q $(BIN_DIR)
	echo $(TMP_DIR)
	del /s/q/f $(TMP_DIR)\*.* > NUL
	rmdir /s/q $(TMP_DIR)
	echo $(LIB_DIR)
	if exist $(LIB_DIR) del /s/q/f $(LIB_DIR)\*.* > NUL
	if exist $(LIB_DIR) rmdir /s/q $(LIB_DIR)
	echo $(PROJ_DIR)
	if exist $(PROJ_DIR) del /s/q/f $(PROJ_DIR)\*.* > NUL
	if exist $(PROJ_DIR) rmdir /s/q $(PROJ_DIR)

dependencies: $(PROJ_DIR) $(PROJ_DIR_FILES) $(PROJ_DIR)\..\xs_idf_deps.txt
 	if exist $(TMP_DIR)\xsProj-$(ESP32_SUBCLASS)\main\idf_component.yml del $(TMP_DIR)\xsProj-$(ESP32_SUBCLASS)\main\idf_component.yml
 	echo "# Configure dependencies..." & cd $(PROJ_DIR) & $(BUILD_DEPENDENCIES)


# precursor: idfVersionCheck $(BLE) $(PROJ_DIR) $(PROJ_DIR_FILES) $(SDKCONFIG_H) $(LIB_DIR) $(BIN_DIR)\xs_$(ESP32_SUBCLASS).a

precursor: idfVersionCheck $(BLE) dependencies $(SDKCONFIG_H) $(LIB_DIR) $(BIN_DIR)\xs_$(ESP32_SUBCLASS).a
	fc /b $(BIN_DIR)\xs_$(ESP32_SUBCLASS).a $(BLD_DIR)\xs_$(ESP32_SUBCLASS).a > nul 2>&1 || copy $(BIN_DIR)\xs_$(ESP32_SUBCLASS).a $(BLD_DIR)\.

debug: precursor
	$(KILL_SERIAL2XSBUG)
	$(START_XSBUG)
	copy $(BIN_DIR)\xs_$(ESP32_SUBCLASS).a $(BLD_DIR)\.
	-cd $(PROJ_DIR) & python %IDF_PATH%\tools\idf.py $(IDF_PY_LOG_FLAG) $(PORT_COMMAND) -b $(UPLOAD_SPEED) build flash -D TMP_DIR="$(TMP_DIR)" -D mxDebug=1 -D SDKCONFIG_HEADER="$(SDKCONFIG_H)" -D CMAKE_MESSAGE_LOG_LEVEL=$(CMAKE_LOG_LEVEL) -D DEBUGGER_SPEED=$(DEBUGGER_SPEED) -D SDKCONFIG_DEFAULTS="$(SDKCONFIG_FILE)" $(IDF_BUILD_OPTIONS)
	-copy $(BLD_DIR)\xs_esp32.map $(BIN_DIR)\. > nul 2>&1
	-copy $(BLD_DIR)\xs_esp32.bin $(BIN_DIR)\. > nul 2>&1
	-copy $(BLD_DIR)\partition_table\partition-table.bin $(BIN_DIR)\. > nul 2>&1
	-copy $(BLD_DIR)\bootloader\bootloader.bin $(BIN_DIR)\. > nul 2>&1
	-copy $(PARTITIONS_PATH) $(BIN_DIR)\. > nul 2>&1
	-copy $(BLD_DIR)\ota_data_initial.bin $(BIN_DIR)\. > nul 2>&1
	$(START_SERIAL2XSBUG)

release: precursor
	$(KILL_SERIAL2XSBUG)
	if exist $(BLD_DIR)\xs_esp32.elf del $(BLD_DIR)\xs_esp32.elf
	if not exist $(BLD_DIR) mkdir $(BLD_DIR)
	copy $(BIN_DIR)\xs_$(ESP32_SUBCLASS).a $(BLD_DIR)\.
	cd $(PROJ_DIR) & python %IDF_PATH%\tools\idf.py $(IDF_PY_LOG_FLAG) $(PORT_COMMAND) -b $(UPLOAD_SPEED) build flash -D TMP_DIR="$(TMP_DIR)" -D mxDebug=0 -D SDKCONFIG_HEADER="$(SDKCONFIG_H)" -D CMAKE_MESSAGE_LOG_LEVEL=$(CMAKE_LOG_LEVEL) -D DEBUGGER_SPEED=$(DEBUGGER_SPEED) -D SDK_CONFIG_DEFAULTS=$(SDKCONFIG_FILE) $(IDF_BUILD_OPTIONS)
	copy $(BLD_DIR)\xs_esp32.map $(BIN_DIR)\.
	copy $(BLD_DIR)\xs_esp32.bin $(BIN_DIR)\.
	copy $(BLD_DIR)\partition_table\partition-table.bin $(BIN_DIR)
	copy $(BLD_DIR)\bootloader\bootloader.bin $(BIN_DIR)\.
	python %IDF_PATH%\tools\idf.py $(IDF_PY_LOG_FLAG) $(PORT_COMMAND) -b $(UPLOAD_SPEED) monitor

prepare:
	if exist $(BLD_DIR)\xs_esp32.elf del $(BLD_DIR)\xs_esp32.elf
	if not exist $(BLD_DIR) mkdir $(BLD_DIR)
	copy $(BIN_DIR)\xs_$(ESP32_SUBCLASS).a $(BLD_DIR)\.
	set HOME=$(PROJ_DIR)
	cd $(PROJ_DIR)
		
build: precursor prepare
	echo $(BUILD_CMD)
	$(BUILD_CMD)
	$(BUILD_MSG)
	copy $(BLD_DIR)\bootloader\bootloader.bin $(BIN_DIR)
	copy $(BLD_DIR)\partition_table\partition-table.bin $(BIN_DIR)
	if exist $(BLD_DIR)\ota_data_initial.bin copy $(BLD_DIR)\ota_data_initial.bin $(BIN_DIR)
	copy $(BLD_DIR)\xs_esp32.bin $(BIN_DIR)
	copy $(BLD_DIR)\xs_esp32.map $(BIN_DIR)
	echo Build complete.

xsbug:
	$(KILL_SERIAL2XSBUG)
	$(START_XSBUG)
	$(START_SERIAL2XSBUG)

DEPLOY_PRE:
	$(KILL_SERIAL2XSBUG)
	if not exist $(BIN_DIR)\xs_esp32.bin echo "Please build before deploy"
	if not exist $(BIN_DIR)\xs_esp32.bin exit 1
	if exist $(BLD_DIR)\xs_esp32.bin move /Y $(BLD_DIR)\xs_esp32.bin $(BLD_DIR)\xs_esp32.bin_prev
	if exist $(PARTITIONS_PATH) move /Y $(PARTITIONS_PATH) $(PARTITIONS_PATH)_prev
	if exist $(BLD_DIR)\bootloader\bootloader.bin move /Y $(BLD_DIR)\bootloader\bootloader.bin $(BLD_DIR)\bootloader\bootloader.bin_prev
	if exist $(BLD_DIR)\ota_data_initial.bin move /Y $(BLD_DIR)\ota_data_initial.bin $(BLD_DIR)\ota_data_initial.bin_prev

DEPLOY_START:
	if exist $(BIN_DIR)\xs_esp32.bin copy $(BIN_DIR)\xs_esp32.bin $(BLD_DIR)
	if exist $(BIN_DIR)\$(PARTITIONS_BIN) copy $(BIN_DIR)\$(PARTITIONS_BIN) $(PARTITIONS_PATH)
	if exist $(BIN_DIR)\bootloader.bin  copy $(BIN_DIR)\bootloader.bin $(BLD_DIR)\bootloader\bootloader.bin
	if exist $(BIN_DIR)\ota_data_initial.bin copy $(BIN_DIR)\ota_data_initial.bin $(BLD_DIR)\ota_data_initial.bin
	set HOME=$(PROJ_DIR)
	cd $(PROJ_DIR)
	echo $(DEPLOY_CMD)
	$(DEPLOY_CMD)

DEPLOY_END:
	if exist $(BLD_DIR)\xs_esp32.bin del $(BLD_DIR)\xs_esp32.bin
	if exist $(PARTITIONS_PATH) del $(PARTITIONS_PATH)
	if exist $(BLD_DIR)\bootloader\bootloader.bin del $(BLD_DIR)\bootloader\bootloader.bin
	if exist $(BLD_DIR)\ota_data_initial.bin del $(BLD_DIR)\ota_data_initial.bin
	if exist $(BLD_DIR)\xs_esp32.bin_prev move /Y $(BLD_DIR)\xs_esp32.bin_prev $(BLD_DIR)\xs_esp32.bin
	if exist $(PARTITIONS_PATH)_prev move /Y $(PARTITIONS_PATH)_prev $(PARTITIONS_PATH)
	if exist $(BLD_DIR)\bootloader\bootloader.bin_prev move /Y $(BLD_DIR)\bootloader\bootloader.bin_prev $(BLD_DIR)\bootloader\bootloader.bin
	if exist $(BLD_DIR)\ota_data_initial.bin_prev move /Y $(BLD_DIR)\ota_data_initial.bin_prev $(BLD_DIR)\ota_data_initial.bin

deploy: DEPLOY_PRE DEPLOY_START DEPLOY_END

idfVersionCheck:
	python $(PROJ_DIR_TEMPLATE)\versionCheck.py $(EXPECTED_ESP_IDF) $(IDF_VERSION) || (echo "Expected ESP-IDF $(EXPECTED_ESP_IDF), found $(IDF_VERSION)" && exit 1)

# MODIF 1 by CS w/ Claude: avoid an ESP-IDF reconfigure (slow) on every build.
# - removed the "dependencies" prerequisite: it is a phony target (no file), so nmake always saw
#   $(SDKCONFIG_H) as out of date. "dependencies" still runs before this, via "precursor".
# - the touch was "COPY /B $(SDKCONFIG_H)+,,": with a path, COPY writes the copy in the current dir
#   ($(PROJ_DIR) after the "cd" above) instead of touching the file in place; so sdkconfig.h stayed
#   older than its prerequisites. Now we cd into its dir first, then touch.
$(SDKCONFIG_H): $(SDKCONFIG_FILE) $(TMP_DIR)\xs_idf_components.txt
	@echo Reconfiguring ESP-IDF...
	if exist $(PROJ_DIR)\sdkconfig del $(PROJ_DIR)\sdkconfig
	cd $(PROJ_DIR) 
	$(IDF_RECONFIGURE_CMD)
	pushd $(SDKCONFIG_H_DIR) & COPY /B sdkconfig.h+,, > nul & popd


$(LIB_DIR):
	if not exist $(LIB_DIR)\$(NULL) mkdir $(LIB_DIR)

$(TMP_DIR)\buildinfo.c:
$(TMP_DIR)\buildinfo.h:
	echo typedef struct { const char *date, *time, *src_version, *env_version;} _tBuildInfo; extern _tBuildInfo _BuildInfo; > $(TMP_DIR)\buildinfo.h
	echo #include "buildinfo.h" > $(TMP_DIR)\buildinfo.c
	echo _tBuildInfo _BuildInfo = {"$(BUILD_DATE)","$(BUILD_TIME)","$(SRC_GIT_VERSION)","$(ESP_GIT_VERSION)"}; >> $(TMP_DIR)\buildinfo.c

$(TMP_DIR)\buildinfo.c.o: $(TMP_DIR)\buildinfo.h $(TMP_DIR)\buildinfo.c
	$(CC) $(C_DEFINES) $(C_INCLUDES) $(C_FLAGS) $(TMP_DIR)\buildinfo.c -o $(TMP_DIR)\buildinfo.c.o

$(BIN_DIR)\xs_$(ESP32_SUBCLASS).a: $(TMP_DIR)\buildinfo.c.o $(PROJ_DIR)\main\main.c $(SDKCONFIG_H) $(XS_OBJ) $(TMP_DIR)\mc_xs.o $(TMP_DIR)\mc_resources.o $(OBJECTS)
	@echo # ld xs_esp32.bin
	-@del $(BIN_DIR)\xs_$(ESP32_SUBCLASS).a 2> nul
	$(AR) $(AR_OPTIONS) $(BIN_DIR)\xs_$(ESP32_SUBCLASS).a $(XS_OBJ) $(TMP_DIR)\mc_xs.o $(TMP_DIR)\mc_resources.o $(OBJECTS) $(TMP_DIR)\buildinfo.c.o

$(PROJ_DIR) : $(PROJ_DIR_TEMPLATE)
	echo d | xcopy /s $(PROJ_DIR_TEMPLATE)\* $(PROJ_DIR)

$(PROJ_DIR)\main:
	mkdir $(PROJ_DIR)\main

$(PROJ_DIR)\main\debugger_none.c: $(PROJ_DIR)\main $(PLATFORM_DIR)\lib\debugger\debugger_none.c
	xcopy /D /Y /K $(PLATFORM_DIR)\lib\debugger\debugger_none.c $(@D)

$(PROJ_DIR)\main\debugger_uart.c: $(PROJ_DIR)\main $(PLATFORM_DIR)\lib\debugger\debugger_uart.c
	xcopy /D /Y /K $(PLATFORM_DIR)\lib\debugger\debugger_uart.c $(@D)

$(PROJ_DIR)\main\debugger_uart_cdc.c: $(PROJ_DIR)\main $(PLATFORM_DIR)\lib\debugger\debugger_uart_cdc.c
	xcopy /D /Y /K $(PLATFORM_DIR)\lib\debugger\debugger_uart_cdc.c $(@D)

$(PROJ_DIR)\main\debugger_cdc.c: $(PROJ_DIR)\main $(PLATFORM_DIR)\lib\debugger\debugger_cdc.c
	xcopy /D /Y /K $(PLATFORM_DIR)\lib\debugger\debugger_cdc.c $(@D)

$(PROJ_DIR)\main\debugger_tinyusb.c: $(PROJ_DIR)\main $(PLATFORM_DIR)\lib\debugger\debugger_tinyusb.c
	xcopy /D /Y /K $(PLATFORM_DIR)\lib\debugger\debugger_tinyusb.c $(@D)

$(PROJ_DIR)\main\main.c: $(PROJ_DIR)\main $(BUILD_DIR)\devices\esp32\lib\main\main.c
	xcopy /D /Y /K $(BUILD_DIR)\devices\esp32\lib\main\main.c $(@D)

$(PROJ_DIR)\main\component.mk: $(PROJ_DIR)\main $(PROJ_DIR_TEMPLATE)\main\component.mk
	xcopy /D /Y /K $(PROJ_DIR_TEMPLATE)\main\component.mk $(@D)

$(PROJ_DIR)\main\CMakeLists.txt: $(PROJ_DIR)\main $(PROJ_DIR_TEMPLATE)\main\CMakeLists.txt
	xcopy /D /Y /K $(PROJ_DIR_TEMPLATE)\main\CMakeLists.txt $(@D)

$(PROJ_DIR)\CMakeLists.txt: $(PROJ_DIR_TEMPLATE)\CMakeLists.txt
	xcopy /D /Y /K $(PROJ_DIR_TEMPLATE)\CMakeLists.txt $(@D)

$(PROJ_DIR)\Makefile: $(PROJ_DIR_TEMPLATE)\Makefile
	xcopy /D /Y /K $(PROJ_DIR_TEMPLATE)\Makefile $(@D)

$(PROJ_DIR)\components\bootloader\subproject\main\bootloader_start.c: $(PROJ_DIR) $(BOOTLOADERPATH)\subproject\main\bootloader_start.c
	echo Using custom bootloader: $(BOOTLOADERPATH)
	xcopy /s /y $(BOOTLOADERPATH)\* $(PROJ_DIR)\components\bootloader\\
	copy /b $(PROJ_DIR)\components\bootloader\subproject\main\bootloader_start.c+,, $(PROJ_DIR)\components\bootloader\subproject\main\bootloader_start.c

$(XS_OBJ): $(XS_HEADERS)
# MODIF 2 by CS w/ Claude: these objects #include "mc.defines.h" (project defines, e.g. MODDEF_XS_MODS)
# but live in the shared LIB_DIR; w/o this rule, switching between projects w/ different defines (e.g. a
# mods host vs a plain app) reused stale objects compiled w/ the other project's defines.
$(LIB_DIR)\xsHost.o $(LIB_DIR)\xsHosts.o $(LIB_DIR)\xsPlatform.o: $(TMP_DIR)\mc.defines.h
{$(XS_DIR)\sources\}.c{$(LIB_DIR)\}.o:
	@echo # cc $(@F) (strings in flash)
	$(CC) $(C_DEFINES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

{$(XS_DIR)\platforms\esp\}.c{$(LIB_DIR)\}.o:
	@echo # cc $(@F) (strings in flash)
	$(CC) $(C_DEFINES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

{$(XS_DIR)\platforms\mc\}.c{$(LIB_DIR)\}.o:
	@echo # cc $(@F) (strings in flash)
	$(CC) $(C_DEFINES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

{$(PLATFORM_DIR)\lib\pow\}.c{$(LIB_DIR)\}.o:
	@echo # cc $(@F) (strings in flash)
	$(CC) $(C_DEFINES) $(C_INCLUDES) $(C_FLAGS) $< -o $@

# See make.esp32.mk
$(TMP_DIR)\mc_xs.o: $(TMP_DIR)\mc.xs.c
	@echo # cc $(@F) (slots in flash)
	$(CC) $(C_DEFINES) $(C_INCLUDES) $(C_FLAGS) -fno-merge-constants $? -o $@

$(TMP_DIR)\mc_resources.o: $(TMP_DIR)\mc.resources.c
	@echo # cc $(@F) (slots in flash)
	$(CC) $(C_DEFINES) $(C_INCLUDES) $(C_FLAGS) -fno-merge-constants $? -o $@

$(TMP_DIR)\mc.xs.c: $(MODULES) $(MANIFEST)
	@echo # xsl modules
	xsl <<args.txt
-b $(MODULES_DIR) -o $(TMP_DIR) $(PRELOADS) $(STRIPS) $(CREATION) -u / $(MODULES)
<<

$(TMP_DIR)\mc.resources.c: $(DATA) $(RESOURCES) $(MANIFEST)
	@echo # mcrez resources
	mcrez <<args.txt
$(DATA) $(RESOURCES) -o $(TMP_DIR) -p $(ESP32_SUBCLASS) -r mc.resources.c
<<
