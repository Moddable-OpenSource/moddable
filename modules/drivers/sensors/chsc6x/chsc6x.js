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

/*
	Chipsemi CHSC6X capacitive touch controller (Seeed Studio Round Display for XIAO).
	Zephyr's binding for the part is "chipsemi,chsc6x".

	No data sheet is available. Seeed's drivers and measurements on the
	hardware give this: a 5 byte read with no register address.

		0	1 while touched, 0 when not
		1	event in the top two bits: 0x00 down, 0x80 contact, 0x40 up
		2	x
		3	0 (x high bits?)
		4	y

	One touch point. A 16 byte read with two fingers down showed nothing
	past byte 4. Byte 0 was briefly 0xFC, perhaps a second finger arriving;
	only 1 is treated as touched. The interrupt output pulses low once per
	report, about every 10 ms while touched, with a final pulse for the up report.

	When untouched the controller sleeps and NACKs most reads, waking for
	about 12 ms every 225 ms. After an interrupt the controller is awake, so
	the driver reads each report when its interrupt arrives and sample()
	returns the latest one. The interrupt is required. onSample is optional:
	without it, sample() can be polled. There is no ID register, so the
	constructor cannot check that the part is present.
*/

class CHSC6X {
	#io;
	#data = new Uint8Array(5);
	#touched = false;
	#sample;
	#onSample;

	constructor(options) {
		const {sensor, interrupt, onSample} = options;
		if (!interrupt)
			throw new Error("interrupt required");
		if ("target" in options)
			this.target = options.target;

		const io = this.#io = new sensor.io({
			hz: 400_000,
			address: 0x2E,
			...sensor
		});

		try {
			io.interrupt = new interrupt.io({
				...interrupt,
				edge: interrupt.io.Falling,
				target: this,
				onReadable() {
					const sensor = this.target;
					if (sensor.#read())
						sensor.#onSample?.();
				}
			});
			this.#onSample = onSample;
		}
		catch (e) {
			this.close();
			throw e;
		}
	}
	close() {
		this.#io?.interrupt?.close();
		this.#io?.close();
		this.#io = undefined;
		this.#sample = undefined;
	}
	configure(/* options */) {
	}
	sample() {
		const sample = this.#sample;
		this.#sample = undefined;
		return sample;
	}
	#read() {
		const data = this.#data;
		try {
			this.#io.read(data);
		}
		catch {
			return false;
		}
		if ((1 !== data[0]) || (0x40 === (data[1] & 0xC0))) {		// no touch: [] once to end the touch (as CST816S does)
			if (!this.#touched)
				return false;
			this.#touched = false;
			this.#sample = [];
		}
		else {
			this.#touched = true;
			this.#sample = [{x: data[2], y: data[4], id: 0}];
		}
		return true;
	}
	get configuration() {
		return {
			interrupt: true
		};
	}

	static {
		this.prototype[Symbol.dispose] = this.prototype.close;
	}
}

export default CHSC6X;
