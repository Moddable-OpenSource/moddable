/*
 * Copyright (c) 2025-2026  Moddable Tech, Inc.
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
	to do:

		one list for immediate callback – so can be removed in cancel called immediately

		add event for screen updates
*/

import Timer from "timer";

const events = Object.freeze([
		"secondchange",	
		"minutechange",
		"hourchange",
		"daychange",
		// add non-time events after here
		"connected",
		"resize",
		"willFocus",
		"didFocus",
		"wakeup",
		"health",
		"notifications",
		"darkMode",
		"backlight",
]);

const offset = 50;		// Pebble Timer callbacks can be early... that's really bad for a watchface. So, we schedule them late by this number of milliseconds to ensure they fall in the next interval (usually second)
function connected() { return native("xs_global_connected").call(this); };
function obstructed() { return native("xs_global_obstructed").call(this); };
function focus() { return native("xs_global_focus").call(this); };
function wakeup() { return native("xs_global_wakeup").call(this); };
function health() { return native("xs_global_health").call(this); };
function notifications() { return native("xs_global_notifications").call(this); };
function darkMode() { return native("xs_global_darkMode").call(this); };
function backlight() { return native("xs_global_backlight").call(this); };

export class Pebble {
	#events = new Map;
	#timeChange;

	addEventListener(event, callback) {
		const index = events.indexOf(event)
		if (index < 0)
			return;

		const e = this.#events.getOrInsert(event, []);

		switch (index) {
			case 4:		// "connected":
				if (!e.length)
					connected(true);
				break;

			case 5:		// "resize":
				if (!e.length && !obstructed(true))
					return;			// app doesn't support obstruct notification (not a watchface)
				break;

			case 6:		// "willFocus":
				focus(1);
				break;

			case 7:		// "didFocus":
				focus(2);
				break;

			case 8:		// "wakeup":
				wakeup(true);
				break;

			case 9:		// "health":
				health(true);
				break;

			case 10:	// "notifications":
				if (!e.length)
					notifications(true);

				// always deliver the current count immediately
				Timer.set(() => {
					callback(notifications());
				});
				break;

			case 11:	// "darkMode":
				if (!e.length)
					darkMode(true);

				// always deliver the current state immediately
				Timer.set(() => {
					callback(darkMode());
				});
				break;

			case 12:	// "backlight":
				if (!e.length)
					backlight(true);

				// always deliver the current state immediately
				Timer.set(() => {
					callback(backlight());
				});
				break;

			default:
				// always invoke time callback immediately
				Timer.set(() => {
					callback({date: new Date});
				});

				this.#schedule();
				break;

		}

		e.push(callback)
	}
	#schedule() {
		const seconds = this.#events.has("secondchange"), minutes = this.#events.has("minutechange"),
						hours = this.#events.has("hourchange"), days = this.#events.has("daychange");
		if (!seconds && !minutes && !hours && !days) {
			Timer.clear(this.#timeChange);
			this.#timeChange = undefined;
			return;
		}

		this.#timeChange ??= Timer.repeat(id => this.#tick(id), 1000);
		let interval = 1000;
		if (seconds)
			;
		else if (minutes)
			interval *= 60;
		else if (hours)
			interval *= 60 * 60;
		else
			interval *= 60 * 60 * 24;

		const now = new Date;
		Timer.schedule(this.#timeChange, offset + interval - (now.valueOf() % interval), interval);
		this.#timeChange.minutes ??= now.getMinutes();
		this.#timeChange.interval = interval;
	}
	removeEventListener(event, callback) {
		const list = this.#events.get(event);
		if (!list) return;

		const index = list.indexOf(callback);
		if (index < 0) return;

		list.splice(index, 1);
		if (0 !== list.length)
			return;
			
		this.#events.delete(event);
		switch (event) {
			case "connected":
				connected(false);
				break;

			case "resize":
				obstructed(false);
				break;

			case "willFocus":		// "willFocus":
				focus(-1);
				break;

			case "didFocus":		// "didFocus":
				focus(-2);
				break;

			case "wakeup":
				wakeup(false);
				break;

			case "health":
				health(false);
				break;

			case "notifications":
				notifications(false);
				break;

			case "darkMode":
				darkMode(false);
				break;

			case "backlight":
				backlight(false);
				break;

			default:
				this.#schedule();		// only needed for time events
				break;
		}
	}
	do(event, arg) {
		try {
			this.#events.get(event)?.forEach(cb => cb(arg));
		}
		catch (e) {
			trace(`Event ("${event}") exception: ${e.toString()}\n`);
			trace(e.stack, "\n");
		}
	}
	#tick(id) {
		const now = new Date();
		if (this.#events.has("secondchange"))
			this.do("secondchange", {date: new Date(now)});
		const minutes = now.getMinutes();
		if (minutes !== id.minutes) {
			id.minutes = minutes;

			if (this.#events.has("minutechange"))
				this.do("minutechange", {date: new Date(now)});

			if (!minutes) {
				if (this.#events.has("hourchange"))
					this.do("hourchange", {date: new Date(now)});
				if (this.#events.has("daychange") && !now.getHours())
					this.do("daychange", {date: new Date(now)});
			}
		}

		const interval = id.interval;
		Timer.schedule(id, offset + interval - (Date.now() % interval), interval);
	}

	light(enable) { return native("xs_global_light").call(this, enable); }

	get connected() {
		return connected();
	}
	get hour12() {
		return native("xs_global_get_hour12").call(this);
	}
	get model() {return native("xs_global_model_get").call(this);}
	get firmwareVersion() {return native("xs_global_firmwareVersion_get").call(this);}
	get launch() {return native("xs_global_launch_get").call(this);}
	get wake() {return native("xs_global_wake_get").call(this);}
	get alarm() {return native("xs_global_alarm_get").call(this);}
	get quietTime() {return native("xs_global_quietTime_get").call(this);}
	get muted() {return native("xs_global_muted_get").call(this);}

	exit(reason) { return native("xs_global_exit").call(this, reason); }

	static {
		const light = Object(this.prototype.light);
		Object.defineProperty(light, "isColor", {
			get() { return native("xs_global_light_isColor_get").call(this); }
		});
		this.prototype.light = light;
	}
}

export default Pebble;
