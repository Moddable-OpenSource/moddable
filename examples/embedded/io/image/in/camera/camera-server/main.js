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

import BMPSpooler from "bmpSpooler"
import Bitmap from "commodetto/Bitmap";
import Camera from "embedded:io/image/in/camera";
import Net from "net";

let width = 176, height = 144;
let frame;

const camera = new Camera({
	width,
	height,
	imageType: Bitmap.RGB565LE,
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
		const bitmap = frame.bitmap ??= new Bitmap(width, height, camera.imageType, frame, 0);
		this.frame = frame;
		frame.inUse += 1;
		this.spooler = new BMPSpooler(width, height, (render /*, width, height */) => {
			render.drawBitmap(bitmap, 0, 0);
		});
	},
	onResponse(response) {
		response.headers.set("content-length", this.spooler.byteLength);
		response.headers.set("content-type", "image/bmp");
		this.respond(response);
	},
	onWritable(count) {
		const bytes = this.spooler.get(count);
		if (bytes)
			this.write(bytes);
	},
	onDone() {
		this.frame.inUse -= 1;
	},
	onError() {
		if (this.frame)
			this.frame.inUse -= 1;
	}
};

trace(`Server ready at: http://${Net.get("IP")}:${port}\n`);
