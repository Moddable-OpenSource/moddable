// Copyright (C) 2026 Moddable Tech, Inc. All rights reserved.
// This code is governed by the BSD license found in the LICENSE file.
/*---
description: https://github.com/Moddable-OpenSource/moddable/issues/1873
flags: [onlyStrict]
features: [set-methods]
---*/

var s = new Set([1, 2]);
var log = [];
var other = {
	size: 2,
	has(v) {
		log.push(v);
		if (log.length === 1) s.add(3);
		return false;
	},
	keys() { throw new Error("keys"); }
};
var r = s.difference(other);
var calls = log.join(",");
var result = [...r].join(",");
if (calls !== "1,2")
	throw new Error("has calls: expected 1,2 but got " + calls);
if (result !== "1,2")
	throw new Error("result: expected 1,2 but got " + result);
