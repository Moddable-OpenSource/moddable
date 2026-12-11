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

class Compass extends Native("xs_compass_destructor") {
	constructor(options) { super(); native("xs_compass").call(this, options); }
	close() { return native("xs_compass_close").call(this); }

	configure(options) { return native("xs_compass_configure").call(this, options); }
	sample() { return native("xs_compass_sample").call(this); }

	static get available() { return native("xs_compass_available_get").call(this); }

	static {
		this.prototype[Symbol.dispose] = this.prototype.close;
	}
}

export default Compass;
