/*
* Copyright (c) 2026 Moddable Tech, Inc.
*
*   This file is part of the Moddable SDK Tools.
*
*   The Moddable SDK Tools is free software: you can redistribute it and/or modify
*   it under the terms of the GNU General Public License as published by
*   the Free Software Foundation, either version 3 of the License, or
*   (at your option) any later version.
*
*   The Moddable SDK Tools is distributed in the hope that it will be useful,
*   but WITHOUT ANY WARRANTY; without even the implied warranty of
*   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
*   GNU General Public License for more details.
*
*   You should have received a copy of the GNU General Public License
*   along with the Moddable SDK Tools.  If not, see <http://www.gnu.org/licenses/>.
*
*/

declare module "embedded:io/audio/in" {
  // audio/speex is wideband at 9.8 kbit/s, with or without its RFC 5574 parameters
  type AudioType = "LPCM" | "audio/speex" | `audio/speex;${string}`;

  interface AudioInOptions {
    bitsPerSample?: 8 | 16;
    channels?: 1;
    sampleRate?: 16000;
    audioType?: AudioType;
    format?: "buffer";
    target?: any;
  }

  class AudioIn implements Disposable {
    target?: any;
    constructor(options: AudioInOptions & {
      onReadable?: (this: AudioIn, byteLength: number, sampleCount?: number) => void;
      /** capture ended on its own; error.message says why */
      onError?: (this: AudioIn, error: Error) => void;
    });
    /** buffer level property:  RMS of samples, from 0 (silence) to 1 (full scale) */
    read(byteLength?: number): ArrayBuffer & { readonly level: number }
    read(buffer: ByteBuffer): number
    start(): void;
    stop(options?: { flush?: boolean }): void
    close(): void;
    readonly bitsPerSample: 8 | 16;
    readonly channels: 1;
    readonly sampleRate: 16000;
    readonly audioType: AudioType;
    get format(): "buffer"
    set format(value: "buffer")
    [Symbol.dispose](): void;
  }

  namespace AudioIn {
    interface PhoneOptions {
      audioType?: "LPCM";
      bitsPerSample?: 16;
      channels?: 1;
      sampleRate?: 16000;
      /** the stream ended on its own; error.message says why */
      onError?: (this: Phone, error: Error) => void;
      target?: any;
    }

    /** sends the microphone to PebbleKit JS, which receives 16 kHz, 16-bit, mono LPCM in audiostream events */
    class Phone implements Disposable {
      target?: any;
      constructor(options: PhoneOptions);
      start(): void;
      stop(): void;
      close(): void;
      readonly audioType: "LPCM";
      readonly bitsPerSample: 16;
      readonly channels: 1;
      readonly sampleRate: 16000;
      [Symbol.dispose](): void;
    }
  }

  export { AudioIn as default };
}
