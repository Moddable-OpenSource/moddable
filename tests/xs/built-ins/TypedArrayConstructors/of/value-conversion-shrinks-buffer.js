/*---
description: of skips the writes to indices that converting a value takes out of bounds of the result (https://github.com/Moddable-OpenSource/moddable/issues/1840)
includes: [testTypedArray.js, compareArray.js]
features: [TypedArray, resizable-arraybuffer]
---*/

testWithTypedArrayConstructors(function(TA) {
	var BPE = TA.BYTES_PER_ELEMENT;

	var buffer = new ArrayBuffer(4 * BPE, { maxByteLength: 4 * BPE });
	var fixed = new TA(buffer, 0, 4);
	var shrinks = {
		valueOf() {
			buffer.resize(3 * BPE);
			return 2;
		}
	};
	var result = TA.of.call(function() { return fixed; }, 1, shrinks, 3, 4);
	assert.sameValue(result, fixed, 'fixed length result');
	assert.compareArray(Array.from(new TA(buffer)), [1, 0, 0], 'fixed length view out of bounds');

	buffer = new ArrayBuffer(4 * BPE, { maxByteLength: 4 * BPE });
	var tracking = new TA(buffer);
	shrinks = {
		valueOf() {
			buffer.resize(2 * BPE);
			return 2;
		}
	};
	result = TA.of.call(function() { return tracking; }, 1, shrinks, 3, 4);
	assert.sameValue(result, tracking, 'length tracking result');
	assert.compareArray(Array.from(tracking), [1, 2], 'length tracking view shrunk');
	buffer.resize(4 * BPE);
	assert.compareArray(Array.from(tracking), [1, 2, 0, 0], 'no writes past the shrunk length');
});
