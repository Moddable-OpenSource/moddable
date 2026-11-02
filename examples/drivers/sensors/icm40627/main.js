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

import ICM40627 from "embedded:sensor/Accelerometer-Gyroscope/ICM40627";
import Timer from "timer";

// BRD2608A keeps the ICM-40627 unpowered until PA10 is high. That pin is
// not the I2C sensor rail. Hold the Digital object so the pin stays driven.
let imuPower;

if (undefined !== device.pin?.imuEnable) {
	const Digital = device.io.Digital;
	imuPower = new Digital({
		pin: device.pin.imuEnable,
		mode: Digital.Output,
		initialValue: 1
	});
	Timer.delay(80);
}

const sensor = new ICM40627({
	sensor: {
		...device.spi.imu,
		io: device.io.SPI
	}
});

sensor.configure({
	accelerometer: {
		scale: 2,
		sampleRate: 100,
		mode: "low noise"
	},
	gyroscope: {
		scale: 250,
		sampleRate: 100,
		mode: "low noise"
	}
});

Timer.repeat(() => {
	const sample = sensor.sample();
	if (undefined === sample) {
		trace("IMU: no sample\n");
		return;
	}

	const accel = sample.accelerometer;
	const gyro = sample.gyroscope;
	trace(`Accel: [${accel.x.toFixed(3)}, ${accel.y.toFixed(3)}, ${accel.z.toFixed(3)}] m/s^2`);
	trace(` Gyro: [${gyro.x.toFixed(3)}, ${gyro.y.toFixed(3)}, ${gyro.z.toFixed(3)}] rad/s`);
	trace(` Temp: ${sample.thermometer.temperature.toFixed(2)} C\n`);
}, 200);
