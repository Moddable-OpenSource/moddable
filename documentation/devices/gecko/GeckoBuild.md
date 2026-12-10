# Using the Moddable SDK with Gecko
Copyright 2016-2026 Moddable Tech, Inc.<BR>
Revised: December 9, 2026

This document describes how to build and flash Moddable applications for Silicon Labs EFR32 boards from the command line. Series 2 parts, including the xG26 Dev Kit, are built with the gecko2 platform. See [Using the Moddable SDK with Gecko2](../gecko2/gecko2.md).

Three targets build an image:

- `gecko/mighty` is radio board BRD4162A on Wireless Starter Kit mainboard BRD4001A. Part `EFR32MG12P332F1024GL125` (Cortex-M4, 1 MB flash, 256 KB RAM).
- `gecko/thunderboard2` is Thunderboard Sense 2, board BRD4166A. Same part as Mighty Gecko.
- `gecko/blue` is radio board BRD4100A. Part `EFR32BG1P232F256GM48` (Cortex-M4, 256 KB flash, 31 KB RAM).

`mcconfig` compiles, links, and flashes the image. There is no Simplicity Studio project step and no `xs_gecko.a` archive.

> Note: [Gecko Series 2](../gecko2/gecko2.md) is recommended for new designs.

## Requirements

- The Moddable SDK, with its tools built. See [Getting Started](../../Moddable%20SDK%20-%20Getting%20Started.md). `$MODDABLE` must point at the checkout you are building.
- Simplicity Studio 5, which supplies Gecko SDK 4.4.x. The default SDK directory is `~/SimplicityStudio/SDKs/gecko_sdk`. The build reads `sdk_version` from `gecko_sdk.slcs` and refuses any SDK that is not 4.4.x.
- Commander, used only when flashing. The default path is inside Simplicity Studio:

	`/Applications/Simplicity Studio.app/Contents/Eclipse/developer/adapter_packs/commander/Commander.app/Contents/MacOS/commander`

- The GNU Arm embedded toolchain (`arm-none-eabi-gcc`) on `PATH`. Homebrew's toolchain is also found at `/opt/homebrew/bin` and `/usr/local/bin`.

Override the defaults by exporting `GECKO_SDK_DIR`, `GECKO_GCC`, or `GECKO_COMMANDER` (or `COMMANDER`) before `mcconfig`.

## Build and flash

```text
cd $MODDABLE/examples/helloworld
mcconfig -d -m -p gecko/mighty
mcconfig -d -m -p gecko/thunderboard2
mcconfig -d -m -p gecko/blue
```

`-m` is required. Without it, `mcconfig` writes the makefile and exits.

`-t build` compiles and links `xs_gecko.hex` and does not flash. `-t deploy` flashes an existing build. The default target flashes with Commander, then connects a debugger at 115200 8N1 on the board controller's virtual COM port. `-d` opens the xsbug application. `-dl` opens xsdb. `-dn` flashes and does not open a debugger.

The debugger UART is the onboard VCOM, not an external FTDI adapter: USART0, TX PA0 location 0, RX PA1 location 0, VCOM enable PA5 driven high. In a debug build those three pins and USART0 are reserved for the xsbug protocol. An instrument build (`-i`) uses the same pins as a plain-text console at 115200 8N1, so `instruments:` lines and `trace` output appear on that port. A release build leaves them free.

If no `/dev/cu.usbmodem*` or `/dev/cu.JLink*` port is present, the link still succeeds and the makefile prints a hint. Set `GECKO_SERIAL` to the VCOM device when the port name is not the first match.

## Pins

A pin number is `port * 16 + index`. PA0 is 0, PB0 is 16, PC0 is 32, PD0 is 48, PE0 is 64, and PF4 is 84.

The Mighty Gecko provider (`build/devices/gecko/targets/mighty/host/provider.js`) publishes:

| Name | Pins |
| :--- | :--- |
| `device.pin.led`, `led1`, `led2` | PF4 (84), PF4 (84), PF5 (85) |
| `device.pin.button`, `button1`, `button2` | PF6 (86), PF6 (86), PF7 (87) |
| `device.spi.default` | clock PA8 (8), out PA7 (7), in PA6 (6) |
| `device.i2c.default` | data PC11 (43), clock PC10 (42) |
| `device.pin.sensorEnable` | PB10 (26). Powers the mainboard Si7021 and connects it to `device.i2c.default`. |

