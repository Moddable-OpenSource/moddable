/*
 * Copyright (c) 2026  Moddable Tech, Inc.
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

import STHS34PF80 from "embedded:sensor/PresenceMotion/STHS34PF80";
import Timer from "timer";

const sensor = new STHS34PF80({
	sensor: {
		...device.i2c.default,
		io: device.io.SMBus
	}
});

sensor.configure({sampleRate: 4});

Timer.repeat(() => {
	const sample = sensor.sample();
	if (!sample)
		return;

	const {temperature, infrared, presence, motion, temperatureShock} = sample;
	trace(`Ambient: ${temperature.toFixed(2)} °C, IR: ${infrared} LSB, presence: ${presence}, motion: ${motion}, temperature shock: ${temperatureShock}\n`);
}, 250);
