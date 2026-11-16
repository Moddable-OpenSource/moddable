/*
 * Copyright (c) 2019-2026  Moddable Tech, Inc.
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

import DigitalBank from "embedded:io/digitalbank";

class Digital extends DigitalBank {
	constructor(options) {
		let port;
		let pin = options.pin;

		if (undefined === pin)
			throw new Error("invalid");
		if (undefined !== pin.port) {
			port = pin.port;
			pin = pin.pin;
		}
		const pins = 1 << (pin & 0x1F);
		const o = {
			pins,
			mode: options.mode,
			format: options.format
		};
		const edge = options.edge, onReadable = options.onReadable;
		if (edge & Digital.Rising)
			o.rises = pins;
		if (edge & Digital.Falling)
			o.falls = pins;
		if (onReadable)
			o.onReadable = onReadable;
		if ("activeLow" in options)
			o.activeLow = options.activeLow;
		if ("initialValue" in options)
			o.initialValue = Number(options.initialValue) ? pins : 0;
		if ("target" in options)
			o.target = options.target;
		if (port)
			o.port = port;
		const bank = (pin >> 5) & 0xFF;
		if (bank)
			o.bank = bank;
		super(o);
	}
	read() {
		return super.read() ? 1 : 0;
	}
	write(value) {
		super.write(Number(value) ? ~0 : 0);
	}
}
Digital.Input = DigitalBank.Input;
Digital.InputPullUp = DigitalBank.InputPullUp;
Digital.InputPullDown = DigitalBank.InputPullDown;
Digital.InputPullUpDown = DigitalBank.InputPullUpDown;

Digital.Output = DigitalBank.Output;
Digital.OutputOpenDrain = DigitalBank.OutputOpenDrain;

Digital.ActiveLow = DigitalBank.ActiveLow;

Digital.Rising = 1;
Digital.Falling = 2;

export default Digital;
