/*---
description: Set.prototype.union copies the receiver after other.keys() runs
flags: [onlyStrict]
---*/

var s1 = new Set([1]);
var other = {
	size: 1,
	has(v) { return false; },
	keys() { s1.add(2); return [3].values(); }
};
var result = [...s1.union(other)].join(", ");
if (result !== "1, 2, 3")
	throw new Error("union: expected \"1, 2, 3\" but got \"" + result + "\"");

var s2 = new Set([1]);
var other2 = {
	size: 1,
	has(v) { return false; },
	keys() { s2.add(2); return [3].values(); }
};
var result2 = [...s2.symmetricDifference(other2)].join(", ");
if (result2 !== "1, 2, 3")
	throw new Error("symmetricDifference: expected \"1, 2, 3\" but got \"" + result2 + "\"");
