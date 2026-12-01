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

import VEML6035 from "embedded:sensor/AmbientLight/VEML6035";
import Timer from "timer";

// Some boards keep the sensor unpowered until this pin is high. Hold the
// object so the pin stays driven. On BRD2608A this rail also powers the
// Si7021, Si7210, and BMP384.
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

const sensor = new VEML6035({
	sensor: {
		...device.i2c.default,
		io: device.io.SMBus
	}
});

Timer.repeat(() => {
	const sample = sensor.sample();
	if (sample === undefined)
		trace("Illuminance: no sample\n");
	else
		trace(`Illuminance: ${sample.illuminance.toFixed(2)} lux\n`);
}, 2000);
