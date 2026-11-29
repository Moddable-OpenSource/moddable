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

import Timer from "timer";

const Register = Object.freeze({
	SYSRANGE_START: 0x00,
	SYSTEM_SEQUENCE_CONFIG: 0x01,
	SYSTEM_INTERMEASUREMENT_PERIOD: 0x04,
	SYSTEM_INTERRUPT_CONFIG_GPIO: 0x0A,
	SYSTEM_INTERRUPT_CLEAR: 0x0B,
	RESULT_INTERRUPT_STATUS: 0x13,
	RESULT_RANGE_STATUS: 0x14,
	GPIO_HV_MUX_ACTIVE_HIGH: 0x84,
	SOFT_RESET: 0xBF,
	MODEL_ID: 0xC0,
	OSC_CALIBRATE_VAL: 0xF8
});

const initialization = Object.freeze([
	0xFF, 0x01, 0x00, 0x00, 0xFF, 0x00, 0x09, 0x00,
	0x10, 0x00, 0x11, 0x00, 0x24, 0x01, 0x25, 0xFF,
	0x75, 0x00, 0xFF, 0x01, 0x4E, 0x2C, 0x48, 0x00,
	0x30, 0x20, 0xFF, 0x00, 0x30, 0x09, 0x54, 0x00,
	0x31, 0x04, 0x32, 0x03, 0x40, 0x83, 0x46, 0x25,
	0x60, 0x00, 0x27, 0x00, 0x50, 0x06, 0x51, 0x00,
	0x52, 0x96, 0x56, 0x08, 0x57, 0x30, 0x61, 0x00,
	0x62, 0x00, 0x64, 0x00, 0x65, 0x00, 0x66, 0xA0,
	0xFF, 0x01, 0x22, 0x32, 0x47, 0x14, 0x49, 0xFF,
	0x4A, 0x00, 0xFF, 0x00, 0x7A, 0x0A, 0x7B, 0x00,
	0x78, 0x21, 0xFF, 0x01, 0x23, 0x34, 0x42, 0x00,
	0x44, 0xFF, 0x45, 0x26, 0x46, 0x05, 0x40, 0x40,
	0x0E, 0x06, 0x20, 0x1A, 0x43, 0x40, 0xFF, 0x00,
	0x34, 0x03, 0x35, 0x44, 0xFF, 0x01, 0x31, 0x04,
	0x4B, 0x09, 0x4C, 0x05, 0x4D, 0x04, 0xFF, 0x00,
	0x44, 0x00, 0x45, 0x20, 0x47, 0x08, 0x48, 0x28,
	0x67, 0x00, 0x70, 0x04, 0x71, 0x01, 0x72, 0xFE,
	0x76, 0x00, 0x77, 0x00, 0xFF, 0x01, 0x0D, 0x01,
	0xFF, 0x00, 0x80, 0x01, 0x01, 0xF8, 0xFF, 0x01,
	0x8E, 0x01, 0x00, 0x01, 0xFF, 0x00, 0x80, 0x00,
]);

const MAX_RANGE = 200; // centimeters
const TIMEOUT = 1000; // milliseconds

class VL53L0X {
	#io;
	#interrupt;
	#stopVariable;
	#rangingMode = 0;
	#rangingFrequency = 90;
	#pending = false;
	#started;
	#initialized = false;
	#result = new Uint8Array(12);

	constructor(options) {
		if ("target" in options)
			this.target = options.target;

		try {
			const io = this.#io = new options.sensor.io({
				hz: 400_000,
				...options.sensor,
				address: 0x29
			});
			if (io.readUint8(Register.MODEL_ID) !== 0xEE)
				throw new Error("unexpected sensor");

			io.writeUint8(Register.SOFT_RESET, 0);
			Timer.delay(2);
			io.writeUint8(Register.SOFT_RESET, 1);
			Timer.delay(2);
			waitFor(io, Register.MODEL_ID, 0xFF, 0xEE);
			Timer.delay(2);

			io.writeUint8(0x89, io.readUint8(0x89) | 1);
			io.writeUint8(0x88, 0);
			io.writeUint8(0x80, 1);
			io.writeUint8(0xFF, 1);
			io.writeUint8(0x00, 0);
			this.#stopVariable = io.readUint8(0x91);
			io.writeUint8(0x00, 1);
			io.writeUint8(0xFF, 0);
			io.writeUint8(0x80, 0);
			io.writeUint8(0x60, io.readUint8(0x60) | 0x12);

			for (let i = 0; i < initialization.length; i += 2)
				io.writeUint8(initialization[i], initialization[i + 1]);

			io.writeUint8(Register.SYSTEM_INTERRUPT_CONFIG_GPIO, 4);
			io.writeUint8(Register.GPIO_HV_MUX_ACTIVE_HIGH, io.readUint8(Register.GPIO_HV_MUX_ACTIVE_HIGH) & ~0x10);
			io.writeUint8(Register.SYSTEM_INTERRUPT_CLEAR, 1);

			// 0.25 MCPS, 14/10 PCLK, ~33 ms
			io.writeUint16(0x44, 0x0020, true);
			io.writeUint8(0x32, 3);
			io.writeUint8(0x30, 9);
			io.writeUint8(0xFF, 1);
			io.writeUint8(0x30, 0x20);
			io.writeUint8(0xFF, 0);
			io.writeUint16(0x71, 0x028F, true);

