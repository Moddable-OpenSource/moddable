/*---
description: read, write, and setSize reject a negative offset or size and leave the file unchanged
flags: [module]
---*/

import files from "./files_FIXTURE.js";

function assertThrows(f, message) {		// ECMA-419 says only "throw"; implementations differ in the error type
	let error;
	try {
		f();
	}
	catch (e) {
		error = e;
	}
	assert(error instanceof Error, message);
}

const path = "invalid.dat";

files.delete(path);
assert(!files.status(path).isFile());

const f = files.openFile({path, mode: "w+"});
f.write(new Uint8Array(16).fill(7), 0);

const buffer = new Uint8Array(4);
for (const bad of [-1, -16, -0x80000000]) {
	assertThrows(() => f.write(buffer, bad), `write at ${bad}`);
	assertThrows(() => f.read(4, bad), `read count at ${bad}`);
	assertThrows(() => f.read(buffer, bad), `read buffer at ${bad}`);
	assertThrows(() => f.setSize(bad), `setSize ${bad}`);
	assert.sameValue(f.status().size, 16, `size unchanged after ${bad}`);
}

const bytes = new Uint8Array(f.read(16, 0));
assert(bytes.every(b => 7 === b), "content unchanged");

f.close();
files.delete(path);
