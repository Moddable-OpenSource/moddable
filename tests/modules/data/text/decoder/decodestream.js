/*---
description: 
flags: [module]
---*/

import TextDecoder from "text/decoder";

let decoder = new TextDecoder;

// break in two byte sequence (C4 A2)
assert.sameValue("", decoder.decode(Uint8Array.of(0xC4), {stream: true}));
assert.sameValue("Ģ", decoder.decode(Uint8Array.of(0xA2), {stream: true}));

assert.sameValue("", decoder.decode(Uint8Array.of(0xC4), {stream: true}));
assert.sameValue("Ģ", decoder.decode(Uint8Array.of(0xA2)));

assert.sameValue("", decoder.decode(Uint8Array.of(0xC4), {stream: true}));
assert.sameValue("\uFFFD", decoder.decode());

// break in three byte sequence (E9 A1 B9)
assert.sameValue("", decoder.decode(Uint8Array.of(0xE9), {stream: true}));
assert.sameValue("", decoder.decode(Uint8Array.of(0xA1), {stream: true}));
assert.sameValue("项", decoder.decode(Uint8Array.of(0xB9), {stream: true}));

assert.sameValue("", decoder.decode(Uint8Array.of(0xE9), {stream: true}));
assert.sameValue("", decoder.decode(Uint8Array.of(0xA1), {stream: true}));
assert.sameValue("项", decoder.decode(Uint8Array.of(0xB9)));

assert.sameValue("", decoder.decode(Uint8Array.of(0xE9, 0xA1), {stream: true}));
assert.sameValue("项", decoder.decode(Uint8Array.of(0xB9), {stream: true}));

assert.sameValue("", decoder.decode(Uint8Array.of(0xE9, 0xA1), {stream: true}));
assert.sameValue("项", decoder.decode(Uint8Array.of(0xB9)));

assert.sameValue("", decoder.decode(Uint8Array.of(0xE9), {stream: true}));
assert.sameValue("项", decoder.decode(Uint8Array.of(0xA1, 0xB9), {stream: true}));

assert.sameValue("", decoder.decode(Uint8Array.of(0xE9), {stream: true}));
assert.sameValue("项", decoder.decode(Uint8Array.of(0xA1, 0xB9)));

assert.sameValue("", decoder.decode(Uint8Array.of(0xE9), {stream: true}));
assert.sameValue("\uFFFD", decoder.decode());

assert.sameValue("", decoder.decode(Uint8Array.of(0xE9, 0xA1), {stream: true}));
assert.sameValue("\uFFFD", decoder.decode());

assert.sameValue("", decoder.decode(Uint8Array.of(0xF0, 0x9F, 0x92), {stream: true}));
assert.sameValue("\uFFFD", decoder.decode());

// sequence spanning a buffered partial sequence and a short chunk:
// the scan must take the buffered bytes before src and stop at the end of the input.
// The chunk is a view whose backing store holds continuation bytes (0x90) past its length,
// so the bytes seen are F0 90 90. Reading past the view would complete the sequence as U+10410.
assert.sameValue("", decoder.decode(Uint8Array.of(0xF0, 0x90), {stream: true}));
assert.sameValue("", decoder.decode(new Uint8Array(8).fill(0x90).subarray(0, 1), {stream: true}));
assert.sameValue("\uFFFD", decoder.decode());

// bytes that cannot continue a sequence are not held:
// 0x80 is below the 0x90 lower bound for an F0 lead, so F0 80 is two U+FFFD right away.
assert.sameValue("\uFFFD\uFFFD", decoder.decode(Uint8Array.of(0xF0, 0x80), {stream: true}));
assert.sameValue("\uFFFD\uFFFD", decoder.decode(new Uint8Array(8).fill(0x90).subarray(0, 2), {stream: true}));
assert.sameValue("", decoder.decode());

assert.sameValue("\uFFFDA", decoder.decode(Uint8Array.of(0xE2, 0x41), {stream: true}));
assert.sameValue("", decoder.decode());

// a lead byte is held only until the next byte shows it is incomplete
const lead = Uint8Array.of(0xF3);
assert.sameValue("", decoder.decode(lead, {stream: true}));
assert.sameValue("\uFFFD", decoder.decode(lead, {stream: true}));
assert.sameValue("\uFFFD", decoder.decode(lead, {stream: true}));
assert.sameValue("\uFFFD", decoder.decode(lead, {stream: true}));
assert.sameValue("\uFFFD", decoder.decode());

// BOM is removed only at the start of a stream
assert.sameValue("A", decoder.decode(Uint8Array.of(0xEF, 0xBB, 0xBF, 0x41), {stream: true}));
assert.sameValue("\uFEFFB", decoder.decode(Uint8Array.of(0xEF, 0xBB, 0xBF, 0x42), {stream: true}));
assert.sameValue("\uFEFF", decoder.decode(Uint8Array.of(0xEF, 0xBB, 0xBF)));
assert.sameValue("C", decoder.decode(Uint8Array.of(0xEF, 0xBB, 0xBF, 0x43)));
assert.sameValue("", decoder.decode(Uint8Array.of(0xEF, 0xBB), {stream: true}));
assert.sameValue("D", decoder.decode(Uint8Array.of(0xBF, 0x44)));

// fatal throws on the call that receives the bad byte, and the decoder is usable afterwards
const decoderFatal = new TextDecoder("utf-8", {fatal: true});
assert.throws(TypeError, () => decoderFatal.decode(Uint8Array.of(0xE2, 0x41), {stream: true}));
assert.sameValue("B", decoderFatal.decode(Uint8Array.of(0x42)));
assert.sameValue("", decoderFatal.decode(Uint8Array.of(0xE2, 0x82), {stream: true}));
assert.throws(TypeError, () => decoderFatal.decode(Uint8Array.of(0x41)));
assert.sameValue("C", decoderFatal.decode(Uint8Array.of(0x43)));
