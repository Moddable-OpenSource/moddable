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

// Seeed Studio XIAO MG24 Sense, part EFR32MG24B220F1536IM48.
// Pin = port * 16 + index.
// The USB debugger is the onboard SAMD11 CMSIS-DAP. USART0 TX PA8 / RX PA9
// is that console. There is no VCOM enable pin, and that USART is not
// serial.default. serial.default is EUSART1: RX PC02 (D2), TX PC03 (D3).
// The user LED is PA7 and is active low.
// There is a reset button and no user button.
// Edge I2C is SDA PC4 and SCL PC5. The LSM6DS3TR-C answers at 0x6A on that bus.
// Edge SPI is SCK PA3, MISO PA4, MOSI PA5. D18 (PD2) is the connector chip select.
// The onboard 4 MB flash uses chip select PA6. It is not the default SPI select.
// The microphone enable is PC8. Its analog output is PC9.
// The analog example reads D3, which is PC03.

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
			select: 50,
			mode: 0
		}
	},
	pin: {
		led: 7,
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
