/*
* Copyright (c) 2025-2026 Moddable Tech, Inc.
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

interface CompassOptions {
  onSample?: (this: Compass) => void;
}

interface CompassConfigureOptions {
  /** smallest change in heading, in degrees, that calls onSample */
  filter?: number;
}

interface CompassSample {
  /** degrees clockwise from magnetic north, from 0 up to 360 */
  heading: number;
}

declare class Compass implements Disposable {
  /** false when the watch has no compass; the constructor throws then */
  static readonly available: boolean;
  constructor(options: CompassOptions);
  close(): void;
  configure(options: CompassConfigureOptions): void;
  /** the heading, or undefined when there is no valid one, as while the compass calibrates */
  sample(): CompassSample | undefined;
  [Symbol.dispose](): void;
}

export default Compass;
