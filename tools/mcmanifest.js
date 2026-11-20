/*
 * Copyright (c) 2016-2026 Moddable Tech, Inc.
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

import { FILE, TOOL } from "tool";
import UncodeRanges from "unicode-ranges";
import URL from "url";

var formatNames = {
	gray16: "gray16",
	gray256: "gray256",
	rgb332: "rgb332",
	rgb565le: "rgb565le",
	rgb565be: "rgb565be",
	clut16: "clut16",
	argb4444: "argb4444",
	monochromealigned: "monochromealigned",
	argb2222: "argb2222",
	gray4: "gray4",
	x: "monochromealigned",
};

var formatValues = {
	gray16: 4,
	gray256: 5,
	rgb332: 6,
	rgb565le: 7,
	rgb565be: 8,
	clut16: 11,
	argb4444: 12,
	monochromealigned: 21,
	argb2222: 23,
	gray4: 24,
};

export class MakeFile extends FILE {
	constructor(path) {
		super(path)
	}
	echo(tool, ...strings) {
		if (tool.windows)
			this.write("\t@echo # ");
		else
			this.write("\t@echo '# ");
		for (var string of strings)
			this.write(string);
		if (tool.windows)
			this.write("\n");
		else
			this.write("'\n");
	}
	escapePathSpaces(path) {
		return path.replace(/ /g, "\\ ")
	}
	generate(tool) {
		this.generateDefinitions(tool);
		if (tool.environment?.MAKE_FRAGMENT)				// override default .mk file
			tool.fragmentPath = tool.environment.MAKE_FRAGMENT;
		if (undefined === tool.fragmentPath)
			throw new Error(`MAKE_FRAGMENT not found: unknown platform "${tool.platform}"!`);

		if (tool.platform == "zephyr") {
			var prefixPath = tool.fragmentPath + ".prefix";
			this.write(tool.readFileString(prefixPath));
		}

		for (var result of tool.pioFiles) {
			var source = result.source;
			var target = result.target;
			this.line("PIO_HEADERS += $(TMP_DIR)", tool.slash, target, ".pio.h");
		}

		if (tool.platform != "zephyr") {
			this.write(tool.readFileString(tool.fragmentPath));
		}
		this.line("");
		this.generateRules(tool)
		if (tool.platform == "zephyr") {
			if (tool.debug && ("app" === tool.xsbugLaunch)) {
				let start_xsbug_command;
				if (tool.currentPlatform === "mac")
					start_xsbug_command = `open --env XSBUG_PROJECT=${tool.mainPath} -a ${tool.buildPath}/bin/mac/release/xsbug.app -g `;
				else if (tool.currentPlatform == "win")
					start_xsbug_command = "echo start xsbug";
//				start_xsbug_command = 'tasklist /nh /fi "imagename eq xsbug.exe" | find /i "xsbug.exe" > nul || (start ${NATIVE_XSBUG})';
//				start_xsbug_command = `cmd.exe /C xsbug`;
//				start_xsbug_command = `${tool.buildPath}/devices/zephyr/config/win_start_xsbug`;
				else         // lin
					start_xsbug_command = `env XSBUG_PROJECT=${tool.mainPath} ${tool.buildPath}/devices/zephyr/config/lin_start_xsbug`;

				this.line("execute_process(");
				this.line(`  COMMAND ${start_xsbug_command}`);
				this.line(")");
			}

			var suffixPath = tool.fragmentPath + ".suffix";
			this.write(tool.readFileString(suffixPath));
			this.line("");
		}
		this.close();
	}
	generateDataDefinitions(tool) {
		if (tool.platform == "zephyr") {
			for (var result of tool.dataFiles) {
				this.write("list(APPEND mDATA ${DATA_DIR}");
				this.write("/");
				this.write(result.target);
				this.line(")");
			}
			tool.nodeRedExtracts?.forEach((source, target) => {
				this.write("list(APPEND mDATA ${DATA_DIR}");
				this.write("/");
				this.write(target);
				this.line(")");
			});
		}
		else {
			this.write("DATA =");
			for (var result of tool.dataFiles) {
				this.write("\\\n\t$(DATA_DIR)");
				this.write(tool.slash);
				this.write(result.target);
			}
			tool.nodeRedExtracts?.forEach((source, target) => {
				this.write("\\\n\t$(DATA_DIR)");
				this.write(tool.slash);
				this.write(target);
			});
		}
		this.line("");
		this.line("");
	}
	generateDataRules(tool) {
		for (var result of tool.dataFiles) {
			var source = result.source;
			var target = result.target;
			if (tool.platform == "zephyr") {
				var output = "${DATA_DIR}/" + target;
				//@@
				this.line("add_custom_command(");
				this.line("\tOUTPUT " + output);
				this.line("\tCOMMAND ${CMAKE_COMMAND} -E copy " + source + " " + output )
				this.line("\tDEPENDS " + source);
				this.line("\tVERBATIM)");
				this.line("");
			}
			else {
				this.line("$(DATA_DIR)", tool.slash, target, ": ", source);
				this.echo(tool, "copy ", target);
				if (tool.windows)
					this.line("\tcopy /Y $** $@");
				else
					this.line("\tcp $< $@");
			}
		}
		tool.nodeRedExtracts?.forEach((source, target) => {
			if (tool.platform == "zephyr") {
				this.line("add_custom_command(");
				this.line("\tOUTPUT ${DATA_DIR}/" + target);
				this.line(`\tCOMMAND nodered2mcu -e ${target} -o \${DATA_DIR} ${source}`);
				this.line("\tDEPENDS " + source);
				this.line("\tVERBATIM)");
				this.line("");
			}
			else {
				this.line("$(DATA_DIR)", tool.slash, target, ": ", source);
				this.echo(tool, "extract from Node-RED ", target);
				this.line(`\tnodered2mcu -e ${target} -o $(@D) ${source}`);
			}
		});
		this.line("");
	}
	checkConfigSymbols(tool, sdkconfig, outputConfigDirectory) {
		let path = outputConfigDirectory + tool.slash + "build" + tool.slash + "config" + tool.slash + "sdkconfig.json";
		if (1 != tool.isDirectoryOrFile(path))
			return;
		let symbols;
		try {
			symbols = JSON.parse(tool.readFileString(path));
		}
		catch {
			return;
		}
		let unknown = [];
		sdkconfig.split(/[\r\n]+/).forEach(line => {
			let match = /^CONFIG_([A-Za-z0-9_]+)=/.exec(line);
			if (match && !(match[1] in symbols))
				unknown.push(match[1]);
		});
		if (!unknown.length)
			return;
		const prefixes = new Set;
		for (let name in symbols) {
			let parts = name.split("_");
			if (parts.length > 2)
				prefixes.add(parts[0] + "_" + parts[1]);
		}
		const renames = this.readConfigRenames(tool);
		unknown.forEach(name => {
			let to = renames["CONFIG_" + name];
			let parts = name.split("_");
			if (!to && !((parts.length > 2) && prefixes.has(parts[0] + "_" + parts[1])))
				return;
			tool.reportWarning(null, 0, `sdkconfig: ESP-IDF does not define CONFIG_${name}${to ? ` (renamed to ${to})` : ""} - the setting has no effect`);
		});
	}
	readConfigRenames(tool) {
		const renames = {};
		const idf = tool.getenv("IDF_PATH");
		if (!idf)
			return renames;
		const read = path => {
			if (1 != tool.isDirectoryOrFile(path))
				return;
			tool.readFileString(path).split(/[\r\n]+/).forEach(line => {
				let parts = line.trim().split(/\s+/);
				if ((2 == parts.length) && parts[0].startsWith("CONFIG_") && !parts[0].startsWith("#"))
					renames[parts[0]] = parts[1];
			});
		};
		read(idf + tool.slash + "sdkconfig.rename");
		let components = idf + tool.slash + "components";
		if (-1 == tool.isDirectoryOrFile(components)) {
			tool.enumerateDirectory(components).forEach(name => {
				if (!name.startsWith("."))
					read(components + tool.slash + name + tool.slash + "sdkconfig.rename");
			});
		}
		return renames;
	}
	setConfigOption(sdkconfig, option) {
		let name = option.name;
		let value = option.value;
		let index = sdkconfig.indexOf(name);
		let changed = false;
		if (-1 != index) {
			++index;
			if ("n" == value) {
				if ("y" == sdkconfig.charAt(index + name.length)) {
					sdkconfig = sdkconfig.replace(new RegExp(name + ".*"), name + "=");
					changed = true;
				}
			}
			else {
				if (value != sdkconfig.charAt(index + name.length)) {
					sdkconfig = sdkconfig.replace(new RegExp(name + ".*"), name + "=" + value);
					changed = true;
				}
			}
		}
		return { sdkconfig, changed };
	}
	generateConfigurationRules(tool) {
		if ("esp32" !== tool.platform)
			return;

		if (!tool.environment.SDKCONFIGPATH)
			return;		// mcrun

		const ESP32_SUBCLASS = tool.environment.ESP32_SUBCLASS ?? "esp32";
		const baseConfigDirectory = tool.buildPath + tool.slash + "devices" + tool.slash + "esp32" + tool.slash + "xsProj-" + ESP32_SUBCLASS;
		const outputConfigDirectory = tool.outputPath + tool.slash + "tmp" + tool.slash + "esp32" + tool.slash + (tool.subplatform ?? "") + tool.slash + (tool.debug ? "debug" : (tool.instrument ? "instrument" : "release")) + tool.slash + tool.environment.NAME + tool.slash + "xsProj-" + ESP32_SUBCLASS;
		tool.createDirectory(outputConfigDirectory);

		let PARTITIONS_FILE = tool.environment.PARTITIONS_FILE ?? tool.environment.PARTITIONS_FILE_FOR_TARGET;
		if (!PARTITIONS_FILE) {
			const PROJ_DIR_TEMPLATE = `${tool.buildPath}/devices/esp32/xsProj-${tool.environment.ESP32_SUBCLASS}`;
			PARTITIONS_FILE = `${PROJ_DIR_TEMPLATE}/partitions.csv`
		}
		let partitions = tool.readFileString(PARTITIONS_FILE);

		const usesMods = tool.defines.xs?.mods || tool.defines.XS_MODS;
		const wantsTest = tool.defines.xs?.test || tool.defines.XS_TEST
		const wantsOTA = tool.defines.ota?.autosplit;
		const wantsStorage = tool.defines.file?.partition;

		if (wantsOTA || usesMods || wantsStorage || wantsTest) {
			let factoryLine, hasOTA, hasMod, hasStorage, storagePartition = wantsStorage?.slice(1);

			function parse(value) {
				if (value.startsWith("0x"))
					return parseInt(value, 16);
				if (value.endsWith("K"))
					return parseInt(value) * 1024;
				if (value.endsWith("M"))
					return parseInt(value) * 1024 * 1024;
				return parseInt(value);
			}

			partitions = partitions.split("\n");
			for (let i = 0; i < partitions.length; i++) {
				let line = partitions[i].trim();
				if (!line || line.startsWith("#")) continue;
				
				line = line.split(",").map(item => item.trim());
				if ("app" === line[1]) {
					const kind = line[2].toLowerCase();
					if (kind.startsWith("ota"))
						hasOTA = true;
					else if ("factory" === kind)
						factoryLine = i;
				}
				else if (("xs" === line[0]) && (("data" === line[1]) || (64 === parse(line[1]))))
					hasMod = true;
				else if ((storagePartition === line[0]) && ("data" === line[1]))
					hasStorage = true;
			}

			if (undefined !== factoryLine) {
				const OTADATA_SIZE = 0x2000;
				const MODS_SIZE = 0x40000;
				const STORAGE_SIZE = tool.defines.file?.fat32 ? 0x90000 : 0x10000;		// FAT with wear levelling needs a much larger minimum partition than SPIFFS or littlefs
				const TEST_SIZE = 0x10000;
				let line = partitions[factoryLine].split(",").map(item => item.trim());
				let size = parse(line[4]);

				if (!hasOTA && wantsOTA)
					size -= OTADATA_SIZE;	// space for ota_data
				if (!hasMod && usesMods)
					size -= MODS_SIZE;		// space for mods
				if (!hasStorage && wantsStorage)
					size -= STORAGE_SIZE;	// space for files
				if (wantsTest)
					size -= TEST_SIZE;		// scratch space for flash unit tests

				if (!hasOTA && wantsOTA) {
					const size1 = Math.idiv(size >> 1, 0x10000) * 0x10000;		// "Partitions of type app have to be placed at offsets aligned to 0x10000"
					const size2 = size - size1;
		
					partitions[factoryLine] =
`ota_0, app, ota_0, ${line[3]}, 0x${size1.toString(16).toUpperCase()},
ota_1, app, ota_1, , 0x${size2.toString(16).toUpperCase()},
otadata, data, ota, , ${OTADATA_SIZE},`;
					tool.report(`mcconfig: ESP32 factory app partition divided into OTA partitions of size 0x${size1.toString(16)} and 0x${size2.toString(16)}`)
				}
				else
					partitions[factoryLine] = `factory, app, factory, , 0x${size.toString(16)}`;
				if (!hasMod && usesMods) {
					partitions[factoryLine] += "\n" + `xs, 0x40, 1, , 0x${MODS_SIZE.toString(16)}`,
					tool.report(`mcconfig: mod partition of size 0x${MODS_SIZE.toString(16)} created from factory app partition`)
				}
				if (!hasStorage && wantsStorage) {
					partitions[factoryLine] += "\n" + `storage, data, spiffs, , 0x${STORAGE_SIZE.toString(16)},`,
					tool.report(`mcconfig: file storage partition of size 0x${STORAGE_SIZE.toString(16)} created from factory app partition`)
				}
				if (wantsTest) {
					partitions[factoryLine] += "\n" + `xs_test, data, 1, , 0x${TEST_SIZE.toString(16)},`,
					tool.report(`mcconfig: xs_test partition of size 0x${TEST_SIZE.toString(16)} created from factory app partition`)
				}
			}
			partitions = partitions.join("\n");
		}
		let buildPartitionsFile = outputConfigDirectory + tool.slash + "partitions.csv";
		tool.setenv("PARTITIONS_FILE", buildPartitionsFile);
		this.line("PARTITIONS_FILE = ", buildPartitionsFile);
		
		if (1 === tool.isDirectoryOrFile(buildPartitionsFile)) {
			if (partitions === tool.readFileString(buildPartitionsFile))
				partitions = undefined;		// hasn't changed, so don't write
		}
		if (partitions)
			tool.writeFileString(buildPartitionsFile, partitions);
		
		// Read base debug build sdkconfig.defaults file
		let mergedConfig = [];
		let regex = /[\r\n]+/gm;
			
		let baseConfigFile = baseConfigDirectory + tool.slash + "sdkconfig.defaults";
		let baseConfig = tool.readFileString(baseConfigFile);
		let baseConfigLength = baseConfig.length;

		tool.setenv("CONFIGDIR", outputConfigDirectory);
		this.line("CONFIGDIR = ", outputConfigDirectory);

		// For release builds merge base sdkconfig.defaults.release file
		if (tool.debug === false) {
			let releaseBaseConfigFile = baseConfigFile + ".release";
			let entries = tool.readFileString(releaseBaseConfigFile);
			mergedConfig = entries.split(regex);

			// For instrumented release builds merge base "sdkconfig.inst" file
			if (tool.instrument === true) {
				let instConfigFile = baseConfigDirectory + tool.slash + "sdkconfig.inst";
				let instConfig = tool.readFileString(instConfigFile);
				mergedConfig = mergedConfig.concat(instConfig.split(regex));
			}
		}

		for (let name in tool.manifest.esp32Config)
			mergedConfig.push(name + "=" + tool.manifest.esp32Config[name]);

		// Merge any application sdkconfig files
		if (tool.environment.SDKCONFIGPATH != baseConfigDirectory) {
			let appConfigFile = tool.environment.SDKCONFIGPATH + tool.slash + "sdkconfig.defaults";
			if (1 == tool.isDirectoryOrFile(appConfigFile)) {
				let entries = tool.readFileString(appConfigFile);
				mergedConfig = mergedConfig.concat(entries.split(regex));
			}
			
			if ((false === tool.debug) && (1 == tool.isDirectoryOrFile(appConfigFile + ".release"))) {
				let entries = tool.readFileString(appConfigFile + ".release");
				mergedConfig = mergedConfig.concat(entries.split(regex));
			}
				
			if (tool.debug === false && tool.instrument === true) {
				appConfigFile = tool.environment.SDKCONFIGPATH + tool.slash + "sdkconfig.inst";
				if (1 == tool.isDirectoryOrFile(appConfigFile)) {
					let entries = tool.readFileString(appConfigFile);
					mergedConfig = mergedConfig.concat(entries.split(regex));
				}
			}
		}
		
		let port = tool.getenv("UPLOAD_PORT");
		if (port) {
			if (port.charAt(0) != '"')
				port = `"${port}"`;
			mergedConfig.push("CONFIG_ESPTOOLPY_PORT=" + port);
		}

		// Merge differences
		let appended = false;
		mergedConfig.forEach(option => {
			if (option.length && ('#' != option.charAt(0))) {
				let parts = option.split('=');
				let name = parts[0];
				let value = parts[1];
				let start = baseConfig.indexOf(name + "=");
				if (-1 != start) {
					start += name.length + 1;
					let end = start;
					let c = baseConfig.charAt(end);
					while (c != '\n' && c != '\r') {
						if (++end >= baseConfigLength)
							break;
						c = baseConfig.charAt(end);
					}
					let original = baseConfig.slice(start, end);
					if (original != value) {
						if ("n" == value)
							value = "";
						baseConfig = baseConfig.replace(new RegExp(name + "=.*"), name + "=" + value);
					}
				}
				else {
					if (!appended) {
						baseConfig += "\n";
						appended = true;
					}
					baseConfig += name + "=" + value + "\n";
				}
			}
		});

		// Write the result, if it has changed
		let buildConfigFile = outputConfigDirectory + tool.slash + "sdkconfig.mc";
		tool.setenv("SDKCONFIG_FILE", buildConfigFile);
		this.line("SDKCONFIG_FILE=", buildConfigFile);
		if (tool.isDirectoryOrFile(buildConfigFile) == 1){
			const oldConfig = tool.readFileString(buildConfigFile);
			if (oldConfig != baseConfig)
				tool.writeFileString(buildConfigFile, baseConfig);
		}
		else
			tool.writeFileString(buildConfigFile, baseConfig);

	}
	generateBLEDefinitions(tool) {
		if (tool.platform == "zephyr") {
			//@@ zephyr
			this.line("# need to implement generateBLEDefinitions");
		}
		else {
			this.write("BLE =");
			this.write("\\\n\t$(TMP_DIR)");
			this.write(tool.slash);
			this.write("mc.bleservices");
			this.line("");
		}
		this.line("");
	}
	generateBLERules(tool) {
		if (tool.platform == "zephyr") {
			//@@ zephyr
			this.line("# need to implement generateBLERules");
			return;
		}
		let defines = tool.defines;
		let client = false;
		let server = false;
		let nimble = false;
		if (defines && ("ble" in defines)) {
			if ("server" in defines.ble && true == defines.ble.server)
				server = true;
			if ("client" in defines.ble && true == defines.ble.client)
				client = true;
			nimble = ("esp32" == tool.platform);		// Bluedroid is legacy; esp32 builds use NimBLE
		}
		this.write("$(TMP_DIR)");
		this.write(tool.slash);
		this.write("mc.bleservices:");
		for (var result of tool.bleServicesFiles)
			this.write(` ${result.source}`);
		this.line("");
		if (tool.bleServicesFiles.length) {
			let platform = (nimble ? 'nimble' : tool.platform);
			this.echo(tool, "bles2gatt bleservices");
			if (server) {
				if (tool.windows)
					this.line(`\ttype nul >> ${tool.moddablePath}/modules/network/ble/${platform}/modBLEServer.c`);
				else
					this.line(`\ttouch ${tool.moddablePath}/modules/network/ble/${platform}/modBLEServer.c`);
			}
			if (client) {
				if (tool.windows)
					this.line(`\ttype nul >> ${tool.moddablePath}/modules/network/ble/${platform}/modBLEClient.c`);
				else
					this.line(`\ttouch ${tool.moddablePath}/modules/network/ble/${platform}/modBLEClient.c`);
			}
		}
		this.write("\tbles2gatt");
		if (tool.bleServicesFiles.length)
			this.write(tool.windows ? " $**" : " $^");
		if (client)
			this.write(" -c");
		if (server)
			this.write(" -v");
		if (nimble)
			this.write(" -n");
		if ("esp32" == tool.platform) {
			let sdkconfigFile = tool.getenv("SDKCONFIG_FILE");
			this.write(" -s ");
			this.write(sdkconfigFile);
			if (tool.windows) {
				let idfBuildDir = tool.outputPath + "\\tmp\\" + tool.platform + "\\" + tool.subplatform + "\\" + (tool.debug ? "debug\\idf" : "release\\idf");
				let idfBuildDirMinGW = idfBuildDir.replace(/\\/g, "/");
				tool.setenv("IDF_BUILD_DIR_MINGW", idfBuildDirMinGW);
				if (sdkconfigFile  !== undefined){
					let sdkconfigFileMinGW = sdkconfigFile.replace(/\\/g, "/");
					tool.setenv("SDKCONFIG_FILE_MINGW", sdkconfigFileMinGW);
				}
				let binDirMinGW = tool.binPath.replace(/\\/g, "/");
				tool.setenv("BIN_DIR_MINGW", binDirMinGW);
			}
		}
		this.write(" -o $(TMP_DIR)");
		this.line("");
		this.line("");
	}
	generateDefinitions(tool) {
		this.line('# WARNING: This file is automatically generated. Do not edit. #');
		if (tool.platform == "zephyr") {
			if (tool.debug) {
				this.line("set(DEBUG 1)");
				this.line("list(APPEND mFLAGS \"-DmxDebug=1\")");
			}
			if (tool.debug || tool.instrument) {
				this.line("set(INSTRUMENT 1)");
				this.line("list(APPEND mFLAGS \"-DMODINSTRUMENTATION=1\")");
				this.line("list(APPEND mFLAGS \"-DmxInstrument=1\")");
			}
			if (tool.verbose)
				this.line("set(VERBOSE 1)");
			for (var result in tool.environment)
				this.line("set(", result, " ", tool.environment[result].replace(/ /g, "\\ "), ")");
			this.line("");

			this.line("set(BIN_DIR ", tool.binPath, ")");
			this.line("set(BUILD_DIR ", tool.buildPath, ")");
			this.line("set(DATA_DIR ", tool.dataPath, ")");
			this.line("set(MAIN_DIR ", tool.mainPath, ")");
			this.line("set(MODULES_DIR ", tool.modulesPath, ")");
			this.line("set(RESOURCES_DIR ", tool.resourcesPath, ")");
			this.line("set(TMP_DIR ", tool.tmpPath, ")");
			this.line("set(LIB_DIR ", tool.libPath, ")");
			this.line("set(XS_DIR ", tool.xsPath, ")");
			this.line("set(XSBUG_HOST ", tool.xsbug?.host ?? "localhost", ")");
			this.line("set(XSBUG_PORT ", tool.xsbug?.port ?? 5002, ")");
			if (tool.debug) {
				if ("default" === tool.xsbugLaunch) {
					if ("vscode" === tool.getenv("TERM_PROGRAM"))
						tool.xsbugLaunch = "none";
					else
						tool.xsbugLaunch = "app";
				}
				this.line("set(XSBUG_LAUNCH ", tool.xsbugLaunch, ")");
				if ("log" === tool.xsbugLaunch)
					this.line("set(XSBUG_LOG 1)");
			}
		}
		else {
			if (tool.debug)
				this.line("DEBUG = 1");
			if (tool.debug || tool.instrument)
				this.line("INSTRUMENT = 1");
			if (tool.verbose)
				this.line("VERBOSE = 1");
			for (var result in tool.environment) {
				if (result == "C_FLAGS")
					this.line(`${result} = ${tool.environment[result]}`);
				else
					this.line(result, " = ", tool.environment[result].replace(/ /g, "\\ "));
			}
			this.line("");
	
			this.line("BIN_DIR = ", tool.binPath);
			this.line("BUILD_DIR = ", tool.buildPath);
			this.line("DATA_DIR = ", tool.dataPath);
			this.line("MAIN_DIR = ", tool.mainPath);
			this.line("MODULES_DIR = ", tool.modulesPath);
			this.line("RESOURCES_DIR = ", tool.resourcesPath);
			this.line("TMP_DIR = ", tool.tmpPath);
			this.line("LIB_DIR = ", tool.libPath);
			this.line("XS_DIR = ", tool.xsPath);
			this.line("XSBUG_HOST = ", tool.xsbug?.host ?? "localhost");
			this.line("XSBUG_PORT = ", tool.xsbug?.port ?? 5002);
			if (tool.debug) {
				if ("default" === tool.xsbugLaunch) {
					if ("vscode" === tool.getenv("TERM_PROGRAM"))
						tool.xsbugLaunch = "none";
					else
						tool.xsbugLaunch = "app";
				}
				this.line("XSBUG_LAUNCH = ", tool.xsbugLaunch);
				if ("log" === tool.xsbugLaunch)
					this.line("XSBUG_LOG = 1");
			}
		}
			
		this.line("");

		const ESP32_SUBCLASS = tool.environment.ESP32_SUBCLASS ?? "esp32";
		tool.outputConfigDirectory = tool.outputPath + tool.slash + "tmp" + tool.slash + "esp32" + tool.slash + (tool.subplatform ?? "") + tool.slash + (tool.debug ? "debug" : (tool.instrument ? "instrument" : "release")) + tool.slash + tool.environment.NAME; //  + tool.slash + "xsProj-" + ESP32_SUBCLASS;

		this.generateManifestDefinitions(tool);
		this.generateModulesDefinitions(tool);
		this.generateObjectsDefinitions(tool);
		this.generateDataDefinitions(tool);
		this.generateBLEDefinitions(tool);
		this.generateResourcesDefinitions(tool);
		this.generateDependenciesDefinitions(tool);
	}
	generateManifestDefinitions(tool) {
		this.write("MANIFEST =");
		for (var result in tool.manifests.already) {
			this.write(" \\\n\t");
			this.write(result);
		}
		this.line("");
		this.line("");
	}
	generateModulesDefinitions(tool) {
		this.write("MODULES =");
		for (var result of tool.nodered2mcuFiles) {
			this.write("\\\n\t$(MODULES_DIR)");
			this.write(tool.slash);
			this.write(result.target + ".xsb");
		}
		for (var result of tool.cdvFiles) {
			this.write("\\\n\t$(MODULES_DIR)");
			this.write(tool.slash);
			this.write(result.target + ".xsb");
		}
		for (var result of tool.jsFiles) {
			this.write("\\\n\t$(MODULES_DIR)");
			this.write(tool.slash);
			this.write(result.target);
		}
		for (var result of tool.tsFiles) {
			this.write("\\\n\t$(MODULES_DIR)");
			this.write(tool.slash);
			this.write(result.target);
		}
		this.line("");
		this.line("");
	}
	generateModulesRules(tool) {
		const generatedTS = [];

		for (let result of tool.nodered2mcuFiles) {
			let source = result.source;
			let target = result.target;
			const extension = ".js";
			if (tool.platform == "zephyr") {
				var output = "${MODULES_DIR}/" + target + extension;

				this.line(`cmake_path(CONVERT ${source} TO_NATIVE_PATH_LIST the_source NORMALIZE)`);
				this.line(`cmake_path(CONVERT ${output} TO_NATIVE_PATH_LIST the_output NORMALIZE)`);
				this.line(`cmake_path(GET the_output PARENT_PATH the_output)`);		// nodered2mcu -o takes a directory
				this.line("add_custom_command(");
				this.line("\tOUTPUT " + output);
				this.line("\tCOMMAND nodered2mcu ${the_source} -o ${the_output}");
				this.line("\tDEPENDS " + source);
				this.line("\tVERBATIM)");
	
				tool.jsFiles.push({
					source: tool.modulesPath + "/" + target + extension,
					target: target + ".xsb"
				});
			}
			else {
				const output = "$(MODULES_DIR)" + tool.slash + target + extension;
				this.line(output, ": ", source);
				this.echo(tool, "nodered2mcu ", target);
				this.line("\tnodered2mcu ", source, " -o $(@D)");
	
				tool.jsFiles.push({
					source: tool.modulesPath + tool.slash + target + extension,
					target: target + ".xsb"
				});
			}
		}

		for (let result of tool.cdvFiles) {
			let source = result.source;
			let target = result.target;
			const extension = ("typescript" === result.query?.language) ? ".ts" : ".js";
			let pragmas = "";
			for (const name in result.query)
				pragmas += " " + "-p " + name + "=" + result.query[name];

			if (tool.platform == "zephyr") {
				const output = tool.modulesPath + "/" + target + extension;
				this.line(`cmake_path(CONVERT ${source} TO_NATIVE_PATH_LIST the_source)`);
				this.line(`cmake_path(CONVERT ${tool.modulesPath} TO_NATIVE_PATH_LIST the_output)`);
				this.line("add_custom_command(");
				this.line("\tOUTPUT " + output);
				this.line("\tCOMMAND cdv ${the_source} -o ${the_output} -n " + target + pragmas);
				this.line("\tDEPENDS " + source);
				this.line("\tVERBATIM)");
	
				if (".js" === extension) {
					tool.jsFiles.push({
						source: tool.modulesPath + "/" + target + extension,
						target: target + ".xsb"
					});
				}
				else {
					tool.tsFiles.push({
						source: tool.modulesPath + "/" + target + extension,
						target: target + ".xsb"
					});
					generatedTS.push(output);
				}
			}
			else {
				const output = tool.modulesPath + tool.slash + target + extension;
				this.line(output, ": ", source);
				this.echo(tool, "cdv ", target);
				this.line("\tcdv ", source, " -o $(@D)", " -n ", target, pragmas);

				if (".js" === extension) {
					tool.jsFiles.push({
						source: tool.modulesPath + tool.slash + target + extension,
						target: target + ".xsb"
					});
				}
				else {
					tool.tsFiles.push({
						source: tool.modulesPath + tool.slash + target + extension,
						target: target + ".xsb"
					});
					generatedTS.push(output);
				}
			}
		}

		for (var result of tool.jsFiles) {
			var source = result.source;
			// var sourceParts = tool.splitPath(source);
			var target = result.target;
			var targetParts = tool.splitPath(target);
			var options = "";
			if (result.commonjs)
				options += " -p";
			if (tool.debug)
				options += " -d";
			if (tool.nativeCode)
				options += " -c";
			const check = (TSConfigFile.filter(tool, [{source}])).length;
			const typeCheck = tool.typeCheck && check;
			const lintCheck = tool.lintCheck && check;

			if (tool.platform == "zephyr") {
				source = source.replaceAll("#", tool.escapedHash);
				const sourceDir = source.slice(0, source.lastIndexOf(tool.slash));
				const fileName = source.split(tool.slash).at(-1);
				var output = "${MODULES_DIR}" + tool.slash + target.replaceAll("#", tool.escapedHash);
				var outputPath = output.slice(0, output.lastIndexOf(tool.slash));
				this.line(`cmake_path(CONVERT "${source}" TO_NATIVE_PATH_LIST the_source)`);
				this.line(`cmake_path(CONVERT "${sourceDir}" TO_NATIVE_PATH_LIST the_source_dir)`);
				this.line(`cmake_path(CONVERT "${outputPath}" TO_NATIVE_PATH_LIST the_output)`);
				if (lintCheck)
					this.line('cmake_path(CONVERT "${MODDABLE}/eslint.config.mjs" TO_NATIVE_PATH_LIST lint_path)');
				this.line("add_custom_command(");
				this.line("\tOUTPUT " + output);
				if (lintCheck) 
					this.line("\tCOMMAND eslint " + fileName + " --config ${lint_path}");
				this.line("\tCOMMAND xsc ${the_source}" + options + " -e -o ${the_output} -r " + targetParts.name.replaceAll("#", tool.escapedHash));
				this.line("\tDEPENDS " + source + (typeCheck ? " ${TYPECHECK_FILE}" : ""));
				this.line(`\tWORKING_DIRECTORY ${sourceDir}`);
				this.line("\tVERBATIM)");
				this.line("");
			}
			else {
				this.line("$(MODULES_DIR)", tool.slash, target.replaceAll("#", tool.escapedHash), ": ", this.escapePathSpaces(source.replaceAll("#", tool.escapedHash)), typeCheck ? " $(MODULES_DIR)" + tool.slash + ".typeCheck" : "");
				if (lintCheck) {
					const sourceDir = source.slice(0, source.lastIndexOf(tool.slash));
					const fileName = source.split(tool.slash).at(-1);
					this.echo(tool, `eslint ${fileName}`);
					this.line(`\tcd "${sourceDir}" && eslint ${fileName} --config $(MODDABLE)/eslint.config.mjs`);
				}
				this.echo(tool, "xsc ", target);
				this.line("\txsc ", this.escapePathSpaces(source), options, " -e -o $(@D) -r ", targetParts.name.replaceAll("#", "\\#"));
			}
		}
		this.line("");
		
		if (tool.typeCheck) {
			const sources = TSConfigFile.filter(tool, tool.jsFiles);
			if ("zephyr" === tool.platform) {
				this.line("set(JAVASCRIPT_SOURCE_FILES");
				sources.map(file => file.source.replaceAll("#", tool.escapedHash)).forEach(source => this.line("\t", source));
				this.line(")");
			}
			else {
				this.line();
				this.line("$(MODULES_DIR)", tool.slash, ".typeCheck: " + sources.map(item => this.escapePathSpaces(item.source)).join(" "));
				this.echo(tool, "tsc ", "tsconfig-js.json", " (typeCheck JavaScript)");
				if (tool.windows) {
					this.line(`\t${tool.typescript.compiler} -p $(MODULES_DIR)${tool.slash}tsconfig-js.json || ( echo "# typescript compile failure" && exit 1 ) `);
					this.line(`\ttype nul >> $(MODULES_DIR)${tool.slash}.typeCheck`);
				}
				else {
					this.write(`\t${tool.typescript.compiler} -p $(MODULES_DIR)${tool.slash}tsconfig-js.json ; if [ $$? -ne 0 ]; then echo "# typescript compile failure" && exit 1; else `);
					this.write(`touch $(MODULES_DIR)${tool.slash}.typeCheck`);
					this.line("; fi");
				}
				this.line("");
			}
		}

		if (tool.tsFiles.length) {
			if (tool.platform === "zephyr") {
				generatedTS.push("${TMP_DIR}/mc.devicetree.d.ts");

				for (const result of tool.tsFiles) {
					let source = result.source;
					const target = result.target;
					const targetParts = tool.splitPath(target);
					const lastSlash = target.lastIndexOf(tool.slash);
					const targetDir = lastSlash >= 0 ? target.slice(0, lastSlash) : "";
					const sourceParts = tool.splitPath(source);
					const targetNoExt = target.slice(0, -4);
					const sourceNoExt = tool.windows ? source.slice(3, -3) : source.slice(0, -3);
					const temporary = tool.slash + "tsc" + tool.slash + targetNoExt + sourceNoExt + ".js";

					let options = "";
					if (result.commonjs)
						options += " -p";
					if (tool.debug)
						options += " -d";
					if (tool.nativeCode)
						options += " -c";

					source = source.replaceAll("#", tool.escapedHash);

					const sourceDir = source.slice(0, source.lastIndexOf(tool.slash));
					const fileName = source.split(tool.slash).at(-1);
					this.line("list(APPEND TYPESCRIPT_SOURCE_FILES");
					this.line("\t" + source);
					this.line(")");

					this.line("list(APPEND TYPESCRIPT_CONVERTED_FILES");
					this.line("\t${TMP_DIR}", temporary);
					this.line(")");

					const targetName = lastSlash >= 0 ? target.slice(lastSlash + tool.slash.length, -4) : target.slice(0, -4);
					const tsconfigRelative = (targetDir ? targetDir + tool.slash : "") + targetName + "-tsconfig.json";
					this.line("list(APPEND TYPESCRIPT_TSCONFIG_FILES");
					this.line('\t"${MODULES_DIR}/', tsconfigRelative, '"');
					this.line(")");

					this.line('cmake_path(CONVERT "${TMP_DIR}', temporary, '" TO_NATIVE_PATH_LIST the_source)');
					var output = "${MODULES_DIR}" + tool.slash + target.replaceAll("#", tool.escapedHash);
					var outputPath = output.slice(0, output.lastIndexOf(tool.slash));
					this.line(`cmake_path(CONVERT "${outputPath}" TO_NATIVE_PATH_LIST the_output)`);
					this.line("add_custom_command(");
					this.line("\tOUTPUT ", output.slice(0,-4), ".xsb");
					if (tool.lintCheck)
						this.line(`\tCOMMAND eslint ${fileName} --config ${NATIVE_MODDABLE}" + tool.slash + eslint.config.mjs`);
					this.line("\tCOMMAND xsc ${the_source} ", options, " -e -o ${the_output} -r ", targetParts.name.replaceAll("#", tool.escapedHash));
					this.line("\tDEPENDS ${TMP_DIR}", temporary);
					this.line(`\tWORKING_DIRECTORY ${sourceDir}`);
					this.line("\tVERBATIM");
					this.line(")");
					this.line("");
				}
			}
			else {
				for (var result of tool.tsFiles) {
					var source = result.source;
					var target = result.target;
					var targetParts = tool.splitPath(target);
					var lastSlash = target.lastIndexOf(tool.slash);
					var targetDir = lastSlash >= 0 ? target.slice(0, lastSlash) : "";
					var sourceParts = tool.splitPath(source);
					var targetNoExt = target.slice(0, -4);
					var sourceNoExt = tool.windows ? source.slice(2, -3) : source.slice(0, -3);
					var temporary = tool.slash + "tsc" + tool.slash + targetNoExt + sourceNoExt + ".js";
					this.line("$(MODULES_DIR)", tool.slash, target.replaceAll("#", tool.escapedHash), ": $(TMP_DIR)", temporary.replaceAll("#", tool.escapedHash));

					if (tool.lintCheck) {
						const sourceDir = source.slice(0, source.lastIndexOf(tool.slash));
						const fileName = source.split(tool.slash).at(-1);
						this.echo(tool, `eslint ${fileName}`);
						this.line(`\tcd "${sourceDir}" && eslint ${fileName} --config $(MODDABLE)/eslint.config.mjs`);
					}
					this.echo(tool, "xsc ", target);
					var options = "";
					if (result.commonjs)
						options += " -p";
					if (tool.debug)
						options += " -d";
					if (tool.nativeCode)
						options += " -c";
					this.line("\txsc $(TMP_DIR)", temporary, options, " -e -o $(@D) -r ", targetParts.name.replaceAll("#", "\\#"));

					var targetName = lastSlash >= 0 ? target.slice(lastSlash + tool.slash.length, -4) : target.slice(0, -4);
					var tsconfigRelative = (targetDir ? targetDir + tool.slash : "") + targetName + "-tsconfig.json";

					this.line();
					this.line("$(TMP_DIR)", temporary.replaceAll("#", tool.escapedHash), " : ", this.escapePathSpaces(source.replaceAll("#", tool.escapedHash)), " $(MODULES_DIR)", tool.slash, "tsconfig-base.json ", generatedTS.join(" "));
					this.echo(tool, "tsc ", sourceParts.name, ".ts");
					if (tool.windows)
						this.line(`\t${tool.typescript.compiler} -p $(MODULES_DIR)${tool.slash}${tsconfigRelative} || ( echo "# typescript compile failure" && exit 1 ) `);
					else
						this.line(`\t${tool.typescript.compiler} -p $(MODULES_DIR)${tool.slash}${tsconfigRelative} ; if [ $$? -ne 0 ]; then echo "# typescript compile failure" && exit 1; fi`);
					this.line("");
				}
			}
		}

		for (var result of tool.pioFiles) {
			var source = result.source;
			var target = result.target;
			this.line("$(TMP_DIR)", tool.slash, target, ".pio.h: ", source);
			this.echo(tool, "pioasm ", target);
			this.line("\t$(PIOASM) -o c-sdk $< $@");
			this.line("");
		}
		//@@MDK zephyr?
	}
	generateObjectsDefinitions(tool) {
	}
	generateObjectsRules(tool) {
	}
	generateResourcesDefinitions(tool) {
		if (tool.platform == "zephyr") {
			this.line("list(APPEND mRESOURCES ${STRINGS})");
			for (var result of tool.resourcesFiles) {
				this.write("list(APPEND mRESOURCES ${RESOURCES_DIR}");
				this.write("/");
				this.write(result.target);
				this.line(")");
			}
			for (var result of tool.bmpColorFiles) {
				this.write("list(APPEND mRESOURCES ${RESOURCES_DIR}");
				this.write("/");
				this.write(result.target);
				this.line(")");
			}
			for (var result of tool.bmpAlphaFiles) {
				this.write("list(APPEND mRESOURCES ${RESOURCES_DIR}");
				this.write("/");
				this.write(result.target);
				this.line(")");
			}
			for (var result of tool.bmpFontFiles) {
				this.write("list(APPEND mRESOURCES ${RESOURCES_DIR}");
				this.write("/");
				this.write(result.target);
				this.line(")");
			}
			for (var result of tool.bmpMaskFiles) {
				this.write("list(APPEND mRESOURCES ${RESOURCES_DIR}");
				this.write("/");
				this.write(result.target);
				this.line(")");
			}
			if (tool.format?.startsWith("clut")) {
				for (var result of tool.clutFiles) {
					this.write("list(APPEND mRESOURCES ${RESOURCES_DIR}");
					this.write("/");
					this.write(result.target);
					this.line(")");
				}
			}
			for (var result of tool.imageFiles) {
				this.write("list(APPEND mRESOURCES ${RESOURCES_DIR}");
				this.write("/");
				this.write(result.target);
				this.line(")");
			}
			for (var result of tool.outlineFontFiles) {
				result.faces.forEach(face => {
					this.write("list(APPEND mRESOURCES ${RESOURCES_DIR}");
					this.write(tool.slash);
					if ("-alpha" === face.suffix) {
						this.line(face.name + `-${face.size}.fnt)`);
						this.write("list(APPEND mRESOURCES ${RESOURCES_DIR}");
						this.write("/");
						this.line(`face.name}-${face.size}-alpha.bmp)`);
					}
					else if ("-mask" === face.suffix) {
						this.line(`${face.name}-${face.size}.bf4)`);
					}
				});
			}
			for (var result of tool.soundFiles) {
				this.write("list(APPEND mRESOURCES ${RESOURCES_DIR}");
				this.write("/");
				this.write(result.target);
				this.line(")");
			}
			for (var result of tool.stringFiles) {
				this.write("list(APPEND mRESOURCES ${RESOURCES_DIR}");
				this.write("/");
				this.write(result.target);
				this.line(")");
			}
			if (tool.stringFiles.length) {
				this.write("list(APPEND mRESOURCES ${RESOURCES_DIR}");
				this.write("/");
				this.write(tool.localsName + ".mhi");
				this.line(")");
			}
		}
		else {
			this.write("RESOURCES = $(STRINGS)");
			for (var result of tool.resourcesFiles) {
				this.write("\\\n\t$(RESOURCES_DIR)");
				this.write(tool.slash);
				this.write(result.target);
			}
			for (var result of tool.bmpColorFiles) {
				this.write("\\\n\t$(RESOURCES_DIR)");
				this.write(tool.slash);
				this.write(result.target);
			}
			for (var result of tool.bmpAlphaFiles) {
				this.write("\\\n\t$(RESOURCES_DIR)");
				this.write(tool.slash);
				this.write(result.target);
			}
			for (var result of tool.bmpFontFiles) {
				this.write("\\\n\t$(RESOURCES_DIR)");
				this.write(tool.slash);
				this.write(result.target);
			}
			for (var result of tool.bmpMaskFiles) {
				this.write("\\\n\t$(RESOURCES_DIR)");
				this.write(tool.slash);
				this.write(result.target);
			}
			if (tool.format?.startsWith("clut")) {
				for (var result of tool.clutFiles) {
					this.write("\\\n\t$(RESOURCES_DIR)");
					this.write(tool.slash);
					this.write(result.target);
				}
			}
			for (var result of tool.imageFiles) {
				this.write("\\\n\t$(RESOURCES_DIR)");
				this.write(tool.slash);
				this.write(result.target);
			}
			for (var result of tool.outlineFontFiles) {
				result.faces.forEach(face => {
					this.write("\\\n\t$(RESOURCES_DIR)");
					this.write(tool.slash);
					if ("-alpha" === face.suffix) {
						this.write(face.name + `-${face.size}.fnt`);
						this.write("\\\n\t$(RESOURCES_DIR)");
						this.write(tool.slash);
						this.write(face.name + `-${face.size}-alpha${tool.bitmapExtension}`);
					}
					else if ("-mask" === face.suffix) {
						this.write(face.name + `-${face.size}.bf4`);
					}
				});
			}
			for (var result of tool.soundFiles) {
				this.write("\\\n\t$(RESOURCES_DIR)");
				this.write(tool.slash);
				this.write(result.target);
			}
			for (var result of tool.stringFiles) {
				this.write("\\\n\t$(RESOURCES_DIR)");
				this.write(tool.slash);
				this.write(result.target);
			}
			if (tool.stringFiles.length) {
				this.write("\\\n\t$(RESOURCES_DIR)");
				this.write(tool.slash);
				this.write(tool.localsName + ".mhi");
			}
			this.line("");
		}
		this.line("");
	}
	generateDependenciesDefinitions(tool) {
		if ("mcrun" == tool.toolName)
			return;

		if ("esp32" == tool.platform) {
			let dep, namespace;
			if (tool.dependencies?.length) {
				var projBase = `${tool.tmpPath}${tool.slash}xsProj-${tool.environment.ESP32_SUBCLASS}${tool.slash}managed_components${tool.slash}`;
				this.write("MANAGED_COMPONENT_DIRS = \\\n");
				for (dep of tool.dependencies) {
					let depBase;
					if (undefined !== dep.idf)
						depBase = `$(IDF_PATH)${tool.slash}components${tool.slash}${dep.idf}${tool.slash}`;
					else {
						namespace = dep.namespace ?? "espressif";
						depBase = `${projBase}${namespace}__${dep.name}${tool.slash}`;
					}
					var depLine = "";
					for (var inc of ["include", ...(dep.includes ?? [])]) {
						depLine += "\t";
						if (tool.windows)
							depLine += "-I";
						depLine += `${depBase}${tool.resolveSlash(inc)} \\\n`;
					}
					this.write(depLine);
				}
				this.write("\n");
			}

			let depStr = []
			const idf_component = `${tool.tmpPath}${tool.slash}xsProj-${tool.environment.ESP32_SUBCLASS}${tool.slash}main${tool.slash}idf_component.yml`;
			for (dep of tool.dependencies) {
				namespace = dep.namespace ?? "espressif";
				if (undefined === dep.idf) {
					// Parentheses and && : `&` backgrounds one idf.py on Unix while the
					// other solves, and a wifi_remote-only solve accepts esp_hosted 3.x.
					depStr.push(`(grep -q '${namespace}/${dep.name}' ${idf_component} || idf.py add-dependency "${namespace}/${dep.name}${dep.version ?? ""}")`);
				}
			}
			if (tool.environment.USE_USB == 1)
				depStr.push(`(grep -q 'espressif/esp_tinyusb' ${idf_component} || idf.py add-dependency "espressif/esp_tinyusb")`);
			this.line("BUILD_DEPENDENCIES = " + depStr.join(" && "));
			this.line();

			const core = tool.environment.IDF_COMPONENTS_CORE;
			if (core) {
				let componentsStr = "set(COMPONENTS " + core;
				for (dep of tool.dependencies) {
					if (undefined !== dep.idf)
						componentsStr += ` ${dep.idf}`;
				}
				componentsStr += ")\n";
				const componentsFile = tool.outputConfigDirectory + tool.slash + "xs_idf_components.txt";
				if ((tool.isDirectoryOrFile(componentsFile) != 1) || (tool.readFileString(componentsFile) != componentsStr))
					tool.writeFileString(componentsFile, componentsStr);
			}

			let cmakeTweakFile = tool.outputConfigDirectory + tool.slash + "xs_idf_deps.txt";
			let tweakStr = "set(ESP_COMPONENTS ";
			for (dep of tool.dependencies) {
				namespace = dep.namespace ?? "espressif";
				if (undefined !== dep.idf)
					tweakStr += `${dep.idf} `;
				else
					tweakStr += `${namespace}__${dep.name} `;
			}
			if (this.debug)
				tweakStr += "efuse log ";
			else
				tweakStr += "efuse ";
			if (tool.environment.USE_USB == 1)
				tweakStr += "espressif__esp_tinyusb";
			tweakStr += ")\n";
			if (tool.isDirectoryOrFile(cmakeTweakFile) != 1 || tool.readFileString(cmakeTweakFile) != tweakStr)
				tool.writeFileString(cmakeTweakFile, tweakStr);

		}
	}
	generateDependencyRules(tool) {
	}
	generateResourcesRules(tool) {
		var formatPath;
		var rotationPath;

		if (tool.platform == "zephyr") {
			formatPath = "${TMP_DIR}/mc.format.h";		// cmake needs {var} not (var)
			rotationPath = "${TMP_DIR}/mc.rotation.h";
		}
		else {
			formatPath = "$(TMP_DIR)" + tool.slash + "mc.format.h";
			rotationPath = "$(TMP_DIR)" + tool.slash + "mc.rotation.h";
		}

		for (var result of tool.resourcesFiles) {
			var source = result.source;
			var target = result.target;
			if (tool.platform == "zephyr") {
				var output = "${RESOURCES_DIR}/" +  target;
				//@@
				this.line("add_custom_command(");
				this.line("\tCOMMENT copy-resource-file");
				this.line("\tOUTPUT " + output);
				this.line("\tCOMMAND ${CMAKE_COMMAND} -E copy " + source + " " + output )
				this.line("\tDEPENDS " + source);
				this.line("\tVERBATIM)");
				this.line("");
			}
			else {
				this.line("$(RESOURCES_DIR)", tool.slash, target, ": ", source);
				this.echo(tool, "copy ", target);
				if (tool.isDirectoryOrFile(source) < 0) {
					if (tool.windows)
						this.line("\tcopy /E /Y $** $@");
					else
						this.line("\tcp -R $< $@");
				}
				else {
					if (tool.windows)
						this.line("\tcopy /Y $** $@");
					else
						this.line("\tcp $< $@");
				}
			}
		}

		if (tool.clutFiles) {
			if (!tool.format?.startsWith("clut")) {
				tool.clutFiles.length = 0;
				for (var result of tool.bmpColorFiles)
					delete result.clutName;
			}

			for (var result of tool.clutFiles) {
				var source = result.source;
				var target = result.target;
				if (tool.platform == "zephyr") {
					this.line(`cmake_path(CONVERT "${source}" TO_NATIVE_PATH_LIST the_source)`);
					this.line("add_custom_command (");
					this.line("\tCOMMENT buildclut ");
					this.line("\tOUTPUT ${RESOURCES_DIR}/", target);
					this.line("\tDEPENDS ", source);
					this.line("\tCOMMAND buildclut ${the_source} -o ${NATIVE_RESOURCES_DIR}");
					this.line("\tVERBATIM)");
					this.line();
				}
				else {
					this.line("$(RESOURCES_DIR)", tool.slash, target, ": ", source);
					this.echo(tool, "buildclut ", target);
					this.line("\tbuildclut ", source, " -o $(@D)");
				}
			}
		}

		for (var result of tool.bmpAlphaFiles) {
			var target = result.target;
			if (tool.platform == "zephyr") {
				if (!result.colorFile) {
					var parts = tool.splitPath(target);
					var source = result.source;
					var sources = result.sources;
					var manifest = "";
					var name = " -n " + parts.name.slice(0, -6);
					if (sources) {
						for (var path of sources)
							source += " " + path;
						manifest = " $(MANIFEST)";
					}
					this.line(`cmake_path(CONVERT "${source}" TO_NATIVE_PATH_LIST the_source)`);
					this.line("add_custom_command (");
					this.line("\tCOMMENT bmpAlphaFiles ");
					this.line("\tOUTPUT ${RESOURCES_DIR}/" + target);
					this.line("\tDEPENDS ", source, " ", rotationPath, manifest);
					this.write("\tCOMMAND png2bmp ${the_source} -a");
					if (result.monochrome)
						this.write(" -m -4");
					this.line(" -o ${NATIVE_RESOURCES_DIR} -r ", tool.rotation);
					this.line("\tVERBATIM)");
					this.line("");
				}
			}
			else {
				if (result.colorFile)
					this.line("$(RESOURCES_DIR)", tool.slash, target, ": $(RESOURCES_DIR)", tool.slash, result.colorFile.target);
				else {
					var parts = tool.splitPath(target);
					var source = result.source;
					var sources = result.sources;
					var manifest = "";
					var name = " -n " + parts.name.slice(0, -6);
					if (sources) {
						for (var path of sources)
							source += " " + path;
						manifest = "  $(MANIFEST)";
					}
					this.line("$(RESOURCES_DIR)", tool.slash, target, ": ", source, " ", rotationPath, manifest);
					this.echo(tool, "png2bmp ", target);
					this.write("\tpng2bmp ");
					this.write(source);
					this.write(" -a");
					if (result.monochrome)
						this.write((1 == result.monochrome) ? " -m -4" : " -ma -4");
					else {
						this.write(" -f ");
						if (result.format)
							this.write(result.format);
						else
							this.write(tool.format);
					}
					this.write(" -o $(@D) -r ");
					this.write(tool.rotation);
					this.line(name);
				}
			}
		}
	
		for (var result of tool.bmpColorFiles) {
			var target = result.target;
			var parts = tool.splitPath(target);
			var source = result.source;
			var alphaTarget = result.alphaFile ? result.alphaFile.target : null;
			var clutSource;
			var sources = result.sources;
			var manifest = "";
			var name = " -n " + parts.name.slice(0, -6);
			if (sources) {
				for (var path of sources)
					source += " " + path;
				manifest = "  $(MANIFEST)";
			}

			if (tool.platform == "zephyr") {
				clutSource = result.clutName ? "${RESOURCES_DIR}/" + result.clutName + ".cct" : null;
				this.line(`cmake_path(CONVERT "${source}" TO_NATIVE_PATH_LIST the_source)`);
				this.line(`cmake_path(CONVERT "${clutSource}" TO_NATIVE_PATH_LIST the_clut_source NORMALIZE)`);
				this.line("add_custom_command (");
				this.line("\tCOMMENT bmpColorFiles ");
				this.write("\tOUTPUT ${RESOURCES_DIR}/" + target);
				if (alphaTarget)
					this.write(" ${RESOURCES_DIR}/" +  alphaTarget);
				this.line();
				this.write("\tDEPENDS " + source);

				if (clutSource) {
					this.write(" ");
					this.write(clutSource);
				}
				this.line(" " + formatPath + " " + rotationPath + manifest);

				var output = "\tCOMMAND png2bmp ${the_source}";
				if (!alphaTarget)
					output += " -c";
				if (result.monochrome) {
					if (1 == result.monochrome)
						output += " -m -4";
					else
						output += " -ma -4";
				}
				else {
					output += " -f ";
					if (result.format)
						output += result.format;
					else
						output += tool.format;
					if (clutSource)
						output += " -clut ${the_clut_source}";
				}
				this.line(output + " -o ${NATIVE_RESOURCES_DIR} -r " + tool.rotation + name);
				this.line("\tVERBATIM)");
				this.line("");
			}
			else {
				clutSource = result.clutName ? "$(RESOURCES_DIR)" + tool.slash + result.clutName + ".cct" : null;
				this.write("$(RESOURCES_DIR)");
				this.write(tool.slash);
				this.write(target);
				this.write(": ");
				this.write(source);
				if (clutSource) {
					this.write(" ");
					this.write(clutSource);
				}
				this.write(" ");
				this.write(formatPath);
				this.write(" ");
				this.write(rotationPath);
				this.line(manifest);

				if (tool.windows)
					this.write("\t@echo # png2bmp ");
				else
					this.write("\t@echo \"# png2bmp ");
				this.write(target);
				if (alphaTarget) {
					this.write(" ");
					this.write(alphaTarget);
				}
				if (tool.windows)
					this.line("");
				else
					this.line("\"");
				this.write("\tpng2bmp ");
				this.write(source);
				if (!alphaTarget)
					this.write(" -c");
				if (result.monochrome)
					this.write((1 == result.monochrome) ? " -m -4" : " -ma -4");
				else {
					this.write(" -f ");
					if (result.format)
						this.write(result.format);
					else
						this.write(tool.format);
					if (clutSource) {
						this.write(" -clut ");
						this.write(clutSource);
					}
				}
				this.write(" -o $(@D) -r ");
				this.write(tool.rotation);
				this.line(name);
			}
		}

		for (var result of tool.bmpFontFiles) {
			var parts;
			var source = result.source;
			parts = tool.splitPath(source);
			parts.extension = ".png";
			var pngSource = tool.joinPath(parts);
			var target = result.target;
			parts = tool.splitPath(target);
			var bmpTarget = parts.name + "-alpha" + tool.bitmapExtension;
			if (tool.platform == "zephyr") {
				var bmpSource = "${RESOURCES_DIR}/" + bmpTarget;
				// this.echo(tool, "compressbmf ", target);
				this.line(`cmake_path(CONVERT "${source}" TO_NATIVE_PATH_LIST the_source)`);
				this.line(`cmake_path(CONVERT "${bmpSource}" TO_NATIVE_PATH_LIST the_bmp_source)`);
				this.line(`cmake_path(CONVERT "${pngSource}" TO_NATIVE_PATH_LIST the_png_source)`);
				this.line("add_custom_command(");
				this.line("\tCOMMENT compressbmf ");
				this.line("\tOUTPUT ${NATIVE_RESOURCES_DIR}/" + target);
				this.line("\tDEPENDS ", source, " ", bmpSource, " ", rotationPath);
				this.line("\tCOMMAND compressbmf ${the_source} -i ${the_bmp_source} -o ${NATIVE_RESOURCES_DIR} -r ", tool.rotation);
				this.line("\tVERBATIM)")
				this.line();
				// this.echo(tool, "png2bmp ", bmpTarget);
				
				this.line("add_custom_command(");
				this.line("\tCOMMENT png2bmp ");
				this.line("\tOUTPUT ", bmpSource);
				this.line("\tDEPENDS ", pngSource, " ", rotationPath);
				this.line("\tCOMMAND png2bmp ${the_png_source} -a -o ${NATIVE_RESOURCES_DIR} -r ", tool.rotation, " -t");
				this.line("\tVERBATIM)");
				this.line();
			}
			else {
				var bmpSource = "$(RESOURCES_DIR)" + tool.slash + bmpTarget;
				this.line("$(RESOURCES_DIR)", tool.slash, target, ": ", source, " ", bmpSource, " ", rotationPath);
				this.echo(tool, "compressbmf ", target);
				this.line("\tcompressbmf ", source, " -i ", bmpSource, " -o $(@D) -r ", tool.rotation);
				this.line(bmpSource, ": ", pngSource, " ", rotationPath);
				this.echo(tool, "png2bmp ", bmpTarget);
				this.line("\tpng2bmp ", pngSource, " -a -o $(@D) -r ", tool.rotation, " -t");
			}
		}

		for (var result of tool.bmpMaskFiles) {
			var target = result.target;
			var parts = tool.splitPath(target);
			var source = result.source;
			var bmpTarget = parts.name + ".bmp";
			var bmpSource;
			if (tool.platform == "zephyr") {
				bmpSource = "${RESOURCES_DIR}/" + bmpTarget;
				this.line(`cmake_path(CONVERT "${source}" TO_NATIVE_PATH_LIST the_source)`);
				this.line(`cmake_path(CONVERT "${bmpSource}" TO_NATIVE_PATH_LIST the_bmp_source)`);
				this.line("add_custom_command(");
				this.line("\tCOMMENT bmpMaskFiles ");
				this.line("\tOUTPUT ${RESOURCES_DIR}", tool.slash, target);
				this.line("\tDEPENDS ", bmpSource);
				// this.echo(tool, "rle4encode ", target);
				this.line("\tCOMMAND rle4encode ${the_bmp_source} -o ${NATIVE_RESOURCES_DIR}");
				var sources = result.sources;
				var manifest = "";
				var name = " -n " + parts.name.slice(0, -6);
				if (sources) {
					for (var path of sources)
						source += " " + path;
					manifest = "  $(MANIFEST)";
				}
				this.line("\tVERBATIM)");
				this.line();
				this.line("add_custom_command(");
				this.line("\tCOMMENT bmpMaskFiles ");
				this.line("\tOUTPUT ", bmpSource);
				this.line("\tDEPENDS ", source, " ", rotationPath, manifest);
				// this.echo(tool, "png2bmp ", bmpTarget);
				this.line("\tCOMMAND png2bmp ${the_source} -a -o ${NATIVE_RESOURCES_DIR} -r ", tool.rotation, " -t ", name);
				this.line("\tVERBATIM)");
				this.line();
			}
			else {
				bmpSource = "$(RESOURCES_DIR)" + tool.slash + bmpTarget;
				this.line("$(RESOURCES_DIR)", tool.slash, target, ": ", bmpSource);
				this.echo(tool, "rle4encode ", target);
				this.line("\trle4encode ", bmpSource, " -o $(@D)");
				var sources = result.sources;
				var manifest = "";
				var name = " -n " + parts.name.slice(0, -6);
				if (sources) {
					for (var path of sources)
						source += " " + path;
					manifest = "  $(MANIFEST)";
				}
				this.line(bmpSource, ": ", source, " ", rotationPath, manifest);
				this.echo(tool, "png2bmp ", bmpTarget);
				this.line("\tpng2bmp ", source, " -a -o $(@D) -r ", tool.rotation, " -t ", name);
			}
		}

		for (var result of tool.imageFiles) {
			var source = result.source;
			var target = result.target;
			if (result.quality !== undefined) {
				var temporary = target + result.quality;
				if (tool.platform == "zephyr") {
					this.line(`cmake_path(CONVERT "${source}" TO_NATIVE_PATH_LIST the_source)`);
					this.line("add_custom_command(");
					this.line("\tCOMMENT imageFiles+quality");
					this.line("\tOUTPUT ${RESOURCES_DIR}/", temporary);
					this.line("\tDEPENDS ", source, " ", rotationPath);
					// this.echo(tool, "image2cs ", temporary);
					this.line("\tCOMMAND image2cs ${the_source} -o ${NATIVE_RESOURCES_DIR} -q ", result.quality, " -r ", tool.rotation);
					this.line("\tVERBATIM)");
					this.line();
					this.line("add_custom_command(");
					this.line("\tCOMMENT imageFile+quality ");
					this.line("\tOUTPUT ${RESOURCES_DIR}/", target);
					this.line("\tDEPENDS ${RESOURCES_DIR}/", temporary);
					this.line("\tCOMMAND ${CMAKE_COMMAND} -E copy ${RESOURCES_DIR}/" + temporary + " " + "${RESOURCES_DIR}/" + target);
					this.line("\tVERBATIM)");
					this.line();
				}
				else {
					this.line("$(RESOURCES_DIR)", tool.slash, temporary, ": ", source, " ", rotationPath);
					this.echo(tool, "image2cs ", temporary);
					this.line("\timage2cs ", source, " -o $(@D) -q ", result.quality, " -r ", tool.rotation);
					this.line("$(RESOURCES_DIR)", tool.slash, target, ": $(RESOURCES_DIR)", tool.slash, temporary);
					this.echo(tool, "copy ", target);
					if (tool.windows)
						this.line("\tcopy /Y $** $@");
					else
						this.line("\tcp $< $@");
				}
			}
			else {
				if (tool.platform == "zephyr") {
					this.line(`cmake_path(CONVERT "${source}" TO_NATIVE_PATH_LIST the_source)`);
					this.line("add_custom_command(");
					this.line("\tCOMMENT imageFiles ");
					this.line("\tOUTPUT ${RESOURCES_DIR}/", target);
					this.line("\tDEPENDS ", source, " ", rotationPath);
					// this.echo(tool, "image2cs ", target);
					this.line("\tCOMMAND image2cs ${the_source} -o ${NATIVE_RESOURCES_DIR} -r ", tool.rotation);
					this.line("\tVERBATIM)");
					this.line();
				}
				else {
					this.line("$(RESOURCES_DIR)", tool.slash, target, ": ", source, " ", rotationPath);
					this.echo(tool, "image2cs ", target);
					this.line("\timage2cs ", source, " -o $(@D) -r ", tool.rotation);
				}
			}
		}

		for (var result of tool.outlineFontFiles) {
			var source = this.escapePathSpaces(result.source);

			if (!tool.getenv("FONTBM")) {
				if (tool.spawn(tool.windows ? "where" : "which", "fontbm") !== 0) 
					throw new Error("$(FONTBM) environment variable not set. Is fontbm installed?");
				tool.setenv("FONTBM", "fontbm");
			}

			result.faces.forEach(face => {
				const name = face.name + "-" + face.size;

				const characterFiles = (("string" === typeof face.characterFiles) ? [face.characterFiles] : (face.characterFiles ?? []));
				characterFiles.forEach((file, i) => {
					characterFiles[i] = tool.resolveFilePath(file);
					if (!characterFiles[i])
						throw new Error(`characterFile "${file}" not found`);
				});

				if (tool.platform == "zephyr") {
					var s;
					this.line(`cmake_path(CONVERT "${source}" TO_NATIVE_PATH_LIST the_source)`);
					this.line("add_custom_command(");
					this.line("\tCOMMENT outlineFontFiles ");
					this.line("\tOUTPUT ${RESOURCES_DIR}/", ("-alpha" === face.suffix) ? `${name}.fnt` : `${name}.bf4`);
					s = "\tDEPENDS " + source + " ${RESOURCES_DIR}/" +  name + ".txt ${RESOURCES_DIR}/" + name + ".json";
					if (face.localization)
						s += " " + "${RESOURCES_DIR}/" + "locals.mhi";
					this.line(s);

					let characters = face.characters ?? "";
					const blocks = ("string" === typeof face.blocks) ? [face.blocks] : (face.blocks ?? (characters ? [] : ["Basic Latin"]));
					blocks.forEach(block => {
						const info = UncodeRanges.find(info => info.category === block);
						if (!info)
							tool.reportWarning(NULL, 0, `Unknown Unicode block: "${block}"`);
						const count = info.range[1] - info.range[0] + 1;
						const c = new Array(count);
						for (let i = 0; i < count; i++)
							c[i] = String.fromCharCode(i + info.range[0]);
						characters += c.join("");
					});
				
					let path = tool.resourcesPath + "/" + name + ".txt";
					let former = tool.isDirectoryOrFile(path) ? tool.readFileString(path) : "";
					if (former !== characters)
						tool.writeFileBuffer(path, ArrayBuffer.fromString(characters));

					path = tool.resourcesPath + "/" + name + ".json";
					let options = JSON.stringify({kern: face.kern ?? false, monochrome: face.monochrome ?? false, localization: face.localization ?? false, source, rotation: tool.rotation});
					former = tool.isDirectoryOrFile(path) ? tool.readFileString(path) : "";
					if (former !== options)
						tool.writeFileString(path, options);				

					characterFiles.push("${RESOURCES_DIR}/" + `${name}.txt`);
					if (face.localization)
						characterFiles.push(`${RESOURCES_DIR}/${tool.localsName}.txt`);
					this.line("\tCOMMAND ${FONTBM} --font-file ${the_source}", ` --font-size ${face.size} --output "` + "${NATIVE_RESOURCES_DIR}" + tool.slash + `${name}" --texture-crop-width --texture-crop-height --texture-name-suffix none --data-format bin ${face.kern ? "--kerning-pairs regular" : ""} ${face.monochrome ? "--monochrome" : ""} ${characterFiles.map(file => "--chars-file \"" + file + "\"").join(" ")}`);

					if ("-mask" === face.suffix) {
						this.line("\tCOMMAND png2bmp ${NATIVE_RESOURCES_DIR}", tool.slash, name + ".png", " -a -o ${NATIVE_RESOURCES_DIR} -r ", tool.rotation, " -t");
						this.line("\tCOMMAND compressbmf ${NATIVE_RESOURCES_DIR}", tool.slash, name + ".fnt", " -i ${NATIVE_RESOURCES_DIR}", tool.slash, name + "-alpha.bmp", " -o ${NATIVE_RESOURCES_DIR} -r ", tool.rotation);
					}
					this.line("\tVERBATIM)");
					this.line();

					if ("-alpha" === face.suffix) {
						this.line(`cmake_path(CONVERT "${RESOURCES_DIR}/${name}.png}" TO_NATIVE_PATH_LIST the_source NORMALIZE)`);
						this.line("add_custom_command(");
						this.line("\tCOMMENT outlineFontFiles-alpha ");
						this.line("\tOUTPUT ${RESOURCES_DIR)/", name + "-alpha.bmp");
						this.line("\tDEPENDS ${RESOURCES_DIR}/", `${name}.fnt`);
						this.line("\tCOMMAND png2bmp ${the_source}", ` -a -o ${NATIVE_RESOURCES_DIR} ${face.monochrome ? "-m" : ""} -r `, tool.rotation, " -t");
						this.line("\tVERBATIM)");
						this.line();
					}
				}
				else {
					let line = Array.of("$(RESOURCES_DIR)", tool.slash, ("-alpha" === face.suffix) ? `${name}.fnt` : `${name}.bf4`, ": ", source,
							" ", "$(RESOURCES_DIR)", tool.slash, name + ".txt",
							" ", "$(RESOURCES_DIR)", tool.slash, name + ".json");
					if (face.localization)
						line.push(" ", "$(RESOURCES_DIR)", tool.slash, "locals.mhi");
					characterFiles.forEach(file => line.push(" ", file));
					this.line.apply(this, line);
					this.echo(tool, "fontbm ", name);

					let characters = face.characters ?? "";
					const blocks = ("string" === typeof face.blocks) ? [face.blocks] : (face.blocks ?? (characters ? [] : ["Basic Latin"]));
					blocks.forEach(block => {
						const info = UncodeRanges.find(info => info.category === block);
						if (!info)
							tool.reportWarning(NULL, 0, `Unknown Unicode block: "${block}"`);
						const count = info.range[1] - info.range[0] + 1;
						const c = new Array(count);
						for (let i = 0; i < count; i++)
							c[i] = String.fromCharCode(i + info.range[0]);
						characters += c.join("");
					});
				
					let path = tool.resourcesPath + tool.slash + name + ".txt";
					let former = tool.isDirectoryOrFile(path) ? tool.readFileString(path) : "";
					if (former !== characters)
						tool.writeFileBuffer(path, ArrayBuffer.fromString(characters));

					path = tool.resourcesPath + tool.slash + name + ".json";
					let options = JSON.stringify({kern: face.kern ?? false, monochrome: face.monochrome ?? false, localization: face.localization ?? false, source, rotation: tool.rotation});
					former = tool.isDirectoryOrFile(path) ? tool.readFileString(path) : "";
					if (former !== options)
						tool.writeFileString(path, options);				

					characterFiles.push(`$(RESOURCES_DIR)${tool.slash}${name}.txt`);
					if (face.localization)
						characterFiles.push(`$(RESOURCES_DIR)${tool.slash}${tool.localsName}.txt`);
					this.line(`\t$(FONTBM) --font-file ${source} --font-size ${face.size} --output "$(RESOURCES_DIR)${tool.slash}${name}" --texture-crop-width --texture-crop-height --texture-name-suffix none --data-format bin ${face.kern ? "--kerning-pairs regular" : ""} ${face.monochrome ? "--monochrome" : ""} ${characterFiles.map(file => "--chars-file \"" + file + "\"").join(" ")}`);
					if ("-alpha" === face.suffix) {
						let format = tool.format;
						if ((tool.format == "argb2222") && face.monochrome) {
							format = "monochromealigned";
						}
						this.line("$(RESOURCES_DIR)", tool.slash, name + "-alpha", tool.bitmapExtension, ": ", "$(RESOURCES_DIR)", tool.slash, `${name}.fnt`);
						this.line("\tpng2bmp ", "$(RESOURCES_DIR)", tool.slash, name + ".png", " -a -o $(@D) -f ", format, " -r ", tool.rotation, " -t");
					}
					else if ("-mask" === face.suffix) {
						this.line("\tpng2bmp ", "$(RESOURCES_DIR)", tool.slash, name + ".png", " -a -o $(@D) -r ", tool.rotation, " -t");
						this.line("\tcompressbmf ", "$(RESOURCES_DIR)", tool.slash, name + ".fnt", " -i ", "$(RESOURCES_DIR)", tool.slash, name + "-alpha.bmp", " -o $(@D) -r ", tool.rotation);
					}
				}
			});
		}

		let bitsPerSample = 16, numChannels = 1, sampleRate = 11025, audioFormat = "uncompressed";
		let defines = tool.defines;
		if (defines) {
			let audioOut = defines.audioOut;
			if (audioOut) {
				if ("bitsPerSample" in audioOut) bitsPerSample = audioOut.bitsPerSample;
				if ("numChannels" in audioOut) numChannels = audioOut.numChannels;
				if ("sampleRate" in audioOut) sampleRate = audioOut.sampleRate;
				if ("format" in audioOut) audioFormat = audioOut.format;
			}
		}
		for (var result of tool.soundFiles) {
			var source = result.source;
			var target = result.target;
			if (tool.platform == "zephyr") {
				trace("wav2maud for zephyr\n");
			}
			else {
				this.line("$(RESOURCES_DIR)", tool.slash, target, ": ", source);
				this.echo(tool, "wav2maud ", target);
				this.line("\twav2maud ", source, " -o $(@D) -r ", sampleRate, " -c ", numChannels, " -s ", bitsPerSample, " -f ", audioFormat);
			}
		}

		if (tool.platform == "zephyr") {
			var depends;
			var output = "";
			output = "${RESOURCES_DIR}/" + tool.localsName + ".mhi";
			for (var result of tool.stringFiles) {
				depends += "${RESOURCES_DIR}/" + tool.localsName + ".mhi";
				output += " ${RESOURCES_DIR}/" + result.target;
			}
			var theStringFiles = [];
			var i = 0;
			for (var source of tool.stringSources) {
				this.line(`cmake_path(CONVERT ${source} TO_NATIVE_PATH_LIST the_string_file_${i} NORMALIZE)`);
				theStringFiles[i] = `the_string_file_${i}`;
				i++;
			}
			this.line("add_custom_command (");
			this.line("\tOUTPUT " + output);
			this.line("\tCOMMENT mclocal");
			this.write("\tCOMMAND mclocal");
			i = 0;
			for (var result of theStringFiles) {
				this.write(" ${" + theStringFiles[i++] + "}");
			}
			if (!defines || !defines.locals || !defines.locals.all)
				this.write(" -d");
			if (tool.format)
				this.write(" -s");
			this.line(" -o ${NATIVE_RESOURCES_DIR} -r ", tool.localsName);
			this.line("\tVERBATIM)");
			this.line("");
		}
		else {
			for (var result of tool.stringFiles)
				this.line("$(RESOURCES_DIR)", tool.slash, result.target, ": ", "$(RESOURCES_DIR)", tool.slash, tool.localsName, ".mhi");
			this.write("$(RESOURCES_DIR)");
			this.write(tool.slash);
			this.write(tool.localsName + ".mhi: $(HEADERS)");
			for (var source of tool.stringSources) {
				this.write(" ");
				this.write(source);
			}
			this.line("");
			this.echo(tool, "mclocal strings");
			this.write("\tmclocal");
			for (var source of tool.stringSources) {
				this.write(" ");
				this.write(source);
			}
			if (!defines || !defines.locals || !defines.locals.all)
				this.write(" -d");
			if (tool.format)
				this.write(" -s");
			this.line(" -o $(@D) -r ", tool.localsName);
		}
		this.line("");
	}
	generateRules(tool) {
		this.generateModulesRules(tool);
		this.generateObjectsRules(tool);
		this.generateDataRules(tool);
		this.generateConfigurationRules(tool);
		this.generateBLERules(tool);
		this.generateResourcesRules(tool);
		this.generateDependencyRules(tool);
	}
}

export class PrerequisiteFile {
	constructor(path, tool) {
		this.path = path;
		this.tool = tool;
		this.former = tool.isDirectoryOrFile(path) ? tool.readFileString(path) : "";
		this.current = ""
	}
	close() {
		if (this.former.localeCompare(this.current))
			this.tool.writeFileString(this.path, this.current);
	}
	line(...strings) {
		for (var string of strings)
			this.write(string);
		this.write("\n");
	}
	write(string) {
		this.current += string;
	}
}

export class TSConfigFile extends PrerequisiteFile {
	generate(tool, typescript = true, javascript = false) {
		if (typescript) {
			// Build paths map for type resolution
			const paths = TSConfigFile.paths(tool);
			for (let result of tool.tsFiles) {
				let specifier = result.target.slice(0, -4);
				if (tool.windows)
					specifier = specifier.replaceAll("\\", "/");
				specifier = tool.unresolvePrefix(specifier);
				paths[specifier] = [ result.source.slice(0, -3) ];
			}
			for (let result of tool.jsFiles) {
				let specifier = result.target.slice(0, -4);
				if (tool.windows)
					specifier = specifier.replaceAll("\\", "/");
				specifier = tool.unresolvePrefix(specifier);
				if (!(specifier in paths))
					paths[specifier] = [ result.source.slice(0, result.source.lastIndexOf(".")) ];
			}
			if ("zephyr" === tool.platform)
				paths["mc/devicetree"] = [tool.tmpPath + tool.slash + "mc.devicetree.js"];

			// Build base compilerOptions
			const compilerOptions = {
				forceConsistentCasingInFileNames: true,
				module: "preserve",
				moduleDetection: "force",		// xsc compiles every source as a module, imports or not
				resolveJsonModule: true,
				paths,
				lib: ["es2025", "esnext.disposable"],
				sourceMap: true,
				target: "es2025"
			};
			if (tool.typescript.tsconfig?.compilerOptions)
				Object.assign(compilerOptions, tool.typescript.tsconfig.compilerOptions);

			// Write base config (this file = tsconfig-base.json)
			const baseJson = { ...tool.typescript.tsconfig, compilerOptions };
			delete baseJson.files;
			const baseContent = JSON.stringify(baseJson, null, "\t");
			this.write(baseContent);
			this.close();

			// Generate per-file tsconfigs with isolated output directories
			const basePath = tool.modulesPath + tool.slash + "tsconfig-base.json";
			const tscDir = tool.tmpPath + tool.slash + "tsc";
			const companions = TSConfigFile.companions(tool);
			for (let result of tool.tsFiles) {
				const target = result.target;
				const targetNoExt = target.slice(0, -4);
				const lastSlash = target.lastIndexOf(tool.slash);
				const targetName = lastSlash >= 0 ? target.slice(lastSlash + 1, -4) : target.slice(0, -4);
				const sourceParts = tool.splitPath(result.source);
				const outDir = tscDir + tool.slash + targetNoExt;
				const tsconfigDir = tool.modulesPath + (lastSlash >= 0 ? tool.slash + target.slice(0, lastSlash) : "");
				const tsconfigPath = tsconfigDir + tool.slash + targetName + "-tsconfig.json";

				const perFileJson = {
					extends: basePath,
					compilerOptions: {
						rootDir: tool.windows ? result.source.slice(0, 3) : "/",
						outDir: outDir
					},
					files: [result.source, ...companions]
				};
				const perFileContent = JSON.stringify(perFileJson, null, "\t");
				const perFileExisting = tool.isDirectoryOrFile(tsconfigPath) ? tool.readFileString(tsconfigPath) : "";
				if (perFileExisting.localeCompare(perFileContent))
					tool.writeFileString(tsconfigPath, perFileContent);
			}
			return;
		}

		// JavaScript typeCheck case (tsconfig-js.json) - unchanged
		const json = {
			...tool.typescript.tsconfig,
			compilerOptions: {
				forceConsistentCasingInFileNames: true,
				module: "preserve",
				moduleDetection: "force",		// xsc compiles every source as a module, imports or not
				resolveJsonModule: true,
				paths: {
				},
				lib: ["es2025", "esnext.disposable"],
				sourceMap: true,
				target: "es2025"
			},
			files: [
			]
		}
		const paths = json.compilerOptions.paths = TSConfigFile.paths(tool);
		const sources = TSConfigFile.filter(tool, tool.jsFiles);
		for (let result of sources) {
			let specifier = result.target.slice(0, -4);
			if (tool.windows)
				specifier = specifier.replaceAll("\\", "/");
			specifier = tool.unresolvePrefix(specifier);
			if (!(specifier in paths))
				paths[specifier] = [ result.source.slice(0, result.source.lastIndexOf(".")) ];
			json.files.push(result.source);
		}
		json.files.push(...TSConfigFile.companions(tool));
		json.compilerOptions = {
			...json.compilerOptions,
			allowJs: true,
			checkJs: true,
			noEmit: true,
			strict: true,
			noImplicitAny: false,
			noImplicitThis: false,
			strictNullChecks: false
		}
		if ("zephyr" === tool.platform)
			paths["mc/devicetree"] = [tool.tmpPath + tool.slash + "mc.devicetree.js"];
		if (tool.typescript.tsconfig?.compilerOptions) {
			json.compilerOptions = {
				...json.compilerOptions,
				...tool.typescript.tsconfig.compilerOptions
			}
		}
		this.write(JSON.stringify(json, null, "\t"));
		this.close();
	}
	// support for config/*
	static companions(tool) {
		const specifiers = new Set([...tool.jsFiles, ...tool.tsFiles].map(item => item.target.slice(0, -4)));
		return [...tool.dtsFiles.filter(item => specifiers.has(item.target)).flatMap(item => [item.source, ...(item.sources ?? [])]), ...TSConfigFile.host(tool)];
	}
	// support for host provider typings
	static host(tool) {
		if ("zephyr" === tool.platform)		// generated from the devicetree by mcdevicetree
			return [tool.tmpPath + tool.slash + "mc.devicetree.d.ts"];
		const host = (tool.environment.TYPINGS ?? (tool.moddablePath + tool.slash + "typings")) + tool.slash + "host" + tool.slash;
		if (tool.subplatform) {
			if (tool.externalSubplatform) {
				if (1 == tool.isDirectoryOrFile(tool.environment.SUBPLATFORMDIRECTORY + tool.slash + "host" + tool.slash + "provider.d.ts"))
					return [];
			}
			else {
				const path = host + tool.platform + tool.slash + tool.subplatform + ".d.ts";
				if (1 == tool.isDirectoryOrFile(path))
					return [path];
			}
		}
		const path = host + tool.platform + ".d.ts";
		if (1 == tool.isDirectoryOrFile(path))
			return [path];
		return tool.subplatform ? [host + "generic.d.ts"] : [];
	}
	static paths(tool) {
		const paths = {};
		for (let result of tool.dtsFiles) {
			let specifier = result.target;
			if (tool.windows)
				specifier = specifier.replaceAll("\\", "/");
			specifier = tool.unresolvePrefix(specifier);
			paths[specifier] = [ result.source.slice(0, -5) ];
		}
		return paths;
	}
	static filter(tool, sources) {
		const MODDABLE = tool.environment.MODDABLE;
		const modules = MODDABLE + tool.slash + "modules" + tool.slash;
		const build = MODDABLE + tool.slash + "build" + tool.slash;
		const node = tool.slash + "node_modules" + tool.slash;
		return sources.filter(item => !item.source.startsWith(modules) && !item.source.startsWith(build) && !item.source.includes(node) && !item.source.endsWith(".json"));
	}
}

export class FormatFile extends PrerequisiteFile {
	generate(tool) {
		this.line('/* WARNING: This file is automatically generated. Do not edit. */');
		this.line("");
		this.line("#define kCommodettoBitmapFormat ", formatValues[tool.format]);
		this.close();
	}
}

