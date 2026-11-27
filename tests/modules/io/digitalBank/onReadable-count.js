/*---
description: 
flags: [async]
---*/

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

let count = 0, value = 1;

const output = openPin(OUTPUT_PIN, DigitalBank.Output);
output.write(0);

const input = openPin(INPUT_PIN, DigitalBank.Input, {
	rises: true,
	falls: true,
	onReadable(triggers) {
		count++;
		if (count < 20) {
			value = !value;
			output.write(value ? bit(OUTPUT_PIN) : 0);
		} else {
			$DONE();
		}
	}
});

output.write(value ? bit(OUTPUT_PIN) : 0);
$TESTMC.timeout(100, "`onReadable` should have been triggered");
