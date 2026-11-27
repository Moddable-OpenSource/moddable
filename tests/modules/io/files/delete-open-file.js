/*---
description: deleting or moving an open file either fails or succeeds, but never damages the volume
flags: [module]
---*/

import files from "./files_FIXTURE.js";

function attempt(f) {		// POSIX allows deleting and moving an open file; FatFs with FF_FS_LOCK refuses
	try {
		f();
		return true;
	}
	catch {
		return false;
	}
}

function pattern(length, seed) {
	const bytes = new Uint8Array(length);
	for (let i = 0; i < length; i++)
		bytes[i] = (i * 7 + seed) & 0xFF;
	return bytes;
}

function check(path, expected, message) {
	using f = files.openFile({path});
	const bytes = new Uint8Array(f.read(expected.length, 0));
	assert.sameValue(bytes.length, expected.length, `${message}: length`);
	assert(bytes.every((b, i) => b === expected[i]), `${message}: content`);
}

const a = "open-a.dat", b = "open-b.dat", c = "open-c.dat";
for (const path of [a, b, c])
	files.delete(path);

// delete an open file, keep writing to it, then use the space it occupied
{
	const first = pattern(4096, 1);
	const f = files.openFile({path: a, mode: "w+"});
	f.write(first, 0);
	const deleted = attempt(() => files.delete(a));
	f.write(pattern(4096, 2), 4096);
	f.close();
	assert.sameValue(files.status(a).isFile(), !deleted, "deleted only if delete succeeded");

	const second = pattern(8192, 3);
	using g = files.openFile({path: b, mode: "w+"});
	g.write(second, 0);
	g.close();
	check(b, second, "new file after deleting an open file");
	if (!deleted)
		check(a, first, "open file that could not be deleted");
}

// move an open file, keep writing to it
let moved, isFile, size;
{
	files.delete(a);
	const f = files.openFile({path: a, mode: "w+"});
	f.write(pattern(2048, 4), 0);
	moved = attempt(() => files.move(a, c));
	f.write(pattern(2048, 5), 2048);
	f.close();
	const path = moved ? c : a;
	isFile = files.status(path).isFile();
	size = isFile ? files.status(path).size : undefined;
	check(b, pattern(8192, 3), "other file untouched by the move");
}

for (const path of [a, b, c])		// before the asserts, so a failure doesn't leave the volume full for the tests that follow
	files.delete(path);

assert(isFile, "file is where the move left it");
assert.sameValue(size, 4096, `both writes landed (moved: ${moved})`);
