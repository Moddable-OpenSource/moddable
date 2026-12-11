/*
 * Copyright (c) 2026  Moddable Tech, Inc.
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
	Reconcile system time with the real-time clock (device.rtc).
	See guides/time/how-time-initialized.md.
*/

import Time from "time";

const kValidTime = 1_767_225_600_000;		// 2026-01-01T00:00:00Z. Earlier system time is uninitialized.

function openSettings() {
	return globalThis.device?.keyValue?.open({path: "time", format: "int32"});
}

function saveOffsets() {
	const settings = openSettings();
	if (!settings)
		return;
	if (settings.read("timezone") !== Time.timezone)
		settings.write("timezone", Time.timezone);
	if (settings.read("dst") !== Time.dst)
		settings.write("dst", Time.dst);
	settings.close();
}

function restoreOffsets() {
	const settings = openSettings();
	if (!settings)
		return;
	let value = settings.read("timezone");
	if (undefined !== value)
		Time.timezone = value;
	value = settings.read("dst");
	if (undefined !== value)
		Time.dst = value;
	settings.close();
}

export default function (done) {
	const options = globalThis.device?.rtc;
	if (options) {
		let rtc;
		try {
			rtc = new options.io(options);
			const now = Date.now();
			if (now >= kValidTime) {
				rtc.time = now;
				saveOffsets();
			}
			else {
				const time = rtc.time;		// undefined if the RTC lost power or was never set
				if (time >= kValidTime) {
					Time.set(time / 1000);
					restoreOffsets();
				}
			}
		}
		catch {
			// RTC did not respond. Leave the system time alone.
		}
		rtc?.close();
	}
	done();
}
