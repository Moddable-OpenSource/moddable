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

// Digital bank IO instance configured as an input does NOT implement `write`
const input = openPin(INPUT_PIN, DigitalBank.Input);
assert.throws(Error, () => {
	input.write(0);
}, "`write` should not be implemented for digital bank input");
input.close();


// Digital bank IO instance configured as an output does implement `write`
const output = openPin(OUTPUT_PIN, DigitalBank.Output);
output.write(0);

// `write` should only accept input that can be coerced to numbers
let invalidInputs = [
	Symbol(),
	BigInt("1")
]
for (let invalidInput of invalidInputs) {
	assert.throws(TypeError, () => {
		output.write(invalidInput);
	}, `Digital write should throw an error when input that can't be coerced to a number is given`);
}

// `write` should not be callable after calling `close`
output.close();
assert.throws(SyntaxError, () => {
	output.write(0);
}, `Cannot write after pin is closed`);
