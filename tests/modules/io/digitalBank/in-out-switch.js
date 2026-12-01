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

let input = openPin(INPUT_PIN, DigitalBank.Input);
let output = openPin(OUTPUT_PIN, DigitalBank.Output);

output.write(bit(OUTPUT_PIN));
assert.sameValue(input.read(), bit(INPUT_PIN), "output high should be read on the input");
input.close();
output.close();

input = openPin(OUTPUT_PIN, DigitalBank.Input);
output = openPin(INPUT_PIN, DigitalBank.Output);

output.write(bit(INPUT_PIN));
assert.sameValue(input.read(), bit(OUTPUT_PIN), "swapped output high should be read on the swapped input");
input.close();
output.close();
