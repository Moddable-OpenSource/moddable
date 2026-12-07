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

// Speex is supported in one form. This is its media type in full, with the parameters of RFC 5574:
// wideband, 9.8 kbit/s, one 20 ms frame in each packet.
const speexType = 'audio/speex;rate=16000;mode="3";ptime=20';
// vbr and cng are preferences to the encoder: any value is accepted. Speex here is always constant bit rate, without comfort noise.
const speexParameters = Object.freeze({rate: "16000", mode: "3", ptime: "20", maxptime: "20", vbr: undefined, cng: undefined});

class AudioIn extends Native("xs_audioin_destructor") {
	constructor(options) {
		// the parameters of audio/speex are checked here. the native constructor is given the media type alone.
		const parts = ("string" === typeof options?.audioType) ? options.audioType.split(";") : [];
		if ("audio/speex" === parts[0]?.trim()) {
			// parameters are optional. those present that have one supported value must have that value.
			for (let i = 1; i < parts.length; i++) {
				const part = parts[i].split("=");
				const name = part[0].trim();
				let value = (part[1] ?? "").trim();
				if (value.startsWith('"') && value.endsWith('"'))
					value = value.slice(1, -1);
				const expected = speexParameters[name];
				if ((2 !== part.length) || !Object.hasOwn(speexParameters, name) || ((undefined !== expected) && (expected !== value)))
					throw new RangeError("invalid audioType");
			}
			options = {...options, audioType: "audio/speex"};
		}
		super();
		native("xs_audioin_constructor").call(this, options);
	}
	close() { return native("xs_audioin_close").call(this); }
	read(option) { return native("xs_audioin_read").call(this, option); }
	start() { return native("xs_audioin_start").call(this); }
	stop(options) { return native("xs_audioin_stop").call(this, options); }

	get format() { return native("xs_audioin_get_format").call(this); }
	set format(it) { native("xs_audioin_set_format").call(this, it); }

	get audioType() {
		const audioType = native("xs_audioin_get_audioType").call(this);
		return ("audio/speex" === audioType) ? speexType : audioType;
	}
	get bitsPerSample() { return native("xs_audioin_get_bitsPerSample").call(this); }
	get channels() { return native("xs_audioin_get_channels").call(this); }
	get sampleRate() { return native("xs_audioin_get_sampleRate").call(this); }

	static {
		this.prototype[Symbol.dispose] = this.prototype.close;
	}
}

// sends the microphone to the app's PebbleKit JS, which receives 16 kHz, 16-bit, mono LPCM
AudioIn.Phone = class extends Native("xs_audioin_phone_destructor") {
	constructor(options) { super(); native("xs_audioin_phone_constructor").call(this, options); }
	close() { return native("xs_audioin_phone_close").call(this); }
	start() { return native("xs_audioin_phone_start").call(this); }
	stop() { return native("xs_audioin_phone_stop").call(this); }

	get audioType() { return "LPCM"; }
	get bitsPerSample() { return 16; }
	get channels() { return 1; }
	get sampleRate() { return 16000; }

	static {
		this.prototype[Symbol.dispose] = this.prototype.close;
	}
};

export default AudioIn;
