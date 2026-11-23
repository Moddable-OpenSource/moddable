/*
 * Copyright (c) 2026  Moddable Tech, Inc.
 * Epson RX8130CE RTC (I2C address 0x32).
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

const REG_SEC     = 0x10;
const REG_FLAG    = 0x1D;
const REG_CTRL0   = 0x1E;

const FLAG_VLF    = 0x02;   // bit 1
const CTRL0_STOP  = 0x40;   // bit 6

class RX8130CE {
	#io;
	#buf = new Uint8Array(7);

	constructor(options) {
		const { clock } = options;
		this.#io = new clock.io({
			...clock,
			hz: 400_000,
			address: 0x32
		});

		// Clear VLF and ensure STOP is clear so the oscillator runs
		try {
			let flag = this.#io.readUint8(REG_FLAG);
			if (flag & FLAG_VLF) {
				this.#io.writeUint8(REG_FLAG, flag & ~FLAG_VLF);
				trace("RX8130CE: cleared VLF\n");
			}
			let ctrl = this.#io.readUint8(REG_CTRL0);
			if (ctrl & CTRL0_STOP) {
				this.#io.writeUint8(REG_CTRL0, ctrl & ~CTRL0_STOP);
				trace("RX8130CE: cleared STOP – oscillator started\n");
			}
		}
		catch (e) {
			trace(`RX8130CE init warning: ${e}\n`);
		}
	}

	// Returns milliseconds since epoch (same as Date.getTime())
	get time() {
		const buf = this.#buf;
		this.#io.readBuffer(REG_SEC, buf);
		const second = bcdToDec(buf[0] & 0x7F);
		const minute = bcdToDec(buf[1] & 0x7F);
		const hour   = bcdToDec(buf[2] & 0x3F);
		const day    = bcdToDec(buf[4] & 0x3F);
		const month  = bcdToDec(buf[5] & 0x1F) - 1;	// JS months 0-11
		const year   = 2000 + bcdToDec(buf[6]);

		return Date.UTC(year, month, day, hour, minute, second);
	}

	// Accepts milliseconds since epoch
	set time(ms) {
		const d = new Date(ms);
		const buf = this.#buf;

		// Stop the clock while writing
		let ctrl = this.#io.readUint8(REG_CTRL0);
		this.#io.writeUint8(REG_CTRL0, ctrl | CTRL0_STOP);

		buf[0] = decToBcd(d.getUTCSeconds());
		buf[1] = decToBcd(d.getUTCMinutes());
		buf[2] = decToBcd(d.getUTCHours());
		buf[3] = 0;									// weekday (not used)
		buf[4] = decToBcd(d.getUTCDate());
		buf[5] = decToBcd(d.getUTCMonth() + 1);		// RTC months 1-12
		buf[6] = decToBcd(d.getUTCFullYear() % 100);

		this.#io.writeBuffer(REG_SEC, buf);

		// Clear VLF (if set) and restart the clock
		let flag = this.#io.readUint8(REG_FLAG);
		if (flag & FLAG_VLF)
			this.#io.writeUint8(REG_FLAG, flag & ~FLAG_VLF);

		this.#io.writeUint8(REG_CTRL0, ctrl & ~CTRL0_STOP);
	}

	close() {
		this.#io?.close();
	}
}

function bcdToDec(bcd) {
	return ((bcd >> 4) * 10) + (bcd & 0x0F);
}
function decToBcd(dec) {
	return ((Math.floor(dec / 10) << 4) | (dec % 10));
}

export default RX8130CE;
