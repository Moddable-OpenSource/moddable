/*
 * Copyright (c) 2016-2026  Moddable Tech, Inc.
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

// BRD4160A, EFR32MG1P132F256GM48. Pin skeleton only.
// Onboard pins were not recorded. Gecko SDK 4.4.1 has no BRD4160A kit header
// (the MG1 kits in that SDK are BRD4150A–BRD4155A and BRD4300B).
// The previous manifest in this directory was a copy of Mighty Gecko and is not a pinout.

const device = {
	board: "BRD4160A",
	part: "EFR32MG1P132F256GM48"
};

export default device;
