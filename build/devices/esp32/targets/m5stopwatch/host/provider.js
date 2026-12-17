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

import Timer from "timer";
import SMBus from "embedded:io/smbus";
import Button from "button";
import IMU from "embedded:sensor/Accelerometer-Gyroscope-Magnetometer/BMI270";
import Touch from "embedded:sensor/Touch/CST816S";
import RTC from "embedded:RTC/RX8130CE";

const HZ = 100_000;

// M5GFX reads the id as a little-endian uint16 at 0x00.
const PM1_ADDRESS = 0x6E;
const PM1_ID = 0x2050;
const EXPANDER_ADDRESS = 0x4F;

function open(address) {
	const io = new SMBus({
		...device.i2c.default,
		hz: HZ,
		address
	});
	// Both controllers may be asleep on the first transaction.
	io.writeQuick();
	Timer.delay(10);
	return io;
}

function readIdentityWord(io, expected) {
	for (let attempt = 0; ; attempt++) {
		try {
			const id = io.readUint16(0x00);
			if (expected === undefined || id === expected || attempt === 2)
				return id;
		}
		catch (e) {
			if (attempt === 2)
				throw e;
		}
		Timer.delay(1);
	}
}

class Power {
	#io;
	#chargeInputReady = false;

	constructor() {
		this.#io = open(PM1_ADDRESS);
	}

