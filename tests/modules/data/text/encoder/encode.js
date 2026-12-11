/*---
description: 
flags: [module]
---*/

import TextEncoder from "text/encoder";

const encoder = new TextEncoder;

assert(encoder.encode("A") instanceof Uint8Array, "result is Uint8Array");

// input is optional
assert(encoder.encode() instanceof Uint8Array, "result is Uint8Array");
equal(encoder.encode());
equal(encoder.encode(undefined));
equal(encoder.encode(""));

equal(encoder.encode("A"), 65);
equal(encoder.encode("AB"), 65, 66);

equal(encoder.encode("A\0B"), 65, 0, 66);
equal(encoder.encode("©!"), 0xC2, 0xA9, 33);
equal(encoder.encode(" \u1234 "), 32, 0xE1, 0x88, 0xB4, 32);
equal(encoder.encode(" \uD800\uDC00!"), 32, 0xf0, 0x90, 0x80, 0x80, 33);
equal(encoder.encode("\uD800" + "\uDC00"), 0xf0, 0x90, 0x80, 0x80);
equal(encoder.encode("\uD7FF\uE000"), 0xED, 0x9F, 0xBF, 0xEE, 0x80, 0x80);

// a surrogate that is not part of a pair is encoded as U+FFFD
equal(encoder.encode(" \uDC00\uD800!"), 32, 0xEF, 0xBF, 0xBD, 0xEF, 0xBF, 0xBD, 33);
equal(encoder.encode("\uD800"), 0xEF, 0xBF, 0xBD);
equal(encoder.encode("A\uDFFF"), 65, 0xEF, 0xBF, 0xBD);
equal(encoder.encode("\uD800" + "\uD800" + "\uDC00"), 0xEF, 0xBF, 0xBD, 0xf0, 0x90, 0x80, 0x80);

equal(encoder.encode(1), 49);
equal(encoder.encode(123n), 49, 50, 51);
equal(encoder.encode(null), 110, 117, 108, 108);
equal(encoder.encode({toString() {return "AB";}}), 65, 66);
assert.throws(TypeError, () => encoder.encode(Symbol()), "symbol is not converted to a string");

function equal(buffer, ...bytes) {
	assert.sameValue(bytes.length, buffer.length, "different length buffers");
	
	for (let i = 0; i < bytes.length; i++)
		assert.sameValue(bytes[i], buffer[i], "mismatch at offset " + i)
}
