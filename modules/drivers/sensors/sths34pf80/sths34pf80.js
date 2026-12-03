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

import Time from "time";
import Timer from "timer";

const Register = Object.freeze({
	FUNC_CFG_ADDR: 0x08,
	FUNC_CFG_DATA: 0x09,
	WHO_AM_I: 0x0F,
	AVG_TRIM: 0x10,
	PAGE_RW: 0x11,
	CTRL1: 0x20,
	CTRL2: 0x21,
	CTRL3: 0x22,
	STATUS: 0x23,
	FUNC_STATUS: 0x25
});

const SampleRates = Object.freeze([0, 0.25, 0.5, 1, 2, 4, 8, 15, 30]);
const BDU = 0x10;
const DRDY = 0x04;

export default class STHS34PF80 {
	#io;
	#data = new Uint8Array(5);
	#view = new DataView(this.#data.buffer);

	constructor(options) {
		if ("target" in options)
			this.target = options.target;

		const {sensor} = options;
		const io = this.#io = new sensor.io({
			hz: 400_000,
			address: 0x5A,
			...sensor
		});
		try {
			if (io.readUint8(Register.WHO_AM_I) !== 0xD3)
				throw new Error("unexpected STHS34PF80 device ID");

			powerDown(io, io.readUint8(Register.CTRL1));
			io.writeUint8(Register.CTRL2, 0x80);
			Timer.delay(3);
			io.writeUint8(Register.AVG_TRIM, 0x02);
			io.writeUint8(Register.CTRL3, 0);
			this.configure({sampleRate: 8});
		}
		catch (error) {
			io.close();
			throw error;
		}
	}

	configure(options) {
		const io = this.#io;
		if (!io)
			throw new Error("sensor closed");
		if (!("sampleRate" in options))
			return;

		const rate = SampleRates.indexOf(options.sampleRate);
		if (rate < 1)
			throw new RangeError("invalid sampleRate");

		const control = io.readUint8(Register.CTRL1);
		if (rate === rateIndex(control))
			return;

		powerDown(io, control);

		io.writeUint8(Register.CTRL2, 0x10);
		try {
			io.writeUint8(Register.PAGE_RW, 0x40);
			try {
				io.writeUint8(Register.FUNC_CFG_ADDR, 0x2A);
				io.writeUint8(Register.FUNC_CFG_DATA, 0x01);
			}
			finally {
				io.writeUint8(Register.PAGE_RW, 0);
			}
		}
		finally {
			io.writeUint8(Register.CTRL2, 0);
		}
		io.writeUint8(Register.CTRL1, BDU | rate);
	}

	get configuration() {
		const control = this.#io.readUint8(Register.CTRL1);
		return {sampleRate: SampleRates[rateIndex(control)], interrupt: false};
	}

	sample() {
		const io = this.#io;
		if (!(io.readUint8(Register.STATUS) & DRDY))
			return;

		io.readBuffer(Register.FUNC_STATUS, this.#data);
		const flags = this.#data[0];
		return {
			temperature: this.#view.getInt16(3, true) / 100,
			infrared: this.#view.getInt16(1, true),
			presence: !!(flags & 0x04),
			motion: !!(flags & 0x02),
			temperatureShock: !!(flags & 0x01)
		};
	}

	close() {
		const io = this.#io;
		if (!io)
			return;
		this.#io = undefined;
		try {
			powerDown(io, io.readUint8(Register.CTRL1));
		}
		finally {
			io.close();
		}
	}

	static {
		this.prototype[Symbol.dispose] = this.prototype.close;
	}
}

function rateIndex(control) {
	return Math.min(control & 0x0F, 8);
}

function powerDown(io, control) {
	const rate = SampleRates[rateIndex(control)];
	if (!rate)
		return;

	io.readUint8(Register.FUNC_STATUS);
	const start = Time.ticks;
	const timeout = 2_000 / rate;
	while (!(io.readUint8(Register.STATUS) & DRDY)) {
		if (Time.delta(start) >= timeout)
			throw new Error("STHS34PF80 data-ready timeout");
		Timer.delay(2);
	}
	io.writeUint8(Register.CTRL1, control & ~0x0F);
	io.readUint8(Register.FUNC_STATUS);
}
