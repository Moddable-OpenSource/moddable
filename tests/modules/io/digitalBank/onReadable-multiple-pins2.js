/*---
description: 
flags: [async]
---*/

const DigitalBank = device.io.DigitalBank;

const pairs = [
	[$TESTMC.config.digital[0], $TESTMC.config.digital[1]],
	[$TESTMC.config.digital[2], $TESTMC.config.digital[3]]
];

function bit(pin) {
	return 1 << (pin & 31);
}
function bankOf(pin) {
	return pin >> 5;
}
function openOutputs(pins) {
	const groups = new Map();
	for (const pin of pins) {
		const bank = bankOf(pin);
		let group = groups.get(bank);
		if (!group)
			groups.set(bank, group = {mask: 0});
		group.mask |= bit(pin);
	}
	const opened = [];
	for (const [bank, group] of groups) {
		const options = {pins: group.mask, mode: DigitalBank.Output};
		if (bank)
			options.bank = bank;
		const io = new DigitalBank(options);
		io.write(0);
		opened.push({bank, io});
	}
	return opened;
}
function writeHigh(groups, pins, high) {
	for (const group of groups) {
		let mask = 0;
		for (const pin of pins) {
			if ((bankOf(pin) === group.bank) && high.includes(pin))
				mask |= bit(pin);
		}
		group.io.write(mask);
	}
}

const inputs = pairs.map(pair => pair[0]);
const seen = new Set();
const groups = new Map();
for (const pin of inputs) {
	const bank = bankOf(pin);
	let group = groups.get(bank);
	if (!group)
		groups.set(bank, group = {mask: 0});
	group.mask |= bit(pin);
}
for (const [bank, group] of groups) {
	const options = {
		pins: group.mask,
		rises: group.mask,
		mode: DigitalBank.Input,
		onReadable(triggers) {
			for (const pin of inputs) {
				if ((bankOf(pin) === bank) && (triggers & bit(pin)))
					seen.add(pin);
			}
			if (inputs.every(pin => seen.has(pin)))
				$DONE();
		}
	};
	if (bank)
		options.bank = bank;
	new DigitalBank(options);
}

const outputs = pairs.map(pair => pair[1]);
const outputBanks = openOutputs(outputs);
writeHigh(outputBanks, outputs, outputs);
$TESTMC.timeout(100, "`onReadable` should have been triggered");
