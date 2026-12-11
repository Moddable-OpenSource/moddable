/*---
description: 
flags: [module]
---*/

import TextEncoder from "text/encoder";

// no arguments!
const encoder = new TextEncoder;

assert.sameValue("utf-8", encoder.encoding);
assert.throws(TypeError, () => encoder.encoding = "utf-16");