export class RotationFile extends PrerequisiteFile {
	generate(tool) {
		this.line('/* WARNING: This file is automatically generated. Do not edit. */');
		this.line("");
		this.line("#define kPocoRotation ", tool.rotation);
		this.close();
	}
}

class Rule {
	constructor(tool) {
		this.tool = tool;
	}
	appendFile(files, target, source, include, bySpecifier) {
		this.count++;
		source = this.tool.resolveFilePath(source);
		const key = bySpecifier ? target + "\n" + source : source;
		if (!files.already[key]) {
			files.already[key] = true;
			if (include) {
				let result = files.find(file => file.target == target);
				if (!result) {
					//this.tool.report(target + " " + source);
					let result = { target, source };
					files.push(result);
					return result;
				}
				if (result.sources)
					result.sources.push(source);
				else
					result.sources = [source];
			}
		}
	}
	appendFolder(folders, folder) {
		this.count++;
		if (!folders.already[folder]) {
			folders.already[folder] = true;
			folders.push(folder);
		}
	}
	appendSource(target, source, include, suffix, parts, kind) {
	}
	appendTarget(target) {
	}
	iterate(target, sourceIn, include, suffix, straight) {
		var tool = this.tool;
		var source = (typeof sourceIn == "string") ? sourceIn : sourceIn.source;
		var sourceParts = tool.splitPath(source);
		var directory = this.tool.resolveDirectoryPath(sourceParts.directory);
		if (directory) {
			this.count = 0;
			var star = sourceParts.name.lastIndexOf("*");
			var prefix = (star >= 0) ? sourceParts.name.slice(0, star) : sourceParts.name + sourceParts.extension;
			var names = tool.enumerateDirectory(directory);
			var c = names.length;
			for (var i = 0; i < c; i++) {
				var name = names[i];
				if (name[0] == ".")
					continue;
				var path = directory + tool.slash + name;
				var parts = tool.splitPath(path);
				if ((".ts" === parts.extension) && parts.name.endsWith(".d")) {
					parts.name = parts.name.slice(0, parts.name.length - 2);
					parts.extension = ".d.ts";
				} 
				if (star >= 0) {
					if (prefix) {
						if (parts.name.startsWith(prefix))
							name = parts.name.slice(prefix.length);
						else
							continue;
					}
					else
						name = parts.name;
				}
				else {
					if (parts.name == prefix)
						name = prefix;
					else if (parts.name + parts.extension == prefix)
						name = sourceParts.name;
					else
						continue;
				}
				var kind = tool.isDirectoryOrFile(path);
				var query = (typeof sourceIn === "string") ? {} : {...sourceIn};
				if (straight)
					this.appendSource(target, path, include, suffix, parts, kind, query);
				else
					this.appendSource(target + name, path, include, suffix, parts, kind, query);
			}
			if (!this.count) {
				var trailingSlash = source.lastIndexOf("/");
				if (trailingSlash == source.length - 1)
					this.appendFolder(tool.cFolders, source);
				else 
					this.noFilesMatch(source, star);
			}
		}
		else
			tool.reportError(null, 0, "directory not found: " + source);
	}
	noFilesMatch(target) {
	}
	process(property) {
		var tool = this.tool;
		var target = "~";
		if (target in property) {
			var sources = property[target];
			if (sources instanceof Array) {
				for (var source of sources)
					this.iterate(target, source, false, true);
			}
			else
				this.iterate(target, sources, false, true);
		}
		for (var target in property) {
			var sources = property[target];
			if (target == "~") {
			}
			else {
				target = tool.resolvePrefix(target);
				target = tool.resolveSlash(target);
				var slash = target.lastIndexOf(tool.slash);
				if (slash >= 0)
					this.appendTarget(target.slice(0, slash));
				var star = target.lastIndexOf("*");
				if (star >= 0) {
					var suffix = target.slice(star + 1);
					target = target.slice(0, star);
					if (sources instanceof Array) {
						for (var source of sources) {
							if (typeof source == "string")
								source = tool.resolveSlash(source);
							else
								source.source = tool.resolveSlash(source.source);
							this.iterate(target, source, true, suffix, false);
						}
					}
					else
						this.iterate(target, sources, true, suffix, false);
				}
				else {
					var suffix = ""
					var pipe = target.lastIndexOf("|");
					if (pipe >= 0) {
						var suffix = target.slice(pipe + 1);
						target = target.slice(0, pipe);
					}
					if (sources instanceof Array) {
						for (var source of sources)
							this.iterate(target, source, true, suffix, true);
					}
					else
						this.iterate(target, sources, true, suffix, true);
				}
			}
		}
	}
};

