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
	TDK InvenSense ICM-40627 6-axis IMU.
	SPI mode 0, MSB first, chip select active low. WHO_AM_I is 0x4E.

	Bank 0 registers. A read sets bit 7 of the address. Chip select rises
	between transactions. Soft reset returns the part to bank 0. Sensor
	data is then switched to big-endian, and the I2C pins are disabled.

	Temperature is raw / 132.48 + 25 °C. This is not the ICM-42670-P scale.
	Accelerometer values are m/s². Gyroscope values are rad/s.
	sample() returns undefined when INT_STATUS data-ready is clear.
*/

import Time from "time";
import Timer from "timer";

const Register = Object.freeze({
	DEVICE_CONFIG: 0x11,
	TEMP_DATA1: 0x1D,
	INT_STATUS: 0x2D,
	INTF_CONFIG0: 0x4C,
	INTF_CONFIG1: 0x4D,
	PWR_MGMT0: 0x4E,
	GYRO_CONFIG0: 0x4F,
	ACCEL_CONFIG0: 0x50,
	WHO_AM_I: 0x75,
	REG_BANK_SEL: 0x76
});

const WHO_AM_I_VALUE = 0x4E;
const SOFT_RESET = 0x01;
// Big-endian sensor data and FIFO count, UI_SIFS_CFG = 3 (I2C disabled).
const INTF_CONFIG0_SPI = 0x33;
const INTF_CONFIG1_PLL = 0x01;
const DATA_READY = 1 << 3;
const RESET_DONE = 1 << 4;

const RESET_MS = 100;
const WRITE_QUIET_MS = 1;		// 200 µs after leaving off; Timer.delay is 1 ms
const GYRO_VALID_MS = 30;
const GYRO_KEEP_ON_MS = 45;		// gyro must stay on this long before turning off

// Full-scale field, bits 7:5. Index is the field value.
const AccelFullScale = Object.freeze([16, 8, 4, 2]);			// g
const GyroFullScale = Object.freeze([2000, 1000, 500, 250, 125, 62.5, 31.25, 15.625]);	// degrees/second

// ODR field, bits 3:0. Not ordered by rate. 6.25 Hz and below are accelerometer only.
const AccelODR = Object.freeze({
	8000: 0x3,
	4000: 0x4,
	2000: 0x5,
	1000: 0x6,
	200: 0x7,
	100: 0x8,
	50: 0x9,
	25: 0xA,
	12.5: 0xB,
	6.25: 0xC,
	3.125: 0xD,
	1.5625: 0xE,
	500: 0xF
});

const GyroODR = Object.freeze({
	8000: 0x3,
	4000: 0x4,
	2000: 0x5,
	1000: 0x6,
	200: 0x7,
	100: 0x8,
	50: 0x9,
	25: 0xA,
	12.5: 0xB,
	500: 0xF
});

const GyroMode = Object.freeze({
	"off": 0b00,
	"standby": 0b01,
	"low noise": 0b11
});
const AccelMode = Object.freeze({
	"off": 0b00,
	"low power": 0b10,
	"low noise": 0b11
});

const GRAVITY = 9.80665;
const DEG2RAD = Math.PI / 180;

function awaitSince(startedAt, ms) {
	if (undefined === startedAt)
		return;
	const elapsed = Time.delta(startedAt);
	if (elapsed < ms)
		Timer.delay(ms - elapsed);
}

class ICM40627 {
	#io;
	#accelScale;		// LSB per m/s²
	#gyroScale;			// LSB per rad/s
	#accelEnabled = false;
	#gyroEnabled = false;
	#gyroOn = false;
	#powerMgmt0 = 0;
	#reg = new Uint8Array(2);
	#data = new Uint8Array(15);
	#view;
	#writeQuietAt;
	#gyroOnAt;
	#accelG;
	#accelRate;
	#accelFSSel;
	#accelODR;
	#accelMode;
	#gyroDps;
	#gyroRate;
	#gyroFSSel;
	#gyroODR;
	#gyroMode;

	constructor(options) {
		if ("target" in options)
			this.target = options.target;

		try {
			const io = this.#io = new options.sensor.io({
				hz: 4_000_000,
				mode: 0,
				...options.sensor
			});
			this.#view = new DataView(this.#data.buffer, 1, 14);

			this.#writeRaw(Register.REG_BANK_SEL, 0);
			this.#writeRaw(Register.DEVICE_CONFIG, SOFT_RESET);
			Timer.delay(RESET_MS);

