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

output.write(0);
assert.sameValue(input.read(), 0, "output low should be read on the input");

const outBit = bit(OUTPUT_PIN);
const values = [
	outBit >>> 1,
	(outBit << 1) & 0xFFFFFFFF,
	0.5,
	-0,
	false,
	true,
	null,
	{},
	undefined,
	Promise,
	"0",
	"1",
	"error"
];
for (let value of values) {
	 output.write(value);
	 assert.sameValue(input.read(), 0, `Read value should be 0 after writing value ${value}`);
}