	// Register pair 0x00-0x01.
	readId() {
		return readIdentityWord(this.#io, PM1_ID);
	}

	getPekState() {
		return !!(this.#io.readUint8(0x48) & 1);
	}

	set singleResetDisabled(disabled) {
		// The PM1 retains this setting across ESP32 resets. Leave double-off alone.
		const current = this.#io.readUint8(0x49);
		const next = disabled ? current | 1 : current & ~1;
		if (current !== next)
			this.#io.writeUint8(0x49, next);
		if (this.#io.readUint8(0x49) !== next)
			throw new Error("Power button configuration failed");
	}

	// StopWatch routes the charger's active-low CHG_STAT to PM1 G2.
	#prepareChargeInput() {
		const io = this.#io;
		const mode = io.readUint8(0x10);
		const mux = io.readUint8(0x16);
		if ((mode & 0x04) || (mux & 0x30)) {
			if (this.readId() !== PM1_ID)
				throw new Error("Unexpected M5PM1 ID");
			io.writeUint8(0x10, mode & ~0x04);
			io.writeUint8(0x16, mux & ~0x30);
		}
		this.#chargeInputReady = true;
	}

	#readVoltage(register) {
		const millivolts = this.#io.readUint16(register);
		if (millivolts === 0xFFFF)
			throw new Error("Invalid voltage");
		return millivolts / 1000;
	}

	get batteryVoltage() {
		return this.#readVoltage(0x22);
	}

	get inputVoltage() {
		return this.#readVoltage(0x24);
	}

	get charging() {
		if (!this.#chargeInputReady)
			this.#prepareChargeInput();
		return !(this.#io.readUint8(0x12) & 0x04);
	}

	isCharging() {
		return this.charging;
	}

	// M5GFX boot: 0x09 = 0 (I2C sleep off), 0x0A = 0 (watchdog off),
	// then set bits 0x17 in 0x06 (charge, DCDC, LDO, LED). 0x06 is written
	// only from a byte just read.
	enableRails() {
		this.#io.writeUint8(0x09, 0x00);
		this.#io.writeUint8(0x0A, 0x00);
		const before = this.#io.readUint8(0x06);
		this.#io.writeUint8(0x06, before | Power.RAILS);
		return {before, after: this.#io.readUint8(0x06)};
	}
}
Power.RAILS = 0x17;
Power.ID = PM1_ID;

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

class Backlight {
	#value = 1;

	set brightness(value) {
		if (value <= 0)
			value = 0;
		else if (value >= 1)
			value = 1;
		this.#value = value;
		if (globalThis.screen)
			globalThis.screen.brightness = value * 100;
	}
	get brightness() {
		return this.#value;
	}
	write(value) {
		this.brightness = value / 100;
	}
	close() {
	}
}

class Expander {
	#io;

	constructor() {
		this.#io = open(EXPANDER_ADDRESS);
	}

	// UID at 0x00-0x01, REV at 0x02.
	readIdentity() {
		return {
			uid: readIdentityWord(this.#io),
			rev: this.#io.readUint8(0x02)
		};
	}

	// IO8 is the panel supply, IO5 is AMOLED reset. Both are bits in the low
	// registers (0x13 drive, 0x03 direction, 0x05 output). A cleared drive bit
	// is push-pull. The reset pulse rewrites the verified output byte so a
	// later read cannot clear the supply bit.
	enableDisplay() {
		const pins = Expander.DISPLAY;
		// Read the UID before disabling I2C idle sleep, as in M5Unified.
		readIdentityWord(this.#io);
		this.#io.writeUint8(0x23, 0x00);
		const cfg = this.#io.readUint8(0x23);
		const drive = this.#modify(0x13, (value) => value & ~pins);
		if ((cfg !== 0) || (drive.after & pins))
			return {cfg, drive};

		const mode = this.#modify(0x03, (value) => value | pins);
		if ((mode.after & pins) !== pins)
			return {cfg, drive, mode};

		const out = this.#modify(0x05, (value) => value | pins);
		Timer.delay(10);
		const held = this.#io.readUint8(0x05);
		if ((held & pins) !== pins)
			return {cfg, drive, mode, out, held};

		const low = held & ~Expander.OLED_RST;
		// Match co5300Init's GPIO reset timing when reset is on the expander.
		this.#io.writeUint8(0x05, low);
		Timer.delay(20);
		this.#io.writeUint8(0x05, low | Expander.OLED_RST);
		Timer.delay(200);
		return {cfg, drive, mode, out, held, reset: this.#io.readUint8(0x05)};
	}

	// IO4 is touch reset. Display bits in the output register stay set.
	prepareTouchReset() {
		const bit = Expander.TP_RST;
		this.#modify(0x13, (value) => value & ~bit);
		this.#modify(0x03, (value) => value | bit);
		this.#requireDisplay();
	}
	setTouchReset(level) {
		const before = this.#requireDisplay();
		const next = level ? (before | Expander.TP_RST) : (before & ~Expander.TP_RST);
		this.#io.writeUint8(0x05, next);
		const after = this.#requireDisplay();
		if ((after & Expander.TP_RST) !== (next & Expander.TP_RST))
			throw new Error(`touch reset 0x${after.toString(16)}`);
	}

	// IO3 powers the codec. Display bits in the same output register stay set.
	setCodecPower(level) {
		const bit = Expander.AU_EN;
		this.#modify(0x13, (value) => value & ~bit);
		this.#modify(0x03, (value) => value | bit);
		const before = this.#requireDisplay();
		this.#io.writeUint8(0x05, level ? (before | bit) : (before & ~bit));
		this.#requireDisplay();
	}

	// IO10 is the speaker amp, in the high registers. Leave it low until playback.
	prepareAmplifier() {
		const bit = Expander.AMP;
		try {
			this.#modify(0x14, (value) => value & ~bit);
		}
		catch (e) {
			trace(`M5IOE1 amp drive: ${e}\n`);
		}
		this.#modify(0x04, (value) => value | bit);
		this.setAmplifier(0);
	}
	setAmplifier(level) {
		const bit = Expander.AMP;
		this.#modify(0x06, (value) => level ? (value | bit) : (value & ~bit));
	}

	// PYG9 is PWM1. Keep the GPIO latch low when PWM is disabled.
	prepareMotor() {
		const bit = 0x01;
		this.motorEnabled = false;
		this.#io.writeUint16(0x25, 2000);	// 2 kHz
		this.#modify(0x06, value => value & ~bit);
		this.#modify(0x14, value => value & ~bit);
		this.#modify(0x04, value => value | bit);
	}
	get motorEnabled() {
		return !!(this.#io.readUint16(0x1B) & 0x8000);
	}
	set motorEnabled(enabled) {
		// Bit 15 enables PWM, bits 0-11 set the duty cycle to 75%.
		this.#io.writeUint16(0x1B, enabled ? 0x8000 | 0x0C00 : 0);
	}

	#requireDisplay() {
		const out = this.#io.readUint8(0x05);
		if ((out & Expander.DISPLAY) !== Expander.DISPLAY)
			throw new Error(`display pins 0x${out.toString(16)}`);
		return out;
	}

	#modify(register, change) {
		const before = this.#io.readUint8(register);
		const wrote = change(before) & 0xFF;
		this.#io.writeUint8(register, wrote);
		return {before, after: this.#io.readUint8(register)};
	}
}
Expander.AU_EN = 0x04;
Expander.AMP = 0x02;
Expander.TP_RST = 0x08;
Expander.OLED_RST = 0x10;
Expander.DISPLAY = 0x90;

class TouchReset {
	constructor(options) {
		const expander = globalThis.expander;
		expander.prepareTouchReset();
		expander.setTouchReset(options.initialValue ? 1 : 0);
	}
	write(value) {
		globalThis.expander.setTouchReset(value ? 1 : 0);
	}
	close() {
	}
}

const device = {
	i2c: {
		default: {
			io: "I2C",
			data: 47,
			clock: 48
		}
	},
	pin: {
		buttonA: 2,
		buttonB: 1,
		touchInterrupt: 13
	},
	peripheral: {
		button: {
			Default: ButtonA,
			A: ButtonA,
			B: ButtonB
		},
		Power,
		Expander,
		Backlight
	},
	sensor: {
		Touch: class extends Touch {
			constructor(options) {
				super({
					...options,
					sensor: {
						...device.i2c.default,
						io: device.io.SMBus
					},
					reset: {
						io: TouchReset
					},
					interrupt: {
						io: device.io.Digital,
						mode: device.io.Digital.InputPullUp,
						pin: device.pin.touchInterrupt
					}
				});
			}

		},
		IMU: class extends IMU {
			constructor(options) {
				super({
					...options,
					sensor: {
						...device.i2c.default,
						io: device.io.SMBus,
						address: 0x68
					}
				});
			}
			sample() {
				const sample = super.sample();
				const flip = 180 === screen?.rotation;
				const accelerometer = sample.accelerometer;
				if (accelerometer) {
					const {x, y, z} = accelerometer;
					sample.accelerometer = flip ? {x: y, y: x, z} : {x: -y, y: -x, z};
				}
				const gyroscope = sample.gyroscope;
				if (gyroscope) {
					const {x, y, z} = gyroscope;
					sample.gyroscope = flip ? {x: y, y: x, z} : {x: -y, y: -x, z};
				}
				return sample;
			}
		}
	}
};

device.rtc = {
	io: RTC,
	clock: {
		...device.i2c.default,
		io: "SMBus"
	}
};

export default device;