class DataRule extends Rule {
	appendSource(target, source, include, suffix, parts, kind) {
		var tool = this.tool;
		if (kind < 0)
			return;
		this.appendFile(tool.dataFiles, target + parts.extension, source, include);
	}
	appendTarget(target) {
		this.appendFolder(this.tool.dataFolders, target);
	}
	noFilesMatch(source, star) {
		this.tool.reportWarning(null, 0, "no data match: " + source);
	}
};

class BLERule extends Rule {
	appendSource(target, source, include, suffix, parts, kind) {
		if ((parts.extension == ".json") && (parts.directory.endsWith("bleservices"))) {
			this.appendFile(this.tool.bleServicesFiles, parts.name, source, include);
		}
	}
};

class ModulesRule extends Rule {
	appendSource(target, source, include, suffix, parts, kind, query) {
		var tool = this.tool;
		if (kind < 0)
			return;
		if (tool.dataFiles.already[source])
			return;
		else if ((parts.extension == ".js") || (parts.extension == ".mjs"))
			this.appendFile(tool.jsFiles, target + ".xsb", source, include);
		else if (parts.extension == ".c")
			this.appendFile(tool.cFiles, parts.name + ".c.o", source, include);
		else if (parts.extension == ".cc")
			this.appendFile(tool.cFiles, parts.name + ".cc.o", source, include);
		else if (parts.extension == ".cpp")
			this.appendFile(tool.cFiles, parts.name + ".cpp.o", source, include);
		else if (parts.extension == ".m")
			this.appendFile(tool.cFiles, parts.name + ".m.o", source, include);
		else if (parts.extension == ".swift")		// compiled by a recipe of the platform (tools/mcconfig/make.<platform>.swift.mk)
			this.appendFile(tool.cFiles, parts.name + ".swift.o", source, include);
		else if (parts.extension == ".java")
			this.appendFile(tool.javaFiles, parts.name + ".class", source, include);
		else if (parts.extension == ".h") {
			this.appendFolder(tool.cFolders, parts.directory);
			this.appendFolder(tool.hFiles, source);
			if ("cdv" === query.transform) {
				const result = this.appendFile(tool.cdvFiles, target, source, include);
				if (result) {
					result.query = {...query};
					delete result.query.source; 
					delete result.query.transform; 
				}
			}
			else if (parts.name.endsWith(".cdv"))
				this.appendFile(tool.cdvFiles, target.slice(0, -4), source, include);
		}
		else if (parts.extension == ".ts")
			this.appendFile(tool.tsFiles, target + ".xsb", source, include);
		else if (parts.extension == ".d.ts")		// a typing may be the typing of several specifiers (WebSocket, web/websocket)
			this.appendFile(tool.dtsFiles, target, source, include, true);
		else if (parts.extension == ".json") {
			// build and package configuration, never modules. they are matched by wildcards like "$(TYPINGS)/*" and would otherwise be compiled into the application
			if (parts.name.startsWith("manifest") || parts.name.startsWith("tsconfig") || ("package" == parts.name) || ("package-lock" == parts.name))
				;
			else if ("nodered2mcu" === query.transform)
				this.appendFile(tool.nodered2mcuFiles, target, source, include);
			else
				this.appendFile(tool.jsFiles, target + ".xsb", source, include);
		}
		else if (parts.extension == ".pio")
			this.appendFile(tool.pioFiles, target, source, include);
	}
	appendTarget(target) {
		this.appendFolder(this.tool.jsFolders, target);
	}
	noFilesMatch(source, star) {
		this.tool.reportWarning(null, 0, "no modules match: " + source);
	}
};

