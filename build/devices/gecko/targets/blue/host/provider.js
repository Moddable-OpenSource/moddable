/*
 * Copyright (c) 2016-2026  Moddable Tech, Inc.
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

// BRD4100A, EFR32BG1P232F256GM48. Pin = port * 16 + index.
// Debug VCOM is USART0 PA0/PA1 location 0, enable PA5. It is not a serial.default.
// LEDs and buttons are PF4–PF7, active high, same pins as Mighty Gecko.
// Expansion I2C0 is PC11/PC10. Expansion SPI is USART1 on PC6/PC7/PC8.

const device = {
	i2c: {
		default: {
			io: "I2C",
			data: 43,
			clock: 42
		}
	},
	spi: {
		default: {
			io: "SPI",
			clock: 40,
			out: 38,
			in: 39
		}
	},
	pin: {
		led: 84,
		led1: 84,
		led2: 85,
		button: 86,
		button1: 86,
		button2: 87
	}
};

export default device;
