/*
 * Copyright (c) 2016-2026  Moddable Tech, Inc.
 *
 *   This file is part of the Moddable SDK Runtime.
 *
 *   The Moddable SDK Runtime is free software: you can redistribute it and/or modify
 *   it under the terms of the GNU Lesser General Public License as published by
 *   the Free Software Foundation, either version 3 of the License, or
 *   (at your option) any later version.
 *
 *   The Moddable SDK Runtime is distributed in the hope that it will be useful,
 *   but WITHOUT ANY WARRANTY; without even the implied warranty of
 *   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *   GNU Lesser General Public License for more details.
 *
 *   You should have received a copy of the GNU Lesser General Public License
 *   along with the Moddable SDK Runtime.  If not, see <http://www.gnu.org/licenses/>.
 *
 */

/*
	Touch is ECMA-419 only: config.Touch or device.sensor.Touch, a class whose
	instances have sample(). With an interrupt the driver calls onSample.
	Without one, sample() is polled every 16 ms.
*/

import config from "mc/config";
import Time from "time";
import Timer from "timer";

const HostScreen = config.Screen ?? class {
	get width() { return 240 }
	get height() { return 320 }
	get rotation() { return 0 }
	set rotation(value) {}
};

class Screen extends HostScreen {
	#timer;
	#touch;

	set context(value) {
		if (!value) {
			if (this.#touch) {
				Timer.clear(this.#touch.timer);
				this.#touch.close?.();
				this.#touch = undefined;
			}
			if (this.#timer) {
				Timer.clear(this.#timer);
				this.#timer = undefined;
			}
			return;
		}
		if (this.#touch) {
			this.#touch.context = value;
			return;
		}

		this.#timer = Timer.set(() => {
			this.#touch.context.onIdle();
		}, 1, 100);
		Timer.schedule(this.#timer);

		const touchCount = config.touchCount ?? 1;
		const Touch = config.Touch || globalThis.device?.sensor?.Touch;
		if (!Touch || !touchCount) {
			this.#touch = {context: value};
			return;
		}

		const onSample = () => {
			const touch = this.#touch;
			const points = touch.sample();
			if (!points) return;

			const ticks = points.ticks ?? Time.ticks;
			let mask = (1 << touchCount) - 1;
			for (let i = 0, length = points.length; i < length; i++) {
				const point = points[i];
				const id = point.id;
				if (id >= touchCount)
					continue;
				const last = touch.points[id];

				mask &= ~(1 << id);
				this.rotate?.(point);
				if (last) {
					last.x = point.x;
					last.y = point.y;
					touch.context.onTouchMoved(id, point.x, point.y, ticks);
				}
				else {
					touch.points[id] = {x: point.x, y: point.y};
					touch.context.onTouchBegan(id, point.x, point.y, ticks);
				}
			}

			for (let i = 0; mask; i += 1, mask >>= 1) {
				if (mask & 1) {
					const last = touch.points[i];
					if (last) {
						touch.points[i] = undefined;
						touch.context.onTouchEnded(i, last.x, last.y, ticks);
					}
				}
			}
		};

		const touch = new Touch({onSample});
		touch.points = new Array(touchCount);
		touch.context = value;
		this.#touch = touch;
		if (!touch.configuration?.interrupt)
			touch.timer = Timer.repeat(onSample, 16);
	}
	get context() {
		return this.#touch?.context;
	}
	get rotation() {
		return super.rotation;
	}
	set rotation(value) {
		if (config.rotation)
			value = (value + config.rotation) % 360;
		super.rotation = value;
		this.rotate = rotate[value];
	}
	clear() {
	}
	start(interval) {
		const timer = this.#timer;
		if (!timer) return;

		if (interval < 5)
			interval = 5;

		Timer.schedule(timer, interval, interval);
	}
	stop() {
		const timer = this.#timer;
		if (!timer) return;

		Timer.schedule(timer);
	}
	animateColors(clut) {
		this.clut = clut;
		return true;		// need screen update
	}
}

const rotate = {
	90: function(point) {
			const x = point.x;
			point.x = point.y;
			point.y = this.height - x;
		},
	180: function(point) {
			point.x = this.width - point.x;
			point.y = this.height - point.y;
		},
	270: function(point) {
			const x = point.x;
			point.x = this.width - point.y;
			point.y = x;
		},
};
Object.freeze(rotate, true);

export default function (done) {
	if (!config.Screen) {
		done();
		return;
	}
	if (!globalThis.screen) {
		globalThis.screen = new Screen({});

		if (config.corner)
			screen.corner ??= config.corner;

		if (config.driverRotation) {
			if (config.rotation)
				screen.rotation = (config.driverRotation + config.rotation) % 360;
			else
				screen.rotation = config.driverRotation;
		}

		if (globalThis.device?.peripheral?.Backlight) {
			let brightness = config.brightness;
			if ((undefined === brightness) || ("none" === brightness))
				brightness = 100;
			else if ("off" === brightness)
				brightness = 0;
			else
				brightness = parseInt(brightness);

			globalThis.backlight = new device.peripheral.Backlight;
			globalThis.backlight.brightness = brightness / 100;
		}
	}

	done();
}
