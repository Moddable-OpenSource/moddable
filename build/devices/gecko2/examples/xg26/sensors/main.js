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

// BRD2608A (gecko2/xg26). The four I2C sensors share SDA PC5, SCL PC4,
// and the PC9 power rail. The host keeps that rail high while any of
// these instances is open. The ICM-40627 is a separate SPI device.

import Timer from "timer";

const humidity = new device.sensor.Humidity();
const light = new device.sensor.Light();
const magnetometer = new device.sensor.Magnetometer();
const barometer = new device.sensor.Barometer();

trace("BRD2608A sensors\n");

Timer.repeat(() => {
	const climate = humidity.sample();
	const rh = climate?.hygrometer?.humidity;
	const celsius = climate?.thermometer?.temperature;
	trace(`Si7021 ${celsius?.toFixed?.(2)} C  ${rh == null ? "no sample" : (rh * 100).toFixed(2) + " %RH"}\n`);

	const lux = light.sample();
	trace(`VEML6035 ${lux ? lux.illuminance.toFixed(2) + " lux" : "no sample"}\n`);

	const field = magnetometer.sample();
	trace(`Si7210 ${field ? field.z.toFixed(2) + " uT" : "no sample"}\n`);

	const air = barometer.sample();
	if (air)
		trace(`BMP384 ${air.thermometer.temperature.toFixed(2)} C  ${air.barometer.pressure.toFixed(2)} Pa\n`);
	else
		trace("BMP384 no sample\n");
}, 2000);
