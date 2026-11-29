/*
 * Copyright (c) 2026 Moddable Tech, Inc.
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



import Timer from "timer";
import VL53L0X from "embedded:sensor/Proximity/VL53L0X";

const sensor = new VL53L0X({
	sensor: {
		...device.i2c.default,
		io: device.io.SMBus
	}
});

sensor.configure({rangingMode: 1, rangingFrequency: 90});
trace(`Sensor configuration: ${JSON.stringify(sensor.configuration)}\n`);

Timer.repeat(() => {
	const sample = sensor.sample();
	if (!sample)
		return;
	if (sample.near)
		trace(`Distance: ${sample.distance} cm\n`);
	else
		trace(`No valid range within ${sample.max} cm\n`);
}, 100);