			const status = this.#readUint8(Register.INT_STATUS);
			if (!(status & RESET_DONE))
				throw new Error("reset failed");

			this.#writeRaw(Register.INTF_CONFIG0, INTF_CONFIG0_SPI);
			this.#writeRaw(Register.INTF_CONFIG1, INTF_CONFIG1_PLL);

			const id = this.#readUint8(Register.WHO_AM_I);
			if (WHO_AM_I_VALUE !== id)
				throw new Error("unexpected sensor");

			this.configure(options);
		}
		catch (e) {
			this.close();
			throw e;
		}
	}
	configure(options) {
		if ("accelerometer" in options)
			this.#configureAccelerometer(options.accelerometer);
		if ("gyroscope" in options)
			this.#configureGyroscope(options.gyroscope);
	}
	#configureAccelerometer(accelerometer) {
		const first = undefined === this.#accelMode;
		let scale = this.#accelG;
		let rate = this.#accelRate;
		let mode = this.#accelMode;
		let fsSel = this.#accelFSSel;
		let odr = this.#accelODR;

		if ("scale" in accelerometer) {
			fsSel = AccelFullScale.indexOf(accelerometer.scale);
			if (fsSel < 0)
				throw new RangeError("invalid accel scale");
			scale = accelerometer.scale;
		}
		else if (first) {
			scale = 2;
			fsSel = AccelFullScale.indexOf(2);
		}

		if ("sampleRate" in accelerometer) {
			odr = AccelODR[accelerometer.sampleRate];
			if (undefined === odr)
				throw new RangeError("invalid accel rate");
			rate = accelerometer.sampleRate;
		}
		else if (first) {
			rate = 100;
			odr = AccelODR[100];
		}

		if ("mode" in accelerometer) {
			if (!(accelerometer.mode in AccelMode))
				throw new RangeError("invalid accel mode");
			mode = accelerometer.mode;
		}
		else if (first)
			mode = "low noise";

		if (("low noise" === mode) && (rate < 12.5))
			throw new RangeError("invalid accel rate");
		if (("low power" === mode) && (rate >= 1000))
			throw new RangeError("invalid accel rate");

		const writeConf = first || ("scale" in accelerometer) || ("sampleRate" in accelerometer);
		this.#accelG = scale;
		this.#accelRate = rate;
		this.#accelFSSel = fsSel;
		this.#accelODR = odr;
		this.#accelScale = (32768 / scale) / GRAVITY;

		if (writeConf)
			this.#writeUint8(Register.ACCEL_CONFIG0, (fsSel << 5) | odr);

		if (first || ("mode" in accelerometer)) {
			this.#accelMode = mode;
			this.#setPowerMode({accel: AccelMode[mode]});
			this.#accelEnabled = "off" !== mode;
		}
	}
	#configureGyroscope(gyroscope) {
		const first = undefined === this.#gyroMode;
		let scale = this.#gyroDps;
		let rate = this.#gyroRate;
		let mode = this.#gyroMode;
		let fsSel = this.#gyroFSSel;
		let odr = this.#gyroODR;

		if ("scale" in gyroscope) {
			fsSel = GyroFullScale.indexOf(gyroscope.scale);
			if (fsSel < 0)
				throw new RangeError("invalid gyro scale");
			scale = gyroscope.scale;
		}
		else if (first) {
			scale = 250;
			fsSel = GyroFullScale.indexOf(250);
		}

		if ("sampleRate" in gyroscope) {
			odr = GyroODR[gyroscope.sampleRate];
			if (undefined === odr)
				throw new RangeError("invalid gyro rate");
			rate = gyroscope.sampleRate;
		}
		else if (first) {
			rate = 100;
			odr = GyroODR[100];
		}

		if ("mode" in gyroscope) {
			if (!(gyroscope.mode in GyroMode))
				throw new RangeError("invalid gyro mode");
			mode = gyroscope.mode;
		}
		else if (first)
			mode = "low noise";

		const nextOn = "off" !== mode;
		if (this.#gyroOn && !nextOn)
			awaitSince(this.#gyroOnAt, GYRO_KEEP_ON_MS);

		const writeConf = first || ("scale" in gyroscope) || ("sampleRate" in gyroscope);
		this.#gyroDps = scale;
		this.#gyroRate = rate;
		this.#gyroFSSel = fsSel;
		this.#gyroODR = odr;
		this.#gyroScale = (32768 / scale) / DEG2RAD;

		if (writeConf)
			this.#writeUint8(Register.GYRO_CONFIG0, (fsSel << 5) | odr);

		if (first || ("mode" in gyroscope)) {
			this.#gyroMode = mode;
			this.#setPowerMode({gyro: GyroMode[mode]});
			if (nextOn && !this.#gyroOn)
				this.#gyroOnAt = Time.ticks;
			else if (!nextOn)
				this.#gyroOnAt = undefined;
			this.#gyroOn = nextOn;
			this.#gyroEnabled = "low noise" === mode;
		}
	}
	#setPowerMode({accel, gyro} = {}) {
		let value = this.#powerMgmt0;
		if (undefined !== gyro)
			value = (value & ~0b1100) | (gyro << 2);
		if (undefined !== accel)
			value = (value & ~0b0011) | accel;
		if (value === this.#powerMgmt0)
			return;

		const prev = this.#powerMgmt0;
		this.#writeUint8(Register.PWR_MGMT0, value);
		this.#powerMgmt0 = value;

		const leftOff = ((0 === (prev & 0b1100)) && (0 !== (value & 0b1100)))
			|| ((0 === (prev & 0b0011)) && (0 !== (value & 0b0011)));
		if (leftOff)
			this.#writeQuietAt = Time.ticks;
	}
	#writeUint8(register, value) {
		awaitSince(this.#writeQuietAt, WRITE_QUIET_MS);
		this.#writeQuietAt = undefined;
		this.#writeRaw(register, value);
	}
	#writeRaw(register, value) {
		const reg = this.#reg;
		reg[0] = register & 0x7F;
		reg[1] = value;
		this.#io.write(reg);
		this.#io.flush(true);
	}
	#readUint8(register) {
		const reg = this.#reg;
		reg[0] = register | 0x80;
		reg[1] = 0;
		this.#io.transfer(reg);
		this.#io.flush(true);
		return reg[1];
	}
	sample() {
		if (this.#gyroEnabled)
			awaitSince(this.#gyroOnAt, GYRO_VALID_MS);

		if (!this.#accelEnabled && !this.#gyroEnabled)
			return;

		const status = this.#readUint8(Register.INT_STATUS);
		if (!(status & DATA_READY))
			return;

		const data = this.#data;
		data[0] = Register.TEMP_DATA1 | 0x80;
		data.fill(0, 1);
		this.#io.transfer(data);
		this.#io.flush(true);

		const view = this.#view;
		const result = {
			thermometer: {
				temperature: (view.getInt16(0, false) / 132.48) + 25
			}
		};

		if (this.#accelEnabled) {
			result.accelerometer = {
				x: view.getInt16(2, false) / this.#accelScale,
				y: view.getInt16(4, false) / this.#accelScale,
				z: view.getInt16(6, false) / this.#accelScale
			};
		}
		if (this.#gyroEnabled) {
			result.gyroscope = {
				x: view.getInt16(8, false) / this.#gyroScale,
				y: view.getInt16(10, false) / this.#gyroScale,
				z: view.getInt16(12, false) / this.#gyroScale
			};
		}
		return result;
	}
	close() {
		const io = this.#io;
		if (!io)
			return;
		this.#io = undefined;
		try {
			if (this.#powerMgmt0 && (undefined === this.#gyroOnAt || Time.delta(this.#gyroOnAt) >= GYRO_KEEP_ON_MS)) {
				awaitSince(this.#writeQuietAt, WRITE_QUIET_MS);
				const reg = this.#reg;
				reg[0] = Register.PWR_MGMT0;
				reg[1] = 0;
				io.write(reg);
				io.flush(true);
			}
		}
		catch {
		}
		io.close();
	}
	get configuration() {
		const result = {};
		if (undefined !== this.#accelMode) {
			result.accelerometer = {
				scale: this.#accelG,
				sampleRate: this.#accelRate,
				mode: this.#accelMode
			};
		}
		if (undefined !== this.#gyroMode) {
			result.gyroscope = {
				scale: this.#gyroDps,
				sampleRate: this.#gyroRate,
				mode: this.#gyroMode
			};
		}
		return result;
	}
	get identification() {
		return {
			model: "TDK ICM-40627",
			classification: "Accelerometer-Gyroscope"
		};
	}

	static {
		this.prototype[Symbol.dispose] = this.prototype.close;
	}
}

export default ICM40627;
