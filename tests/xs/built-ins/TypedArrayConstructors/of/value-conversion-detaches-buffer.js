/*---
description: of skips the remaining writes when converting a value detaches the buffer of the result (https://github.com/Moddable-OpenSource/moddable/issues/1840)
includes: [testTypedArray.js, compareArray.js]
features: [TypedArray, arraybuffer-transfer]
---*/

testWithTypedArrayConstructors(function(TA) {
	var buffer = new ArrayBuffer(4 * TA.BYTES_PER_ELEMENT);
	var sample = new TA(buffer);
	var transferred;
	var detaches = {
		valueOf() {
			transferred = buffer.transfer();
			return 2;
		}
	};
	var converted = 0;
	var last = {
		valueOf() {
			converted++;
			return 4;
		}
	};

	var result = TA.of.call(function() { return sample; }, 1, detaches, 3, last);
	assert.sameValue(result, sample, 'result');
	assert.sameValue(sample.length, 0, 'sample.length');
	assert.sameValue(converted, 1, 'values after the detach are still converted');
	assert.compareArray(Array.from(new TA(transferred)), [1, 0, 0, 0]);
});
