/*---
description: 
flags: [async, module]
---*/

import Timer from "timer";
const DigitalBank = device.io.DigitalBank;

const INPUT_PIN = $TESTMC.config.digital[0];
const OUTPUT_PIN = $TESTMC.config.digital[1];

function bit(pin) {
	return 1 << (pin & 31);
}
function openPin(pin, mode, extra) {
	const options = Object.assign({pins: bit(pin), mode}, extra);
	if (extra?.rises)
		options.rises = bit(pin);
	if (extra?.falls)
		options.falls = bit(pin);
	const bank = pin >> 5;
	if (bank)
		options.bank = bank;
	return new DigitalBank(options);
}

const output = openPin(OUTPUT_PIN, DigitalBank.Output);
output.write(0);

const input = openPin(INPUT_PIN, DigitalBank.Input, {
	falls: true,
	onReadable(triggers) {
		$DONE("`onReadable` should not have been triggered");
	}
});

output.write(bit(OUTPUT_PIN));
Timer.set(() => $DONE(), 100);
