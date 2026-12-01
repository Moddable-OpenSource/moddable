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

// Thunderboard Sense 2 (BRD4166A).
// Si7021, BMP280 (address 0x77), and CCS811 use drivers already in the tree.
// Si1133 and Si7210 have no driver here. The ICM-20948 driver speaks I2C;
// this board connects that part with SPI. The microphone needs I2S.

import Humidity from "embedded:sensor/Humidity-Temperature/SI7020";
import Barometer from "embedded:sensor/Barometer-Temperature/BMP280";
import Gas from "embedded:sensor/CarbonDioxideGasSensor-VOCSensor/CCS811";
import Timer from "timer";

const Digital = device.io.Digital;

const sensorPower = new Digital({
	pin: device.pin.sensorEnable,
	mode: Digital.Output,
	initialValue: 1
});
Timer.delay(80);

const humidity = new Humidity({ sensor: device.i2c.default });
const barometer = new Barometer({
	sensor: {
		...device.i2c.default,
		address: 0x77
	}
});

const gasPower = new Digital({
	pin: device.pin.gasEnable,
	mode: Digital.Output,
	initialValue: 1
});
const gasWake = new Digital({
	pin: device.pin.gasWake,
	mode: Digital.Output,
	initialValue: 0
});
Timer.delay(10);

const gas = new Gas({
	sensor: {
		...device.i2c.gas,
		io: device.io.SMBus
	}
});

trace("Thunderboard Sense 2\n");
trace("Si1133 and Si7210 have no driver. ICM-20948 is SPI. Microphone needs I2S.\n");

Timer.repeat(() => {
	const climate = humidity.sample();
	const air = barometer.sample();
	const rh = climate.hygrometer.humidity;
	const celsius = climate.thermometer.temperature;

	trace(`Si7021 ${celsius?.toFixed(2)} C  ${rh == null ? undefined : (rh * 100).toFixed(2)} %RH\n`);
	trace(`BMP280 ${air.thermometer.temperature?.toFixed(2)} C  ${air.barometer.pressure?.toFixed(2)} Pa\n`);

	if ((rh != null) && (celsius != null)) {
		gas.configure({
			humidity: rh * 100,
			temperature: celsius
		});
	}

	const voc = gas.sample();
	const co2 = voc?.carbonDioxideGasSensor?.C02;
	if (voc)
		trace(`CCS811 ${co2} ppm  ${voc.vocSensor?.tvoc} ppb\n`);
}, 2000);
