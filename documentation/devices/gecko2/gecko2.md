# Using the Moddable SDK with Gecko2
Copyright 2026 Moddable Tech, Inc.<BR>
Revised: October 31, 2026

This document is a guide to building apps for Silicon Labs Series 2 EFR32 parts using the Moddable SDK. Series 1 boards stay on the [gecko](../gecko/GeckoBuild.md) platform.

The first target is `gecko2/xg26`, the xG26 Dev Kit (xG26-DK2608A, board BRD2608A). The part is `EFR32MG26B510F3200IM68`. There is no Wi-Fi on this part.

## Table of Contents

* [Overview](#overview)
* [Platforms](#platforms)
	* [xG26](#platforms-xg26)
* [Build Types](#builds)
	* [Debug](#build-debug)
	* [Instrumented](#build-instrumented)
	* [Release](#build-release)
* Setup instructions

	| [![Apple logo](./../../assets/moddable/mac-logo.png)](#mac) | [![Windows logo](./../../assets/moddable/win-logo.png)](#win) | [![Linux logo](./../../assets/moddable/lin-logo.png)](#lin) |
	| :--- | :--- | :--- |
	| •  [Installing](#mac-instructions)<BR>•  [Troubleshooting](#mac-troubleshooting) | •  [Installing](#win-instructions) | •  [Installing](#lin-instructions) |

* [Troubleshooting](#troubleshooting)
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
| xG26 Dev Kit<br>BRD2608A | `gecko2/xg26` | BLE<BR>Si7021, Si7210, VEML6035, BMP384<BR>ICM-40627 IMU<BR>LED and RGB PWM<BR>2 buttons | <li>[Product page](https://www.silabs.com/development-tools/wireless/efr32xg26-dev-kit)</li><li>[UG584](https://www.silabs.com/documents/public/user-guides/ug584-brd2608a.pdf)</li> |

The Seeed XIAO MG24 is a later `gecko2` target.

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

<a id="troubleshooting"></a>
## Troubleshooting

#### Missing `-m`

`mcconfig` without `-m` writes the makefile and exits 0. Always pass `-m` when you expect a compile or a flash.

#### Shared library directory

gecko2 apps of the same configuration share `build/tmp/gecko2/xg26/<debug|instrument|release>/lib`. Do not build two gecko2 apps in parallel. `mcconfig -t clean` deletes that shared directory.

#### PWM pin 5

Do not run the stock `examples/io/pwm/led` fade on pin 5. Pin 5 is PA5, USART0 TX, the debugger VCOM. Fade `device.pin.led` (PD7) instead. LED0 is active-low, so a high duty cycle turns it off.

#### Analog pin

`examples/io/analog` uses pin 0 (PA0). There is no onboard analog sensor. Pick a free GPIO.

<a id="pins"></a>
## Pins and IO

A pin number is `port * 16 + index`. PA0 is 0, PB0 is 16, PC0 is 32, and PD0 is 48. This part has ports A through D.

The host clock is the 39 MHz HFXO, multiplied by the DPLL to 78 MHz (`N` 3039, `M` 1519) and selected as `SYSCLK`. The HFXO load capacitance is the factory token, or 140 when that token is blank. The C heap is 494 KB and the C stack is 8 KB. The JavaScript `creation.static` block is 398 KB, which must stay smaller than that heap. On a Bluetooth image, libc `malloc` is the Silicon Labs memory manager, so the JavaScript block and the Bluetooth host share that heap.

The provider (`build/devices/gecko2/targets/xg26/host/provider.js`) publishes:

| Name | Pin |
| :--- | :--- |
| `device.pin.led` | PD7 (55). LED0, active low. Also `device.peripheral.led.Default`. |
| `device.pin.ledRed` | PD7 (55). RGB red PWM, active low. |
| `device.pin.ledGreen` | PA4 (4). RGB green PWM, active low. |
| `device.pin.ledBlue` | PB0 (16). RGB blue PWM, active low. |
| `device.pin.button` | PB2 (18). Button0. Also `device.peripheral.button.Default`. |
| `device.pin.button1` | PB3 (19). Button1. Also `device.peripheral.button.B`. |
| `device.pin.sensorEnable` | PC9 (41). Active high. Powers the Si7021, Si7210, VEML6035, and BMP384. |
| `device.pin.imuEnable` | PA10 (10). Active high. Powers the ICM-40627. This is not the I2C sensor rail. |
| `device.pin.imuInterrupt` | PB1 (17). ICM-40627 interrupt. The poll example does not use it. |
| `device.i2c.default` | SDA PC5 (37), SCL PC4 (36). |
| `device.spi.imu` | SCLK PC1 (33), MOSI PC3 (35), MISO PC2 (34), CS PC0 (32). Mode 0. |
| `device.sensor.IMU` | ICM-40627 on `device.spi.imu`. Powers `imuEnable`. |

`examples/io/digital/blink` drives the LED pin high for on. On this board that turns LED0 off. The shared example is unchanged.

IO in this image is `embedded:io/digital`, `embedded:io/i2c`, `embedded:io/spi`, `embedded:io/analog`, and `embedded:io/pwm`. SMBus is the JavaScript wrapper on I2C.

| Example | Part | Driver |
| :--- | :--- | :--- |
| `examples/drivers/sensors/si7020` | Si7021 | `embedded:sensor/Humidity-Temperature/SI7020` |
| `examples/drivers/sensors/si7210` | Si7210 | `embedded:sensor/Magnetometer/SI7210` |
| `examples/drivers/sensors/veml6035` | VEML6035 | `embedded:sensor/AmbientLight/VEML6035` |
| `examples/drivers/sensors/bmp384` | BMP384 at I2C `0x77` | `embedded:sensor/Barometer-Temperature/BMP384` |
| `examples/drivers/sensors/icm40627` | ICM-40627 | `embedded:sensor/Accelerometer-Gyroscope/ICM40627` |

The part on the humidity example is an Si7021. The SI7020 driver speaks that command set. The Si7210 measures the field perpendicular to the package and reports it as `z` in microtesla, on the ±20 mT scale. BMP384 is a different chip from BMP280. The ICM-40627 example polls acceleration in m/s² and rotation in rad/s. At rest, one accelerometer axis is near ±9.8 and the gyroscope axes are near 0.

The tail of internal flash is three regions of 8 KB pages. `xs_test` is 32 KB (`embedded:storage/flash`, include `$(MODDABLE)/modules/io/flash`). `storage` is the 128 KB littlefs volume (`embedded:storage/files`, include `$(MODDABLE)/modules/io/files`). Key-Value is the last 16 KB (`embedded:storage/key-value`, include `$(MODDABLE)/modules/io/storage`). It does not use nvm3. `examples/io/storage/webstorage` is the check. The external MX25 is not this store.

<a id="testing"></a>
## Testing

`testmc` runs the Moddable SDK module tests on the board. Build it debug with xsdb:

```text
cd $MODDABLE/tools/testmc
mcconfig -dl -m -p gecko2/xg26
```

At the `(xsdb)` prompt, `test` paths are relative to `$MODDABLE/tests`. Start with a small suite:

```text
(xsdb) test modules/data/crc
```

There is no display, Wi-Fi, audio, or OTA on this target. Those tests fail at import. `modules/io/flash` and `modules/io/files` use the internal-flash partitions above. Digital, I²C, PWM, SPI, and Key-Value tests use the pin map in `tools/testmc/manifest.json`. Digital read/write tests that expect two pins jumpered need a wire between the first two `config.digital` pins (PA7 and PA8).

<a id="bluetooth"></a>
## Bluetooth

The Silicon Labs Bluetooth stack, including RAIL, is linked when the application includes the ECMA-419 BLE peripheral or central. The digital-only helloworld image does not include it. A Bluetooth image starts the 32.768 kHz LFXO, routes it to SYSRTC, puts the buck DCDC in regulation with the +10 dBm peak current, and initializes the sleep timer, the power manager, the PA table, and PSA Crypto before the stack.

Zigbee, Thread, Matter, Wi-Fi, external flash, OTA, a display, and audio stay out. The Seeed XIAO MG24 is a later `gecko2` target, not this one.
