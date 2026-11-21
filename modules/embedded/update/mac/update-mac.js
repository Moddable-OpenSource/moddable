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

class Update extends Native("xs_update_destructor") {
	constructor() {throw new TypeError}
	close() { return native("xs_update_close").call(this); }
	complete() { return native("xs_update_complete").call(this); }

	write(buffer, byteOffset) { return native("xs_update_write").call(this, buffer, byteOffset); }

	get format() { return native("xs_update_get_format").call(this); }
	set format(value) { native("xs_update_set_format").call(this, value); }

	static {
		this.prototype[Symbol.dispose] = this.prototype.close;
	}
}

function open(options, prototype) { return native("xs_update_open").call(this, options, prototype); }

export default Object.freeze({
	open(options) {
		return open(options, Update.prototype);		
	},
}, true);
