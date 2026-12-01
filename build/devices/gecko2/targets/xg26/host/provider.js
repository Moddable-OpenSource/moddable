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

// xG26-DK2608A, board BRD2608A, part EFR32MG26B510F3200IM68.
// Pin = port * 16 + index.
// Debug VCOM is USART0 TX PA5 / RX PA6. There is no VCOM enable pin.
// That USART is not serial.default.
// LED0 is PD7 (55) and is active low. The shared blink example drives the pin high.
// RGB PWM is PD7 / PA4 / PB0, all active low.
// Button0 is PB2 (18). Button1 is PB3 (19).
// The environmental sensors share I2C SDA PC5 (37) and SCL PC4 (36).
// PC9 (41) high powers that group and stays high while any of them is open.
// Si7021 is 0x40, Si7210 is 0x30, VEML6035 is 0x29, BMP384 is 0x77.
// The ICM-40627 is a separate SPI device. SCLK PC1 (33), MISO PC2 (34),
// MOSI PC3 (35), CS PC0 (32), mode 0. PA10 (10) high powers it.
// PB1 (17) is the interrupt. The poll example does not use it.
// The ICS-43434 microphone is I2S on USART1: clock PD3 (51), data PD4 (52),
// word select PD5 (53). PC8 (40) high powers it. USART0 stays the debugger.
// The MX25R6435F 8 MB flash uses those same SPI pins with CS PA7 (7).
// It is the embedded:storage/flash partition "external". Opening it claims
// EUSART1, so it cannot be open together with device.spi.default.

import Button from "button";
import LED from "led/digital";
import ICM40627 from "embedded:sensor/Accelerometer-Gyroscope/ICM40627";
import Humidity from "embedded:sensor/Humidity-Temperature/SI7020";
import AmbientLight from "embedded:sensor/AmbientLight/VEML6035";
import Magnetometer from "embedded:sensor/Magnetometer/SI7210";
import Barometer from "embedded:sensor/Barometer-Temperature/BMP384";
import Timer from "timer";

class ButtonA {
	constructor(options) {
		return new Button({
			...options,
			io: device.io.Digital,
			pin: device.pin.button,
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
			pin: device.pin.button1,
			mode: device.io.Digital.InputPullUp,
			activeLow: true
		});
	}
}

// One Digital for PC9. A second open of the same pin throws "in use".
let sensorPower;
let sensorPowerUsers = 0;

function acquireSensorPower() {
	if (sensorPowerUsers === 0) {
		const Digital = device.io.Digital;
		sensorPower = new Digital({
			pin: device.pin.sensorEnable,
			mode: Digital.Output,
			initialValue: 1
		});
		Timer.delay(80);
	}
	sensorPowerUsers++;
}

function releaseSensorPower() {
	sensorPowerUsers--;
	if (sensorPowerUsers > 0)
		return;
	sensorPowerUsers = 0;
	sensorPower?.close();
	sensorPower = undefined;
}

function EnvironmentalSensor(Base, smbus) {
	return class extends Base {
		#held = false;
		constructor(options = {}) {
			acquireSensorPower();
			try {
				super({
					...options,
					sensor: {
						...device.i2c.default,
						...options.sensor,
						data: device.i2c.default.data,
						clock: device.i2c.default.clock,
						io: smbus ? device.io.SMBus : device.io.I2C
					}
				});
			}
			catch (e) {
				releaseSensorPower();
				throw e;
			}
			this.#held = true;
		}
		close() {
			super.close();
			if (!this.#held)
				return;
			this.#held = false;
			releaseSensorPower();
		}
		static {
			this.prototype[Symbol.dispose] = this.prototype.close;
		}
	};
}

const device = {
	i2c: {
		default: {
			io: "I2C",
			data: 37,
			clock: 36
		}
	},
	spi: {
		default: {
			io: "SPI",
			clock: 33,
			out: 35,
			in: 34,
			select: 32,
			mode: 0
		},
		imu: {
			io: "SPI",
			clock: 33,
			out: 35,
			in: 34,
			select: 32,
			mode: 0
		}
	},
	pin: {
		led: 55,
		ledRed: 55,
		ledGreen: 4,
		ledBlue: 16,
		button: 18,
		button1: 19,
		sensorEnable: 41,
		imuEnable: 10,
		imuInterrupt: 17
	},
	peripheral: {
		button: {
			Default: ButtonA,
			A: ButtonA,
			B: ButtonB
		},
		led: {
			Default: class {
				constructor() {
					return new LED({
						io: device.io.Digital,
						pin: device.pin.led,
						invert: true
					});
				}
			}
		}
	},
	sensor: {
		IMU: class extends ICM40627 {
			#power;
			constructor(options = {}) {
				const Digital = device.io.Digital;
				const power = new Digital({
					pin: device.pin.imuEnable,
					mode: Digital.Output,
					initialValue: 1
				});
				Timer.delay(80);
				try {
					super({
						...options,
						sensor: {
							...device.spi.imu,
							io: device.io.SPI
						}
					});
				}
				catch (e) {
					power.close();
					throw e;
				}
				this.#power = power;
			}
			close() {
				super.close();
				this.#power?.close();
				this.#power = undefined;
			}

			static {
				this.prototype[Symbol.dispose] = this.prototype.close;
			}
		},
		Humidity: EnvironmentalSensor(Humidity, false),
		Light: EnvironmentalSensor(AmbientLight, true),
		Magnetometer: EnvironmentalSensor(Magnetometer, true),
		Barometer: EnvironmentalSensor(Barometer, true)
	}
};

export default device;