			calibrate(io, true);
			calibrate(io, false);
			io.writeUint8(Register.SYSTEM_SEQUENCE_CONFIG, 0xE8);
			this.#initialized = true;

			const {interrupt, onSample} = options;
			if (interrupt && onSample) {
				this.#interrupt = new interrupt.io({
					...interrupt,
					mode: interrupt.io.InputPullUp,
					edge: interrupt.io.Falling,
					onReadable: onSample.bind(this)
				});
			}
		}
		catch (e) {
			try {
				this.close();
			}
			finally {
				throw e;
			}
		}
	}

	configure(options) {
		if (!this.#io)
			throw new Error("closed");

		let mode = this.#rangingMode, frequency = this.#rangingFrequency;
		if ("rangingMode" in options) {
			mode = options.rangingMode;
			if ((mode !== 0) && (mode !== 1))
				throw new RangeError("invalid rangingMode");
		}
		if ("rangingFrequency" in options) {
			frequency = options.rangingFrequency;
			if (!Number.isInteger(frequency) || (frequency < 33) || (frequency > 2550))
				throw new RangeError("invalid rangingFrequency");
		}
		if ((mode === this.#rangingMode) && (frequency === this.#rangingFrequency))
			return;

		this.#stop();
		this.#rangingMode = mode;
		this.#rangingFrequency = frequency;
		if (mode)
			this.#start();
	}

	get configuration() {
		if (!this.#io)
			throw new Error("closed");
		return {
			rangingMode: this.#rangingMode,
			rangingFrequency: this.#rangingFrequency,
			interrupt: !!this.#interrupt
		};
	}

	get identification() {
		if (!this.#io)
			throw new Error("closed");
		return {model: "ST VL53L0X", classification: "Proximity"};
	}

	sample() {
		const io = this.#io;
		if (!io)
			throw new Error("closed");
		if (!this.#rangingMode && !this.#pending) {
			this.#start();
			return;
		}

		if (!(io.readUint8(Register.RESULT_INTERRUPT_STATUS) & 7)) {
			if (!this.#rangingMode && ((Date.now() - this.#started) >= TIMEOUT)) {
				this.#stop();
				throw new Error("measurement timeout");
			}
			return;
		}

		const result = this.#result;
		io.readBuffer(Register.RESULT_RANGE_STATUS, result);
		const time = Date.now();
		io.writeUint8(Register.SYSTEM_INTERRUPT_CLEAR, 1);
		this.#pending = false;

		// Device status 11: valid range.
		const millimeters = (result[10] << 8) | result[11];
		const near = (((result[0] >> 3) & 15) === 11) && (millimeters <= 2000);
		return {distance: near ? millimeters / 10 : null, near, max: MAX_RANGE, time};
	}

	close() {
		this.#interrupt?.close();
		this.#interrupt = undefined;
		const io = this.#io;
		if (!io)
			return;
		try {
			if (this.#initialized)
				this.#stop();
		}
		finally {
			this.#io = undefined;
			io.close();
		}
	}

	#start() {
		const io = this.#io;
		io.writeUint8(0x80, 1);
		io.writeUint8(0xFF, 1);
		io.writeUint8(0x00, 0);
		io.writeUint8(0x91, this.#stopVariable);
		io.writeUint8(0x00, 1);
		io.writeUint8(0xFF, 0);
		io.writeUint8(0x80, 0);
		io.writeUint8(Register.SYSTEM_INTERRUPT_CLEAR, 1);

		if (this.#rangingMode) {
			const calibration = io.readUint16(Register.OSC_CALIBRATE_VAL, true);
			const period = this.#rangingFrequency * (calibration || 1);
			io.writeBuffer(Register.SYSTEM_INTERMEASUREMENT_PERIOD,
				Uint8Array.of(period >>> 24, period >>> 16, period >>> 8, period));
			io.writeUint8(Register.SYSRANGE_START, 4);
		}
		else {
			io.writeUint8(Register.SYSRANGE_START, 1);
			this.#pending = true;
			this.#started = Date.now();
		}
	}

	#stop() {
		const io = this.#io;
		io.writeUint8(Register.SYSRANGE_START, 1);
		io.writeUint8(0xFF, 1);
		io.writeUint8(0x00, 0);
		io.writeUint8(0x91, 0);
		io.writeUint8(0x00, 1);
		io.writeUint8(0xFF, 0);
		io.writeUint8(Register.SYSTEM_INTERRUPT_CLEAR, 1);
		this.#pending = false;
	}

	static {
		this.prototype[Symbol.dispose] = this.prototype.close;
	}
}

function waitFor(io, register, mask, value) {
	for (let remaining = TIMEOUT; remaining > 0; remaining--) {
		if ((io.readUint8(register) & mask) === value)
			return;
		Timer.delay(1);
	}
	throw new Error("sensor timeout");
}

function calibrate(io, vhv) {
	io.writeUint8(Register.SYSTEM_SEQUENCE_CONFIG, vhv ? 1 : 2);
	io.writeUint8(Register.SYSRANGE_START, vhv ? 0x41 : 1);
	for (let remaining = TIMEOUT; remaining > 0; remaining--) {
		if (io.readUint8(Register.RESULT_INTERRUPT_STATUS) & 7) {
			io.writeUint8(Register.SYSTEM_INTERRUPT_CLEAR, 1);
			io.writeUint8(Register.SYSRANGE_START, 0);
			return;
		}
		Timer.delay(1);
	}
	throw new Error("calibration timeout");
}

export default VL53L0X;
