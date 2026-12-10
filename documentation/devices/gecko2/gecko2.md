# Using the Moddable SDK with Gecko2
Copyright 2026 Moddable Tech, Inc.<BR>
Revised: December 9, 2026

This document is a guide to building apps for Silicon Labs Series 2 EFR32 parts using the Moddable SDK. Series 1 boards stay on the [gecko](../gecko/GeckoBuild.md) platform.

The first target is `gecko2/xg26`, the xG26 Dev Kit (xG26-DK2608A, board BRD2608A). The part is `EFR32MG26B510F3200IM68`. There is no Wi-Fi on this part.

## Table of Contents

* [Overview](#overview)
* [Platforms](#platforms)
	* [xG26](#platforms-xg26)
	* [mg24](#platforms-mg24)
* [Build Types](#builds)
	* [Debug](#build-debug)
	* [Instrumented](#build-instrumented)
	* [Release](#build-release)
* Setup instructions

	| [![Apple logo](./../../assets/moddable/mac-logo.png)](#mac) | [![Windows logo](./../../assets/moddable/win-logo.png)](#win) | [![Linux logo](./../../assets/moddable/lin-logo.png)](#lin) |
	| :--- | :--- | :--- |
	| •  [Installing](#mac-instructions)<BR>•  [Troubleshooting](#mac-troubleshooting) | •  [Installing](#win-instructions) | •  [Installing](#lin-instructions) |

* [Pins and IO](#pins)
* [Testing](#testing)
* [Bluetooth](#bluetooth)


<a id="overview"></a>
## Overview

Before you can build applications, you need to:

- Install the Moddable SDK and build its tools
- Install Simplicity Studio 6, which registers Simplicity SDK 2026.6.2, GNU Arm 14.2.rel1, and Commander 1.25

The instructions below have you verify the setup by running the `helloworld` example on the device using `mcconfig`, the command line tool that builds and runs Moddable applications.

> See the [Tools documentation](./../../tools/tools.md) for more information about `mcconfig`

`mcconfig` compiles, links, and flashes the image. There is no Simplicity Studio project, no SLC generate step, and no bootloader. The application is linked at the start of flash.

When building with `mcconfig`, you specify the device target with the **platform identifier** on `-p`. For the xG26 Dev Kit:

```text
cd $MODDABLE/examples/helloworld
mcconfig -d -m -p gecko2/xg26
```

`-m` is required. Without it, `mcconfig` writes the makefile and exits.

<a id="platforms"></a>
## Platforms

<a id="platforms-xg26"></a>
### xG26

EFR32MG26B510F3200IM68 has the following features:

- 78 MHz Cortex-M33 with FPU (39 MHz HFXO through the DPLL)
- BLE
- 512 KB RAM
- 3200 KB flash
- +10 dBm

| Name | Platform identifier | Key features | Links |
| :---: | :--- | :--- | :--- |
| <img src="./../assets/devices/xg26_dev_kit.png" width=125><br>xG26 Dev Kit<br>BRD2608A | `gecko2/xg26` | BLE<BR>Si7021, Si7210, VEML6035, BMP384<BR>ICM-40627 IMU<BR>LED and RGB PWM<BR>2 buttons | <li>[Product page](https://www.silabs.com/development-tools/wireless/efr32xg26-dev-kit)</li><li>[UG584](https://www.silabs.com/documents/public/user-guides/ug584-brd2608a.pdf)</li> |

<a id="platforms-xg26"></a>
### mg24

EFR32MG24B220F1536IM48 has 1536 KB of flash and 256 KB of RAM. The C heap is 192 KB and `creation.static` is 128 KB. The console is USART0 on PA8 and PA9, through the onboard SAMD11 CMSIS-DAP. Commander talks only to a J-Link, so this target flashes with OpenOCD. The user LED is PA7, active low. The edge I2C is SDA PC4 and SCL PC5. The LSM6DS3TR-C is at address `0x6A` on that bus. The microphone enable is PC8 and its analog output is PC9. The 4 MB SPI flash is not in this image.

`gecko2/xiao_mg24_round_128` is the XIAO MG24 Sense with the Seeed Studio Round Display for XIAO, a 1.28-inch, 240 x 240 touch display.

`gecko2/xiao_mg24_gc9a01` is the same part and the same CMSIS-DAP console, with a GC9A01 on the XIAO SPI header. A Bluetooth image on any of the XIAO MG24 targets powers the FM8625H switch from PB5 and uses the ceramic antenna. Set `defines.ble.antenna.external` to select the U.FL. Leave it out, or set it false, for the ceramic antenna. It merges with the `ble.server` or `ble.client` property the BLE manifest already contributes:

```json
"defines": {
	"ble": {
		"antenna": {
			"external": true
		}
	}
}
```

| Name | Platform identifier | Key features | Links |
| :---: | :--- | :--- | :--- |
| <img src="./../assets/devices/xiao_mg24_sense.png" width=125><br>XIAO MG24 Sense | `gecko2/xiao_mg24_sense` | BLE<BR>LSM6DS3TR-C<BR>analog microphone<BR>user LED | <li>[Product page](https://www.seeedstudio.com/Seeed-XIAO-MG24-Sense-p-6248.html)</li><li>[Getting started](https://wiki.seeedstudio.com/xiao_mg24_getting_started/)</li> |
| <img src="./../assets/devices/xiao_round.png" width=125><br>XIAO MG24 Sense on<br>Round Display for XIAO | `gecko2/xiao_mg24_round_128` | BLE<BR>1.28" 240 x 240 GC9A01 display<BR>CHSC6X touch<BR>PCF8563 RTC<BR>microSD<BR>user LED | <li>[Product page](https://www.seeedstudio.com/Seeed-XIAO-MG24-Sense-p-6248.html)</li><li>[Round Display](https://www.seeedstudio.com/1-28-Round-Touch-Display-for-Seeed-Studio-XIAO-ESP32.html/)</li><li>[Getting started](https://wiki.seeedstudio.com/get_start_round_display/)</li> |

<a id="builds"></a>
## Build Types
Gecko2 supports three kinds of builds: debug, instrumented, and release. You select which kind of build you want from the command line when running `mcconfig`.

<a id="build-debug"></a>
### Debug
A debug build is used for debugging JavaScript. The device connects to xsbug at startup over the board-controller VCOM. `-d` opens the xsbug application. `-dl` opens xsdb. `-dn` flashes and does not open a debugger. `-t xsbug` connects to the image already on the board.

Debug and instrumented builds enable `EFM_ASSERT` (`DEBUG_EFM_USER`). A failed assert prints `assert: file:line` on the VCOM UART and stops. A hard fault prints `fault: CFSR` and the fault status.

The `-d` option on the `mcconfig` command line selects a debug build.

<a id="build-instrumented"></a>
### Instrumented
An instrumented build is used for debugging native code. The JavaScript debugger is disabled. Instrumentation data usually available in xsbug is output to the serial console once a second as `instruments:` lines. `trace` output appears on the same port. The makefile does not start `serial2xsbug` for `-i`.

The `-i` option on the `mcconfig` command line selects an instrumented build.

<a id="build-release"></a>
### Release
A release build is for production. The JavaScript debugger is disabled, instrumentation statistics are not collected, and serial console output is suppressed. Asserts and hard faults halt silently.

Omitting both the `-d` and `-i` options on the `mcconfig` command line selects a release.

`-t build` compiles and links `xs_gecko2.hex` and does not flash. `-t deploy` flashes an existing build. The default target flashes with Commander (`flash xs_gecko2.hex --device EFR32MG26B510F3200IM68`), then connects a debugger at 115200 8N1 on the board controller's virtual COM port.

<a id="mac"></a>
## macOS

The Moddable SDK build for gecko2 uses Simplicity SDK 2026.6.2, GNU Arm 14.2.rel1, and Commander 1.25, all registered by Simplicity Studio 6.

Studio 5 and Gecko SDK 4.4.x remain the Series 1 toolchain. Do not point `gecko2` at `~/SimplicityStudio/SDKs/gecko_sdk`.

<a id="mac-instructions"></a>
### Installing

1. Install the Moddable SDK tools by following the instructions in the [Getting Started document](./../../Moddable%20SDK%20-%20Getting%20Started.md). `$MODDABLE` must point at the checkout you are building.

2. Install Simplicity Studio 6 and, from its package manager, Simplicity SDK 2026.6.2. Studio writes the SDK path to `~/.silabs/sdks.json` and the GCC and Commander paths to `~/.silabs/tools.json`. The build reads those files. A different SDK version is refused.

3. Connect the xG26 Dev Kit to the Mac with the board-controller USB. Leave the power switch on AEM.

4. Verify the setup by building `helloworld`:

	```text
	cd ${MODDABLE}/examples/helloworld
	mcconfig -d -m -p gecko2/xg26
	```

Override the defaults by exporting `SIMPLICITY_SDK_DIR`, `GECKO2_GCC`, or `GECKO_COMMANDER` (or `COMMANDER`) before `mcconfig`.

<a id="mac-troubleshooting"></a>
### Troubleshooting

When you're trying to install applications, you may experience roadblocks in the form of errors or warnings; this section explains some common issues on macOS and how to resolve them.

For issues that are common on macOS, Windows, and Linux, see the [Troubleshooting section](#troubleshooting) at the bottom of this document.

#### Device not connected

If Commander reports that it cannot connect to a J-Link, check the USB cable, leave the power switch on AEM, and confirm `commander adapter probe` lists the kit. Set `GECKO_SERIAL` to the VCOM device when the port name is not the first `/dev/cu.usbmodem*` or `/dev/cu.JLink*` match.

The debugger UART is USART0, TX PA5, RX PA6, 115200 8N1, no flow control. There is no VCOM enable pin. In a debug or instrumented build those two pins and USART0 are reserved. This USART is not `serial.default`.

The `port` of an `embedded:io/serial` instance is the EUSART number. Port 1, EUSART1, is the default and the only port on MG24. MG26 also has ports 2 and 3. EUSART0 is not a port: it is the low-energy instance, and it does not transmit at the clock a UART uses. SPI shares EUSART1 and later, taking the first one that is not already open. The receive and transmit buffers are 256 bytes each. Change them with `defines.serial.rx.bufsize` and `defines.serial.tx.bufsize`, each a power of two.

<a id="win"></a>
## Windows

Install Simplicity Studio 6 and Simplicity SDK 2026.6.2 the same way as on macOS. If the build does not find `~/.silabs/sdks.json` or Commander, set `SIMPLICITY_SDK_DIR`, `GECKO2_GCC`, and `GECKO_COMMANDER` to the Studio 6 install.

<a id="win-instructions"></a>
### Installing

1. Install the Moddable SDK tools by following the instructions in the [Getting Started document](./../../Moddable%20SDK%20-%20Getting%20Started.md).

2. Install Simplicity Studio 6 and Simplicity SDK 2026.6.2.

3. Verify the setup:

	```text
	cd %MODDABLE%\examples\helloworld
	mcconfig -d -m -p gecko2/xg26
	```

<a id="lin"></a>
## Linux

Install Simplicity Studio 6 and Simplicity SDK 2026.6.2 the same way as on macOS. If the build does not find `~/.silabs/sdks.json` or Commander, set `SIMPLICITY_SDK_DIR`, `GECKO2_GCC`, and `GECKO_COMMANDER`.

<a id="lin-instructions"></a>
### Installing

1. Install the Moddable SDK tools by following the instructions in the [Getting Started document](./../../Moddable%20SDK%20-%20Getting%20Started.md).

2. Install Simplicity Studio 6 and Simplicity SDK 2026.6.2.

3. Verify the setup:

	```text
	cd ${MODDABLE}/examples/helloworld
	mcconfig -d -m -p gecko2/xg26
	```

<a id="pins"></a>
## Pins and IO

A pin number is `port * 16 + index`. PA0 is 0, PB0 is 16, PC0 is 32, and PD0 is 48. This part has ports A through D.

On `gecko2/xg26` the Si7021, Si7210, VEML6035, and BMP384 are `device.sensor.Humidity`, `device.sensor.Magnetometer`, `device.sensor.Light`, and `device.sensor.Barometer`. They share I2C SDA PC5 and SCL PC4. PC9 powers that group and stays high while any of them is open. `build/devices/gecko2/examples/xg26/sensors` samples all four. The ICM-40627 remains `device.sensor.IMU` on its own SPI bus.

The host clock is the 39 MHz HFXO, multiplied by the DPLL to 78 MHz (`N` 3039, `M` 1519) and selected as `SYSCLK`. The HFXO load capacitance is the factory token, or 140 when that token is blank. The C heap is 494 KB and the C stack is 8 KB. The JavaScript `creation.static` block is 398 KB, which must stay smaller than that heap. On a Bluetooth image, libc `malloc` is the Silicon Labs memory manager, so the JavaScript block and the Bluetooth host share that heap.

Interrupt handlers, such as the ones behind `embedded:io/digital` and `embedded:io/serial`, post their notifications from a fixed pool of messages because they cannot allocate memory. The pool holds 2 messages. When it is full, the runtime traces `message pool full` and the notification waits for the next interrupt. A full pool is a configuration error: applications with many instances that receive interrupts at the same time should make the pool larger with `defines.task.messagePool`:

```json
"defines": {
	"task": {
		"messagePool": 4
	}
}
```

The tail of internal flash is regions of 8 KB pages. NVM3, Silicon Labs' object store, is 40 KB. It holds Key-Value storage (`embedded:storage/key-value`, include `$(EMBEDDED)/storage/key-value`), the Bluetooth stack's built-in bonding database, and PSA Internal Trusted Storage, and is in every image that uses one of them. `xs_test` is 32 KB (`embedded:storage/flash`, include `$(EMBEDDED)/storage/flash`). `storage` is the 128 KB littlefs volume (`embedded:storage/files`, include `$(EMBEDDED)/storage/files`). The last 16 KB is not used. Flashing an application does not erase them. To erase Key-Value storage and forget all bonds, erase NVM3, for example `flash erase_address 0x0814A000 0xA000` in OpenOCD on MG24.

Key-Value storage holds at most 128 values in all domains together. A domain name is at most 31 bytes and a key at most 63. A value and its names share one NVM3 object of at most 254 bytes: 3 bytes of header, the domain, the key, then the value. A write past these limits throws (`full`, or `RangeError` for a value that is too big).

OTA is optional. Include `$(EMBEDDED)/update` to reserve it. That manifest links an 8 KB stub at `0x08000000` and splits the flash below the tail into two equal slots. `embedded:storage/flash` then publishes `running` (the executing slot, read-only) and `nextota` (the other slot, minus the 8 KB boot mark). `update.complete` writes the mark and returns. The stub copies the new image over the running slot on the next reset. An application that does not include the update manifest keeps a single image at `0x08000000` and does not reserve a second slot.

The xG26 Dev Kit also has an 8 MB Macronix MX25R6435F. The target defines `flash.external`, and `embedded:storage/flash` then publishes a partition named `external` (SCLK PC1, MISO PC2, MOSI PC3, chip select PA7). The chip is put in deep power-down at startup and stays there until that partition is opened. A target that does not define `flash.external` does not build the driver. The IMU uses the same SPI pins with chip select PC0, so the external partition and `device.spi.default` cannot be open together.

<a id="bluetooth"></a>
## Bluetooth

The Silicon Labs Bluetooth stack, including RAIL, is linked when the application includes the ECMA-419 BLE peripheral or central. The digital-only helloworld image does not include it. A Bluetooth image starts the 32.768 kHz LFXO, routes it to SYSRTC, puts the buck DCDC in regulation with the +10 dBm peak current, and initializes the sleep timer, the power manager, the PA table, and PSA Crypto before the stack.

Zigbee, Thread, Matter, Wi-Fi, and audio output stay out. The ICS-43434 microphone is `embedded:io/audio/in` on USART1 (clock PD3, data PD4, word select PD5, enable PC8) so USART0 remains the debugger. `examples/embedded/io/audio/in/levelmonitor` prints the average sample. An MG24 image that includes the ECMA-419 Bluetooth central or peripheral links the xG24 controller and the 20 dBm PA table.
