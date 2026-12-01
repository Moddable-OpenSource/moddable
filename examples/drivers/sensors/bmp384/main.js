/*
 * Copyright (c) 2026 Moddable Tech, Inc.
 *
 *   This file is part of the Moddable SDK.
 *
 *   This work is licensed under the
 *       Creative Commons Attribution 4.0 International License.
 *   To view a copy of this license, visit
 *       <https://creativecommons.org/licenses/by/4.0>.
 *   or send a letter to Creative Commons, PO Box 1866,
 *   Mountain View, CA 94042, USA.
 *
 */

import BMP384 from "embedded:sensor/Barometer-Temperature/BMP384";
import Timer from "timer";

// Some boards keep the sensor unpowered until this pin is high. Hold the
// object so the pin stays driven. On BRD2608A this rail also powers the
// Si7021, Si7210, and VEML6035.
let sensorPower;

if (undefined !== device.pin?.sensorEnable) {
	const Digital = device.io.Digital;
	sensorPower = new Digital({
		pin: device.pin.sensorEnable,
		mode: Digital.Output,
		initialValue: 1
	});
	Timer.delay(80);
}

// BRD2608A wires the BMP384 SDO pin so the address is 0x77, the same
// address the Simplicity board component uses. This is not a BMP280.
const sensor = new BMP384({
	sensor: {
		...device.i2c.default,
		io: device.io.SMBus,
		address: 0x77
	}
});

Timer.repeat(() => {
	const sample = sensor.sample();
	if (sample === undefined) {
		trace("Pressure: no sample\n");
		return;
	}
	trace(`Temperature: ${sample.thermometer.temperature.toFixed(2)} C\n`);
	trace(`Pressure: ${sample.barometer.pressure.toFixed(2)} Pa\n`);
}, 2000);
