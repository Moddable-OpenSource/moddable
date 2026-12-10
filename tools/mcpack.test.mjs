/*
 * Copyright (c) 2026  Moddable Tech, Inc.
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

// Run with: node --test tools/mcpack.test.mjs
// Loads the Tool class from mcpack.js with the SDK-only imports removed, and
// checks how a module inside a package whose path contains spaces and
// non-ASCII characters is recorded.

import { test } from "node:test";
import assert from "node:assert/strict";
import { readFileSync } from "node:fs";
import { dirname, join } from "node:path";
import { fileURLToPath, URL } from "node:url";

const here = dirname(fileURLToPath(import.meta.url));
const header = "export default class extends TOOL {";
const raw = readFileSync(join(here, "mcpack.js"), "utf8");
assert.ok(raw.includes(header), "mcpack.js class header changed; update the loader in this test");
const source = raw
	.replace(/^import .*$/gm, "")
	.replace(header, "const Tool = class extends TOOL {");
const Tool = new Function("TOOL", "URL", source + "\nreturn Tool;")(class {}, URL);

function makeTool(packageDir) {
	const tool = Object.create(Tool.prototype);
	const packageURL = Tool.prototype.pathToURL.call(tool, packageDir);
	Object.assign(tool, {
		windows: false,
		slash: "/",
		modules: new Map(),
		explicitBuiltinSpecifiers: new Set(),
		importedBuiltinSpecifiers: [],
		queue: [],
		providers: {},
		providerSpecifiers: new Map(),
		globals: {},
		verbose: false,
		report() {},
		reportError() { throw new Error("unexpected reportError"); },
		throwPackageNotFoundError() { throw new Error("package not found"); },
		throwInvalidModuleSpecifierError() { throw new Error("invalid specifier"); },
		listSpecifiers(path) {
			// only the entry module imports the dependency; the dependency imports nothing
			const from = path.endsWith("main.js") ? [{ from: "./lib/Ünï.js", line: 1 }] : [];
			return { async: false, default: false, global: [], from };
		},
		ESM_RESOLVE(specifier, parentURL) {
			return new URL(specifier, parentURL).href;
		},
		LOOKUP_PACKAGE_SCOPE() {
			return packageURL;
		},
		READ_PACKAGE_JSON() {
			return { name: "pkg", main: "./main.js" };
		},
		isDirectoryOrFile(path) {
			return /\.jsx?$|\.json$/.test(path) ? 1 : -1;
		},
	});
	return { tool, packageURL };
}

test("module specifiers inside a package path with spaces and non-ASCII are decoded", () => {
	const { tool, packageURL } = makeTool("/My Projects/Жпп/app");
	const fileURL = packageURL + "/main.js";
	Tool.prototype.parseModule.call(tool, { fileURL });
	const item = tool.modules.get(new URL("./lib/Ünï.js", fileURL).href);
	assert.ok(item, "dependency module was recorded");
	assert.deepEqual(item.specifiers, ["pkg/lib/Ünï.js"]);
});

test("run() emits manifest entries under decoded specifiers for such a package", () => {
	const packageDir = "/My Projects/Жпп/app";
	const { tool } = makeTool(packageDir);
	Object.assign(tool, {
		packagePath: packageDir,
		buildPath: "/My Projects/Жпп/app/build",
		hasCreationMain: true,
		snippets: [],
		errorCount: 0,
		currentDirectory: packageDir,
		getPlatformBuiltins() { return []; },
		mapBuiltins() { return new Map(); },
		getBuiltins() { return []; },
		includeManifest() {},
		needsNetwork() { return false; },
		createDirectories() { return "/My Projects/Жпп/app/build/tmp"; },
		writeDirectoryFileString() {},
		writeFileString() {},
		then() {},
		argv: [],
	});
	Tool.prototype.run.call(tool);
	const keys = Object.keys(tool.manifest.modules).filter(key => key.startsWith("pkg/lib/"));
	assert.deepEqual(keys, ["pkg/lib/Ünï"]);
	assert.equal(tool.manifest.modules["pkg/lib/Ünï"], "/My Projects/Жпп/app/lib/Ünï.js");
});
