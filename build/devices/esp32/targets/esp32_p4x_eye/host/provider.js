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

import Backlight from "backlight";
import Button from "button";
import LED from "led/digital";
import JogDial from "jogdial";

class ButtonA {
	constructor(options) {
		return new Button({
			...options,
			io: device.io.Digital,
			pin: device.pin.buttonA,
			mode: device.io.Digital.InputPullUp,
			activeLow: true
		});
	}
}

class ButtonB {
	constructor(options) {
		return new Button({
			...options,
			io: device.io.Digital,
			pin: device.pin.buttonB,
			mode: device.io.Digital.InputPullUp,
			activeLow: true
		});
	}
}

class ButtonC {
	constructor(options) {
		return new Button({
			...options,
			io: device.io.Digital,
			pin: device.pin.buttonC,
			mode: device.io.Digital.InputPullUp,
			activeLow: true
		});
	}
}

const device = {
	i2c: {
		default: {
			io: "I2C",
			data: 14,
			clock: 13
		}
	},
	spi: {
		default: {
			io: "SPI",
			clock: 17,
			out: 16,
			port: 1		// SPI2_HOST, the ST7789 bus
		}
	},
	pin: {
		button: 3,
		buttonA: 3,
		buttonB: 4,
		buttonC: 5,
		backlight: 20,
		led: 23,
		power: 12,
		sdPower: 46,
		displayDC: 19,
		displaySelect: 18,
		jogdial: {
			signal: 48,
			control: 47,
			button: 2
		}
	},
	peripheral: {
		Backlight: class {
			constructor() {
				return new Backlight({
					io: device.io.PWM,
					pin: device.pin.backlight,
					invert: true
				});
			}
		},
		button: {
			Default: ButtonA,
			A: ButtonA,
			B: ButtonB,
			C: ButtonC
		},
		led: {
			Default: class {
				constructor(options) {
					return new LED({
						...options,
						io: device.io.Digital,
						pin: device.pin.led
					});
				}
			}
		},
		JogDial: class extends JogDial {
			constructor(options) {
				super({
					...options,
					jogdial: device.pin.jogdial
				});
			}
		}
	}
};

export default device;
