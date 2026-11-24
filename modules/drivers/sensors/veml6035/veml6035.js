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
	Vishay VEML6035 ambient light sensor
	https://www.vishay.com/docs/84944/veml6035.pdf

	Registers are 16-bit, little-endian. There is no chip-id register.
	The default is the highest range: low sensitivity, gain 1, 100 ms
	integration. Lux is resolution times the ALS count. The resolution
	steps match the Silicon Labs board driver: 0.0004 lux/count at the
	most sensitive setting, doubled for each step away from that.
*/

import Time from "time";
import Timer from "timer";

const Register = Object.freeze({
	ALS_CONF: 0x00,
	WH: 0x01,
	WL: 0x02,
	PSM: 0x03,
	ALS: 0x04
});

const Conf = Object.freeze({
	SENS_LOW: 0x1000,
	DG_DOUBLE: 0x0800,
	GAIN_DOUBLE: 0x0400,
	SD_OFF: 0x0001
});

function integrationBits(time) {
	switch (time) {
		case 25: return 0x0C << 6;
		case 50: return 0x08 << 6;
		case 100: return 0;
		case 200: return 0x01 << 6;
		case 400: return 0x02 << 6;
		case 800: return 0x03 << 6;
		default: return -1;
	}
}

function resolution(gain, integrationTime) {
	let scale = 0.0004;
	scale *= 8;
	if (gain < 4)
		scale *= 2;
	if (gain < 2)
		scale *= 2;
	switch (integrationTime) {
		case 400: scale *= 2; break;
		case 200: scale *= 4; break;
		case 100: scale *= 8; break;
		case 50: scale *= 16; break;
		case 25: scale *= 32; break;
	}
	return scale;
}

function confValue(gain, integrationTime) {
	let value = Conf.SENS_LOW | integrationBits(integrationTime);
	if (gain === 2)
		value |= Conf.GAIN_DOUBLE;
	else if (gain === 4)
		value |= Conf.GAIN_DOUBLE | Conf.DG_DOUBLE;
	return value;
}

class VEML6035 {
	#io;
	#gain = 1;
	#integrationTime = 100;
	#readyAt = 0;

	constructor(options) {
		if ("target" in options)
			this.target = options.target;

		const io = this.#io = new options.sensor.io({
			hz: 400_000,
			address: 0x29,
			...options.sensor
		});

		try {
			Timer.delay(10);
			let conf = io.readUint16(Register.ALS_CONF);
			io.writeUint16(Register.ALS_CONF, (conf & 0xE000) | Conf.SD_OFF);
			io.writeUint16(Register.WH, 0);
			io.writeUint16(Register.WL, 0);
			io.writeUint16(Register.PSM, 0);
			this.configure({
				gain: 1,
				integrationTime: 100
			});
		}
		catch (e) {
			this.close();
			throw e;
		}
	}
	configure(options) {		// validate every option before changing anything
		let gain = this.#gain, integrationTime = this.#integrationTime, changed = false;
		if ("gain" in options) {
			gain = options.gain;
			if (gain !== 1 && gain !== 2 && gain !== 4)
				throw new RangeError("invalid gain");
			changed = true;
		}
		if ("integrationTime" in options) {
			integrationTime = options.integrationTime;
			if (integrationBits(integrationTime) < 0)
				throw new RangeError("invalid integrationTime");
			changed = true;
		}
		if (changed) {
			const current = this.#io.readUint16(Register.ALS_CONF);
			this.#io.writeUint16(Register.ALS_CONF, (current & 0xE000) | confValue(gain, integrationTime));
			this.#gain = gain;
			this.#integrationTime = integrationTime;
			this.#readyAt = Time.ticks;
		}
	}
	close() {
		this.#io?.close();
		this.#io = undefined;
	}
	sample() {		// ALS updates once per integration: undefined until a new reading can exist
		if (Time.delta(this.#readyAt) < this.#integrationTime)
			return;
		const counts = this.#io.readUint16(Register.ALS);
		this.#readyAt = Time.ticks;
		return {illuminance: counts * resolution(this.#gain, this.#integrationTime)};
	}
	get configuration() {
		return {
			gain: this.#gain,
			integrationTime: this.#integrationTime
		};
	}
	get identification() {
		return {
			model: "Vishay VEML6035",
			classification: "AmbientLight"
		};
	}

	static {
		this.prototype[Symbol.dispose] = this.prototype.close;
	}
}

export default VEML6035;
