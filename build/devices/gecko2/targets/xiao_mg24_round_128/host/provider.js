/*
 * Copyright (c) 2026  Moddable Tech, Inc.
 *
 *   This file is part of the Moddable SDK Runtime.
 *
 *   The Moddable SDK Runtime is free software: you can redistribute it and/or modify
 *   it under the terms of the GNU Lesser General Public License as published by
 *   the Free Software Foundation, either version 3 of the License, or
 *   (at your option) any later version.
 *
 *   The Moddable SDK Runtime is distributed in the hope that it will be useful,
 *   but WITHOUT ANY WARRANTY; without even the implied warranty of
 *   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *   GNU Lesser General Public License for more details.
 *
 *   You should have received a copy of the GNU Lesser General Public License
 *   along with the Moddable SDK Runtime.  If not, see <http://www.gnu.org/licenses/>.
 *
 */

// Seeed Studio XIAO MG24 Sense on the Seeed Round Display for XIAO (1.28", 240x240).
// GC9A01 LCD: SCK D8, MISO D9, MOSI D10, CS D1, D/C D3, backlight D6 (active high), no reset.
// CHSC6X touch at I2C 0x2E with interrupt D7. PCF8563 RTC on the same I2C bus (D4/D5).
// microSD CS D2. Display battery sense D0.
// On this part those are PA3, PA4, PA5, PC1, PC3, PC6, PC7, PC4/PC5, PC2, and PC0.
// Pin = port * 16 + index.
// The display's KE switch must be ON for the backlight (D6) and battery sense (D0).
// USART0 TX PA8 / RX PA9 is the SAMD11 console. The display uses every
// header pin, so there is no serial.default.
// The user LED is PA7 and is active low.

import LED from "led/digital";
import Touch from "embedded:sensor/Touch/CHSC6X";
import RTC from "embedded:RTC/PCF8563";

const device = {
	i2c: {
		default: {
			io: "I2C",
			data: 36,
			clock: 37
		}
	},
	spi: {
		default: {
			io: "SPI",
			clock: 3,
			out: 5,
			in: 4,
			select: 33,
			mode: 0
		}
	},
	pin: {
		led: 7,
		displayDC: 35,
		displaySelect: 33,
		backlight: 38,
		touchInterrupt: 39,
		sdSelect: 34,
		battery: 32,
		flashSelect: 6,
		micEnable: 40,
		micInput: 41
	},
	peripheral: {
		led: {
			Default: class {
				constructor() {
					return new LED({
						io: device.io.Digital,
						pin: device.pin.led,
						invert: true
					});
				}
			}
		}
	},
	sensor: {
		Touch: class {
			constructor(options) {
				return new Touch({
					...options,
					sensor: {
						...device.i2c.default,
						io: device.io.I2C
					},
					interrupt: {
						io: device.io.Digital,
						mode: device.io.Digital.InputPullUp,
						pin: device.pin.touchInterrupt
					}
				});
			}
		}
	}
};

// PCF8563 at 0x51 on the display's I2C bus. Its alarm interrupt is not wired to the XIAO.
device.rtc = {
	io: RTC,
	clock: {
		...device.i2c.default,
		io: "SMBus"
	}
};

export default device;
