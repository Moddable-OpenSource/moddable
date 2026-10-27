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

// BRD4162A on WSTK BRD4001A. Pin = port * 16 + index.
// Debug VCOM is USART0 PA0/PA1, enable PA5. It is not a serial.default.
// Expansion header SPI is USART2. CLK, TX, and RX locations differ (1, 2, 0).
// Expansion header I2C0 is PC10/PC11 (locations 14 and 16).
// The mainboard Si7021 shares that bus and stays disconnected until PB10 is high.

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
			clock: 8,
			out: 7,
			in: 6
		}
	},
	pin: {
		led: 84,
		led1: 84,
		led2: 85,
		button: 86,
		button1: 86,
		button2: 87,
		sensorEnable: 26
	}
};

export default device;