The Thunderboard Sense 2 provider (`build/devices/gecko/targets/thunderboard2/host/provider.js`) publishes:

| Name | Pins |
| :--- | :--- |
| `device.pin.led`, `led1`, `led2` | PD8 (56, red), PD8 (56), PD9 (57, green). Active high. |
| `device.pin.button`, `button1`, `button2` | PD14 (62), PD14 (62), PD15 (63) |
| `device.i2c.default` | data PC4 (36), clock PC5 (37). I2C1, location 17. |
| `device.i2c.gas` | data PB6 (22), clock PB7 (23). Same I2C1, location 6. |
| `device.pin.sensorEnable` | PF9 (89). Powers the Si7021 (0x40) and the BMP280 (0x77) on `device.i2c.default`. |
| `device.pin.gasEnable`, `gasWake` | PF14 (94) high powers the CCS811. PF15 (95) low wakes it. |

`examples/drivers/sensors/thunderboard2` samples the Si7021, the BMP280, and the CCS811. Si1133 and Si7210 have no driver in this repository. The ICM-20948 driver speaks I2C, and the board connects that part with SPI. The microphone needs I2S.

The Blue Gecko provider (`build/devices/gecko/targets/blue/host/provider.js`) publishes:

| Name | Pins |
| :--- | :--- |
| `device.pin.led`, `led1`, `led2` | PF4 (84), PF4 (84), PF5 (85) |
| `device.pin.button`, `button1`, `button2` | PF6 (86), PF6 (86), PF7 (87) |
| `device.spi.default` | clock PC8 (40), out PC6 (38), in PC7 (39). USART1. |
| `device.i2c.default` | data PC11 (43), clock PC10 (42) |

Blue Gecko has 31 KB of RAM. Its C heap is 24 KB, its C stack is 4 KB, and the JavaScript `creation.static` block is 20 KB. Mighty Gecko and Thunderboard Sense 2 keep the 192 KB heap, 8 KB stack, and 128 KB block. This part has two USARTs and one I2C.

There is no `serial.default`, `analog.default`, or `pwm.default`. Mighty Gecko's expansion-header SPI signals are USART2, and their route locations are not one location: clock location 1, TX location 2, RX location 0. Thunderboard Sense 2 has no `spi.default`. Constructors take pin numbers and find a free route. A pin with no route throws.

IO is ECMA-419 (`embedded:io/*`):

| Class | Behavior |
| :--- | :--- |
| `embedded:io/digital` | Any free GPIO. Bank read and write, and `onReadable`. |
| `embedded:io/serial` | USART asynchronous. Debug builds keep USART0 for VCOM. |
| `embedded:io/spi` | USART synchronous. Chip select is a GPIO. |
| `embedded:io/i2c` | I2C0 or I2C1. A second pin pair on an open peripheral is selected for that transfer. Instances that share a peripheral use the same `hz`. |
| `embedded:io/analog` | ADC0, single-ended, VDD reference. Port C only (pins 32–47). Other ports throw `no ADC route`. |
| `embedded:io/pwm` | TIMER0 or TIMER1 compare output on a pin the route table supports. |

This target does not include BLE, RAIL, Zigbee, Wi-Fi, files, flash, Key-Value storage, a display, audio, the legacy `sleep` module, or VDAC.

## Other boards

`gecko/giant` and `gecko/thunderboard` are pin skeletons. Their manifests and `host/provider.js` files record the historical board, part, and pins. Building one stops before any compile:

```text
gecko/<board> is a pin skeleton only. The command-line images are gecko/mighty, gecko/thunderboard2, and gecko/blue
```

| Target | Board | Part | What was recorded |
| :--- | :--- | :--- | :--- |
| `gecko/giant` | STK3700 | EFM32GG990F1024 | LEDs PE2/PE3, buttons PB9/PB10. VCOM UART0 PE0/PE1, enable PF7. Expansion SPI USART1 PD0/PD1/PD2. I2C0 PD6/PD7. |
| `gecko/thunderboard` | BRD4160A | EFR32MG1P132F256GM48 | Board and part only. Onboard pins were not recorded. |

`-p gecko` with no subplatform is an error.
