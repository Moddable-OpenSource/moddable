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

import config from "mc/config";
import Timer from "timer";
import AudioOut from "embedded:io/audio/out-original";

class PowerButton {
	#value = 0;

	read() {
		return this.#value;
	}
	write(value) {
		if (this.#value === value)
			return;
		this.#value = value;
		this.onChanged?.();
	}
}

function hex(value, width) {
	return value.toString(16).padStart(width, "0");
}

export default function(done) {
	// Keep CS high through panel power-up and reset. TE stays an input.
	try {
		globalThis.chipSelect = new device.io.Digital({
			pin: 39,
			mode: device.io.Digital.Output,
			initialValue: 1
		});
		globalThis.tear = new device.io.Digital({
			pin: 38,
			mode: device.io.Digital.InputPullUp
		});
	}
	catch (e) {
		trace(`display pins: ${e}\n`);
	}

	// Instances stay reachable so the shared I²C host is not deleted.
	try {
		const power = globalThis.power = new device.peripheral.Power();
		const id = power.readId();
		if (id !== device.peripheral.Power.ID)
			trace(`M5PM1 0x6e: id=0x${hex(id, 4)} expected 0x2050\n`);
		else {
			const {after} = power.enableRails();
			if ((after & device.peripheral.Power.RAILS) !== device.peripheral.Power.RAILS)
				trace("M5PM1 rails: incomplete\n");
			power.singleResetDisabled = !!config.enablePowerButton;
			if (config.enablePowerButton) {
				const button = new PowerButton();
				globalThis.button = {power:button};
				Timer.repeat(() => {
					let state;
					try {
						state = power.getPekState();
					}
					catch {
						// Keep the last state across transient I2C failures.
						return;
					}
					button.write(state ? 1 : 0);
				}, 100);
			}
		}
	}
	catch (e) {
		trace(`M5PM1 0x6e: ${e}\n`);
	}

	try {
		const expander = globalThis.expander = new device.peripheral.Expander();
		try {
			const display = expander.enableDisplay();
			const pins = device.peripheral.Expander.DISPLAY;
			const ok = (display.cfg === 0)
				&& display.drive && ((display.drive.after & pins) === 0)
				&& display.mode && ((display.mode.after & pins) === pins)
				&& (display.reset !== undefined) && ((display.reset & pins) === pins);
			if (!ok)
				trace("M5IOE1 display: incomplete\n");
		}
		catch (e) {
			trace(`M5IOE1 display: ${e}\n`);
		}
	}
	catch (e) {
		trace(`M5IOE1 0x4f: ${e}\n`);
	}

	enableAudio();

	if (globalThis.expander) {
		try {
			setupVibration(globalThis.expander);
		}
		catch (e) {
			trace(`M5IOE1 vibration: ${e}\n`);
		}
	}

	done?.();
}

function setupVibration(expander) {
	expander.prepareMotor();
	globalThis.vibration = {
		read() {
			return expander.motorEnabled;
		},
		write(value) {
			expander.motorEnabled = value;
		}
	};
}

function enableAudio() {
	const expander = globalThis.expander;
	if (!expander)
		return;

	let clocks;
	try {
		expander.setCodecPower(1);
		Timer.delay(10);
		expander.prepareAmplifier();

		const probe = new device.io.SMBus({
			...device.i2c.default,
			address: 0x18,
			hz: 100_000
		});
		probe.readUint8(0x00);
		probe.close();

		clocks = new AudioOut({onWritable() {}});
		clocks.start();
		Timer.delay(20);
		new ES8311();
		globalThis.audioReady = true;
	}
	catch (e) {
		trace(`ES8311: ${e}\n`);
		try {
			expander.setCodecPower(0);
		}
		catch {
		}
	}
	finally {
		try {
			clocks?.stop();
		}
		catch {
		}
		try {
			clocks?.close();
		}
		catch {
		}
		try {
			expander.setAmplifier(0);
		}
		catch {
		}
	}
}

class ES8311 {
	constructor() {
		const es = new device.io.SMBus({
			...device.i2c.default,
			address: 0x18,
			hz: 100_000
		});
		es.writeUint8(0x00, 0x1F);
		Timer.delay(20);
		es.writeUint8(0x00, 0x00);
		es.writeUint8(0x00, 0x80);
		es.writeUint8(0x01, 0x3F);
		es.writeUint8(0x02, 0x00);
		es.writeUint8(0x03, 0x20);
		es.writeUint8(0x04, 0x20);
		es.writeUint8(0x05, 0x00);
		es.readUint8(0x06);
		es.writeUint8(0x06, 0x07);
		es.readUint8(0x07);
		es.writeUint8(0x07, 0x00);
		es.writeUint8(0x08, 0xFF);
		es.writeUint8(0x00, es.readUint8(0x00) & 0xBF);
		es.writeUint8(0x09, 0x0C);
		es.writeUint8(0x0A, 0x0C);
		es.writeUint8(0x0D, 0x01);
		es.writeUint8(0x0E, 0x02);
		es.writeUint8(0x12, 0x00);
		es.writeUint8(0x13, 0x10);
		// Mic1, PGA +30 dB, same analog gain as the other ES8311 targets. Digital volume stays at 0 dB.
		es.writeUint8(0x14, 0x1A);
		es.writeUint8(0x16, 0x00);
		es.writeUint8(0x17, 0xBF);
		es.writeUint8(0x1C, 0x6A);
		es.writeUint8(0x37, 0x08);
		es.writeUint8(0x32, 0xD0);
		es.close();
	}
}
