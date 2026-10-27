/*
 * Copyright (c) 2021  Moddable Tech, Inc.
 *
 *   This file is part of the Moddable SDK.
 *
 *   This work is licensed under the
 *       Creative Commons Attribution 4.0 International License.
 *   To view a copy of this license, visit
 *       <http://creativecommons.org/licenses/by/4.0>.
 *   or send a letter to Creative Commons, PO Box 1866,
 *   Mountain View, CA 94042, USA.
 *
 */

import Humidity from "embedded:sensor/Humidity-Temperature/SI7020";
import Timer from "timer";

// Some boards keep the sensor unpowered until this pin is high. Hold the
// object so the pin stays driven.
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

const humidity = new Humidity({ sensor: device.i2c.default });

Timer.repeat(() => {
	const sample = humidity.sample();

    trace(`Temperature: ${sample.thermometer.temperature?.toFixed(2)} C `);
    trace(`Humidity: ${sample.hygrometer.humidity == null ? undefined : (sample.hygrometer.humidity * 100).toFixed(2)} %RH\n`);

}, 2000);

