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

let count = 0;

const output = openPin(OUTPUT_PIN, DigitalBank.Output);
output.write(0);

const input = openPin(INPUT_PIN, DigitalBank.Input, {
	rises: true,
	falls: true,
	onReadable(triggers) {
		count++;
		if ((this.read() == bit(INPUT_PIN)) && (count == 1)) {
			$DONE();
		} else {
			$DONE(`onReadable was triggered ${count} times, but only should have been triggered 1 time`);
		}
	}
});

output.write(0);
output.write(0);
output.write(0);
output.write(bit(OUTPUT_PIN));
output.write(bit(OUTPUT_PIN));
output.write(bit(OUTPUT_PIN));
$TESTMC.timeout(100, "`onReadable` should have been triggered");
