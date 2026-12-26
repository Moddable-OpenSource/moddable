/*
 * Copyright (c) 2021-2026  Moddable Tech, Inc.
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
 
import Timer from "timer";

const more = Object.freeze({more: true});

class HTTPClient {
	static #Request = class {
		#client;
		
		constructor(client) {
			this.#client = client;
		}
		read(count = this.#client.#readable) {
			const client = this.#client;
			if (client.#current.request !== this)
				throw new Error("bad state");
			
			if ("receiveBody" !== client.#state)
				return undefined;

			let buffer;
			if ("object" === typeof count) {
				buffer = count;
				count = buffer.byteLength;

				if (buffer.BYTES_PER_ELEMENT > 1)		// allows ArrayBuffer, SharedArrayBuffer, Uint8Array, Int8Array, DataView. disallows multi-byte element arrays.
					throw new Error("invalid buffer");
			}			
			const available = Math.min(client.#readable, client.#chunk ?? ((Infinity === client.#remaining) ? client.#readable : client.#remaining));
			if (count > available) {
				count = available;
				if (buffer) {
					if (ArrayBuffer.isView(buffer))
						buffer = new Uint8Array(buffer.buffer, buffer.byteOffset, count);
					else
						buffer = new Uint8Array(buffer, 0, count);
				}
			}

			client.#readable -= count;
			if (undefined === client.#chunk)
				client.#remaining -= count;
			else
				client.#chunk -= count;

			const result = client.#socket.read(buffer ?? count);

			if (0 === client.#chunk) {
				client.#line = "";
				if (client.#readable) {
					client.#timer = Timer.set(() => {
						client.#timer = undefined;
						client.#onReadable(client.#readable);
					});
				}
			}
			else if (0 === client.#remaining) {
				client.#state = "receivedBody"; 
				client.#timer = Timer.set(() => client.#done());
			}

			return result;
		}
		write(data) {
			const client = this.#client;
			if (client.#current.request !== this)
				throw new Error("bad state");

			if ("sendRequestBody" !== client.#state)
				throw new Error("bad state");

			if (!data) {
				if (true !== client.#requestBody)
					throw new Error("bad data");

				client.#pendingWrite = ArrayBuffer.fromString("0\r\n\r\n");
				client.#writePosition = 0;
				client.#requestBody = false;
				if (client.#writable >= client.#pendingWrite.byteLength) {
					client.#write(client.#pendingWrite);
					client.#pendingWrite = undefined;
					client.#state = "receiveResponseStatus";
					client.#line = "";
					client.#requestBody = false;
				}
				return 0;		// request done. can't write more. 
			}

			const byteLength = data.byteLength;
			if (true === client.#requestBody) {
				if ((byteLength + 8) > client.#writable)
					throw new Error("would block");

				client.#write(ArrayBuffer.fromString(byteLength.toString(16) + "\r\n"), more);
				client.#write(data, more);
				client.#write(ArrayBuffer.fromString("\r\n"));

				return (client.#writable > 8) ? (client.#writable - 8) : 0 
			}
			else {
				if ((byteLength > client.#writable) || (byteLength > client.#requestBody))
					throw new Error("would block");

				client.#write(data);

				client.#requestBody -= byteLength;
				if (0 === client.#requestBody) {
					client.#state = "receiveResponseStatus";
					client.#line = "";
					client.#requestBody = false;
					return 0;		// no more writable after request body has been sent
				}

				return Math.min(client.#writable, client.#requestBody);
			}
		}
	}
	#dns;
	#socket;
	#current;
	#requests = [];
	#host;
	#state = "disconnected";
	#writable = 0;
	#readable = 0;
	#pendingWrite;
	#writePosition;
	#headers;
	#line;
	#status;
	#statusText;
	#remaining;
	#requestBody;
	#chunk;
	#timer;
	#onError;
	
	constructor(options) {
		const {host, port, onError} = options; 

		if (!host) throw new Error("host required");
		this.#host = host;
		this.#onError = onError;
		const target = options.target;
		if (undefined !== target)
			this.target = target;

		this.#dns = new options.dns.io(options.dns);
		this.#dns.resolve({
			host: this.#host, 

			onResolved: (host, address) => {
				if (!this.#dns)
					return;
				this.#dns = undefined;
				try {
					this.#socket = new options.socket.io({
						...options.socket,
						address,
						...(options.socket.tls && {tls: {host, ...options.socket.tls}}),
						port: port ?? 80,
						onReadable: count => this.#onReadable(count),
						onWritable: count => this.#onWritable(count),
						onError: error => this.#error(error)		// a TLS socket reports why
					});
				}
				catch (e) {
					this.#state = "error";
					this.#error?.(e);
				}
			},
			onError: e => {
				if (!this.#dns)
					return;
				this.#dns = undefined;
				this.#state = "error";
				this.#error?.(e);
			}
		});
	}
	close() {
		this.#state = "closed";
		const dns = this.#dns;
		this.#dns = undefined;
		dns?.close?.();
		this.#socket?.close();
		this.#socket = undefined;
		Timer.clear(this.#timer);
		this.#timer = undefined;
		this.#current = undefined;
		this.#requests.length = 0;
	}
	request(options) {
		options = {...options};
		this.#requests.push(options);
		if (("connected" === this.#state) && (1 === this.#requests.length)) {
			this.#next();
			this.#timer = Timer.set(() => {
				this.#timer = undefined;
				this.#onWritable(this.#writable);
			});
		}
		options.request = new HTTPClient.#Request(this); 
		return options.request;
	}
	#onReadable(count) {
		this.#readable = count;

		do {
			if (undefined !== this.#line) {
				this.#socket.format = "number";
			readable:
				while (this.#readable--) {
					const c = this.#socket.read();
					switch (this.#state) {
						case "receiveHeader":
							if (58 === c) {		// :
								const name = this.#line = this.#line.toLowerCase();

								if ((name !== "content-length") && (name !== "transfer-encoding") && (false === this.#current.headersMask?.includes(name))) {
									this.#headers.name = -1;
									this.#line = 0;
									this.#state = "skipHeaderValue";
								}
								else {
									this.#headers.name = name;
									this.#line = "";
									this.#state = "receiveHeaderValue";
								}
							}
							else {
								this.#line += String.fromCharCode(c);
								if (10 === c)
									break readable;		// this is a malformed request (end of line with no colon) – maybe error?
							}
							break;
						case "skipHeaderValue":
							if ((10 === c) && (13 === this.#line)) {
								this.#line = "";
								this.#state = "receiveHeader";		// on to next header
							}
							else
								this.#line = c;
							break;
						default:		// includes "receiveHeaderValue"
							this.#line += String.fromCharCode(c);
							if (10 === c)
								break readable;
							break;
					}
				}

				this.#socket.format = "buffer";

				if (!this.#line.endsWith("\r\n"))
					return;
			}

			switch (this.#state) {
				case "receiveResponseStatus": {
					let i = this.#line.indexOf(" ");
					let j = this.#line.indexOf(" ", i + 1);
					if ((i < 0) || (j < 0))
						this.#error(new Error("bad response"));
					this.#status = parseInt(this.#line.slice(i + 1, j));
					this.#statusText = this.#line.slice(j + 1); 
					this.#line = "";
					this.#state = "receiveHeader";
					this.#headers = new Map;
					} break;

				case "receiveHeader":
				case "receiveHeaderValue":
					if ("\r\n" !== this.#line) {
						const name = this.#headers.name;
						if (-1 !== name) {
							const value = this.#line.trim();
							if (false !== this.#current.headersMask?.includes(name))
								this.#headers.set(name, value);

							if ("content-length" === name)
								this.#remaining = parseInt(value);
							else if ("transfer-encoding" === name) {
								if ("chunked" === value.toLowerCase())
									this.#chunk = 0;
							}
						}

						this.#line = "";
						this.#state = "receiveHeader";
					}
					else {					
						if ((204 === this.#status) || (205 === this.#status))
							this.#remaining = 0;
						else if (undefined !== this.#chunk)
							this.#remaining = undefined;		// ignore content-length if chunked
						else if (undefined === this.#remaining)
							this.#remaining = Infinity;

						delete this.#headers.name;
						this.#current.onHeaders?.call(this.#current.request, this.#status, this.#headers, this.#statusText);
						if (!this.#current) return;			// closed in callback

						this.#headers = undefined;
						this.#state = "receiveBody";
						this.#line = (undefined == this.#chunk) ? undefined : "";
						
						if (0 === this.#remaining)
							return void this.#done();
					}
					break;

				case "receiveBody":
					if (undefined !== this.#chunk) {
						if (0 === this.#chunk) {
							if ("\r\n" === this.#line)
								continue;
							this.#chunk = parseInt(this.#line.trim(), 16);
							this.#line = undefined;
							
							if (0 === this.#chunk) {
								this.#state = "receiveChunkTrailer";
								this.#line = "";
								continue;
							}
						}
						const min = Math.min(this.#readable, this.#chunk);
						if (min)
							this.#current.onReadable?.call(this.#current.request, min);
					}
					else
						this.#current.onReadable?.call(this.#current.request, (this.#remaining === Infinity) ? this.#readable : Math.min(this.#readable, this.#remaining));
					return;
				
				case "receiveChunkTrailer":
					if ("\r\n" !== this.#line)
						throw new Error;

					this.#done();
					return;

				default:
					throw new Error;		//@@ unexpected
			}
		} while (this.#readable);
	}
	#onWritable(count) {
		this.#writable = count;

		do {
			if (this.#pendingWrite) {
				const use = Math.min(this.#pendingWrite.byteLength - this.#writePosition, this.#writable);
				this.#write(new Uint8Array(this.#pendingWrite, this.#writePosition, use));
				this.#writePosition += use;
				if (this.#writePosition !== this.#pendingWrite.byteLength)
					return;

				this.#pendingWrite = undefined;
			}

			switch (this.#state) {
				case "disconnected":
					this.#state = "connected";
					this.#next();
					if ("sendRequest" !== this.#state)
						break;
                    // fall through

				case "sendRequest":
					this.#pendingWrite = (this.#current.method ?? "GET") + " " + (this.#current.path || "/") + " HTTP/1.1\r\n";
					this.#pendingWrite += "host: " + this.#host + "\r\n";
					this.#pendingWrite = ArrayBuffer.fromString(this.#pendingWrite);
					this.#writePosition = 0;

					this.#state = "sendRequestHeader";
					break;

				case "sendRequestHeader": {
					const item = this.#headers.next();
					if (item.done) {
						this.#pendingWrite = "\r\n";
						this.#state = "sendRequestBody";
						this.#headers = undefined;
					}
					else {
						let name = item.value[0];
						this.#pendingWrite = name + ": " + item.value[1] + "\r\n";
						name = name.toLowerCase();
						if ("content-length" === name)
							this.#requestBody = parseInt(item.value[1]);
						else if ("transfer-encoding" === name) {
							if ("chunked" === item.value[1].toLowerCase())
								this.#requestBody = true;
						}
					}
					this.#pendingWrite = ArrayBuffer.fromString(this.#pendingWrite);
					this.#writePosition = 0;
					} break;

				case "sendRequestBody":
					if (this.#requestBody) {
						let writable = this.#writable;
						if (true === this.#requestBody) {
							writable -= 8;
							if (writable <= 0)
								return;
						}
						else
							writable = Math.min(writable, this.#requestBody);
						this.#current.onWritable?.call(this.#current.request, writable);
					}
					else {
						this.#state = "receiveResponseStatus";
						this.#line = "";
					}
					break;
				
				case "closed":
					return;
			}
			
		} while (this.#pendingWrite && this.#writable);
	}
	#error(e = new Error) {
		if (("receivedBody" === this.#state) && this.#timer) {		// completion not reported yet. report before handling error.
			Timer.clear(this.#timer);
			this.#done();
		}

		this.#state = "error";

		try {
			const current = this.#current;
			this.#current = undefined;
			current?.onDone?.call(current.request, e);

			while (this.#requests.length) {
				const request = this.#requests.shift();
				request.onDone?.call(request.request, e);
			}
			this.#onError?.(e);
		}
		catch {
			/* this space intentionally left blank */
		}
		this.close();
	}
	#done() {
		this.#timer = undefined;

		this.#state = "completing";
		this.#current.onDone?.call(this.#current.request, null);
		this.#state = "connected";
		this.#next();
		if (this.#current)
			this.#onWritable(this.#writable);
	}
	#next() {
		this.#current = this.#requests.shift();
		if (!this.#current)
			return;

		this.#line = undefined;
		this.#pendingWrite = undefined;
		this.#state = "sendRequest";
		this.#headers = (this.#current.headers ?? new Map).entries();
		this.#remaining = undefined;
		this.#chunk = undefined;
		this.#requestBody = false;
	}
	#write(data, options) {
		this.#writable = this.#socket.write(data, options);
	}

	static {
		this.prototype[Symbol.dispose] = this.prototype.close;
	}
}

export default HTTPClient;
