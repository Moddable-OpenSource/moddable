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

// Seeed Studio XIAO MG24 Sense with a GC9A01 on the XIAO SPI header.
// The header matches nrf52/xiao_round: SCK D8, MISO D9, MOSI D10, D/C D6, CS D7.
// On this part those are PA3, PA4, PA5, PC6, and PC7.
// Pin = port * 16 + index.
// USART0 TX PA8 / RX PA9 is the SAMD11 console, not serial.default.
// serial.default is EUSART1: RX PC02 (D2), TX PC03 (D3).
// The user LED is PA7 and is active low.
// There is no display reset wire.

import LED from "led/digital";

const device = {
	i2c: {
		default: {
			io: "I2C",
			data: 36,
			clock: 37
		}
	},
	serial: {
		default: {
			io: "Serial",
			port: 0,
			receive: 34,
			transmit: 35
		}
	},
	spi: {
		default: {
			io: "SPI",
			clock: 3,
			out: 5,
			in: 4,
			select: 39,
			mode: 0
		}
	},
	pin: {
		led: 7,
		displayDC: 38,
		displaySelect: 39,
		flashSelect: 6,
		micEnable: 40,
		micInput: 41,
		analog: 35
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
	}
};

export default device;
