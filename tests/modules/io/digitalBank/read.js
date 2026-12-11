/*---
description: 
flags: [onlyStrict]
---*/

const DigitalBank = device.io.DigitalBank;

const INPUT_PIN = $TESTMC.config.digital[0];
const OUTPUT_PIN = $TESTMC.config.digital[1];

function bit(pin) {
	return 1 << (pin & 31);
}
function openPin(pin, mode) {
	const options = {pins: bit(pin), mode};
	const bank = pin >> 5;
	if (bank)
		options.bank = bank;
	return new DigitalBank(options);
}

// Digital IO instance configured as an output does NOT implement `read`
const output = openPin(OUTPUT_PIN, DigitalBank.Output);
assert.throws(Error, () => {
	output.read();
}, "`read` should not be implemented for digital output");
output.close();

// Digital IO instance configured as an input does implement `read`
const input = openPin(INPUT_PIN, DigitalBank.Input);

input.read();

// `read` should not be callable after calling `close`
input.close();
assert.throws(SyntaxError, () => {
	input.read();
}, `Cannot read after pin is closed`);
