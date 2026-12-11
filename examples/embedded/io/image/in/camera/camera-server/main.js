/*
 * Copyright (c) 2016-2026  Moddable Tech, Inc.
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

import Bitmap from "commodetto/Bitmap";
import Camera from "embedded:io/image/in/camera";
import Net from "net";

let width = 176, height = 144;
let frame;

const camera = new Camera({
	width,
	height,
	imageType: Bitmap.RGB565LE,		// BMP stores 16-bit pixels little-endian
	format: "buffer/disposable",
	onReadable: () => {
		if (frame?.inUse) {
			const f = camera.read();		// ignore frame
			f?.close();
			return;
		}
		frame?.close();
		frame = camera.read();
		frame.inUse = 0;
	}
});
width = camera.width;
height = camera.height;
camera.start();

const header = bmpHeader(width, height);

const port = 8080;
new device.network.http.server.io({
	...device.network.http.server,
	port,
	onRoute(request) {
		if (frame && ("/" === request.path))
			return bmpRoute;
	}
});

const bmpRoute = {
	onRequest(/* request */) {
		this.frame = frame;
		frame.bytes ??= new Uint8Array(frame);
		frame.inUse += 1;
		this.position = 0;		// offset into the header followed by the pixels
	},
	onResponse(response) {
		response.headers.set("content-length", header.byteLength + this.frame.byteLength);
		response.headers.set("content-type", "image/bmp");
		this.respond(response);
	},
	onWritable(count) {
		if (this.position < header.byteLength) {
			const use = Math.min(count, header.byteLength - this.position);
			this.write(header.subarray(this.position, this.position + use));
			this.position += use;
			count -= use;
			if (!count)
				return;
		}

		const offset = this.position - header.byteLength;
		const use = Math.min(count, this.frame.byteLength - offset);
		if (use) {
			this.write(this.frame.bytes.subarray(offset, offset + use));
			this.position += use;
		}
	},
	onDone() {
		this.frame.inUse -= 1;
	},
	onError() {
		if (this.frame)
			this.frame.inUse -= 1;
	}
};

// header of a BMP file holding 16-bit RGB 5:6:5 pixels, top row first
function bmpHeader(width, height) {
	if (width & 1)
		throw new Error("bad width");		// each row must be a multiple of 4 bytes

	const byteLength = 0x46;
	const pixelsLength = width * height * 2;
	const header = new DataView(new ArrayBuffer(byteLength));
	const littleEndian = true;
	let offset = 0;

	header.setUint8(offset++, 'B'.charCodeAt());						// imageFileType
	header.setUint8(offset++, 'M'.charCodeAt());
	header.setUint32(offset, byteLength + pixelsLength, littleEndian); offset += 4;	// fileSize
	header.setUint16(offset, 0); offset += 2;							// reserved1
	header.setUint16(offset, 0); offset += 2;							// reserved2
	header.setUint32(offset, byteLength, littleEndian); offset += 4;	// imageDataOffset
	header.setUint32(offset, 0x38, littleEndian); offset += 4;			// biSize
	header.setUint32(offset, width, littleEndian); offset += 4;			// biWidth
	header.setInt32(offset, -height, littleEndian); offset += 4;		// biHeight (negative, because the rows are top-to-bottom)
	header.setUint16(offset, 1, littleEndian); offset += 2;				// biPlanes
	header.setUint16(offset, 16, littleEndian); offset += 2;			// biBitCount
	header.setUint32(offset, 3, littleEndian); offset += 4;				// biCompression (3 == 565 pixels (see masks below), 0 == 555 pixels)
	header.setUint32(offset, pixelsLength, littleEndian); offset += 4;	// biSizeImage
	header.setUint32(offset, 0x0b12, littleEndian); offset += 4;		// biXPelsPerMeter
	header.setUint32(offset, 0x0b12, littleEndian); offset += 4;		// biYPelsPerMeter
	header.setUint32(offset, 0); offset += 4;							// biClrUsed
	header.setUint32(offset, 0); offset += 4;							// biClrImportant
	header.setUint32(offset, 0xF800, littleEndian); offset += 4;		// red mask
	header.setUint32(offset, 0x07E0, littleEndian); offset += 4;		// green mask
	header.setUint32(offset, 0x001F, littleEndian); offset += 4;		// blue mask
	header.setUint32(offset, 0); offset += 4;							// alpha mask

	return new Uint8Array(header.buffer);
}

trace(`Server ready at: http://${Net.get("IP")}:${port}\n`);
