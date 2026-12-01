/*---
description: 
flags: [onlyStrict]
---*/

const DigitalBank = device.io.DigitalBank;

const pairs = [
	[$TESTMC.config.digital[0], $TESTMC.config.digital[1]],
	[$TESTMC.config.digital[2], $TESTMC.config.digital[3]],
	[$TESTMC.config.digital[4], $TESTMC.config.digital[5]]
];

function bit(pin) {
	return 1 << (pin & 31);
}
function bankOf(pin) {
	return pin >> 5;
}
function openPins(pins, mode) {
	const groups = new Map();
	for (const pin of pins) {
		const bank = bankOf(pin);
		let group = groups.get(bank);
		if (!group)
			groups.set(bank, group = {bank, mask: 0, io: null});
		group.mask |= bit(pin);
	}
	for (const group of groups.values()) {
		const options = {pins: group.mask, mode};
		if (group.bank)
			options.bank = group.bank;
		group.io = new DigitalBank(options);
	}
	return groups;
}

const inputs = openPins(pairs.map(pair => pair[0]), DigitalBank.Input);
const outputs = openPins(pairs.map(pair => pair[1]), DigitalBank.Output);

function writeHigh(high) {
	for (const [bank, group] of outputs) {
		let mask = 0;
		for (const [, output] of pairs) {
			if ((bankOf(output) === bank) && high.includes(output))
				mask |= bit(output);
		}
		group.io.write(mask);
	}
}
function inputsMatch(high) {
	for (const [input, output] of pairs) {
		const level = inputs.get(bankOf(input)).io.read() & bit(input);
		if (Boolean(level) !== high.includes(output))
			return false;
	}
	return true;
}

const cases = [
	[pairs[0][1]],
	[pairs[1][1]],
	[pairs[2][1]],
	[pairs[0][1], pairs[1][1]],
	[pairs[0][1], pairs[2][1]],
	[pairs[1][1], pairs[2][1]],
	[pairs[0][1], pairs[1][1], pairs[2][1]],
	[]
];
for (const high of cases) {
	writeHigh(high);
	assert(inputsMatch(high), `inputs did not match outputs ${high}`);
}