var moduleExtensions = [
	".c", ".cc", ".cpp", ".h", ".java", ".js", ".json", ".m", ".swift",
];

class ResourcesRule extends Rule {
	appendBitmap(name, path, include, suffix) {
		var tool = this.tool;
		let colorFile, alphaFile;
		if (tool.bmpAlphaFiles.already[path] || tool.bmpColorFiles.already[path] || tool.bmpMaskFiles.already[path])
			return;
		if (suffix == "-color") {
			colorFile = this.appendFile(tool.bmpColorFiles, name + "-color" + tool.bitmapExtension, path, include);
		}
		else if ((suffix == "-color-monochrome") || (suffix == "-color-monochromealigned")) {
			colorFile = this.appendFile(tool.bmpColorFiles, name + "-color.bm4", path, include);
			colorFile.monochrome = (suffix == "-color-monochrome") ? 1 : 2;
		}
		else if (suffix == "-color-argb4444") {
			colorFile = this.appendFile(tool.bmpColorFiles, name + "-color" + tool.bitmapExtension, path, include);
			colorFile.format = "argb4444";
		}
		else if (suffix == "-alpha") {
			alphaFile = this.appendFile(tool.bmpAlphaFiles, name + "-alpha" + tool.bitmapExtension, path, include);
		}
		else if ((suffix == "-alpha-monochrome") || (suffix == "-alpha-monochromealigned")) {
			alphaFile = this.appendFile(tool.bmpAlphaFiles, name + "-alpha.bm4", path, include);
			alphaFile.monochrome = (suffix == "-alpha-monochrome") ? 1 : 2;
		}
		else if (suffix == "-mask") {
			alphaFile = this.appendFile(tool.bmpMaskFiles, name + "-alpha.bm4", path, include);
		}
		else if ((suffix == "-monochrome") || (suffix == "-monochromealigned")) {
			colorFile = this.appendFile(tool.bmpColorFiles, name + "-color.bm4", path, include);
			colorFile.monochrome = (suffix == "-monochrome") ? 1 : 2;;
			alphaFile = this.appendFile(tool.bmpAlphaFiles, name + "-alpha.bm4", path, include);
			alphaFile.monochrome = colorFile.monochrome;
			alphaFile.colorFile = colorFile;
			colorFile.alphaFile = alphaFile;
		}
		else {
			colorFile = this.appendFile(tool.bmpColorFiles, name + "-color" + tool.bitmapExtension, path, include);
			alphaFile = this.appendFile(tool.bmpAlphaFiles, name + "-alpha" + tool.bitmapExtension, path, include);
			alphaFile.colorFile = colorFile;
			colorFile.alphaFile = alphaFile;
		}
		if (colorFile) {
			colorFile.clutName = tool.clutFiles.current;
		}
	}
	appendFont(name, path, include, suffix) {
		var tool = this.tool;
		if (suffix == "-mask") {
			this.appendFile(tool.bmpFontFiles, name + ".bf4", path, include);
			return false;
		}
		this.appendFile(tool.resourcesFiles, name + ".fnt", path, include);
		return true;
	}
	appendFramework(files, target, source, include) {
		this.count++;
		source = this.tool.resolveDirectoryPath(source);
		if (!files.already[source]) {
			files.already[source] = true;
			if (include) {
				if (!files.find(file => file.target == target)) {
					//this.tool.report(target + " " + source);
					let result = { target, source };
					files.push(result);
					return result;
				}
			}
		}
	}
	appendImage(name, path, include, suffix) {
		var tool = this.tool;
		if (tool.imageFiles.already[path])
			return;
		let file = this.appendFile(tool.imageFiles, name + ".cs", path, include);
		let a = suffix.match(/-image(\(([0-9]+)\))?/);
		file.quality = (a && (a.length == 3) && (a[2] !== undefined)) ? parseInt(a[2]) : undefined;
	}
	appendImageDirectory(name, path, include, suffix) {
		var tool = this.tool;
		var files = tool.imageFiles;
		var source = tool.resolveDirectoryPath(path);
		var target = name + ".cs";
		if (files.already[source])
			return;
		files.already[source] = true;
		if (!include)
			return;
		if (files.find(file => file.target == target))
			return;
		let a = suffix.match(/-image(\(([0-9]+)\))?/);
		let quality = (a && (a.length == 3) && (a[2] !== undefined)) ? parseInt(a[2]) : undefined;
		files.push({ target, source, quality });
		this.count++;
	}
	appendOutlineFont(name, path, include, suffix, query) {
		const tool = this.tool;
		let file = this.appendFile(tool.outlineFontFiles, name + ".fnt", path, include);
		if (!file)
			file = tool.outlineFontFiles.find(file => file.source == path);

		const face = {...query, suffix, name: query.name ?? name};
		if (!face.size)
			throw new Error(`missing required font size for "${face.name}"`);

		if (file.faces?.find(item => (item.size === face.size) && (item.name === face.name))) 
			throw new Error(`duplicate font "${face.name}", size ${face.size}`);

		file.faces ??= [];
		file.faces.push(face);
	}
	appendSound(name, path, include, suffix) {
		var tool = this.tool;
		this.appendFile(tool.soundFiles, name + ".maud", path, include);
	}
	appendPIO(name, path, include, suffix) {
		var tool = this.tool;
		this.appendFile(tool.pioFiles, name + ".h", path, include);
	}
	appendSource(target, source, include, suffix, parts, kind, query) {
		var tool = this.tool;
		if (kind < 0) {
			if (tool.format) {
				for (var fps = 1; fps <= 60; fps++) {
					var extension = "." + fps + "fps";
					if (parts.extension == extension) {
						this.appendImageDirectory(target, source, include, suffix);
						return;
					}
				}
			}
			if (tool.platform == "x-ios" && (parts.extension == ".framework" || parts.extension == ".bundle")) {
				this.appendFramework(tool.resourcesFiles, target + parts.extension, source, include);
				return;
			}
			return;
		}
		if (tool.dataFiles.already[source])
			return;
		if ((parts.extension == ".json") && (parts.directory.endsWith("strings"))) {
			this.appendFile(tool.stringFiles, tool.localsName + "." + parts.name + ".mhr", source, include);
			return;
		}
		if (tool.format) {
			if (parts.extension == ".act") {
				this.appendFile(tool.clutFiles, target + ".cct", source, include);
				tool.clutFiles.current = target;
				return;
			}
			if (parts.extension == ".fnt") {
				this.appendFont(target, source, include, suffix);
				return;
			}
			if (parts.extension == ".png") {
				if (suffix.startsWith("-image")) {
					this.appendImage(target, source, include, suffix);
					return;
				}
				parts.extension = ".fnt";
				if (!tool.bmpFontFiles.already[tool.joinPath(parts)])
					this.appendBitmap(target, source, include, suffix);
				return;
			}
			if ((parts.extension == ".gif") || (parts.extension == ".jpeg") || (parts.extension == ".jpg")) {
				this.appendImage(target, source, include, suffix);
				return;
			}
			if (parts.extension == ".wav") {
				this.appendSound(target, source, include, suffix);
				return;
			}
			if ((parts.extension == ".ttf") || (parts.extension == ".otf")) {
				this.appendOutlineFont(target, source, include, suffix, query);
				return;
			}
			if (parts.extension == "pio") {
				this.appendPIO(target, source, include, suffix);
				return;
			}
		}
		if (moduleExtensions.indexOf(parts.extension) >= 0)
			return;
		this.appendFile(tool.resourcesFiles, target + parts.extension, source, include);
	}
	appendTarget(target) {
		this.appendFolder(this.tool.resourcesFolders, target);
	}
	noFilesMatch(source) {
		this.tool.reportWarning(null, 0, "no resources match: " + source);
	}
};

