/*
 * Copyright (c) 2026 Moddable Tech, Inc.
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
	Silicon Labs Si7210 hall-effect sensor
	https://www.silabs.com/documents/public/data-sheets/si7210-datasheet.pdf

	The part measures one axis, perpendicular to the package. Positive field
	points out of the branded face. sample() reports that axis as z, in
	microtesla. x and y are not measured.

	The scale is the factory ±20 mT range (1.25 µT per count). The ±200 mT
	range needs OTP coefficients and is not used here. The part sleeps until
	an address-only write wakes it, and a register read before that is NACKed.
	It is left awake between samples.
*/

import Timer from "timer";

const Register = Object.freeze({
	HREVID: 0xC0,
	DSPSIGM: 0xC1,
	DSPSIGL: 0xC2,
	POWER_CTRL: 0xC4,
	CTRL4: 0xCD
});

const Power = Object.freeze({
	SLEEP: 0x01,
	STOP: 0x02,
	ONEBURST: 0x04,
	USESTORE: 0x08,
	MEAS: 0x80
});

const CHIP_ID = 0x01;
const MICROTESLA_PER_COUNT = 1.25;
const BURST = (2 << 5) | (2 << 1);

function writePower(io, value) {
	io.writeUint8(Register.POWER_CTRL, value & ~Power.MEAS);
}

class SI7210 {
	#io;
	#revision;

	constructor(options) {
		if ("target" in options)
			this.target = options.target;

		const io = this.#io = new options.sensor.io({
			hz: 400_000,
			address: 0x30,
			...options.sensor
		});

		try {
			Timer.delay(1);
			io.writeQuick();
			Timer.delay(1);
			const id = io.readUint8(Register.HREVID);
			if ((id >> 4) !== CHIP_ID)
				throw new Error("unexpected sensor");
			this.#revision = id & 0x0F;

			let power = io.readUint8(Register.POWER_CTRL);
			writePower(io, (power & ~(Power.ONEBURST | Power.SLEEP)) | Power.STOP);
		}
		catch (e) {
			this.close();
			throw e;
		}
	}
	close() {
		this.#io?.close();
		this.#io = undefined;
	}
	configure(/* options */) {
	}
	sample() {
		const io = this.#io;

		let power = io.readUint8(Register.POWER_CTRL);
		writePower(io, (power & ~(Power.ONEBURST | Power.SLEEP)) | Power.USESTORE | Power.STOP);
		io.writeUint8(Register.CTRL4, BURST);

		power = io.readUint8(Register.POWER_CTRL);
		writePower(io, (power & ~(Power.STOP | Power.SLEEP)) | Power.USESTORE | Power.ONEBURST);

		for (let i = 0; i < 40; i++) {
			power = io.readUint8(Register.POWER_CTRL);
			if (!(power & Power.MEAS))
				break;
		}
		if (power & Power.MEAS)
			return;

		const msb = io.readUint8(Register.DSPSIGM);
		const lsb = io.readUint8(Register.DSPSIGL);
		if (!(msb & 0x80))
			return;

		const counts = ((msb & 0x7F) << 8 | lsb) - 16384;
		return {z: counts * MICROTESLA_PER_COUNT};
	}
	get configuration() {
		return {range: 20};
	}
	get identification() {
		return {
			model: "Silicon Labs Si7210",
			classification: "Magnetometer",
			revision: this.#revision
		};
	}

	static {
		this.prototype[Symbol.dispose] = this.prototype.close;
	}
}

export default SI7210;
