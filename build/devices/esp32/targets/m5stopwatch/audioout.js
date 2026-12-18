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

import AudioOut from "embedded:io/audio/out-original";

function amplifier(level) {
	if (!globalThis.audioReady)
		return;
	globalThis.expander?.setAmplifier(level);
}

class Speaker extends AudioOut {
	static Async = class extends AudioOut.Async {
		start() {
			const result = super.start();
			amplifier(1);
			return result;
		}
		stop() {
			amplifier(0);
			return super.stop();
		}
		close() {
			amplifier(0);
			return super.close();
		}
	};

	start() {
		const result = super.start();
		amplifier(1);
		return result;
	}
	stop() {
		amplifier(0);
		return super.stop();
	}
	close() {
		amplifier(0);
		return super.close();
	}
}

export default Speaker;
