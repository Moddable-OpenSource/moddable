/*---
description: 
flags: [module]
---*/

import TextEncoder from "text/encoder";

const encoder = new TextEncoder;

assert.throws(SyntaxError, () => encoder.encodeInto(), "two arguments required");
assert.throws(SyntaxError, () => encoder.encodeInto("A"), "two arguments required");

assert.throws(Error, () => encoder.encodeInto("A", {}), "Uint8Array destination required");
assert.throws(Error, () => encoder.encodeInto("A", new ArrayBuffer(20)), "Uint8Array destination required");
assert.throws(Error, () => encoder.encodeInto("A", []), "Uint8Array destination required");
assert.throws(Error, () => encoder.encodeInto("A", new SharedArrayBuffer(20)), "Uint8Array destination required");
assert.throws(Error, () => encoder.encodeInto("A", 20), "Uint8Array destination required");

let buffer = new Uint8Array(8);
check("ABCD", buffer, {read: 4, written: 4}, 65, 66, 67, 68, 0, 0, 0, 0);
check("a", buffer, {read: 1, written: 1}, 97, 66, 67, 68, 0, 0, 0, 0);
check("©!", buffer, {read: 2, written: 3}, 0xC2, 0xA9, 33, 68, 0, 0, 0, 0);
check("\0\0\0\0", buffer, {read: 4, written: 4}, 0, 0, 0, 0, 0, 0, 0, 0);
check(" \u1234 ", buffer, {read: 3, written: 5}, 32, 0xE1, 0x88, 0xB4, 32, 0, 0, 0);

encoder.encodeInto("123", new Uint8Array(buffer.buffer, 1));
check("", buffer, {read: 0, written: 0}, 32, 49, 50, 51, 32, 0, 0, 0);

check("\u1234\u1234\u1234", buffer, {read: 2, written: 6}, 0xE1, 0x88, 0xB4, 0xE1, 0x88, 0xB4, 0, 0);
check(" \u1234\u1234\u1234", buffer, {read: 3, written: 7}, 32, 0xE1, 0x88, 0xB4, 0xE1, 0x88, 0xB4, 0);
check("  \u1234\u1234\u1234", buffer, {read: 4, written: 8}, 32, 32, 0xE1, 0x88, 0xB4, 0xE1, 0x88, 0xB4);
check("0123456789", buffer, {read: 8, written: 8}, 48, 49, 50, 51, 52, 53, 54, 55);

// a surrogate that is not part of a pair is encoded as U+FFFD
check("\uD800", buffer, {read: 1, written: 3}, 0xEF, 0xBF, 0xBD, 51, 52, 53, 54, 55);
check("A\uDC00\uD800B", buffer, {read: 4, written: 8}, 65, 0xEF, 0xBF, 0xBD, 0xEF, 0xBF, 0xBD, 66);
check("abcdef\uD800", buffer, {read: 6, written: 6}, 97, 98, 99, 100, 101, 102, 0xBD, 66);

// a surrogate pair is four bytes, written only when all four fit.
// (read counts characters of the string, which depends on how the pair is stored)
let pair = "\uD800" + "\uDC00";
check(pair + pair + pair, buffer, {read: pair.length * 2, written: 8}, 0xF0, 0x90, 0x80, 0x80, 0xF0, 0x90, 0x80, 0x80);
check("ABCDE" + pair, buffer, {read: 5, written: 5}, 65, 66, 67, 68, 69, 0x90, 0x80, 0x80);
pair = String.fromCodePoint(0x10000);
check(pair + pair + pair, buffer, {read: pair.length * 2, written: 8}, 0xF0, 0x90, 0x80, 0x80, 0xF0, 0x90, 0x80, 0x80);
check("ABCDE" + pair, buffer, {read: 5, written: 5}, 65, 66, 67, 68, 69, 0x90, 0x80, 0x80);

assert.throws(TypeError, () => encoder.encodeInto(Symbol(), buffer), "symbol is not converted to a string");

// the string is converted before the destination is accessed
buffer = new Uint8Array(new ArrayBuffer(8, {maxByteLength: 8}));
let result = encoder.encodeInto({toString() {buffer.buffer.resize(2); return "ABCD";}}, buffer);
assert.sameValue(2, result.read);
assert.sameValue(2, result.written);

// the conversion does not use the global String function
buffer = new Uint8Array(4);
const String_ = globalThis.String;
globalThis.String = function () {return {toString() {return "WXYZ";}};};
try {
	result = encoder.encodeInto("a", buffer);
}
finally {
	globalThis.String = String_;
}
assert.sameValue(1, result.read);
assert.sameValue(1, result.written);
assert.sameValue(97, buffer[0]);

function check(string, buffer, expected, ...bytes) {
	const result = encoder.encodeInto(string, buffer); 

	assert.sameValue(expected.read, result.read, "incorrect read");
	assert.sameValue(expected.written, result.written, "incorrect written");

	assert.sameValue(bytes.length, buffer.length, "different length buffers");
	
	for (let i = 0; i < bytes.length; i++)
		assert.sameValue(bytes[i], buffer[i], "mismatch at offset " + i)
}
