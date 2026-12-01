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

// STK3700, EFM32GG990F1024, Cortex-M3. Pin skeleton only.
// The command-line image and ECMA-419 IO drivers are Mighty Gecko (EFR32MG12) only.
// VCOM below is the board-support UART0 on PE0/PE1 with enable PF7 (ROUTE location 1).
// The retired target pointed the debugger at UART1 PB9/PB10, which are the buttons.
// Historical expansion SPI is USART1 location 1. Historical I2C0 location 1 is PD6/PD7.

const device = {
	i2c: {
		default: {
			io: "I2C",
			data: 54,
			clock: 55
		}
	},
	spi: {
		default: {
			io: "SPI",
			clock: 50,
			out: 49,
			in: 48
		}
	},
	serial: {
		vcom: {
			io: "Serial",
			transmit: 64,
			receive: 65,
			enable: 87
		}
	},
	pin: {
		led1: 66,
		led2: 67,
		button1: 25,
		button2: 26
	}
};

export default device;
