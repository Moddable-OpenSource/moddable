/*
 * Copyright (c) 2026  Moddable Tech, Inc.
 *
 *   This file is part of the Moddable SDK.
 *
 *   This work is licensed under the
 *       Creative Commons Attribution 4.0 International License.
 *   To view a copy of this license, visit
 *       <http://creativecommons.org/licenses/by/4.0>.
 *   or send a letter to Creative Commons, PO Box 1866,
 *   Mountain View, CA 94042, USA.
 *
 */

import Resource from "Resource";

const image = new Resource("slot.bin");
const partition = device.flash.open({path: "nextota"});
const ota = device.update.open({
	partition,
	mode: "w",
	byteLength: image.byteLength
});
const block = 8192;

for (let position = 0; position < image.byteLength; position += block) {
	const end = Math.min(position + block, image.byteLength);
	ota.write(image.slice(position, end), position);
}
ota.complete();
trace("mark written\n");
ota.close();
partition.close();
device.system.restart({type: "hard"});
