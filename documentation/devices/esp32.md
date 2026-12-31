# Using the Moddable SDK with ESP32
Copyright 2016-2026 Moddable Tech, Inc.<BR>
Revised: December 7, 2026

This document provides a guide to building apps for the ESP32 line of SoCs from Espressif. The Moddable SDK supports [ESP32](https://www.espressif.com/en/products/socs/esp32), [ESP32-S2](https://www.espressif.com/en/products/socs/esp32-s2), [ESP32-S3](https://www.espressif.com/en/products/socs/esp32-s3), [ESP32-C3](https://www.espressif.com/en/products/socs/esp32-c3), [ESP32-C5](https://www.espressif.com/en/products/socs/esp32-c5), [ESP32-C6](https://www.espressif.com/en/products/socs/esp32-c6), [ESP32-H2](https://www.espressif.com/en/products/socs/esp32-h2), and [ESP32-P4](https://www.espressif.com/en/products/socs/esp32-p4).

## Table of Contents

* [Overview](#overview)
* [Platforms](#platforms)
	* [ESP32](#platforms-esp32)
	* [ESP32-S2](#platforms-esp32-s2)
	* [ESP32-S3](#platforms-esp32-s3)
	* [ESP32-S3 Cameras](#platforms-esp32-s3-cameras)
	* [ESP32-C3](#platforms-esp32-c3)
	* [ESP32-C5](#platforms-esp32-c5)
	* [ESP32-C6](#platforms-esp32-c6)
	* [ESP32-H2](#platforms-esp32-h2)
	* [ESP32-P4](#platforms-esp32-p4)
	* [Specifying ESP32 Subclass in Manifest](#platforms-manifest)
* [Build Types](#builds)
	* [Debug](#build-debug)
	* [Instrumented](#build-instrumented)
	* [Release](#build-release)
* Setup instructions

	| [![Apple logo](./../assets/moddable/mac-logo.png)](#mac) | [![Windows logo](./../assets/moddable/win-logo.png)](#win) | [![Linux logo](./../assets/moddable/lin-logo.png)](#lin) |
	| :--- | :--- | :--- |
	| •  [Installing](#mac-instructions)<BR>•  [Troubleshooting](#mac-troubleshooting)<!-- <BR>•  [Updating](#mac-update) --> | •  [Installing](#win-instructions)<BR>•  [Troubleshooting](#win-troubleshooting)<!-- <BR>•  [Updating](#win-update) --> | •  [Installing](#lin-instructions)<BR>•  [Troubleshooting](#lin-troubleshooting)<!-- <BR>•  [Updating](#lin-update) -->

* [Troubleshooting](#troubleshooting)
* [Using USB on ESP32](#using_usb)
	* [Multi-port devices](#usb_multiport)
	* [Build configuration](#usb_build)
	* [TinyUSB](#usb_tinyusb) (esp32s2, esp32s3)
	* [Serial-JTAG](#usb_serial_jtag) (esp32s3, esp32c3, esp32c5, esp32c6, esp32h2)
* [Using Components from the ESP Component Registry and ESP-IDF](#idf-components)


<a id="overview"></a>
## Overview

Before you can build applications, you need to:

- Install the Moddable SDK and build its tools
- Install the required drivers and development tools for the ESP32 platform

The instructions below will have you verify your setup by running the `helloworld` example on your device using `mcconfig`, a command line tool that builds and runs Moddable applications.

> See the [Tools documentation](./../tools/tools.md) for more information about `mcconfig`


When building with `mcconfig`, you specify your device target by providing the **platform identifier** of your development board to the `-p` argument. For example, use the following command to build for Moddable Six:

```text
mcconfig -d -m -p esp32/moddable_six
```

A list of available ESP32, ESP32-S2, ESP32-S3, ESP32-C3, ESP32-C5, ESP32-C6, ESP32-H2 and ESP32-P4 subplatforms and their platform identifiers is provided in the **Platforms** section below.

<a id="platforms"></a>
## Platforms

<a id="platforms-esp32"></a>
### ESP32

ESP32 has the following features:

- 240 MHz processor
- Dual core
- Wi-Fi
- BLE
- 520 KB RAM
- 4 MB flash

The Moddable SDK supports many devices built on ESP32. The following table lists each device, its platform identifier, a list of key features specific to the device, and links to additional resources.

| Name | Platform identifier | Key features | Links |
| :---: | :--- | :--- | :--- |
| <img src="./../assets/devices/moddable-two.png" width=125><BR>Moddable Two | `esp32/moddable_two`<BR>`simulator/moddable_two` | **2.4" IPS display**<BR>240 x 320 QVGA<BR>16-bit color<BR>Capacitive touch<BR><BR>20 External pins  | <li>[Moddable Two developer guide](./moddable-two.md)</li><li>[Moddable product page](https://www.moddable.com/hardware)</li> |
| <img src="./../assets/devices/moddable-display-2.png" width=125><BR>Moddable Display 2 | `esp32/moddable_display_2`<BR>`simulator/moddable_two` | **2.4" IPS display**<BR>240 x 320 QVGA<BR>16-bit color<BR>Capacitive touch<BR><BR>20 External pins  | <li>[Moddable Display developer guide](./moddable-display.md)</li><li>[Moddable product page](https://www.moddable.com/hardware)</li> |
| ![ESP32](./../assets/devices/esp32.png)<BR>Node MCU ESP32 | `esp32/nodemcu` | |
| ![M5Stack](./../assets/devices/m5stack.png)<BR> M5Stack | `esp32/m5stack` | **1.8" LCD display**<BR>320 x 240 QVGA<BR>16-bit color<BR><BR>Audio playback<BR>NeoPixels<BR>SD card  | <li>[Product page](https://m5stack.com/collections/m5-core/products/basic-core-iot-development-kit)</li> |
| ![M5Stack Fire](./../assets/devices/m5stack-fire.png)<BR>M5Stack Fire | `esp32/m5stack_fire` | **1.8" LCD display**<BR>320 x 240 QVGA<BR>16-bit color<BR><BR>Audio playback<BR>Accelerometer<BR>NeoPixels<BR>SD card | <li>[Product page](https://m5stack.com/collections/m5-core/products/fire-iot-development-kit?variant=16804798169178)</li> |
| ![M5Stick C](./../assets/devices/m5stick-c.png)<BR>M5Stick C | `esp32/m5stick_c`<BR>`simulator/m5stick_c` | **0.96" LCD display**<BR>80 x 160<BR>16-bit color<BR><BR>IMU<BR>Microphone | <li>[Product page](https://m5stack.com/collections/m5-core/products/stick-c?variant=17203451265114)</li> |
| ![M5Stick C PLUS](./../assets/devices/m5stick-cplus.png)<BR>M5Stick C PLUS | `esp32/m5stick_cplus` | **1.14" LCD display**<BR>135 x 240<BR>16-bit color<BR><BR>IMU<BR>Microphone | <li>[Product page](https://docs.m5stack.com/en/core/m5stickc_plus)</li> |
| ![M5Stack Core2](./../assets/devices/m5stack_core2.png)<BR> M5Stack Core2 | `esp32/m5stack_core2` | **1.8" LCD display**<BR>320 x 240 QVGA<BR>16-bit color<BR>Touch screen<BR><BR>Speaker<BR>Microphone<BR>IMU<BR>BM8563 RTC<BR>8MB PSRAM<BR>SD card  | <li>[Product page](https://shop.m5stack.com/products/m5stack-core2-esp32-iot-development-kit)</li> |
|  ![M5Atom](./../assets/devices/m5atom.png)<BR>M5Atom | `esp32/m5atom_echo`<BR>`esp32/m5atom_lite`<BR>`esp32/m5atom_matrix` | 5 x 5 RGB LED matrix panel<BR><BR>MPU6886 Inertial Sensor<BR>6 External Pins | <li>[Product page](https://m5stack.com/collections/m5-atom/products/atom-matrix-esp32-development-kit)</li> |
|  ![M5AtomU](./../assets/devices/m5atomu.png)<BR>M5AtomU | `esp32/m5atom_u` | Neopixel, 1 button<BR>Microphone<BR>6 External Pins | <li>[Product page](https://docs.m5stack.com/en/core/atom_us)</li> |
|  <img src="./../assets/devices/m5paper.png" width=125><BR>M5 Paper | `esp32/m5paper`<BR>`simulator/m5paper` | **960 x 540 ePaper touch screen**<BR>Temperature sensor<BR>SD card | <li>[Product page](https://shop.m5stack.com/products/m5paper-esp32-development-kit-960x540-4-7-eink-display-235-ppi?variant=37595977908396)</li><li>[Moddable SDK docs](./m5paper.md)</li> |
| <img src="./../assets/devices/m5coreink.png" width=125><BR>M5Core Ink | `esp32/m5core_ink ` | **200 x 200 ePaper display**<BR>Buzzer<BR>Dial | <li>[Product page](https://shop.m5stack.com/products/m5stack-esp32-core-ink-development-kit1-54-elnk-display)</li><li>[Moddable SDK docs](./m5core_ink.md)</li> |
|  <img src="./../assets/devices/heltecwifikit32.png" width=125><BR> Heltec WiFi Kit 32 | `esp32/heltec_wifi_kit_32` | **128 x 64 OLED display** | <li>[Product page](https://heltec.org/project/wifi-kit-32/)</li> |
|  <img src="./../assets/devices/wemos_oled_lolin32.png" width=125><BR> Wemos OLED Lolin32 | `esp32/wemos_oled_lolin32` | **128 x 64 OLED display**<BR>No built-in LED's | <li>[Additional information](https://randomnerdtutorials.com/esp32-built-in-oled-ssd1306/)</li> |
|  <img src="https://cdn.sparkfun.com//assets/parts/1/1/5/6/4/13907-01.jpg" width=125><BR>SparkFun Thing | `esp32/esp32_thing` | | <li>[Product page](https://www.sparkfun.com/products/13907)</li> |
|  <img src="https://cdn.sparkfun.com//assets/parts/1/4/2/4/1/15663-SparkFun_Thing_Plus_-_ESP32_WROOM-01.jpg" width=125><BR>SparkFun Thing Plus | `esp32/esp32_thing_plus ` | | <li>[Product page](https://www.sparkfun.com/products/15663)</li> |
| <img src="https://cdn.sparkfun.com//assets/parts/1/3/2/0/9/14917_-_356-ESP-WROVER-KIT_3_Edit.jpg" width=125><BR>ESP32 WRover Kit | `esp32/wrover_kit` | | <li>[Product page](https://www.adafruit.com/product/3384)</li> |
|  <img src="https://media-cdn.seeedstudio.com/media/catalog/product/cache/b5e839932a12c6938f4f9ff16fa3726a/1/0/102991455_preview-07.png" width=125><BR> Wireless Tag WT32-ETH01 | `esp32/wt32_eth01` | **Built-in Ethernet** | <li>[Product page](http://www.wireless-tag.com/portfolio/wt32-eth01/)</li> |
|  <img src="https://docs.espressif.com/projects/esp-dev-kits/en/latest/esp32/_images/esp32-ethernet-kit-v1.2-overview.png" width=125><BR> Espressif ESP32 Ethernet Kit | `esp32/ethernet_devkit` | **Built-in Ethernet** | <li>[Product page](https://docs.espressif.com/projects/esp-dev-kits/en/latest/esp32/esp32-ethernet-kit/user_guide.html)</li> |
| <img src="./../assets/devices/lilygo-ttgo.png" width=125><BR>Lilygo TTGO | `esp32/lilygo_ttgo` | **135 x 240 IPS display**<br>Button | <li>[Product page](https://www.lilygo.cc/products/lilygo%C2%AE-ttgo-t-display-1-14-inch-lcd-esp32-control-board)</li> |
| Moddable Zero | `esp32/moddable_zero` | | <li>[Wiring guide](../displays/wiring-guide-generic-2.4-spi-esp32.md)</li> |


<a id="platforms-esp32-s2"></a>
### ESP32-S2

ESP32-S2 has the following features:

- 240 MHz processor
- Wi-Fi
- 320 KB RAM
- External SRAM support
- 4 MB flash on popular modules

The Moddable SDK supports two ESP32-S2 development kits from Espressif. The following table lists each device, its platform identifier, a list of key features specific to the device, and links to additional resources.

| Name | Platform identifier | Key features | Links |
| :---: | :--- | :--- | :--- |
|  <img src="https://dl.espressif.com/dl/schematics/pictures/esp32-s2-kaluga-1-kit-v1.0-3d.png" width=125><BR>Kaluga | `esp32/kaluga` | **3.2" LCD display**<BR>320 x 240 QVGA<BR>16-bit color<BR><BR>2 MB SRAM<BR>Speaker and Audio Playback<BR>Touch Pad Panel<BR>NeoPixel LED | <li>[Moddable blog post](https://blog.moddable.com/blog/espidf42/)</li><li>[Product page](https://docs.espressif.com/projects/esp-idf/en/latest/esp32s2/hw-reference/esp32s2/user-guide-esp32-s2-kaluga-1-kit.html)</li> |
|  <img src="./../assets/devices/esp32s2-saola.jpg" width=125><BR>Saola<BR>(WROOM & WROVER versions) | `esp32/saola_wroom` <BR> `esp32/saola_wrover`| NeoPixel LED<BR>2 MB SRAM (WROVER version only)| <li>[Moddable blog post](https://blog.moddable.com/blog/espidf42/)</li><li>[Product page](https://docs.espressif.com/projects/esp-idf/en/latest/esp32s2/hw-reference/esp32s2/user-guide-saola-1-v1.2.html)</li> |
| <img src="./../assets/devices/adafruit-qtpys2.png" width=125><BR>Adafruit<BR>QT Py ESP32-S2 | `esp32/qtpys2` |  Neopixel, 1 button, STEMMA/QWIIC | <li>[Product page](https://www.adafruit.com/product/5325)</li>|
| <img src="../assets/devices/xiao-qtpy-ili9341-thumbnail.png" width=140></a><BR>ili9341 | `esp32/qtpys2_ili9341` | ili9341 QVGA display<BR>320 x 240<BR>16-bit color | <li>[Wiring Guide](../displays/images/xiao-qtpy-ili9341-wiring.png)</li> |
| <img src="./../assets/devices/lolin-s2-mini.png" width=100><BR>Lolin<BR>S2 Mini | `esp32/lolin_s2mini` |  1 button | <li>[Product guide](https://www.wemos.cc/en/latest/s2/s2_mini.html)</li>


<a id="platforms-esp32-s3"></a>
### ESP32-S3

ESP32-S3 is the successor to the original ESP32. It has the following features:

- 240 MHz processor (two cores)
- Wi-Fi
- BLE
- 512 KB RAM
- External PSRAM support
- 8 MB flash on popular modules

The Moddable SDK supports devices built on ESP32-S3. The following table lists each device, its platform identifier, a list of key features specific to the device, and links to additional resources.

| Name | Platform identifier | Key features | Links |
| :---: | :--- | :--- | :--- |
| <img src="./../assets/devices/moddable-six.jpg" width=200><BR>Moddable Six | `esp32/moddable_six`<BR> `simulator/moddable_six` | **2.4" IPS display**<BR>240 x 320 QVGA<BR>16-bit color<BR>8-bit parallel display bus<BR>Capacitive touch<BR>Neopixel<BR>Qwiic connector<BR>Optional speaker<br><BR>20 External pins  | <li>[Moddable Six developer guide](./moddable-six.md)</li><li>[Moddable product page](https://www.moddable.com/hardware)</li> |
| <img src="./../assets/devices/moddable-display-6.png" width=125><BR>Moddable Display 6 | `esp32/moddable_display_6`<BR>`simulator/moddable_six` | **2.4" IPS display**<BR>240 x 320 QVGA<BR>16-bit color<BR>8-bit parallel display bus<BR>Capacitive touch<BR>Neopixel<BR>Qwiic connector<BR>Optional speaker<br><BR>20 External pins  | <li>[Moddable Display developer guide](./moddable-display.md)</li><li>[Moddable product page](https://www.moddable.com/hardware)</li> |
|  <img src="./../assets/devices/esp32s3-devkitc.jpg" width=125><BR>ESP32-S3-DevKitC-1-N8 | `esp32/esp32s3` | |<li>[Product page](https://docs.espressif.com/projects/esp-idf/en/latest/esp32s3/hw-reference/esp32s3/user-guide-devkitc-1.html)</li> |
|  <img src="./../assets/devices/adafruit-qt-py-eps32-s3.png" width=125><BR>Adafruit QT Py ESP32-S3 | `esp32/qtpys3` | Neopixel, 1 button, STEMMA/QWIIC  | <li>[Product page](https://www.adafruit.com/product/5426)</li> |
|  <img src="./../assets/devices/adafruit-esp32-s3-tft-feather.png" width=125><BR>Adafruit ESP32-S3 TFT Feather | `esp32/feather_s3_tft` | 1.14" TFT display<BR> 240 x 135 16-bit color | <li>[Product page](https://www.adafruit.com/product/5483)</li>|
|<img src="./../assets/devices/m5atom_echo_s3r.png" width=125><BR>Atom Echo S3R| `esp32/m5atom_echo_s3r` |  Microphone<BR> Speaker<BR> 1 button|<li>[Product page](https://docs.m5stack.com/ja/core/Atom_EchoS3R)</li>|
|<img src="./../assets/devices/atoms3.png" width=125><BR>AtomS3| `esp32/m5atom_s3` |  0.85" IPS display<BR> 128 x 128 16-bit color<BR> 1 button<BR> IMU |<li>[Product page](https://docs.m5stack.com/en/core/AtomS3)</li>|
|<img src="./../assets/devices/atoms3_lite.png" width=125><BR>AtomS3 Lite| `esp32/m5atom_s3_lite` | Neopixel, 1 button |<li>[Product page](https://docs.m5stack.com/en/core/AtomS3%20Lite)</li>|
| <img src="./../assets/devices/m5atom_s3r.png" width=140></a><BR>M5 Atom S3R | `esp32/m5atom_s3r` | 0.85" IPS display<BR> 128 x 128 16-bit color<BR> 1 button<BR>BMI270 IMU<Br>8MB PSRAM| <li>[Product info](https://shop.m5stack.com/products/atoms3r-dev-kit)</li> |
| <img src="./../assets/devices/m5stick_s3.png" width=125><BR>M5StickS3 | `esp32/m5stick_s3` | 1.14" IPS display<BR>135 x 240 16-bit color<BR>2 buttons<BR>BMI270 IMU<BR>Microphone<BR>Speaker<BR>8MB PSRAM<BR>Battery | <li>[Product page](https://docs.m5stack.com/en/core/StickS3)</li> |
| <img src="./../assets/devices/m5stopwatch.png" width=125><br>M5Stack StopWatch | `esp32/m5stopwatch` | 1.75" round AMOLED<BR>468 x 468 16-bit color<BR>Capacitive touch<BR>2 buttons<BR>BMI270 IMU<BR>RX8130CE RTC<BR>Microphone<BR>Speaker<BR>8MB PSRAM<BR>Battery | <li>[Product page](https://docs.m5stack.com/en/core/StopWatch)</li> |
|<img src="./../assets/devices/m5dial.png" width=125><BR>M5Dial| `esp32/m5dial` | 1.28" IPS 240×240 Round Display, Touch, 1 button,Rotary Encoder, RTC |<li>[Product page](https://docs.m5stack.com/en/core/M5Dial)</li>|
|<img src="./../assets/devices/m5dualkey.png" width=125><BR>M5Dualkey| `esp32/m5dualkey` | 2 button<BR>2 LED<BR>Battery |<li>[Product page](https://docs.m5stack.com/ja/chain/Chain_DualKey)</li>|
|<img src="./../assets/devices/m5stamp_s3.png" width=125><BR>M5Stamp S3| `esp32/m5stamp_s3` | Neopixel, 1 button |<li>[Product page](https://shop.m5stack.com/products/m5stamp-esp32s3-module)</li>|
| <img src="./../assets/devices/lilygo-qt-pro-s3.png" width=100><BR>Lilygo T-QT ESP32-S3 | `esp32/lilygo_t_qt` | 0.85" LCD display<br>128 x 128 16 bit color<br>2 buttons<br>Qwiic connector | <li>[Product page](https://www.lilygo.cc/products/t-qt-v1-1)</li>|
| LILYGO T-Circle S3 | `esp32/lilygo_tcircle_s3` | 160 x 160 round LCD<br>CST816D touch<br>BOOT button<br>Speaker, PDM microphone (V1.1)<br>APA102 RGB LED | <li>[Board notes](../../examples/drivers/lilygo-tcircle-s3/readme.md#lilygo-tcircle-s3)</li><li>[Hardware test](../../examples/drivers/lilygo-tcircle-s3)</li> |
| <img src="./../assets/devices/lilygo-t-display-s3.png" width=100><BR>Lilygo T-Display-S3 | `esp32/lilygo_tdisplay_s3` | 1.9" LCD display<br>170 x 320 16 bit color<br>8-bit parallel display<br>Touch<br>2 buttons<br>Qwiic connector<br> | <li>[Product page](https://www.lilygo.cc/products/t-display-s3)</li>|
| <img src="./../assets/devices/lilygo-t-display-s3-amoled.png" width=100><BR>Lilygo T-Display-S3 AMOLED | `esp32/lilygo_tdisplay_s3_amoled` | 1.91" AMOLED display<br>240 x 536 16 bit color<br>QSPI display<br>2 buttons<br>Qwiic connector<br> | <li>[Product page](https://www.lilygo.cc/products/t-display-s3-amoled)</li>|
| <img src="./../assets/devices/lilygo-t-display-s3-amoled-143.png" width=100 alt="Lilygo T-Display-S3 AMOLED 1.43"><BR>Lilygo T-Display-S3 AMOLED 1.43 | `esp32/lilygo_tdisplay_s3_amoled_143` | 1.43" round AMOLED display<BR>466 x 466 16-bit color<BR>QSPI display<BR>Capacitive touch<BR>PCF8563 RTC<BR>SD card slot<BR>16MB Flash / 8MB PSRAM | <li>[Board guide](./lilygo-t-display-s3-amoled-143.md)</li><li>[Product page](https://lilygo.cc/en-us/products/t-display-s3-amoled-1-64?variant=44507650556085)</li> |
| <img src="./../assets/devices/xiao-esp32c3.png" width=125><BR>Seeed Studio<BR>XIAO ESP32S3 | `esp32/xiao_esp32s3` | 1 button | <li>[Product page](https://www.seeedstudio.com/XIAO-ESP32S3-p-5627.html)</li>|
| <img src="../assets/devices/xiao-qtpy-ili9341-thumbnail.png" width=140></a><BR>ili9341 | `esp32/qtpys3_ili9341`<br>`esp32/xiao_esp32s3_ili9341` | ili9341 QVGA display<BR>320 x 240<BR>16-bit color | <li>[Wiring Guide](../displays/images/xiao-qtpy-ili9341-wiring.png)</li> |
| <img src="./../assets/devices/waveshare_s3_amoled_1.75.jpg" width=140><BR>Waveshare<BR>ESP32-S3-Touch-AMOLED-1.75 | `esp32/waveshare_amoled_175` | 1.75" round AMOLED display<BR>466 x 466<BR>16-bit color<BR>QSPI display bus<BR>CST9217 capacitive touch<BR>IMU<BR>RTC<BR>PMU<BR>Speaker | <li>[Product page](https://www.waveshare.com/esp32-s3-touch-amoled-1.75.htm)</li> |
| <img src="../assets/devices/waveshare_s3_amoled_2.06.png" width=140></a>Waveshare<BR>ESP32-S3-Touch-AMOLED-2.06 | `esp32/waveshare_amoled_206` | 2.06" AMOLED display<BR>410 x 502<BR>16-bit color<BR>QSPI display bus<BR>Capacitive touch<BR>IMU<BR>RTC<BR>PMU | <li>[Product page](https://www.waveshare.com/esp32-s3-touch-amoled-2.06.htm)</li> |
|  <img src="./../assets/devices/ws_c6_147.jpg" width=125><BR>Waveshare<br>ESP32-S3-LCD-1.47 | `esp32/ws_esp32s3_1_47` | 1.47" 172x320<br>Display<br>IMU, NeoPixel, Button | <li>[Product page](https://www.waveshare.com/product/arduino/boards-kits/esp32-s3/esp32-s3-lcd-1.47b.htm)</li> |
|  <img src="./../assets/devices/ws_esp32s3_1_3.jpg" width=125><BR>Waveshare<br>ESP32-S3-LCD-1.3 | `esp32/ws_esp32s3_1_3` | 1.3" 240x240<br>Display<br>IMU, NeoPixel | <li>[Product page](https://www.waveshare.com/esp32-s3-lcd-1.3.htm)</li> |

<a id="platforms-esp32-s3-cameras"></a>
### ESP32-S3 Cameras

| Name | Platform identifier | Key features | Links |
| :---: | :--- | :--- | :--- |
| <img src="../assets/devices/lilygo_t_camera_plus_s3.jpg" width=140></a><BR>Lilygo T Camera Plus S3 | `esp32/lilygo_t_camera_plus_s3` | OV2640 Camera<br>1.3" IPS display<br>240 x 240 Touchscreen<br>Microphone<br>Speaker<br> | <li>[Product info](https://www.lilygo.cc/products/t-camera-plus-s3)</li> |
| <img src="../assets/devices/m5atom_s3r_cam.png" width=140></a><BR>M5 Atom S3R Camera | `esp32/m5atom_s3r_cam` | GC0308 Camera<br>BMI270 IMU<Br>8MB PSRAM| <li>[Product info](https://shop.m5stack.com/products/atoms3r-camera-kit)</li> |
| <img src="../assets/devices/m5atom_s3r_m12.png" width=140></a><BR>M5 ATOMS3R Camera Kit M12 Version | `esp32/m5atom_s3r_m12` | OV3660 Camera<br>BMI270 IMU<Br>8MB PSRAM| <li>[Product info](https://shop.m5stack.com/products/atoms3r-camera-kit-m12-version-ov3660)</li> |
| <img src="../assets/devices/m5stack_cores3.jpg" width=140></a><BR>M5Stack Core S3 | `esp32/m5stack_cores3` | GC0308 Camera<br>Microphone<br>Speaker<br>ili9341 QVGA Touchscreen<BR>320 x 240<BR>BMI270 IMU<Br>BM8563 RTC<BR>8MB PSRAM<BR>SD card | <li>[Product info](https://shop.m5stack.com/products/m5stack-cores3-esp32s3-lotdevelopment-kit)</li> |
| <img src="../assets/devices/xiao_esp32s3_sense.jpg" width=140></a><BR>Seed Studio<br>XIAO ESP32S3 Sense | `esp32/xiao_esp32s3_sense` | OV2640 Camera<br>Microphone<br>8MB PSRAM | <li>[Getting Started](https://wiki.seeedstudio.com/xiao_esp32s3_getting_started/)</li><li>[Display Wiring Guide](../displays/images/xiao-qtpy-ili9341-wiring.png)</li> |

<a id="platforms-esp32-c3"></a>
### ESP32-C3

ESP32-C3 has the following features:

- 160 MHz RISC-V MCU
- Wi-Fi
- BLE
- 400 KB RAM
- 4 MB flash on popular modules

The Moddable SDK supports three ESP32-C3 development kits:

| Name | Platform identifier | Key features | Links |
| :---: | :--- | :--- | :--- |
|  <img src="./../assets/devices/esp32c3-devkit-m.jpg" width=125><BR>ESP32-C3-DevKitM-1 | `esp32/esp32c3` |  | <li>[Product page](https://docs.espressif.com/projects/esp-idf/en/latest/esp32c3/hw-reference/esp32c3/user-guide-devkitm-1.html)</li> |
|  <img src="./../assets/devices/esp32c3-dual.png" width=125><BR>ESP32 C3 DevKit clone| `esp32/esp32c3_cdc` |  | <li>[Product page](https://docs.espressif.com/projects/esp-idf/en/latest/esp32c3/hw-reference/esp32c3/user-guide-devkitm-1.html)</li> |
| AI Thinker ESP-C3-32S-Kit <BR> (1 MB and 2 MB versions) | `esp32/c3_32s_kit` <BR> `esp32/c3_32s_kit_2m`| RGB LED  | <li>[Product specification](https://docs.ai-thinker.com/_media/esp32/docs/esp-c3-32s-kit-v1.0_specification.pdf)</li> |
|  <img src="./../assets/devices/c3_devkit_rust.png" width=125><BR>ESP32-C3-DevKit-RUST-1 | `esp32/c3_devkit_rust` |  | <li>[Product page](https://www.espressif.com/en/dev-board/esp32-c3-devkit-rust-1-en)</li> |
|  <img src="./../assets/devices/c3_touch_1_28.png" width=125><BR>ESP32-2424S012C | `esp32/c3_touch_1_28` | 1.28" IPS 240x240<br>Touch Display | <li>[Product page](https://circuitdigest.com/review/inside-the-esp32-2424s012c-development-board-teardown)</li> |
| <img src="./../assets/devices/xiao-esp32c3.png" width=125><BR>Seeed Studio<BR>XIAO ESP32C3 | `esp32/xiao_esp32c3` | 1 button | <li>[Product page](https://www.seeedstudio.com/Seeed-XIAO-ESP32C3-p-5431.html)</li>|
| <img src="./../assets/devices/adafruit-qtpyc3.png" width=125><BR>Adafruit<BR>QT Py ESP32-C3 | `esp32/qtpyc3` |  Neopixel, 1 button, STEMMA/QWIIC | <li>[Product page](https://www.adafruit.com/product/5405)</li>|
| <img src="../assets/devices/xiao-qtpy-ili9341-thumbnail.png" width=140></a><BR>ili9341 | `esp32/qtpyc3_ili9341`<br>`esp32/xiao_esp32c3_ili9341` | ili9341 QVGA display<BR>320 x 240<BR>16-bit color | <li>[Wiring Guide](../displays/images/xiao-qtpy-ili9341-wiring.png)</li> |
| <img src="./../assets/devices/lolin-c3-mini.png" width=100><BR>Lolin<BR>C3 Mini | `esp32/lolin_c3mini` |  1 button | <li>[Product guide](https://www.wemos.cc/en/latest/c3/c3_mini.html)</li>
| <img src="./../assets/devices/lolin-c3-pico.png" width=100><BR>Lolin<BR>C3 Pico | `esp32/lolin_c3pico` |  Neopixel, 1 button | <li>[Product guide](https://www.wemos.cc/en/latest/c3/c3_pico.html)</li>


<a id="platforms-esp32-c5"></a>
### ESP32-C5

ESP32-C5 has the following features:

- 240 MHz RISC-V MCU
- Dual-band 2.4 GHz / 5 GHz Wi-Fi 6
- BLE
- IEEE 802.15.4
- 384 KB HP SRAM
- 4 MB flash on popular modules

The Moddable SDK supports these ESP32-C5 development kits:

| Name | Platform identifier | Key features | Links |
| :---: | :--- | :--- | :--- |
| ESP32-C5 | `esp32/esp32c5`<br>`esp32/esp32c5_cdc` | NeoPixel, Button | |
|  <img src="./../assets/devices/ws_c5_147.jpg" width=125><BR>Waveshare<br>ESP32-C5-LCD-1.47 | `esp32/ws_esp32c5_1_47` | 1.47" 172x320<br>Display<br>NeoPixel, Button | <li>[Product page](https://docs.waveshare.com/ESP32-C5-LCD-1.47)</li> |
| <img src="./../assets/devices/xiao-esp32c5.jpg" width=125><BR>Seeed Studio<BR>XIAO ESP32-C5 | `esp32/xiao_esp32c5` | User LED, 1 button<br>8MB PSRAM, 8MB flash<br>Dual-band Wi-Fi 6 | <li>[Product page](https://www.seeedstudio.com/Seeed-Studio-XIAO-ESP32C5-p-6609.html)</li> |

<a id="platforms-esp32-c6"></a>
### ESP32-C6

ESP32-C6 has the following features:

- 160 MHz RISC-V MCU
- Wi-Fi
- BLE
- 512 KB RAM
- 4 MB flash on popular modules

The Moddable SDK supports these ESP32-C6 development kits:

| Name | Platform identifier | Key features | Links |
| :---: | :--- | :--- | :--- |
|  <img src="./../assets/devices/esp32-c6-devkitc.png" width=125><BR>ESP32-C6-DevKitC-1 | `esp32/esp32c6` | NeoPixel, Button | <li>[Product page](https://docs.espressif.com/projects/espressif-esp-dev-kits/en/latest/esp32c6/esp32-c6-devkitc-1/user_guide.html)</li> |
|  <img src="./../assets/devices/m5nanoc6.png" width=125><BR>M5NanoC6 | `esp32/m5nanoc6` | LED, NeoPixel, Button | <li>[Product page](https://docs.m5stack.com/en/core/M5NanoC6)</li> |
| <img src="./../assets/devices/nesso-n1.png" width=125 alt="Arduino Nesso N1"><BR>Arduino Nesso N1 | `esp32/nesso_n1` | 1.14" touch LCD<BR>135 x 240 16-bit color<BR>2 buttons<BR>BMI270 IMU<BR>Buzzer<BR>16 MB flash<BR>Battery monitoring | <li>[Arduino documentation](https://docs.arduino.cc/hardware/nesso-n1/)</li> |
|  <img src="./../assets/devices/ws_c6_147.jpg" width=125><BR>Waveshare<br>ESP32-C6-LCD-1.47 | `esp32/ws_esp32c6_1_47` | 1.47" 172x320<br>Display<br>NeoPixel, Button | <li>[Product page](https://docs.waveshare.com/ESP32-C6-LCD-1.47)</li> |
| <img src="./../assets/devices/xiao-esp32c6.jpg" width=125><BR>Seeed Studio<BR>XIAO ESP32C6 | `esp32/xiao_esp32c6` | User LED, 1 button | <li>[Product page](https://www.seeedstudio.com/Seeed-Studio-XIAO-ESP32C6-p-5884.html)</li> |
| <img src="./../assets/devices/ws-c6-zero.png" width=125><BR>Waveshare<br>ESP32-C6-Zero | `esp32/ws_esp32c6_zero` | NeoPixel, Button | <li>[Product page](https://www.waveshare.com/esp32-c6-zero.htm)</li> |

<a id="platforms-esp32-h2"></a>
### ESP32-H2

ESP32-H2 has the following features:

- 96 MHz RISC-V MCU
- BLE
- 320 KB RAM
- 4 MB flash on popular modules

The Moddable SDK supports these ESP32-H2 development kits:

| Name | Platform identifier | Key features | Links |
| :---: | :--- | :--- | :--- |
|  <img src="./../assets/devices/esp32-h2-devkitm.png" width=125><BR>ESP32-H2-DevKitM-1 | `esp32/esp32h2` | NeoPixel, Button | <li>[Product page](https://docs.espressif.com/projects/espressif-esp-dev-kits/en/latest/esp32h2/esp32-h2-devkitm-1/user_guide.html)</li> |
|  <img src="./../assets/devices/m5nanoh2.png" width=125><BR>M5NanoH2 | `esp32/m5nanoh2` | LED, NeoPixel, Button | <li>[Product page](https://docs.m5stack.com/en/core/NanoH2)</li> |

<a id="platforms-esp32-p4"></a>
### ESP32-P4

ESP32-P4 has the following features:

- Dual-core RISC-V MCU, up to 400 MHz (360 MHz on revision v1)
- 40 MHz low-power RISC-V core
- No Wi-Fi or BLE on the P4 itself. Some boards add a network coprocessor for Wi-Fi and BLE.
- 768 KB SRAM
- External PSRAM

The Moddable SDK supports these ESP32-P4 development kits:

| Name | Platform identifier | Key features | Links |
| :---: | :--- | :--- | :--- |
| <img src="./../assets/devices/ws_p4_pico.png" width=125><br>Waveshare<br>ESP32-P4-Pico | `esp32/ws_p4_pico` | ES8311 microphone and speaker<br>32 MB flash<br>32 MB PSRAM | <li>[Product page](https://docs.waveshare.com/ESP32-P4-Pico)</li> |
| <img src="./../assets/devices/ws_esp32p4_wifi_3_5.png" width=125><br>Waveshare<br>ESP32-P4-WIFI6-Touch-LCD-3.5 | `esp32/ws_esp32p4_wifi_3_5` | 3.5" 320 x 480 ST7796<br>FT6336 touch<br>ESP32-C6 hosted Wi-Fi and BLE<br>ES8311 microphone and speaker<br>OV5647 MIPI camera<br>microSD 4-bit (some cards need width 1)<br>16 MB flash<br>32 MB PSRAM | <li>[Product page](https://docs.waveshare.com/ESP32-P4-WIFI6-Touch-LCD-3.5)</li> |
| <img src="./../assets/devices/p4x-eye.png" width=125><br>ESP32-P4-EYE | `esp32/esp32_p4x_eye` | 240 x 240 ST7789<br>Buttons and jog dial<br>ESP32-C6 hosted Wi-Fi and BLE<br>OV2710 MIPI camera<br>microSD 4-bit<br>16 MB flash<br>32 MB PSRAM | <li>[User guide](https://docs.espressif.com/projects/esp-dev-kits/en/latest/esp32p4/esp32-p4-eye/user_guide.html)</li> |

The microSD slot on `esp32/ws_esp32p4_wifi_3_5` is 4-bit. Some cards may require width 1 (`sdcard.width` in the target manifest).

<a id="platforms-manifest"></a>
### Specifying ESP32 Subclass in Manifest

The target ESP32 subclass for a build is specified using the `ESP32_SUBCLASS` property in the `build` section of the manifest. This is usually set by the manifest for the target build device. The following example shows how to set the subclass to ESP32-S2.


```
"build":{
	"ESP32_SUBCLASS": "esp32s2"
},
```

| `ESP32_SUBCLASS` | Device |
|:---:|:---:|
| `esp32` or not set | ESP32 |
| `esp32s2` | ESP32-S2 |
| `esp32s3` | ESP32-S3 |
| `esp32c3` | ESP32-C3 |
| `esp32c5` | ESP32-C5 |
| `esp32c6` | ESP32-C6 |
| `esp32h2` | ESP32-H2 |
| `esp32p4` | ESP32-P4 |

<a id="main-task-core"></a>
### Choosing the core of the main machine

The task that runs the main JavaScript machine is pinned to core 1, or to core 0 on a device with one core. Wi-Fi and NimBLE run on core 0 by default, so this keeps JavaScript away from them. Most projects do not need to change it. To use another core, set `core` in the project manifest:

```json
"defines": {
	"main": {
		"core": 0
	}
}
```

For example, a project with its own native tasks on core 1 may do better with JavaScript on core 0. The build fails if the device does not have the core.

Set `core` to `-1` to leave the task unpinned, so FreeRTOS chooses the core. ESP-IDF still pins an unpinned task to the core it is on the first time the task uses a hardware floating-point register.

<a id="builds"></a>
## Build Types
The ESP32 supports three kinds of builds: debug, instrumented, and release. Each is appropriate for different stages in the product development process. You select which kind of build you want from the command line.

<a id="build-debug"></a>
### Debug
A debug build is used for debugging JavaScript. In a debug build, the ESP-IDF logging is disabled and the GDB stub is not present.

The `-d` option on the `mcconfig` command line selects a debug build.

<a id="build-instrumented"></a>
### Instrumented
A debug build is used for debugging native code. In an instrumented build, the ESP-IDF logging is enabled and the GDB stub is present. The JavaScript debugger is disabled. The instrumentation data usually available in xsbug is output to the serial console once a second.

The `-i` option on the `mcconfig` command line selects an instrumented build.

<a id="build-release"></a>
### Release
A release build is for production. In a release build, the ESP-IDF logging is disabled, the GDB stub is not present, the JavaScript debugger is disabled, instrumentation statistics are not collected, and serial console output is suppressed.

Omitting the `-d` and `-i` options on the `mcconfig` command line selects a release. Note that `-r` specifies rotation rather than selecting a release build.

<a id="mac"></a>
## macOS

The Moddable SDK build for ESP32 currently uses ESP-IDF v6.1 (commit `fff9895c`) and the CMake option of Espressif's [`idf.py` tool](https://github.com/espressif/esp-idf/blob/master/tools/idf.py).

<a id="mac-instructions"></a>
### Installing

1. Install the Moddable SDK tools by following the instructions in the [Getting Started document](./../Moddable%20SDK%20-%20Getting%20Started.md).

2. Create an `esp32` directory in your home directory at `~/esp32` for required third party SDKs and tools.

3. If you are running macOS 10.15 (Catalina) or earlier, download and install the Silicon Labs [CP210x USB to UART VCP driver](https://www.silabs.com/products/development-tools/software/usb-to-uart-bridge-vcp-drivers).

	If you run macOS Catalina, an extra step is required to enable the VCP driver. If you see a popup that says "System Extension Blocked" during installation, follow the instructions in the dialog to enable the extension in Security & Privacy System Preferences.

	If you are using macOS 10.16 (Big Sur) or later, you do not need to install the VCP driver.

4. If this is your first install, clone the `ESP-IDF` GitHub repository into your `~/esp32` directory. Make sure to specify the `--recursive` option. Be sure to checkout the `v6.1` tag:

	```text
	cd ~/esp32
	git clone -b v6.1 --recursive https://github.com/espressif/esp-idf.git esp-idf-v6.1
	```

5. (Optional) Update homebrew and then install Python, cmake, ninja, the pip package management system, and pyserial. Also run a `brew upgrade` on those packages, in case you already had older versions installed:

	```text
	brew update
	brew install python3 cmake ninja dfu-util
	brew upgrade python3 cmake ninja dfu-util
	pip install pyserial
	```

6. Connect the ESP32 device to your macOS host with a USB cable.

7. Open your shell startup/initialization file.

	For macOS Mojave and earlier, the default shell is `bash`, so you should open `~/.profile`.

	```text
	open ~/.profile
	```

	Starting with macOS Catalina, the [default shell is `zsh`](https://support.apple.com/en-us/HT208050), so you should open `~/.zshrc`.

	```text
	open ~/.zshrc
	```

8. Add the following line to the file you just opened and save. This sets the `IDF_PATH` environment variable to point at your ESP-IDF directory.

	```text
	export IDF_PATH=$HOME/esp32/esp-idf-v6.1
	```

	<a id="upload_port_mac"></a>
	There is one optional environment variables for advanced users: `UPLOAD_PORT`.

	The ESP-IDF build/config tool `idf.py` automatically detects the serial port in most cases. If it does not, set the path of the port to use in the `UPLOAD_PORT` environment variable.

	```text
	export UPLOAD_PORT=/dev/cu.SLAB_USBtoUART
	```

	To identify the proper serial port, examine the list of serial devices in macOS before and after plugging in your ESP32 device and note the new serial port that shows up. To see a list of serial device files, use the following command in Terminal:

	```text
	ls /dev/cu.*
	```

	The `UPLOAD_PORT` can also be specified on the `mcconfig` command line, which is useful when deploying to multiple ESP32 devices.

	```text
	UPLOAD_PORT=/dev/cu.SLAB_USBtoUART mcconfig -d -m -p esp32/<YOUR_SUBPLATFORM_HERE>
	```

9. Adding the export statements to your `~/.profile` or `~/.zshrc` does not update the environment variables in active shell instances, so open a new shell instance (by opening a new tab/window) or manually run the export statement in your shell before proceeding.

10. Run the ESP-IDF install script. This will install the proper cross-compilation toolchain and utilities needed for the ESP-IDF build.

	```text
	cd $IDF_PATH
	./install.sh
	```

	If you are using a Mac with an M1 chip, you will have to take some additional steps before you can run the install script because the ESP-IDF does not yet have proper support for Darwin-arm64 hosts. [This comment](https://github.com/espressif/esp-idf/issues/6113#issuecomment-756335935) provides step by step instructions that you can follow to work around this issue.

11. Set up your build environment by sourcing the ESP-IDF `export.sh` script. **This must be run __every time__ you open a new shell instance,** either manually or by a startup script.

	```text
	source $IDF_PATH/export.sh
	```

	If you prefer to automate this process for new shell instances, follow the instructions from Steps 7-9 above and add the `source` command at the end of your shell startup/initialization script. Make sure it is after the `export IDF_PATH` command.

12. Verify the setup by building `helloworld` for your device target:


	```text
	cd ${MODDABLE}/examples/helloworld
	mcconfig -d -m -p esp32/<YOUR_SUBPLATFORM_HERE>
	```

	> Note that the first time you build an application for the ESP32 target, the toolchain may prompt you to enter configuration options. If this happens, accept the defaults.

<a id="mac-troubleshooting"></a>
### Troubleshooting

When you're trying to install applications, you may experience roadblocks in the form of errors or warnings; this section explains some common issues on macOS and how to resolve them.

For other issues that are common on macOS, Windows, and Linux, see the [Troubleshooting section](#troubleshooting) at the bottom of this document.


#### Device not connected/recognized

The following error messages mean that the device is not connected to your computer or the computer doesn't recognize the device.

```text
error: cannot access /dev/cu.SLAB_USBtoUART
error: cannot access /dev/usbserial-0001
```

There are a few reasons this can happen:

1. Your device is not plugged into your computer. Make sure it's plugged in when you run the build commands.
2. You have a USB cable that is power only. Make sure you're using a data sync-capable USB cable.
3. A different application is connected to the serial port. For example, a serial monitor may have the port opened. Close the application or disconnect the device from the application.
4. The computer does not recognize your device. To fix this problem, follow the instructions below.


Unplug the device and enter the following command.

```text
ls /dev/cu*
```

Then plug in the device and repeat the same command. If nothing new appears in the terminal output, the device isn't being recognized by your computer.

If you are running macOS 10.15 or earlier, make sure you have the correct VCP driver installed.  If you are running macOS 10.16 or earlier, you do not need to install the VCP driver.

If it is recognized, you now have the device name and you need to edit the `UPLOAD_PORT` environment variable. Enter the following command, replacing `/dev/cu.SLAB_USBtoUART` with the name of the device on your system.

```text
export UPLOAD_PORT=/dev/cu.SLAB_USBtoUART
```

#### SSL certificate errors

Espressif is encouraging moving to Python 3 as 2.7 is not recommended.

However, if you are using Python 2.7 and  encounter SSL certificate errors while building the ESP-IDF, you may need to install Python 2.7 and the required packages manually. We've used [brew](https://brew.sh/) and [pip](https://pypi.org/project/pip/) to install the additional components:

```text
brew install python
brew install python@2
pip install future
pip install pyserial
pip install cryptography
```


<a id="mac-update"></a>
### Updating

This is a substantial update. We have found it best to start with a clean clone.

0. If you have the disk space, you may want to back up your old ESP-IDF.

	```text
	cd ~/esp32/
	mv esp-idf esp-idf.old
	```

1. Remove the directory and clone the repository.

	```text
	cd ~/esp32
	rm -rf esp-idf
	git clone -b v6.1 --recursive https://github.com/espressif/esp-idf.git
	```

2. (Optional - you probably don't have to do this.) Update homebrew and then verify that you have all the necessary tools and that they are up to date:

	```text
	brew update
	brew install python cmake ninja
	brew upgrade python cmake ninja
	pip install pyserial
	```

3. Verify the `IDF_PATH` environment variable is set correctly in your shell's user profile file (e.g. `~/.profile` or `~/.zshrc`, depending on your shell).

	```text
   export IDF_PATH=$HOME/esp32/esp-idf
	```

4. Run the ESP-IDF install script. This will install the proper cross-compilation toolchain and utilities needed for the ESP-IDF build.

	```text
	cd $IDF_PATH
	./install.sh
	```

5. Set up your build environment by sourcing the ESP-IDF `export.sh` script. **This must be run every time you open a new shell instance,** either manually or by a startup script.

	```text
	source $IDF_PATH/export.sh
	```

	If you prefer to automate this process for new shell instances, follow the instructions from Step 3 above and add the `source` command at the end of your shell startup/initialization script. Make sure it is after the `export IDF_PATH` command.

<!-- Tools autobuild now
6. If you have existing ESP32 build output in `$MODDABLE/build/bin/esp32` or `$MODDABLE/build/tmp/esp32`, delete those directories:

    ```text
    cd $MODDABLE/build
    rm -rf bin/esp32
    rm -rf tmp/esp32
    ```

7. Verify the setup by building `helloworld` for your device target:

	```text
	cd ${MODDABLE}/examples/helloworld
	mcconfig -d -m -p esp32/<YOUR_SUBPLATFORM_HERE>
	```

	> Note that the first time you build an application for the ESP32 target, the toolchain may prompt you to enter configuration options. If this happens, accept the defaults.

-->

<a id="win"></a>
## Windows

The Moddable SDK build for ESP32 currently uses ESP-IDF v6.1 (commit `fff9895c`) and the CMake option of Espressif's [`idf.py` tool](https://github.com/espressif/esp-idf/blob/master/tools/idf.py).

<a id="win-instructions"></a>
### Installing

1. Install the Moddable SDK tools by following the instructions in the [Getting Started document](./../Moddable%20SDK%20-%20Getting%20Started.md).

2. Download and install the Silicon Labs [CP210x USB to UART VCP driver](https://www.silabs.com/products/development-tools/software/usb-to-uart-bridge-vcp-drivers). The driver zip file contains x64 and x86 versions of the installer. Most modern PCs run 64-bit Windows and should use the x64 version of the VCP driver. If you run a 32-bit version of Windows, use the x86 version of the driver. (You can determine if your computer is running a 64-bit version of Windows by checking "About your PC" in System Settings.)

3. Download and run the Espressif [ESP-IDF Windows Installer](https://dl.espressif.com/dl/esp-idf/?idf=6.1). This will install the ESP32 Xtensa gcc toolchain, Ninja Build, OpenOCD, and a KConfig Frontend. This tool will also set your `PATH` to include the newly downloaded tools, as necessary.

    It is safe to accept all of the default options in the installer, or to change install locations as necessary.

    If you do not already have CMake or Python, the installer will also prompt you to download and install those tools (you should do so if needed).

	The installer will offer to clone the ESP-IDF git repository for you. If you choose this option, select the "v6.1 (release version)" option and clone into a directory called `esp32\esp-idf` within your home folder.


4. If you did not clone the ESP-IDF using the ESP-IDF Windows Installer, create an `esp32` directory in your home folder, either from File Explorer or a Command Prompt:

    ```text
    cd %USERPROFILE%
    mkdir esp32
    ```

5. If you did not clone the ESP-IDF using the ESP-IDF Windows Installer, clone the `ESP-IDF` Github repository into your `~/esp32` directory. Make sure to specify the `--recursive` option. Then checkout the `v6.1` tag:

    ```text
    cd %USERPROFILE%\esp32
    git clone -b v6.1 --recursive https://github.com/espressif/esp-idf.git
    ```

	If you already have a cloned copy of the ESP-IDF, the simplest way to do the update is to delete the existing `esp-idf` folder and clone it again. [See Espressif's Get ESP-IDF](https://docs.espressif.com/projects/esp-idf/en/v6.1/esp32/get-started/index.html#get-started-get-esp-idf)

6. Connect the ESP32 device to your Windows host with a USB cable.

7. Open the "Environment Variables" dialog of the Control Panel app by following [these instructions](https://www.architectryan.com/2018/08/31/how-to-change-environment-variables-on-windows-10/). From that dialog:
	- Create a User Variable called `IDF_PATH` and set it to the directory where you cloned the ESP-IDF, e.g.:
		- Variable name: `IDF_PATH`
		- Variable value (Use the "Browse Directory..." button to make this selection): `C:\Users\<user>\esp32\esp-idf`

	<a id="upload_port_win"></a>
	There is one optional environment variable for advanced users: `UPLOAD_PORT`.<br><br>
	The ESP-IDF build/config tool `idf.py` automatically detects the serial port in most cases. If it does not, set the path of the port to use in the `UPLOAD_PORT` environment variable following the same procedure as above.

    - `UPLOAD_PORT`: the COM port for your device, e.g. `COM3`

	To identify the correct serial port, launch the Windows Device Manager. Open the "Ports (COM & LPT)" section, verify the "Silicon Labs CP210x USB to UART Bridge" is displayed, and note the associated COM port (e.g. COM3).

8. Newly-set environment variables will not take effect in existing Command Prompt instances, so be sure to open a new Command Prompt instance after applying these changes.

9. Run the ESP-IDF install batch file. This will configure utilities used by the ESP-IDF build for your machine.

	```text
	cd %IDF_PATH%
	install.bat
	```

10. The ESP-IDF Windows Installer provides a command prompt called "ESP-IDF 6.1 CMD" that automatically sets important environment variables and paths. We recommend building ESP32 projects with "ESP-IDF 6.1 CMD." In each new command prompt instance you will need to run the Visual Studio x86 initialization batch file manually. Adjust the path as necessary for your system.

	```text
	"C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars32.bat"
	```

	**Note for experts:** If you are comfortable editing Windows shortcuts, a convenient alternative to this manual process is to modify the "ESP-IDF 6.1 CMD" shortcut to initialize both the ESP-IDF environment and the Visual Studio x86 environment. To do this, right-click the "ESP-IDF 6.1 CMD" shortcut and select "Properties." In the "Target" field of the Properties window, you should see a command that looks like:

	```text
	C:\WINDOWS\system32\cmd.exe /k "C:\Users\<username>\.espressif\idf_cmd_init.bat"
	```

	You can change the Target to include the path to `vcvars32.bat` as follows. Adjust the paths as necessary for your system.

	```text
	%comspec% /k ""%ProgramFiles%\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars32.bat" && pushd %IDF_PATH% && "%IDF_TOOLS_PATH%\idf_cmd_init.bat" && popd"
	```

	It is also convenient to update the "Start in" field of the shortcut to `%MODDABLE%` to start your Command Prompt session in the Moddable SDK directory.

	> Note: These instructions assume you only have one copy of the ESP-IDF installed. `idf_cmd_init.bat` can also take an argument to specify a particular ESP-IDF installation, if necessary. This argument should be set up in the default "ESP-IDF 6.1 CMD" shortcut.

11. In the "ESP-IDF 6.1 CMD" command prompt, verify the setup by building `helloworld` for your device target:

	```text
	cd %MODDABLE%\examples\helloworld
	mcconfig -d -m -p esp32/<YOUR_SUBPLATFORM_HERE>
	```

<a id="win-troubleshooting"></a>
### Troubleshooting

When you're trying to install applications, you may experience roadblocks in the form of errors or warnings; this section explains some common issues on Windows and how to resolve them.

For other issues that are common on macOS, Windows, and Linux, see the [Troubleshooting section](#troubleshooting) at the bottom of this document.

#### ESP-IDF Build is Extremely Slow

The built-in anti-virus software included with Windows 10 and 11 (Microsoft Defender, formerly Windows Defender) can significantly slow down ESP-IDF builds. Espressif's [ESP-IDF Windows Installer](https://dl.espressif.com/dl/idf-installer/esp-idf-tools-setup-online-2.23.exe) includes an option to automatically configure Microsoft Defender with all the exclusions needed to bypass realtime scanning during builds. If your build is slow, try re-running the ESP-IDF Windows Installer to verify that that option is selected. You may also need to manually exclude your Moddable build folder or other custom build output directories by following [these instructions](https://support.microsoft.com/en-us/windows/add-an-exclusion-to-windows-security-811816c0-4dfd-af4a-47e4-c301afe13b26).

#### Python Versions

Espressif recommends using Python 3.9 or later when building with ESP-IDF v6.1. Python 3.9 will be installed by the ESP-IDF Windows Installer.

If you had a previous version of Python (such as Python 2.7) installed on your system, you may need to remove it from the System PATH so that Python 3.9 is chosen by default. Look for entries like `C:\Python27\` or `C:\Python27\Scripts\` in your PATH and remove them if you encounter Python errors during the build process.

#### Python dependencies

If you get an error about Python dependencies not being installed, it means that the ESP-IDF installer failed to update Python. This usually happens due to permissions issues on your machine. To correct it, run `python -m pip install -r %IDF_PATH%\requirements.txt` from the "x86 Native Tools Command Prompt for VS 2026."

#### Device not connected/recognized

If a device is not connected, or the UPLOAD_PORT isn't set to the proper COM port, a number of error messages may appear after building. An error message similar to the following means that the device is not connected to your computer or the computer doesn't recognize the device. Note the `could not open port 'COM3'` message.

```text
raise SerialException("could not open port {!r}: {!r}".format(self.portstr, ctypes.WinError()))
serial.serialutil.SerialException: could not open port 'COM3': FileNotFoundError(2, 'The system cannot find the file specified.', None, 2)
```

There are a few reasons this can happen:

1. Your device is not plugged into your computer. Make sure it's plugged in when you run the build commands.
2. You have a USB cable that is power only. Make sure you're using a data sync-capable USB cable.
3. The computer does not recognize your device. To fix this problem, follow the instructions below.

Check the list of USB devices in Device Manager. If your device shows up as an unknown device, make sure you have the correct VCP driver installed.

If your device shows up on a COM port other than COM3, you need to edit the `UPLOAD_PORT` environment variable. Enter the following command, replacing `COM3` with the appropriate device COM port for your system.

```text
set UPLOAD_PORT=COM5
```

#### Other Errors

Many ESP32 errors on Windows can be corrected by updating the Espressif tools. This is especially true of errors reported during initialization of the "ESP-IDF CMD" Command Prompt and Python version errors during builds.

To update the Espressif tools, download and run the most recent [ESP-IDF Windows Installer](https://dl.espressif.com/dl/idf-installer/esp-idf-tools-setup-online-2.23.exe). Do not use the tool to clone a new ESP-IDF tree if you already have one installed. Instead, choose the option to use an existing ESP-IDF tree and point it to `%IDF_PATH%`.

<a id="win-update"></a>
### Updating

To ensure that your build environment is up to date, perform the following steps:

1. Download and run the Espressif [ESP-IDF Windows Installer](https://dl.espressif.com/dl/idf-installer/esp-idf-tools-setup-online-2.23.exe). This will update the ESP32 Xtensa gcc toolchain, Ninja Build, OpenOCD, and a KConfig Frontend. This tool will also set your `PATH` to include the newly downloaded tools, as necessary.

    It is safe to accept all of the default options in the installer, or to change install locations as necessary.

    If you do not already have CMake or Python, the installer will also prompt you to download and install those tools (you should do so if needed).

    If you choose to clone the ESP-IDF, select the `v6.1 (release version)` of the esp-idf.

	If you use the installer to clone the ESP-IDF, please follow the instructions in the next step to update to the `v6.1` tag.


2. If you did not clone the ESP-IDF using the ESP-IDF Windows Installer, clone  the `ESP-IDF` Github repository into your `~/esp32` directory. Make sure to specify the `--recursive` option and branch `v6.1` tag:

    ```text
    cd %USERPROFILE%\esp32
	git clone -b v6.1 --recursive https://github.com/espressif/esp-idf.git
    ```

3. Open the "Environment Variables" dialog of the Control Panel app by following [these instructions](https://www.architectryan.com/2018/08/31/how-to-change-environment-variables-on-windows-10/). From that dialog, verify the `IDF_PATH` Windows environment variable is set correctly.

	- `IDF_PATH` should have the value `C:\Users\<user>\esp32\esp-idf`

4. Run the ESP-IDF install batch file. This will configure utilities used by the ESP-IDF build for your machine.

	```text
	cd %IDF_PATH%
	install.bat
	```

<!--
5. If you have existing ESP32 build output in `%MODDABLE%\build\bin\esp32` or `%MODDABLE%\build\tmp\esp32`, delete those directories. For instance, using the "x86 Native Tools Command Prompt for VS 2026" command line console:

    ```text
    cd %MODDABLE%\build
    rmdir /S /Q bin\esp32
    rmdir /S /Q tmp\esp32
    ```
-->

6. The ESP-IDF Windows Installer provides a command prompt called "ESP-IDF 5.1 CMD" that automatically sets important environment variables and paths. We recommend building ESP32 projects using "ESP-IDF 5.1 CMD." In each new command prompt instance you will need to run the Visual Studio x86 initialization batch file manually. Adjust the path as necessary for your system.

	```text
	"C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars32.bat"
	```

	**Note for experts:** If you are comfortable editing Windows shortcuts, a convenient alternative to this manual process is to modify the "ESP-IDF 5.1 CMD" shortcut to initialize both the ESP-IDF environment and the Visual Studio x86 environment. To do this, right-click the "ESP-IDF 5.1 CMD" shortcut and select "Properties." In the "Target" field of the Properties window, you should see a command that looks like:

	```text
	C:\WINDOWS\system32\cmd.exe /k "C:\Users\<username>\.espressif\idf_cmd_init.bat"
	```

	You can change the Target to include the path to `vcvars32.bat` as follows. Adjust the paths as necessary for your system.

	```text
	%comspec% /k ""%ProgramFiles%\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars32.bat" && pushd %IDF_PATH% && "%IDF_TOOLS_PATH%\idf_cmd_init.bat" && popd"
	```

	It is also convenient to update the "Start in" field of the shortcut to `%MODDABLE%` to start your Command Prompt session in the Moddable SDK directory.

	> Note: These instructions assume you only have one copy of the ESP-IDF installed. `idf_cmd_init.bat` can also take an argument to specify a particular ESP-IDF installation, if necessary. This argument should be set up in the default "ESP-IDF 5.1 CMD" shortcut.


7. In the "ESP-IDF 5.1 CMD" command prompt, verify the setup by building `helloworld` for your device target:

	```text
	cd %MODDABLE%\examples\helloworld
	mcconfig -d -m -p esp32/<YOUR_SUBPLATFORM_HERE>
	```

<a id="esp32-linux"></a>
## Linux

The Moddable SDK build for ESP32 currently uses ESP-IDF v6.1 (commit `fff9895c`) and the CMake option of Espressif's [`idf.py` tool](https://github.com/espressif/esp-idf/blob/master/tools/idf.py).

<a id="lin-instructions"></a>
### Installing

1. Install the Moddable SDK tools by following the instructions in the [Getting Started document](./../Moddable%20SDK%20-%20Getting%20Started.md).

2. Install the packages required to compile with the `ESP-IDF`.

	For Ubuntu 20.04 or newer (and other Linux distributions that default to Python 3):

	```text
	sudo apt-get update
	sudo apt-get install git wget flex bison gperf python-is-python3 python3-pip python3-serial python-setuptools cmake ninja-build ccache libffi-dev libssl-dev dfu-util
	```

	For Ubuntu prior to 20.04 (and other Linux distributions that default to Python 2):

	```text
	sudo apt-get update
	sudo apt-get install git wget flex bison gperf python python-pip python-setuptools python-serial cmake ninja-build ccache libffi-dev libssl-dev dfu-util
	```

	> Note: The ESP-IDF build recommends Python 3 and will soon stop supporting Python 2.7. If your distribution uses Python 2.7 by default, you can explicitly install Python 3 and set it as the default Python interpreter with these commands. Note that this is a system-wide change that will impact other applications that use Python.

	```text
	sudo apt-get install python3 python3-pip python3-setuptools
	sudo update-alternatives --install /usr/bin/python python /usr/bin/python3 10
	```

3. Create an `esp32` directory in your home directory at `~/esp32` for required third party SDKs and tools.

4. If this is your first install, clone the `ESP-IDF` GitHub repository into your `~/esp32` directory. Make sure to specify the `--recursive` option. Then checkout the `v6.1` tag:

	```text
	cd ~/esp32
	git clone -b v6.1 --recursive https://github.com/espressif/esp-idf.git esp-idf-v6.1
	```

5. Connect the ESP32 device to your Linux host with a USB cable.

6. Open your shell startup/initialization file (e.g.  ` ~/.bash_profile` or `~/.zshrc`, depending on your shell), add the following line to the file, and save. This sets the `IDF_PATH` environment variable to point at your ESP-IDF directory.

	```text
	export IDF_PATH=$HOME/esp32/esp-idf-v6.1
	```

	<a id="upload_port_lin"></a>
	There is an optional environment variable for advanced users: `UPLOAD_PORT`.

	The ESP-IDF build/config tool `idf.py` automatically detects the serial port in most cases. If it does not, set the path of the port to use in the `UPLOAD_PORT` environment variable.

	```text
	export UPLOAD_PORT=/dev/ttyUSB0
	```

	To identify the proper serial port, examine the list of serial devices on your Linux host before and after plugging in your ESP32 device and note the new serial port that shows up. To see a list of serial device files, use the following command:

	```text
	ls /dev/*
	```

	The `UPLOAD_PORT` can also be specified on the `mcconfig` command line, which is useful when deploying to multiple ESP32 devices.

	```text
	UPLOAD_PORT=/dev/ttyUSB0 mcconfig -d -m -p esp32/<YOUR_SUBPLATFORM_HERE>
	```

7. Adding the export statements to your shell startup file does not update the environment variables in active shell instances, so open a new shell instance (by opening a new tab/window) or manually run the export statements in your shell before proceeding.

8. Run the ESP-IDF install script. This will install the proper cross-compilation toolchain and utilities needed for the ESP-IDF build.

	```text
	cd $IDF_PATH
	sh ./install.sh
	```

9. Set up your build environment by sourcing the ESP-IDF `export.sh` script. **This must be run every time you open a new shell instance,** either manually or by a startup script.

	```text
	source $IDF_PATH/export.sh
	```

	If you prefer to automate this process for new shell instances, follow the instructions from Steps 6-7 above and add the `source` command at the end of your shell startup/initialization script. Make sure it is after the `export IDF_PATH` command.

10. Verify the setup by building `helloworld` for your device target:

	```text
	cd $MODDABLE/examples/helloworld
	mcconfig -d -m -p esp32/<YOUR_SUBPLATFORM_HERE>
	```

	> Note that the first time you build an application for the ESP32 target, the toolchain may prompt you to enter configuration options. If this happens, accept the defaults.

<a id="lin-troubleshooting"></a>
### Troubleshooting

When you're trying to install applications, you may experience roadblocks in the form of errors or warnings; this section explains some common issues on Linux and how to resolve them.

For other issues that are common on macOS, Windows, and Linux, see the [Troubleshooting section](#troubleshooting) at the bottom of this document.

#### Permission denied

The ESP32 communicates with the Linux host via the ttyUSB0 device. On Ubuntu Linux the ttyUSB0 device is owned by the `dialout` group. If you get a **permission denied error** when flashing the ESP32, add your user to the `dialout` group:

```text
sudo adduser <username> dialout
sudo reboot
```

#### Device not connected/recognized

The following error messages mean that the device is not connected to your computer or the computer doesn't recognize the device.

```text
error: cannot access /dev/ttyUSB0
```

There are a few reasons this can happen:

1. Your device is not plugged into your computer. Make sure it's plugged in when you run the build commands.
2. You have a USB cable that is power only. Make sure you're using a data sync-capable USB cable.
3. The computer does not recognize your device. To fix this problem, follow the instructions below.


Unplug the device and enter the following command.

```text
ls /dev/cu*
```

Then plug in the device and repeat the same command. If nothing new appears in the terminal output, the device isn't being recognized by your computer.

If it is recognized, you now have the device name and you need to edit the `UPLOAD_PORT` environment variable. Enter the following command, replacing `/dev/ttyUSB1` with the name of the device on your system.

```text
export UPLOAD_PORT=/dev/ttyUSB1
```
<a id="lin-update"></a>
### Updating

This is a substantial update. We have found it best to start with a clean clone.

0. If you have the disk space, you may want to back up your old ESP-IDF.

	```text
	cd ~/esp32/
	mv esp-idf esp-idf.old
	```

1. Remove the directory and clone the repository.

	```text
	cd ~/esp32
	rm -rf esp-idf
	git clone -b v6.1 --recursive https://github.com/espressif/esp-idf.git
	```

2. (optional) Update apt, then install any missing packages (and upgrade existing packages) required to compile with the `ESP-IDF`. The packages to install vary based on your distribution's default Python version.

	For Ubuntu 20.04 or newer (and other Linux distributions that default to Python 3):

	```text
	sudo apt-get update
	sudo apt-get install git wget flex bison gperf python-is-python3 python3-pip python3-serial python-setuptools cmake ninja-build ccache libffi-dev libssl-dev dfu-util
	```

	For Ubuntu prior to 20.04 (and other Linux distributions that default to Python 2):

	```text
	sudo apt-get update
	sudo apt-get install git wget flex bison gperf python python-pip python-setuptools python-serial cmake ninja-build ccache libffi-dev libssl-dev dfu-util
	```

	> Note: The ESP-IDF build recommends Python 3. If your distribution uses Python 2.7 by default, you can explicitly install Python 3 and set it as the default Python interpreter with these commands. Note that this is a system-wide change that will impact other applications that use Python.

	```text
	sudo apt-get install python3 python3-pip python3-setuptools
	sudo update-alternatives --install /usr/bin/python python /usr/bin/python3 10
	```

3. Verify the `IDF_PATH` environment variable is set correctly in your shell's user profile file (e.g. `~/.bash_profile` or `~/.zshrc`, depending on your shell).

	```text
	export IDF_PATH=$HOME/esp32/esp-idf
	```

4. Run the ESP-IDF install script. This will install the proper cross-compilation toolchain and utilities needed for the ESP-IDF build.

	```text
	cd $IDF_PATH
	./install.sh
	```

5. Set up your build environment by sourcing the ESP-IDF `export.sh` script. **This must be run every time you open a new shell instance,** either manually or by a startup script.

	```text
	source $IDF_PATH/export.sh
	```

	If you prefer to automate this process for new shell instances, follow the instructions from Step 3 above and add the `source` command at the end of your shell startup/initialization script. Make sure it is after the `export IDF_PATH` command.

6. If you have existing ESP32 build output in `$MODDABLE/build/bin/esp32` or `$MODDABLE/build/tmp/esp32`, delete those directories:

    ```text
    cd $MODDABLE/build
    rm -rf bin/esp32
    rm -rf tmp/esp32
    ```

7. Verify the setup by building `helloworld` for your device target:

	```text
	cd $MODDABLE/examples/helloworld
	mcconfig -d -m -p esp32/<YOUR_SUBPLATFORM_HERE>
	```

	> Note that the first time you build an application for the ESP32 target, the toolchain may prompt you to enter configuration options. If this happens, accept the defaults.


<a id="troubleshooting"></a>
## Troubleshooting

When you're trying to install applications, you may experience roadblocks in the form of errors or warnings; this section explains some common issues and how to resolve them.

### Incompatible baud rate

The following warning message is normal and is no cause for concern.

```text
warning: serialport_set_baudrate: baud rate 921600 may not work
```

However, sometimes the upload starts but does not complete. You can tell an upload is complete after the progress bar traced to the console goes to 100%. For example:

```text
........................................................... [ 16% ]
........................................................... [ 33% ]
........................................................... [ 49% ]
........................................................... [ 66% ]
........................................................... [ 82% ]
........................................................... [ 99% ]
..                                                         [ 100% ]
```

There are a few reasons the upload may fail partway through:

- You have a faulty USB cable.
- You have a USB cable that does not support higher baud rates.
- You're using a board that requires a lower baud rate than the default baud rate that the Moddable SDK uses.

To solve the last two problems above, you can change to a slower baud rate as follows:

1. Open `$MODDABLE/tools/mcconfig/make.esp32.mk`.

2. Find this line, which sets the upload speed to 921600:

    ```text
    UPLOAD_SPEED ?= 921600
    ```

3. Set the speed to a smaller number. For example:

    ```text
    UPLOAD_SPEED ?= 115200
    ```

> Note: Instead of modifying the `make.esp32.mk` file, you can make a temporary change by setting the environment variable `UPLOAD_SPEED`.

### ESP32 is not in bootloader mode

If an ESP32 is not in bootloader mode, you cannot flash the device. Most development boards built with the ESP32 include circuitry that automatically puts them into bootloader mode when you try to reflash the board. Some do not, and sometimes the auto programming will fail. This is most common on Windows machines.

When your ESP32 is not in bootloader mode, status messages stop being traced briefly when you attempt to flash the device, and after several seconds this error message is traced to the console:

```text
A fatal error occurred: Failed to connect to ESP32: Timed out waiting for packet header
```

To manually put your ESP32 into bootloader mode, follow these steps:

1. Unplug the device.
2. Hold down the BOOT button.
3. Plug the device into your computer.
4. Enter the `mcconfig` command.
5. Wait a few seconds and release the BOOT button.


<a id="using_usb"></a>
## Using USB on ESP32

Originally, programming and debugging with the ESP32 was done over a serial or **UART** connection. Some devices contain an integrated serial-to-USB chip (UART), and some use an external programmer.

In newer devices, Espressif has added USB support. Starting with the ESP32-S2, TinyUSB support was added. TinyUSB support continued with ESP32-S3.

Starting with the ESP32-S3 and continuing with the ESP32-C3, ESP32-C5, ESP32-C6 and ESP32-H2, support for USB is integrated into the device with a USB Serial/JTAG driver. Using the Serial/JTAG driver is preferred as it uses the built-in driver which results in a smaller binary.

<a id="usb_multiport"></a>
### Multi-port devices

There are some development boards that include both the UART and USB connections.

<img src="./../assets/devices/esp32-dual-port.png" width=400>

On macOS, when plugged into the **UART** port, the device is enumerated as a `/dev/cu.usbserial-#####` device. When plugged into the **USB** port, the device is enumerated as a `/dev/cu.usbmodem-#####` device.

The Espressif IDF will install the app to whatever is connected. However, the `xsbug` connection will only work in the method that the application was built for. For example, building an app for the `esp32/esp32s3` target will use the **UART** port to connect to the debugger. Building the app for `esp32/esp32s3_cdc` or `esp32/esp32s3_usb` will connect over the **USB** port.

> Note: If you have built with **USB** configured and are connected to the **UART** port, `xsbug` will not be able to connect.


<a id="usb_build"></a>
#### Build configuration

In a device's manifest.json file, the `USE_USB` build option specifies which USB implementation to use. The `SDKCONFIGPATH` is also specified to pick up the ESP-IDF config files specific to this device:

```
	"build": {
		"ESP32_SUBCLASS": "esp32s2",
		"USE_USB": "1",
		"SDKCONFIGPATH": "./sdkconfig"
		...
```

<a id="usb_tinyusb"></a>
### `USE_USB: 1` - TinyUSB

TinyUSB works with the ESP32-S2 and ESP32-S3 devices.

With TinyUSB, we need to set the `UPLOAD_PORT`. For example:

```
export UPLOAD_PORT=/dev/cu.usbmodem01
```

> See the section for your build platform [macOS](#upload_port_mac), [Windows](https://github.com/Moddable-OpenSource/moddable/blob/public/documentation/devices/esp32.md#upload_port_win), or [Linux](https://github.com/Moddable-OpenSource/moddable/blob/public/documentation/devices/esp32.md#upload_port_lin) which describes how to find your device's `UPLOAD_PORT`.

Build your application:

`mcconfig -d -m -p esp32/esp32s3_usb`

> Note: if your device is not in programming mode, there will be a notice in the build console:

```
# looking for UPLOAD_PORT: /dev/cu.usbmodem01
** Put device in programming mode **
```

When the console says `Done`, press the __Reset__ button on the device.

```
Executing "ninja flash"...
Done
```

After you press __Reset__ on the device, the device will restart and connect to `xsbug`.

These are some of the devices use this technique:

| Platform | Device |
| :---: | :--- |
| `esp32/esp32s3_usb` | Espressif ESP32-S3-DevKitC |
| `esp32/m5atom_s3` | M5 Atom S3 |
| `esp32/m5atom_s3_lite` | M5 Atom S3 Lite |
| `esp32/qtpys2` | Adafruit QT Py S2 |
| `esp32/qtpys3` | Adafruit QT Py S3 |
| `esp32/s2mini` | Lolin S2 mini |
| `esp32/s3_tft_feather` | Adafruit ESP32-S3 TFT Feather |


> Note: A quirk with this variant is that the device enumerates to a different `/dev/cu.usbmodem-#####` whether it is in programming mode or run mode.
>
> For example, building for `esp32/esp32s3_usb` I see `/dev/cu.usbmodem123401` in programming mode. In run-mode, I see `/dev/cu.usbmodem1234561`. So I set `DEBUGGER_PORT=/dev/cu.usbmodem1234561` and `UPLOAD_PORT=/dev/cu.usbmodem123401` to ensure the proper connections are made.


<a id="usb_serial_jtag"></a>
### `USE_USB: 2` - SERIAL-JTAG

The built-in SERIAL-JTAG driver can be used with the ESP32-S3 and ESP32-C3 devices.

There is usually no need to set the `UPLOAD_PORT`, or press buttons on your device. However, if you have multiple devices connected simultaneously, you will have to use the `UPLOAD_PORT` to specify which one to use.

Build your application:

`mcconfig -d -m -p esp32/esp32s3_cdc`

These are some of the devices use this technique:

| Platform | Device |
| :---: | :--- |
| `esp32/moddable_six` | Moddable Six |
| `esp32/c3_devkit_rust` | Espressif C3 DevKit Rust |
| `esp32/esp32c3_cdc` | Espressif C3 DevKitM |
| `esp32/esp32s3_cdc` | Espressif ESP32-S3-DevKitC |
| `esp32/qtpyc3` | Adafruit QT Py C3 |
| `esp32/xiao_esp32c3` | Seeed Xiao ESP32C3 |
| `esp32/xiao_esp32c5` | Seeed Xiao ESP32-C5 |
| `esp32/xiao_esp32c6` | Seeed Xiao ESP32C6 |
| `esp32/ws_esp32c6_zero` | Waveshare ESP32-C6-Zero |
| `esp32/nesso_n1` | Arduino Nesso N1 |


<a id="idf-components"></a>

## Using Components from the ESP Component Registry and ESP-IDF

### ESP Component Registry
The [ESP Component Registry](https://components.espressif.com/) contains many components and libraries for the Espressif devices.

You can write modules that expose the functionality of these components to your JavaScript modules.

Add a `dependency` property in the `platforms`:`esp32` section of the manifest:

```json
	"platforms": {
		"esp32": {
			"dependency": [
				{ "name": "onewire_bus", "version": "^1.0.2" }
			]
		}
	}
```

The library and include files from the dependencies will be loaded from the ESP Registry automatically and made available to your project. You can then write your module with a native part to interface with the component.

The [onewire module](https://github.com/Moddable-OpenSource/moddable/tree/public/modules/drivers/onewire) demonstrates the use of `dependency`.

### ESP-IDF

Components built into the ESP-IDF can be added as a dependency to your build using `dependency` property in the `platforms`:`esp32` section of the manifest:

```json
	"platforms": {
		"esp32": {
			"dependency": [
				{ "idf": "esp_driver_i2c" }
			]
		}
	}
```
The [ST7789 P8](https://github.com/Moddable-OpenSource/moddable/blob/public/modules/drivers/st7789_p8/st7789_p8.js) module demonstrates this use of `dependency`.