export class Tool extends TOOL {
	constructor(argv) {
		super(argv);
		if (this.currentPlatform == "wasm") {
			this.moddablePath = "/moddable";
			this.createDirectory(this.moddablePath);
			this.createDirectory(this.moddablePath + "/build");
		}
		else {
			this.moddablePath = this.getenv("MODDABLE");
			if (!this.moddablePath)
				throw new Error("MODDABLE: variable not found!");
		}
		this.config = {};
		this.debug = false;
		this.xsbugLaunch = "none";
		this.environment = { "MODDABLE": this.moddablePath }
		this.format = null;
		this.instrument = false;
		this.mainPath = null;
		this.make = false;
		this.manifestPath = null;
		this.outputPath = null;
		this.platform = null;
		this.rotation = undefined;
		this.signature = null;
		this.verbose = false;
		this.windows = this.currentPlatform == "win";
		this.slash = this.windows ? "\\" : "/";
		this.escapedHash = this.windows ? "^#" : "\\#";

		this.buildPath = this.moddablePath + this.slash + "build";
		this.xsPath = this.moddablePath + this.slash + "xs";

		var name, path;
		var argc = argv.length;
		for (var argi = 1; argi < argc; argi++) {
			var option = argv[argi];
			switch (option) {
			case "-d":
				this.debug = true;
				this.instrument = true;
				this.xsbugLaunch = "default";
				break;
			case "-dn":
				this.debug = true;
				this.instrument = true;
				this.xsbugLaunch = "none";
				break;
			case "-dx":
				this.debug = true;
				this.instrument = true;
				this.xsbugLaunch = "app";
				break;
			case "-dl":
				this.debug = true;
				this.instrument = true;
				this.xsbugLaunch = "log";
				break;
			case "-f":
				argi++;
				if (argi >= argc)
					throw new Error("-f: no format!");
				name = argv[argi];
				if (this.format)
					throw new Error("-f '" + name + "': too many formats!");
				name = name.toLowerCase();
				if (name in formatNames)
					name = formatNames[name];
				else
					throw new Error("-f '" + name + "': unknown format!");
				this.format = name;
				break;
			case "-i":
				this.instrument = true;
				break;
			case "-m":
				this.make = true;
				break;
			case "-o":
				argi++;
				if (argi >= argc)
					throw new Error("-o: no directory!");
				name = argv[argi];
				if (this.outputPath)
					throw new Error("-o '" + name + "': too many directories!");
				path = this.resolveDirectoryPath(name);
				if (!path)
					throw new Error("-o '" + name + "': directory not found!");
				this.outputPath = path;
				break;
			case "-p":
				argi++;
				if (argi >= argc)
					throw new Error("-p: no platform!");
				name = argv[argi];
				if (this.platform)
					throw new Error("-p '" + name + "': too many platforms!");
				name = name.toLowerCase();

				const slashIndex = name.indexOf("/"), colonIndex = name.indexOf(":");
				const splitOn = ((colonIndex > 0) && ((slashIndex < 0) || (colonIndex < slashIndex))) ? ":" : "/";
				const parts = name.split(splitOn);
				if ("esp8266" === parts[0])
					parts[0] = "esp";
				else if ((parts[0] == "sim") || (parts[0] == "simulator"))
					parts[0] = this.currentPlatform;
				this.platform = parts[0];
				if (parts[1]) {
					if ("/" === splitOn) {
						this.subplatform = parts[1];
						this.environment.SUBPLATFORM = this.subplatform;
						this.environment.SUBPLATFORMDIRECTORY = this.buildPath + this.slash + "devices" + this.slash + this.platform + this.slash + "targets" + this.slash + this.subplatform;
						this.environment.SUBPLATFORMMANIFEST = this.environment.SUBPLATFORMDIRECTORY + this.slash + "manifest.json";
						this.fullplatform = this.platform + "/" + this.subplatform;
					}
					else if (":" == splitOn) {
						let dir = parts[1];
						if (dir.startsWith("~" + this.slash) && this.getenv("HOME"))
							dir = dir.replace("~", this.getenv("HOME"));
						this.environment.SUBPLATFORMDIRECTORY = this.resolveDirectoryPath(dir);
						this.environment.SUBPLATFORMMANIFEST = this.environment.SUBPLATFORMDIRECTORY + this.slash + "manifest.json";
						this.externalSubplatform = true;
						try {
							const manifest = JSON.parse(this.readFileString(this.environment.SUBPLATFORMMANIFEST));
							this.subplatform = manifest.build?.SUBPLATFORM ?? this.environment.SUBPLATFORMDIRECTORY.split(this.slash).at(-1);
						}
						catch {
							throw new Error("invalid subplatform manfest path: " + parts[1]);
						}

						this.environment.SUBPLATFORM = this.subplatform;
						this.fullplatform = this.platform + "/" + this.subplatform;
					}
				}
				else {
					this.fullplatform = this.platform;
				}
				this.environment.PLATFORM = this.platform;
				this.environment.FULLPLATFORM = this.fullplatform;
				break;
			case "-r":
				argi++;
				if (argi >= argc)
					throw new Error("-r: no rotation!");
				if (undefined !== this.rotation)
					throw new Error("-r '" + name + "': too many rotations!");
				name = parseInt(argv[argi]);
				if ((name != 0) && (name != 90) && (name != 180) && (name != 270))
					throw new Error("-r: " + name + ": invalid rotation!");
				this.rotation = name;
				break;
			case "-s":
				argi++;
				if (argi >= argc)
					throw new Error("-s: no signature!");
				if (null !== this.signature)
					throw new Error("-s '" + name + "': too many signatures!");
				name = argv[argi];
				if (name.split('.').length != 3)
					throw new Error("-s: " + name + ": invalid signature!");
				this.signature = name;
				break;
			case "-v":
				this.verbose = true;
				break;
			case "-t":
				if (++argi >= argc)
					throw new Error("-t: no build target!");
				if (undefined === this.buildTarget)
					this.buildTarget = argv[argi];
				else
					this.buildTarget = this.buildTarget + " " + argv[argi];
				break;
			case "-x":
				argi++;
				if (argi >= argc)
					throw new Error("-x: no host");
				name = argv[argi];
				if (undefined !== this.xsbug)
					throw new Error("-x '" + name + "': only one!");
				name = name.split(":");
				this.xsbug = {
					host: name[0],
					port: name[1]
				};
				break;
			case "-l":
				this.xsbugLaunch = "log";
				this.reportWarning(null, 0, "-l deprecated. use -dl instead.");				
				break;
			case "-tc":
				this.typeCheck = true;
				break;
			case "-lc":
				this.lintCheck = true;
				break;
			default:
				name = argv[argi];
				let split = name.split("=");
				if (split.length >= 2) {
					const property = split.shift();
					this.config[property] = split.join("=");
				}
				else {
					if (this.manifestPath)
						throw new Error("'" + name + "': too many manifests!");
					path = this.resolveFilePath(name);
					if (path)
						this.manifestPath = path;
					else if (name.startsWith("http://") || name.startsWith("https://"))
						this.manifestPath = name;
					else
						throw new Error("'" + name + "': manifest not found!");
				}
				break;
			}
		}
		if (!this.fullplatform) {
			this.fullplatform = this.platform = this.currentPlatform;
			this.environment.PLATFORM = this.platform;
			this.environment.FULLPLATFORM = this.platform;
		}
		path = this.environment.MODDABLE + this.slash + "modules" + this.slash + "network" + this.slash + "ble" + this.slash;
		if ("esp32" == this.platform) {
			path += "nimble";		// Bluedroid is legacy; esp32 builds use NimBLE
/**/			let subclass = this.getenv("ESP32_SUBCLASS");
/**/			if (undefined === subclass)
/**/				subclass = "esp32";
/**/			this.environment.ESP32_SUBCLASS = subclass;
		}
		else if ("mac" == this.platform || "win" == this.platform || "lin" == this.platform)
			path += "sim";
		else
			path += this.platform;
		this.environment.BLEMODULEPATH = path;

		let userHome;
		if ("win" == this.currentPlatform){
			userHome = this.getenv("USERPROFILE");
		}else if ("mac" == this.currentPlatform || "lin" == this.currentPlatform){
			userHome = this.getenv("HOME");
		}
		if (userHome !== undefined) this.environment.USERHOME = userHome; 

		if (this.manifestPath) {
			if (this.manifestPath.startsWith("http://") || this.manifestPath.startsWith("https://")) {
				const url = new URL(this.manifestPath);
				const directory = "repos/" + url.hostname + url.pathname;
				if (directory.endsWith(".git"))
					directory = directory.slice(0, -4);

				const parts = directory.split("/");
				const path = this.createDirectories(this.outputPath ?? this.buildPath, "tmp", parts.at(-1));
				const manifest = {
					include: [
						{
							git: url.origin + url.pathname
						}
					]
				};
				if (url.hash)
					manifest.include[0].include = url.hash.slice(1);
				this.manifestPath = path + "/generated_manifest.json";
				this.writeFileString(this.manifestPath, JSON.stringify(manifest, null, "\t"));

				this.currentDirectory = this.mainPath = path;
			}
			else {
				var parts = this.splitPath(this.manifestPath);
				this.currentDirectory = this.mainPath = parts.directory;
			}
		}
		else {
			path = this.resolveFilePath("." + this.slash + "manifest.json");
			if (path)
				this.manifestPath = path;
			else {
				path = this.resolveFilePath(".." + this.slash + "manifest.json");
				if (path)
					this.manifestPath = path;
				else
					throw new Error("no manifest!");
			}
			this.mainPath = this.currentDirectory;
		}
		var parts = this.splitPath(this.mainPath);
		this.environment.NAME = parts.name + parts.extension;
		if (!this.outputPath)
			this.outputPath = this.buildPath;
		if (!this.platform)
			this.platform = this.currentPlatform;
		if (this.platform.startsWith("x-"))
			this.format = null;
		else if (!this.format)
			this.format = "UNDEFINED";
		this.bitmapExtension = (this.format == "monochromealigned") ? ".bm4" : ".bmp";
		if (this.platform == "mac")
			this.environment.SIMULATOR = `${this.moddablePath}/build/bin/mac/${this.build}/mcsim.app`;
		else if (this.platform == "win")
			this.environment.SIMULATOR = `${this.moddablePath}\\build\\bin\\win\\${this.build}\\mcsim.exe`;
		else if (this.platform == "lin")
			this.environment.SIMULATOR = `${this.moddablePath}/build/bin/lin/${this.build}/mcsim`;
			
		this.environment.BUILD_SIMULATOR = this.moddablePath + this.slash + "build" + this.slash + "simulators";
	}
	concatProperties(object, properties, flag) {
		if (properties) {
			for (let name in properties) {
				let property = properties[name];
				if (flag) {
					if (property instanceof Array)
						property = property.map(item => this.resolveSource(item));
					else if (typeof property == "string")
						property = this.resolveSource(property);
				}
				object[name] = this.concatProperty((name in object) ? object[name] : [], property);
			}
		}
	}
	concatProperty(array, value) {
		if ((value instanceof Array) || (typeof value == "string"))
			return array.concat(value);
		return array;
	}
	createFolder(path, folder) {
		const names = folder.split(this.slash);
		for (let name of names) {
			path += this.slash + name;
			this.createDirectory(path)
		}
	}
	includeManifest(it) {
		var currentDirectory = this.currentDirectory;
		if ("string" == typeof it) {
			this.includeManifestPath(this.resolveVariable(it));
		}
		else {
			let { git, branch, tag, manifest = "manifest.json" } = it;
			if (!git)
				throw new Error("no git!");
			let repo = this.resolveVariable(git);
			if (this.windows)
				repo = repo.replace(/\\/g, "/");
			let url = new URL(repo);
			
			let directory = "repos/" + url.hostname + url.pathname;
			if (directory.endsWith(".git"))
				directory = directory.slice(0, -4);
			if (branch)
				directory += "/" + branch;
			if (tag)
				directory += "/" + tag;
			
			let parts = directory.split("/");
			let path = this.createDirectories(this.outputPath, "tmp", this.environment.NAME);
			directory = path + this.slash + parts.join(this.slash);
			
			if (this.buildTarget != "clean") {
				if (this.isDirectoryOrFile(directory) == 0) {
					for (let part of parts) {
						path += this.slash + part;
						this.createDirectory(path);
					}
					this.currentDirectory = path;
					this.report("# git clone " + repo + " to path " + path);
					let result;
					if (branch)
						result = this.spawn("git", "clone", "-b", branch, repo, ".");
					else
						result = this.spawn("git", "clone", repo, ".");
					if (result != 0)
						throw new Error("git failed!");
					if (tag) {
						result = this.spawn("git", "-c", "advice.detachedHead=false", "checkout", tag);
						if (result != 0)
							throw new Error("git failed!");
					}
				}
			}
// 			else {
// 				this.currentDirectory = directory;
// 				this.report("# git pull " + name);
// 				this.spawn("git", "pull");
// 			}
			if (this.isDirectoryOrFile(directory) < 0) {
				if (typeof manifest == "string") {
					this.includeManifestPath(directory + this.slash + this.resolveVariable(manifest));
				}
				else {
					this.currentDirectory = directory;
					manifest = this.parseManifest(null, manifest);
					manifest.directory = directory;
				}
			}
		}
		this.currentDirectory = currentDirectory;
	}
	includeManifestPath(include) {
		let path = this.resolveFilePath(include);
		if (!path) {
			path = this.resolveDirectoryPath(include);
			if (path)
				path = this.resolveFilePath(path + this.slash + "manifest.json");
			if (!path)
				throw new Error("'" + include + "': manifest not found!");
		}
		if (!this.manifests.already[path]) {
			var parts = this.splitPath(path);
			this.currentDirectory = parts.directory;
			var manifest = this.parseManifest(path);
			manifest.directory = parts.directory;
		}
	}
	matchPlatform(platforms, name, simple) {
		let parts = name.split("/");
		while (parts.length) {
			let partial = parts.join("/");
			for (let n in platforms) {
				if (n.endsWith("/*")) {
					let head = n.slice(0, -1);
					if (partial.startsWith(head))
						return platforms[n];
				}
				else if (n.startsWith("*/")) {
					let tail = n.slice(1);
					if (partial.endsWith(tail))
						return platforms[n];
				}
				else if (partial === n)
					return platforms[n];
			}
			parts.length -= 1;
		}

		if (simple)
			return;

		for (let n in platforms) {
			if ("..." === n)
				return platforms[n];
		}
	}
	mergeManifest(all, manifest) {
		var currentDirectory = this.currentDirectory;
		this.currentDirectory = manifest.directory;

		if (this.platform == "zephyr") {
			var len = manifest.zephyrOverlay?.length;
			for (var i = 0; i < len; i++) {
				var path = manifest.zephyrOverlay[i];
				if (path[0] == ".") {
					path = this.resolvePath(manifest.directory + this.slash + path);
					manifest.zephyrOverlay[i] = path;
				}
			}
		}

		this.mergePlatform(all, manifest);

		if ("platforms" in manifest) {
			let platforms = manifest.platforms;
			let platform = this.matchPlatform(platforms, this.fullplatform, false);
			if (platform)
				this.mergePlatform(all, platform);
			delete manifest.platforms;
		}
		this.currentDirectory = currentDirectory;
	}
	mergeDependencies(manifests) {
		manifests.forEach(manifest => {
			manifest.dependencies?.forEach(dep => {
				var found = false;
				for (const cmp of this.manifest.dependency) {
					if (cmp.namespace != dep.namespace) continue;
					if (cmp.name != dep.name) continue;
					if (cmp.idf != dep.idf) continue;
					found = true;
				}
				if (!found)
					this.manifest.dependency.push(dep);
			});
		});
	}
	mergeNodeRed(manifests) {
		if (!this.environment.NODEREDMCU)
			return;
		this.nodeRedExtracts = new Map;
		let nodeTypes = {};

		try {
			const path = this.resolveFilePath(this.resolveVariable("$(NODEREDMCU)/node_types.json"));
			if (path)
				nodeTypes = JSON.parse(this.readFileString(path));
		}
		catch {
		}

		manifests.forEach(manifest => {
			const modules = manifest.modules?.["*"];
			if (!modules) return;

			for (const specifier in modules) {
				const module = modules[specifier];
				if ("object" !== typeof module)
					continue;
				if ("nodered2mcu" !== module.transform)
					return;

				this.currentDirectory = manifest.directory;
				const source = this.resolveFilePath(this.resolveVariable(module.source) + ".json");
				const flows = JSON.parse(this.readFileString(source));

				let credentials;
				if (source.toLowerCase().endsWith(".json")) {
					const path = source.slice(0, -5) + "_cred_mcu.json";
					if (this.resolveFilePath(path))
						credentials = JSON.parse(this.readFileString(path)).credentials;
				}

				const disabledFlows = new Set(flows.filter(node => ("tab" === node.type) && node.disabled).map(node => node.id));
				flows.forEach((node, i) => {
					if (disabledFlows.has(node.z))		// skip disabled nodes, as nodered2mcu does: their manifests may not support this platform
						return;

					let manifest;
					if(("comment" === node.type)&&(node.name?.startsWith("moddable_manifest"))&&(node.info?.startsWith("{"))){
						manifest = JSON.parse(node.info);
					}
					else if (node.d)
						return;
					else if (node.moddable_manifest)
						manifest = {...node.moddable_manifest};
					else if (nodeTypes[node.type])
						manifest = {include: nodeTypes[node.type]};
					else
						return;

					switch (node.type) {
						case "tls-config":
							if (node.ca || credentials?.[node.id]?.cadata)
								this.nodeRedExtracts.set(`${node.id}-ca.der`, source)
							if (node.cert || credentials?.[node.id]?.certdata)
								this.nodeRedExtracts.set(`${node.id}-cert.der`, source)
							if (node.key || credentials?.[node.id]?.keydata)
								this.nodeRedExtracts.set(`${node.id}-key.der`, source)
							break;
						case "mqtt-broker":
							if (node.broker?.startsWith("ws://") || node.broker?.startsWith("wss://"))		// MQTT over WebSocket
								manifest.include = [manifest.include ?? [], "$(MODDABLE)/modules/embedded/network/ws/client"].flat();
							break;
					}

					manifest.directory = this.currentDirectory; 
					const save = this.currentDirectory;
					this.currentDirectory = this.resolveVariable("$(NODEREDMCU)");
					this.parseManifest(source, manifest);
					this.currentDirectory = save;
				});
			}
		});

		// if manifest sets "network": true, include manifest_net.json (as does mcpack)
		const net = this.resolveFilePath(this.resolveVariable("$(MODDABLE)/examples/manifest_net.json"));
		if (!manifests.already[net] && manifests.some(manifest => true === manifest.network)) {
			this.report("# mcconfig include: $(MODDABLE)/examples/manifest_net.json");
			const save = this.currentDirectory;
			this.includeManifestPath(net);
			this.currentDirectory = save;
		}
	}
	mergePlatform(all, platform) {
		this.mergeProperties(all.config, platform.config);
		this.mergeProperties(all.creation, platform.creation);
		if (platform.creation)
			all.creation.has = true;	// indicates that at least  one manifest contains a creation. used by mcconfig.
		this.mergeProperties(all.defines, platform.defines);

		this.concatProperties(all.data, platform.data, true);
		this.concatProperties(all.modules, platform.modules, true);
		this.concatProperties(all.resources, platform.resources, true);
		this.concatProperties(all.ble, platform.ble, true);
		this.concatProperties(all.recipes, platform.recipes);

		all.commonjs = this.concatProperty(all.commonjs, platform.commonjs);
		all.preload = this.concatProperty(all.preload, platform.preload);
		all.strip = platform.strip ? platform.strip : all.strip;
		all.errors = this.concatProperty(all.errors, platform.error);
		all.warnings = this.concatProperty(all.warnings, platform.warning);
		this.mergeProperties(all.run, platform.run);
		this.mergeProperties(all.esp32Config, platform.esp32Config, undefined, "esp32Config");
		this.mergeProperties(all.zephyrConfig, platform.zephyrConfig, undefined, "zephyrConfig");
		this.mergeProperties(all.zephyrShields, platform.zephyrShields);
		this.mergeProperties(all.zephyrOverlay, platform.zephyrOverlay);
		if (platform.typescript) {
			let tsconfig = platform.typescript.tsconfig;
			if (tsconfig) {
				tsconfig = JSON.parse(JSON.stringify(tsconfig), (name, value) => {
					if ("string" === typeof value)
						value = this.resolveVariable(value);
					return value;
				});

				this.mergeProperties(all.typescript.tsconfig, tsconfig, ['compilerOptions']);
				const compilerOptions = tsconfig.compilerOptions;
				for (let name in compilerOptions) {
					let value = compilerOptions[name];
					if ("types" === name)
						value = value.map(path => this.resolveSource(path));
					if ("object" === typeof value) {
						if (value instanceof Array) {
							all.typescript.tsconfig.compilerOptions[name] ??= [];
							all.typescript.tsconfig.compilerOptions[name] = value.concat(all.typescript.tsconfig.compilerOptions[name]); 
						}
						else {
							all.typescript.tsconfig.compilerOptions[name] ??= {};
							this.mergeProperties(all.typescript.tsconfig.compilerOptions[name], value);
						}
					}
					else
						all.typescript.tsconfig.compilerOptions[name] = value;
				}
			}

			all.typescript.compiler = platform.typescript.compiler ?? all.typescript.compiler;
		}
		if (platform.ffi) {
			if (!all.ffi) {
				all.ffi = {
					sources: [],
					functions: {},
				};
			}
			let property = platform.ffi.sources ?? [];
			if (property instanceof Array)
				property = property.map(item => this.resolveSource(item));
			else if (typeof property == "string")
				property = this.resolveSource(property);
			all.ffi.sources = all.ffi.sources.concat(property);
			this.mergeProperties(all.ffi.functions, platform.ffi.functions);
		}
		return;
	}
	mergeProperties(targets, sources, exclude, what) {
		if (sources) {
			for (let name in sources) {
				if (exclude?.includes(name))
					continue;
				let target = targets[name];
				let source = sources[name];
				if (target && source && (typeof target == "object") && (typeof source == "object"))
					this.mergeProperties(target, source, undefined, what);
				else {
					// last one wins, but two manifests disagreeing about a build setting is usually a mistake
					if (what && (undefined !== target) && (target !== source))
						this.reportWarning(null, 0, `${what}: ${name} set to both "${target}" and "${source}" - using "${source}"`);
					targets[name] = source;
				}
			}
		}
	}
	parseBuild(platform) {
		let properties = platform.build;
		if (properties) {
			for (let name in properties) {
				let value = properties[name];
				if (name == "ZEPHYR_BOARD")	
					this.environment[name] = value;
				else if (name == "LIBRARIES" || name == "C_FLAGS") {
					if (undefined == this.environment[name])
						this.environment[name] = value;
					else
						this.environment[name] = `${this.environment[name]} ${value}`;
				}
				else {
					if (typeof value == "string") {
						let shellValue;
						if (name.endsWith(" ?=")) {
							name = name.slice(0, -3);
							if (name in this.environment)
								continue;		// as in make, ?= assigns only a variable not yet defined (here, by a manifest parsed earlier)

							shellValue = this.getenv(name);
							if (undefined !== shellValue)
								value = shellValue;
						}
						if (undefined === shellValue) {
							const dotSlash = "." + this.slash;
							value = this.resolveVariable(value);
							if (value.startsWith(dotSlash)) {
								const path = this.resolveDirectoryPath(dotSlash);
								if (path) {
									if (dotSlash == value)
										value = path;
									else
										value = path + value.slice(1);
								}
							}
						}
					}
					this.environment[name] = value;
				}
			}
		}
	}
	parseManifest(path, manifest) {
		let platformInclude;
		if (!manifest) {
			var buffer = this.readFileString(path);
			try {
				var manifest = JSON.parse(buffer);
			}
			catch (e) {
				var message = e.toString();
				var result = /SyntaxError: ([^:]+: )?([0-9]+): (.+)/.exec(message);
				if (result.length == 4) {
					this.reportError(path, parseInt(result[2]), result[3]);
				}
				throw new Error("'" + path + "': invalid manifest!");;
			}
		}
		if (path)
			this.manifests.already[path] = manifest;
		this.parseBuild(manifest);
		if ("platforms" in manifest) {
			let platforms = manifest.platforms;
			let platform = this.matchPlatform(platforms, this.fullplatform, false);
			if (platform) {
				this.parseBuild(platform);
				platformInclude = platform.include;
				if (platformInclude) {
					if (!("include" in manifest))
						manifest.include = platformInclude;
					else {
						if ("string" === typeof manifest.include)
							manifest.include = [manifest.include];
						manifest.include = manifest.include.concat(platformInclude);
					}
				}
				if ("esp32" == this.platform) {
					if (platform.dependency) {
						manifest.dependencies = [];
						for (let i=0; i<platform.dependency.length; i++) {
							var dep = platform.dependency[i];
//							if (undefined === dep.namespace)
//								dep.namespace = "espressif";
							manifest.dependencies.push(dep);
						}
					}
				}
			}
		}
		if ("include" in manifest) {
			if (manifest.include instanceof Array)
				manifest.include.forEach(include => this.includeManifest(include));
			else
				this.includeManifest(manifest.include);
		}
		this.manifests.push(manifest);
		return manifest;
	}
	resolvePrefix(value) {
		const colon = value.indexOf(":");
		if (colon > 0) {
			value = "~." + value.slice(0, colon) + "/" + value.slice(colon + 1);
		}
		return value;
	}
	resolveSlash(value) {
		if (this.windows)
			value = value.replace(/\//g, "\\");
		return value;
	}
	resolveSource(sourceIn) {
		var source = ("string" == typeof sourceIn) ? sourceIn : sourceIn.source;
		var result = this.resolveVariable(source);
		var slash = result.lastIndexOf(this.slash);
		if (slash < 0)
			throw new Error("'" + source + "': path not found!");
		var directory = this.resolveDirectoryPath(result.slice(0, slash));
		if (!directory)
			throw new Error("'" + source + "': directory not found!");
		result = directory + result.slice(slash);
		if ("string" == typeof sourceIn)
			return result;
		return {...sourceIn, source: result};
	}
	get stringSources() {		// each language can have several files
		return this.stringFiles.flatMap(file => [file.source, ...(file.sources ?? [])]);
	}
	resolveVariable(value) {
		value = value.replace(/\$\(([^\)]+)\)/g, (offset, value) => {
			if (value in this.environment)
				return this.environment[value];
			return this.getenv(value);
		});
		return this.resolveSlash(value);
	}
	run() {
		// merge manifests
		var path = this.manifestPath;
		this.manifests = [];
		this.manifests.already = {};
		var manifest = this.parseManifest(this.manifestPath);
		manifest.directory = this.mainPath;

		this.mergeNodeRed(this.manifests);

		this.manifest = {
			config:{},
			creation:{},
			defines:{},
			dependency:[],
			data:{},
			modules:{},
			resources:{},
			ble:{},
			recipes:{},
			preload:[],
			strip:[],
			commonjs:[],
			errors:[],
			warnings:[],
			run:{},
			typescript: {compiler: "tsc", tsconfig: {compilerOptions: {}}},
			esp32Config:{},
			zephyrConfig:{},
			zephyrShields:{},
			zephyrOverlay:{},
		};
		this.manifests.forEach(manifest => this.mergeManifest(this.manifest, manifest));

		this.mergeDependencies(this.manifests);
	
		if (this.manifest.errors.length) {
			this.manifest.errors.forEach(error => { this.reportError(null, 0, error); });
			throw new Error("incompatible platform!");
		}
		if (this.manifest.warnings.length) {
			this.manifest.warnings.forEach(warning => { this.reportWarning(null, 0, warning); });
		}

		// apply rules
		this.dataFiles = [];
		this.dataFiles.already = {};
		this.dataFolders = [];
		this.dataFolders.already = {};

		this.jsFiles = [];
		this.jsFiles.already = {};
		this.jsFolders = [];
		this.jsFolders.already = {};

		this.cFiles = [];
		this.cFiles.already = {};
		this.cFolders = [];
		this.cFolders.already = {};
		this.hFiles = [];
		this.hFiles.already = {};
		this.javaFiles = [];
		this.javaFiles.already = {};
		
		this.tsFiles = [];
		this.tsFiles.already = {};
		this.dtsFiles = [];
		this.dtsFiles.already = {};
		
		this.cdvFiles = [];
		this.cdvFiles.already = {};
		
		this.nodered2mcuFiles = [];
		this.nodered2mcuFiles.already = {};

		this.resourcesFiles = [];
		this.resourcesFiles.already = {};
		this.resourcesFolders = [];
		this.resourcesFolders.already = {};

		this.bmpColorFiles = [];
		this.bmpColorFiles.already = {};
		this.bmpAlphaFiles = [];
		this.bmpAlphaFiles.already = {};
		this.bmpFontFiles = [];
		this.bmpFontFiles.already = {};
		this.bmpMaskFiles = [];
		this.bmpMaskFiles.already = {};
		this.clutFiles = [];
		this.clutFiles.already = {};
		this.clutFiles.current = "";
		this.imageFiles = [];
		this.imageFiles.already = {};
		this.outlineFontFiles = [];
		this.outlineFontFiles.already = {};
		this.soundFiles = [];
		this.soundFiles.already = {};
		this.stringFiles = [];
		this.stringFiles.already = {};
		this.bleServicesFiles = [];
		this.bleServicesFiles.already = {};
		this.zephyrOverlayFiles = [];
		this.pioFiles = [];
		this.pioFiles.already = {};

		this.dependencies = this.manifest.dependency;

		var rule = new DataRule(this);
		rule.process(this.manifest.data);
		var rule = new ModulesRule(this);
		rule.process(this.manifest.modules);
		var rule = new ResourcesRule(this);
		rule.process(this.manifest.resources);
		var rule = new BLERule(this);
		rule.process(this.manifest.ble);

		if (this.platform == "zephyr") {
			for (var result in this.manifest.zephyrOverlay) {
				this.zephyrOverlayFiles.push(this.manifest.zephyrOverlay[result]);
			}
		}

		if (this.signature == null) {
			if (!this.environment.NAMESPACE)
				this.environment.NAMESPACE = "moddable.tech"
			this.signature = this.environment.NAME + "." + this.environment.NAMESPACE;
		}
		var signature = this.signature.split(".").reverse();
		this.environment.DASH_SIGNATURE = signature.join("-");
		this.environment.DOT_SIGNATURE = signature.join(".");
		this.environment.SLASH_SIGNATURE = "/" + signature.join("/");
	}
	unresolvePrefix(value) {
		if (value.startsWith("~.")) {
			value = value.slice(2).replace("/", ":");
		}
		return value;
	}
}

