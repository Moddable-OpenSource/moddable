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
			groups.set(bank, group = {bank, mask: 0});
		group.mask |= bit(pin);
	}
	const opened = [];
	for (const group of groups.values()) {
		const options = {pins: group.mask, mode};
		if (group.bank)
			options.bank = group.bank;
		opened.push({bank: group.bank, io: new DigitalBank(options)});
	}
	return opened;
}

const inputs = openPins(pairs.map(pair => pair[0]), DigitalBank.Input);
const outputs12 = openPins([pairs[0][1], pairs[1][1]], DigitalBank.Output);
const outputs3 = openPins([pairs[2][1]], DigitalBank.Output);

function writeGroup(groups, pins, high) {
	for (const group of groups) {
		let mask = 0;
		for (const pin of pins) {
			if ((bankOf(pin) === group.bank) && high.includes(pin))
				mask |= bit(pin);
		}
		group.io.write(mask);
	}
}
function inputsMatch(high) {
	for (const [input, output] of pairs) {
		const group = inputs.find(item => item.bank === bankOf(input));
		const level = group.io.read() & bit(input);
		if (Boolean(level) !== high.includes(output))
			return false;
	}
	return true;
}

const first = [pairs[0][1], pairs[1][1]];
writeGroup(outputs3, [pairs[2][1]], []);
for (const high of [[first[0]], [first[1]], first, []]) {
	writeGroup(outputs12, first, high);
	assert(inputsMatch(high), "inputs did not match the first two outputs");
}

for (const high of [[first[0]], [first[1]], first, []]) {
	writeGroup(outputs3, [pairs[2][1]], [pairs[2][1]]);
	writeGroup(outputs12, first, high);
	assert(inputsMatch(high.concat(pairs[2][1])), "inputs did not match all three outputs");
}

writeGroup(outputs3, [pairs[2][1]], []);
writeGroup(outputs12, first, []);
assert(inputsMatch([]), "inputs should be low");
