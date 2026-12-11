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

// BRD4166A Thunderboard Sense 2. Same part as Mighty Gecko, different board.
// Pin = port * 16 + index.
// Debug VCOM is USART0 PA0/PA1, enable PA5. It is not a serial.default.
// Environmental sensors share I2C1 PC4/PC5 (location 17). PF9 powers that group:
// Si7021 at 0x40 and BMP280 at 0x77. High enables them. Si1133 is on this bus too.
// CCS811 is the same I2C1 peripheral on PB6/PB7 (location 6). PF14 powers it.
// PF15 is nWAKE; low wakes the part. A transfer on gas rewrites I2C1's route.
// The red and green LEDs are PD8 and PD9, active high. Buttons are PD14 and PD15.

const device = {
	i2c: {
		default: {
			io: "I2C",
			data: 36,
			clock: 37
		},
		gas: {
			io: "I2C",
			data: 22,
			clock: 23
		}
	},
	pin: {
		led: 56,
		led1: 56,
		led2: 57,
		button: 62,
		button1: 62,
		button2: 63,
		sensorEnable: 89,
		gasEnable: 94,
		gasWake: 95
	}
};

export default device;
