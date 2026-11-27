/*---
description: 
flags: [onlyStrict]
---*/

// Note: The ESP32 has built-in pull-up/pull-down resistors on all GPIO pins except pins 34–39
// https://docs.espressif.com/projects/esp-idf/en/latest/esp32/api-reference/peripherals/gpio.html

const DigitalBank = device.io.DigitalBank;
const pin = $TESTMC.config.digitalPull ?? 14;
const mask = 1 << (pin & 31);
const bank = pin >> 5;

function open(mode) {
	const options = {pins: mask, mode};
	if (bank)
		options.bank = bank;
	return new DigitalBank(options);
}

let input = open(DigitalBank.InputPullUp);
assert.sameValue(input.read(), mask, `Read value should be 1`);

input.close();

input = open(DigitalBank.InputPullDown);
assert.sameValue(input.read(), 0, `Read value should be 0`);

// TO DO (maybe): DigitalBank.InputPullUpDown