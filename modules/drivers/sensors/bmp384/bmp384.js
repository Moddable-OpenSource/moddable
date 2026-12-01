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
	Bosch BMP384 barometric pressure and temperature sensor
	https://www.bosch-sensortec.com/media/boschsensortec/downloads/datasheets/bst-bmp384-ds003.pdf

	Compensation is the Bosch BMP3 floating-point formula (21 NVM coefficients).
	Pressure is Pascal. Temperature is degrees Celsius. This is not a BMP280.

	Chip id 0x50 is shared with the BMP388. BMP390 (0x60) is rejected.
	The default address is 0x77, which is how BRD2608A wires SDO. Pass
	address 0x76 for the other BMP3 address. The constructor does not scan.
*/

import Timer from "timer";

const Register = Object.freeze({
	CHIP_ID: 0x00,
	ERR: 0x02,
	STATUS: 0x03,
	DATA: 0x04,
	PWR_CTRL: 0x1B,
	CALIB: 0x31,
	CMD: 0x7E
});

const CHIP_ID = 0x50;
const CMD_RDY = 0x10;
const DRDY = 0x60;
const ERR_CMD = 0x02;
const SOFT_RESET = 0xB6;
const PWR_FORCED = 0x01 | 0x02 | 0x10;

function quantize(view) {
	const u16 = (offset) => view.getUint16(offset, true);
	const i16 = (offset) => view.getInt16(offset, true);
	const i8 = (offset) => view.getInt8(offset);
	return {
		t1: u16(0) * 256,
		t2: u16(2) / 2 ** 30,
		t3: i8(4) / 2 ** 48,
		p1: (i16(5) - 16384) / 2 ** 20,
		p2: (i16(7) - 16384) / 2 ** 29,
		p3: i8(9) / 2 ** 32,
		p4: i8(10) / 2 ** 37,
		p5: u16(11) * 8,
		p6: u16(13) / 64,
		p7: i8(15) / 256,
		p8: i8(16) / 32768,
		p9: i16(17) / 2 ** 48,
		p10: i8(19) / 2 ** 48,
		p11: i8(20) / 2 ** 65,
		tLin: 0
	};
}

function compensate(calib, rawTemperature, rawPressure) {
	let partial1 = rawTemperature - calib.t1;
	let partial2 = partial1 * calib.t2;
	let tLin = partial2 + (partial1 * partial1) * calib.t3;
	if (tLin < -40)
		tLin = -40;
	else if (tLin > 85)
		tLin = 85;
	calib.tLin = tLin;

	const t2 = tLin * tLin;
	const t3 = t2 * tLin;
	partial1 = calib.p6 * tLin;
	partial2 = calib.p7 * t2;
	let partial3 = calib.p8 * t3;
	const out1 = calib.p5 + partial1 + partial2 + partial3;

	partial1 = calib.p2 * tLin;
	partial2 = calib.p3 * t2;
	partial3 = calib.p4 * t3;
	const out2 = rawPressure * (calib.p1 + partial1 + partial2 + partial3);

	const p2 = rawPressure * rawPressure;
	partial1 = p2;
	partial2 = calib.p9 + calib.p10 * tLin;
	partial3 = partial1 * partial2;
	const partial4 = partial3 + (p2 * rawPressure) * calib.p11;
	let pressure = out1 + out2 + partial4;
	if (pressure < 30000)
		pressure = 30000;
	else if (pressure > 125000)
		pressure = 125000;

	return {temperature: tLin, pressure};
}

class BMP384 {
	#io;
	#calib;
	#data = new Uint8Array(6);

	constructor(options) {
		if ("target" in options)
			this.target = options.target;

		const io = this.#io = new options.sensor.io({
			hz: 400_000,
			address: 0x77,
			...options.sensor
		});

		try {
			Timer.delay(2);
			if (io.readUint8(Register.CHIP_ID) !== CHIP_ID)
				throw new Error("unexpected sensor");

			if (!(io.readUint8(Register.STATUS) & CMD_RDY))
				throw new Error("sensor not ready");
			io.writeUint8(Register.CMD, SOFT_RESET);
			Timer.delay(2);
			if (io.readUint8(Register.ERR) & ERR_CMD)
				throw new Error("reset failed");

			const bytes = new Uint8Array(21);
			io.readBuffer(Register.CALIB, bytes);
			this.#calib = quantize(new DataView(bytes.buffer, bytes.byteOffset, bytes.byteLength));
			io.writeUint8(Register.PWR_CTRL, PWR_FORCED);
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
		if ((io.readUint8(Register.STATUS) & DRDY) !== DRDY)
			return;

		const raw = this.#data;
		io.readBuffer(Register.DATA, raw);
		const rawPressure = raw[0] | (raw[1] << 8) | (raw[2] << 16);
		const rawTemperature = raw[3] | (raw[4] << 8) | (raw[5] << 16);
		const value = compensate(this.#calib, rawTemperature, rawPressure);
		io.writeUint8(Register.PWR_CTRL, PWR_FORCED);
		return {
			barometer: {pressure: value.pressure},
			thermometer: {temperature: value.temperature}
		};
	}
	get identification() {
		return {
			model: "Bosch BMP384",
			classification: "Barometer"
		};
	}

	static {
		this.prototype[Symbol.dispose] = this.prototype.close;
	}
}

export default BMP384;
