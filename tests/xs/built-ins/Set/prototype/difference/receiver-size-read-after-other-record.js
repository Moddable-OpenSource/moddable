/*---
description: Set.prototype.difference reads the receiver's size after GetSetRecord(other)
info: |
  Step 3 calls GetSetRecord(other), which reads other.size. Step 5 then compares
  SetDataSize(set.[[SetData]]) with otherRecord.[[Size]]. A size getter that grows
  the receiver therefore must be observed at step 5, selecting the keys() branch.
flags: [onlyStrict]
---*/

var log = [];
var s1 = new Set([1, 2]);
var other = {
	get size() { log.push("size"); s1.add(3); return 2; },
	has(v) { log.push("has " + v); return false; },
	keys() { log.push("keys"); return [].values(); }
};
s1.difference(other);
var actual = log.join(", ");
if (actual !== "size, keys")
	throw new Error("expected 'size, keys' but got '" + actual + "'");
