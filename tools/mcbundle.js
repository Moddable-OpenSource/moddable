import {TOOL, FILE} from "tool";

class ShellFile extends FILE {
	constructor(path) {
		super(path)
	}
}

const devices = [
	{ platform:"esp/8285", id:"com.esp8266.8285", targets:[ "main.bin" ] },
	{ platform:"esp/adafruit_oled", id:"com.esp8266.adafruit_oled", targets:[ "main.bin" ] },
	{ platform:"esp/adafruit_st7735", id:"com.esp8266.adafruit_st7735", targets:[ "main.bin" ] },
	{ platform:"esp/buydisplay_ctp", id:"com.esp8266.buydisplay_ctp", targets:[ "main.bin" ] },
	{ platform:"esp/crystalfontz_monochrome_epaper", id:"com.esp8266.crystalfontz_monochrome_epaper", targets:[ "main.bin" ] },
	{ platform:"esp/esp8266_st7789", id:"com.esp8266.esp8266_st7789", targets:[ "main.bin" ] },
	{ platform:"esp/generic_square_huzzah", id:"com.esp8266.generic_square_huzzah", targets:[ "main.bin" ] },
	{ platform:"esp/moddable_display_1", id:"com.moddable.display_1", targets:[ "main.bin" ] },
	{ platform:"esp/moddable_display_3", id:"com.moddable.display_3", targets:[ "main.bin" ] },
	{ platform:"esp/moddable_one", id:"com.moddable.one", targets:[ "main.bin" ] },
	{ platform:"esp/moddable_three", id:"com.moddable.three", targets:[ "main.bin" ] },
	{ platform:"esp/moddable_zero", id:"com.moddable.zero", targets:[ "main.bin" ] },
	{ platform:"esp/nodemcu", id:"com.nodemcu.esp8266", targets:[ "main.bin" ] },
	{ platform:"esp/sharp_memory", id:"com.esp8266.sharp_memory", targets:[ "main.bin" ] },
	{ platform:"esp/sharp_memory_square", id:"com.esp8266.sharp_memory_square", targets:[ "main.bin" ] },
	{ platform:"esp/sparkfun_teensyview", id:"com.esp8266.sparkfun_teensyview", targets:[ "main.bin" ] },
	{ platform:"esp/switch_science_reflective_lcd", id:"com.esp8266.switch_science_reflective_lcd", targets:[ "main.bin" ] },
	{ platform:"esp32/c3_32s_kit", id:"com.esp32.c3_32s_kit", targets:[ "bootloader.bin", "partition-table.bin", "xs_esp32.bin" ] },
	{ platform:"esp32/c3_32s_kit_2m", id:"com.esp32.c3_32s_kit_2m", targets:[ "bootloader.bin", "partition-table.bin", "xs_esp32.bin" ] },
	{ platform:"esp32/c3_devkit_rust", id:"com.esp32.c3_devkit_rust", targets:[ "bootloader.bin", "partition-table.bin", "xs_esp32.bin" ] },
	{ platform:"esp32/c3_touch_1_28", id:"com.esp32.c3_touch_1_28", targets:[ "bootloader.bin", "partition-table.bin", "xs_esp32.bin" ] },
	{ platform:"esp32/esp32_p4x_eye", id:"com.espressif.esp32_p4x_eye", targets:[ "bootloader.bin", "partition-table.bin", "xs_esp32.bin" ] },
	{ platform:"esp32/esp32_thing", id:"com.sparkfun.thing.esp32", targets:[ "bootloader.bin", "partition-table.bin", "xs_esp32.bin" ] },
	{ platform:"esp32/esp32_thing_plus", id:"com.sparkfun.thing_plus.esp32", targets:[ "bootloader.bin", "partition-table.bin", "xs_esp32.bin" ] },
	{ platform:"esp32/esp32c3", id:"com.espressif.esp32c3", targets:[ "bootloader.bin", "partition-table.bin", "xs_esp32.bin" ] },
	{ platform:"esp32/esp32c3_cdc", id:"com.espressif.esp32c3_cdc", targets:[ "bootloader.bin", "partition-table.bin", "xs_esp32.bin" ] },
	{ platform:"esp32/esp32c5", id:"com.espressif.esp32c5", targets:[ "bootloader.bin", "partition-table.bin", "xs_esp32.bin" ] },
	{ platform:"esp32/esp32c5_cdc", id:"com.espressif.esp32c5_cdc", targets:[ "bootloader.bin", "partition-table.bin", "xs_esp32.bin" ] },
	{ platform:"esp32/esp32c6", id:"com.espressif.esp32c6", targets:[ "bootloader.bin", "partition-table.bin", "xs_esp32.bin" ] },
	{ platform:"esp32/esp32c6_cdc", id:"com.espressif.esp32c6_cdc", targets:[ "bootloader.bin", "partition-table.bin", "xs_esp32.bin" ] },
	{ platform:"esp32/esp32c6_gc9a01", id:"com.espressif.esp32c6_gc9a01", targets:[ "bootloader.bin", "partition-table.bin", "xs_esp32.bin" ] },
	{ platform:"esp32/esp32h2", id:"com.espressif.esp32h2", targets:[ "bootloader.bin", "partition-table.bin", "xs_esp32.bin" ] },
	{ platform:"esp32/esp32h2_cdc", id:"com.espressif.esp32h2_cdc", targets:[ "bootloader.bin", "partition-table.bin", "xs_esp32.bin" ] },
	{ platform:"esp32/esp32h2_ili9341", id:"com.espressif.esp32h2_ili9341", targets:[ "bootloader.bin", "partition-table.bin", "xs_esp32.bin" ] },
	{ platform:"esp32/esp32s3", id:"com.espressif.esp32s3", targets:[ "bootloader.bin", "partition-table.bin", "xs_esp32.bin" ] },
	{ platform:"esp32/esp32s3_cdc", id:"com.espressif.esp32s3_cdc", targets:[ "bootloader.bin", "partition-table.bin", "xs_esp32.bin" ] },
	{ platform:"esp32/esp32s3_usb", id:"com.espressif.esp32s3_usb", targets:[ "bootloader.bin", "partition-table.bin", "xs_esp32.bin" ] },
	{ platform:"esp32/ethernet_kit", id:"com.espressif.ethernet_kit", targets:[ "bootloader.bin", "partition-table.bin", "xs_esp32.bin" ] },
	{ platform:"esp32/feather_s3_tft", id:"com.adafruit.feather_s3_tft", targets:[ "bootloader.bin", "partition-table.bin", "xs_esp32.bin" ] },
	{ platform:"esp32/heltec_lora_32", id:"com.heltec.lora_32", targets:[ "bootloader.bin", "partition-table.bin", "xs_esp32.bin" ] },
	{ platform:"esp32/heltec_wifi_kit_32", id:"com.heltec.wifi_kit_32", targets:[ "bootloader.bin", "partition-table.bin", "xs_esp32.bin" ] },
	{ platform:"esp32/kaluga", id:"com.espressif.kaluga", targets:[ "bootloader.bin", "partition-table.bin", "xs_esp32.bin" ] },
	{ platform:"esp32/lilygo_t5s", id:"com.lilygo.t5s", targets:[ "bootloader.bin", "partition-table.bin", "xs_esp32.bin" ] },
	{ platform:"esp32/lilygo_t_camera_plus_s3", id:"com.lilygo.t_camera_plus_s3", targets:[ "bootloader.bin", "partition-table.bin", "xs_esp32.bin" ] },
	{ platform:"esp32/lilygo_t_qt", id:"com.lilygo.t_qt", targets:[ "bootloader.bin", "partition-table.bin", "xs_esp32.bin" ] },
	{ platform:"esp32/lilygo_tcircle_s3", id:"com.lilygo.tcircle_s3", targets:[ "bootloader.bin", "partition-table.bin", "xs_esp32.bin" ] },
	{ platform:"esp32/lilygo_tdisplay_s3", id:"com.lilygo.tdisplay_s3", targets:[ "bootloader.bin", "partition-table.bin", "xs_esp32.bin" ] },
	{ platform:"esp32/lilygo_tdisplay_s3_amoled", id:"com.lilygo.tdisplay_s3_amoled", targets:[ "bootloader.bin", "partition-table.bin", "xs_esp32.bin" ] },
	{ platform:"esp32/lilygo_tdisplay_s3_amoled_143", id:"com.lilygo.tdisplay_s3_amoled_143", targets:[ "bootloader.bin", "partition-table.bin", "xs_esp32.bin" ] },
	{ platform:"esp32/lilygo_ttgo", id:"com.lilygo.ttgo", targets:[ "bootloader.bin", "partition-table.bin", "xs_esp32.bin" ] },
	{ platform:"esp32/lolin_c3mini", id:"com.lolin.c3mini", targets:[ "bootloader.bin", "partition-table.bin", "xs_esp32.bin" ] },
	{ platform:"esp32/lolin_c3pico", id:"com.lolin.c3pico", targets:[ "bootloader.bin", "partition-table.bin", "xs_esp32.bin" ] },
	{ platform:"esp32/lolin_s2mini", id:"com.lolin.s2mini", targets:[ "bootloader.bin", "partition-table.bin", "xs_esp32.bin" ] },
	{ platform:"esp32/m5atom_echo", id:"com.m5atom.echo", targets:[ "bootloader.bin", "partition-table.bin", "xs_esp32.bin" ] },
	{ platform:"esp32/m5atom_echo_s3r", id:"com.m5atom.echo_s3r", targets:[ "bootloader.bin", "partition-table.bin", "xs_esp32.bin" ] },
	{ platform:"esp32/m5atom_lite", id:"com.m5atom.lite", targets:[ "bootloader.bin", "partition-table.bin", "xs_esp32.bin" ] },
	{ platform:"esp32/m5atom_lite_echo_base", id:"com.m5atom.lite_echo_base", targets:[ "bootloader.bin", "partition-table.bin", "xs_esp32.bin" ] },
	{ platform:"esp32/m5atom_matrix", id:"com.m5atom.matrix", targets:[ "bootloader.bin", "partition-table.bin", "xs_esp32.bin" ] },
	{ platform:"esp32/m5atom_s3", id:"com.m5atom.s3", targets:[ "bootloader.bin", "partition-table.bin", "xs_esp32.bin" ] },
	{ platform:"esp32/m5atom_s3_echo_base", id:"com.m5atom.s3_echo_base", targets:[ "bootloader.bin", "partition-table.bin", "xs_esp32.bin" ] },
	{ platform:"esp32/m5atom_s3_lite", id:"com.m5atom.s3_lite", targets:[ "bootloader.bin", "partition-table.bin", "xs_esp32.bin" ] },
	{ platform:"esp32/m5atom_s3r", id:"com.m5atom.s3r", targets:[ "bootloader.bin", "partition-table.bin", "xs_esp32.bin" ] },
	{ platform:"esp32/m5atom_s3r_cam", id:"com.m5atom.s3r_cam", targets:[ "bootloader.bin", "partition-table.bin", "xs_esp32.bin" ] },
	{ platform:"esp32/m5atom_s3r_echo_base", id:"com.m5atom.s3r_echo_base", targets:[ "bootloader.bin", "partition-table.bin", "xs_esp32.bin" ] },
	{ platform:"esp32/m5atom_s3r_m12", id:"com.m5atom.s3r_m12", targets:[ "bootloader.bin", "partition-table.bin", "xs_esp32.bin" ] },
	{ platform:"esp32/m5atom_u", id:"com.m5atom.u", targets:[ "bootloader.bin", "partition-table.bin", "xs_esp32.bin" ] },
	{ platform:"esp32/m5core_ink", id:"com.m5core_ink", targets:[ "bootloader.bin", "partition-table.bin", "xs_esp32.bin" ] },
	{ platform:"esp32/m5dial", id:"com.m5dial", targets:[ "bootloader.bin", "partition-table.bin", "xs_esp32.bin" ] },
	{ platform:"esp32/m5dualkey", id:"com.m5dualkey", targets:[ "bootloader.bin", "partition-table.bin", "xs_esp32.bin" ] },
	{ platform:"esp32/m5nanoc6", id:"com.m5nanoc6", targets:[ "bootloader.bin", "partition-table.bin", "xs_esp32.bin" ] },
	{ platform:"esp32/m5nanoh2", id:"com.m5nanoh2", targets:[ "bootloader.bin", "partition-table.bin", "xs_esp32.bin" ] },
	{ platform:"esp32/m5paper", id:"com.m5paper", targets:[ "bootloader.bin", "partition-table.bin", "xs_esp32.bin" ] },
	{ platform:"esp32/m5stack", id:"com.m5stack", targets:[ "bootloader.bin", "partition-table.bin", "xs_esp32.bin" ] },
	{ platform:"esp32/m5stack_core2", id:"com.m5stack.core2", targets:[ "bootloader.bin", "partition-table.bin", "xs_esp32.bin" ] },
	{ platform:"esp32/m5stack_cores3", id:"com.m5stack.cores3", targets:[ "bootloader.bin", "partition-table.bin", "xs_esp32.bin" ] },
	{ platform:"esp32/m5stack_fire", id:"com.m5stack.fire", targets:[ "bootloader.bin", "partition-table.bin", "xs_esp32.bin" ] },
	{ platform:"esp32/m5stamp_s3", id:"com.m5stamp_s3", targets:[ "bootloader.bin", "partition-table.bin", "xs_esp32.bin" ] },
	{ platform:"esp32/m5stick_c", id:"com.m5stick.c", targets:[ "bootloader.bin", "partition-table.bin", "xs_esp32.bin" ] },
	{ platform:"esp32/m5stick_cplus", id:"com.m5stick.cplus", targets:[ "bootloader.bin", "partition-table.bin", "xs_esp32.bin" ] },
	{ platform:"esp32/m5stick_s3", id:"com.m5stick.s3", targets:[ "bootloader.bin", "partition-table.bin", "xs_esp32.bin" ] },
	{ platform:"esp32/m5stopwatch", id:"com.m5stopwatch", targets:[ "bootloader.bin", "partition-table.bin", "xs_esp32.bin" ] },
	{ platform:"esp32/moddable_display_2", id:"com.moddable.display_2", targets:[ "bootloader.bin", "partition-table.bin", "xs_esp32.bin" ] },
	{ platform:"esp32/moddable_display_6", id:"com.moddable.display_6", targets:[ "bootloader.bin", "partition-table.bin", "xs_esp32.bin" ] },
	{ platform:"esp32/moddable_six", id:"com.moddable.six", targets:[ "bootloader.bin", "partition-table.bin", "xs_esp32.bin" ] },
	{ platform:"esp32/moddable_two", id:"com.moddable.two", targets:[ "bootloader.bin", "partition-table.bin", "xs_esp32.bin" ] },
	{ platform:"esp32/moddable_two_io", id:"com.moddable.two_io", targets:[ "bootloader.bin", "partition-table.bin", "xs_esp32.bin" ] },
	{ platform:"esp32/moddable_two_io_v5", id:"com.moddable.two_io_v5", targets:[ "bootloader.bin", "partition-table.bin", "xs_esp32.bin" ] },
	{ platform:"esp32/nesso_n1", id:"com.esp32.nesso_n1", targets:[ "bootloader.bin", "partition-table.bin", "xs_esp32.bin" ] },
	{ platform:"esp32/nodemcu", id:"com.nodemcu.esp32", targets:[ "bootloader.bin", "partition-table.bin", "xs_esp32.bin" ] },
	{ platform:"esp32/oddwires", id:"com.esp32.oddwires", targets:[ "bootloader.bin", "partition-table.bin", "xs_esp32.bin" ] },
	{ platform:"esp32/qtpyc3", id:"com.adafruit.qtpyc3", targets:[ "bootloader.bin", "partition-table.bin", "xs_esp32.bin" ] },
	{ platform:"esp32/qtpyc3_ili9341", id:"com.adafruit.qtpyc3_ili9341", targets:[ "bootloader.bin", "partition-table.bin", "xs_esp32.bin" ] },
	{ platform:"esp32/qtpys2", id:"com.adafruit.qtpys2", targets:[ "bootloader.bin", "partition-table.bin", "xs_esp32.bin" ] },
	{ platform:"esp32/qtpys2_ili9341", id:"com.adafruit.qtpys2_ili9341", targets:[ "bootloader.bin", "partition-table.bin", "xs_esp32.bin" ] },
	{ platform:"esp32/qtpys3", id:"com.adafruit.qtpys3", targets:[ "bootloader.bin", "partition-table.bin", "xs_esp32.bin" ] },
	{ platform:"esp32/qtpys3_cdc", id:"com.adafruit.qtpys3_cdc", targets:[ "bootloader.bin", "partition-table.bin", "xs_esp32.bin" ] },
	{ platform:"esp32/qtpys3_ili9341", id:"com.adafruit.qtpys3_ili9341", targets:[ "bootloader.bin", "partition-table.bin", "xs_esp32.bin" ] },
	{ platform:"esp32/saola_wroom", id:"com.espressif.saola", targets:[ "bootloader.bin", "partition-table.bin", "xs_esp32.bin" ] },
	{ platform:"esp32/saola_wrover", id:"com.espressif.saola_wrover", targets:[ "bootloader.bin", "partition-table.bin", "xs_esp32.bin" ] },
	{ platform:"esp32/waveshare_amoled_175", id:"com.waveshare.amoled_175", targets:[ "bootloader.bin", "partition-table.bin", "xs_esp32.bin" ] },
	{ platform:"esp32/waveshare_amoled_206", id:"com.waveshare.amoled_206", targets:[ "bootloader.bin", "partition-table.bin", "xs_esp32.bin" ] },
	{ platform:"esp32/wemos_oled_lolin32", id:"com.esp32.wemos_oled_lolin32", targets:[ "bootloader.bin", "partition-table.bin", "xs_esp32.bin" ] },
	{ platform:"esp32/wrover_kit", id:"com.esp32.wrover", targets:[ "bootloader.bin", "partition-table.bin", "xs_esp32.bin" ] },
	{ platform:"esp32/ws_esp32c5_1_47", id:"com.waveshare.esp32c5_1_47", targets:[ "bootloader.bin", "partition-table.bin", "xs_esp32.bin" ] },
	{ platform:"esp32/ws_esp32c6_1_47", id:"com.waveshare.esp32c6_1_47", targets:[ "bootloader.bin", "partition-table.bin", "xs_esp32.bin" ] },
	{ platform:"esp32/ws_esp32c6_zero", id:"com.waveshare.esp32c6_zero", targets:[ "bootloader.bin", "partition-table.bin", "xs_esp32.bin" ] },
	{ platform:"esp32/ws_esp32p4_wifi_3_5", id:"com.waveshare.esp32p4_wifi_3_5", targets:[ "bootloader.bin", "partition-table.bin", "xs_esp32.bin" ] },
	{ platform:"esp32/ws_esp32s3_1_3", id:"com.waveshare.esp32s3_1_3", targets:[ "bootloader.bin", "partition-table.bin", "xs_esp32.bin" ] },
	{ platform:"esp32/ws_esp32s3_1_47", id:"com.waveshare.esp32s3_1_47", targets:[ "bootloader.bin", "partition-table.bin", "xs_esp32.bin" ] },
	{ platform:"esp32/ws_esp32s3_touch_1_69", id:"com.waveshare.esp32s3_touch_1_69", targets:[ "bootloader.bin", "partition-table.bin", "xs_esp32.bin" ] },
	{ platform:"esp32/ws_p4_pico", id:"com.waveshare.p4_pico", targets:[ "bootloader.bin", "partition-table.bin", "xs_esp32.bin" ] },
	{ platform:"esp32/wt32_eth01", id:"com.esp32.wt32_eth01", targets:[ "bootloader.bin", "partition-table.bin", "xs_esp32.bin" ] },
	{ platform:"esp32/xiao_esp32c3", id:"com.xiao.esp32c3", targets:[ "bootloader.bin", "partition-table.bin", "xs_esp32.bin" ] },
	{ platform:"esp32/xiao_esp32c3_ili9341", id:"com.xiao.esp32c3_ili9341", targets:[ "bootloader.bin", "partition-table.bin", "xs_esp32.bin" ] },
	{ platform:"esp32/xiao_esp32c5", id:"com.xiao.esp32c5", targets:[ "bootloader.bin", "partition-table.bin", "xs_esp32.bin" ] },
	{ platform:"esp32/xiao_esp32c6", id:"com.xiao.esp32c6", targets:[ "bootloader.bin", "partition-table.bin", "xs_esp32.bin" ] },
	{ platform:"esp32/xiao_esp32s3", id:"com.xiao.esp32s3", targets:[ "bootloader.bin", "partition-table.bin", "xs_esp32.bin" ] },
	{ platform:"esp32/xiao_esp32s3_ili9341", id:"com.xiao.esp32s3_ili9341", targets:[ "bootloader.bin", "partition-table.bin", "xs_esp32.bin" ] },
	{ platform:"esp32/xiao_esp32s3_sense", id:"com.xiao.esp32s3_sense", targets:[ "bootloader.bin", "partition-table.bin", "xs_esp32.bin" ] },
	{ platform:"wasm", id:"com.moddable.wasm", targets:[ "mc.js", "mc.wasm" ] },
];

export default class extends TOOL {
	constructor(argv) {
		super(argv);
		this.moddablePath = this.getenv("MODDABLE");
		if (!this.moddablePath)
			throw new Error("MODDABLE: variable not found!");
		this.debug = false;
		this.environment = { "MODDABLE": this.moddablePath }
		this.make = false;
		this.manifestPath = null;
		this.outputPath = null;
		this.temporary = false;
		this.verbose = false;
		this.windows = this.currentPlatform == "win";
		this.slash = this.windows ? "\\" : "/";
		const argc = argv.length;
		for (let argi = 1; argi < argc; argi++) {
			let option = argv[argi], name, path;
			switch (option) {
			case "-d":
				this.debug = true;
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
			default:
				name = argv[argi];
				if (this.manifestPath)
					throw new Error("'" + name + "': too many manifests!");
				path = this.resolveFilePath(name);
				if (!path)
					throw new Error("'" + name + "': manifest not found!");
				this.manifestPath = path;
				break;
			}
		}
		if (this.manifestPath) {
			const parts = this.splitPath(this.manifestPath);
			this.currentDirectory = parts.directory;
		}
		else {
			const path = this.resolveFilePath("." + this.slash + "manifest.json");
			if (path)
				this.manifestPath = path;
			else
				throw new Error("no manifest!");
		}
		if (!this.outputPath)
			this.outputPath = this.currentDirectory;
			
		var parts = this.splitPath(this.currentDirectory);
		this.environment.NAME = parts.name + parts.extension;
	}
	parseBuild(platform) {
		let properties = platform.build;
		if (properties) {
			for (let name in properties) {
				let value = properties[name];
				if (typeof value == "string")
					this.environment[name] = this.resolveVariable(value);
				else
					this.environment[name] = value;
			}
		}
	}
	parseManifest(path) {
		const buffer = this.readFileString(path);
		try {
			return JSON.parse(buffer);
		}
		catch (e) {
			const message = e.toString();
			const result = /SyntaxError: ([^:]+: )?([0-9]+): (.+)/.exec(message);
			if (result.length == 4) {
				this.reportError(path, parseInt(result[2]), result[3]);
			}
			throw new Error("'" + path + "': invalid manifest!");;
		}
	}
	resolveSlash(value) {
		if (this.windows)
			value = value.replace(/\//g, "\\");
		return value;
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
		const path = this.manifestPath;
		const manifest = this.parseManifest(path);
		this.parseBuild(manifest);
		const store = manifest.bundle ?? manifest.store;
		if (!store) {
			throw new Error("no store!");;
		}
		
		const id = store.id;
		if (!id)
			throw new Error("no id!");;
		const parts = id.split(".");
		if (parts.length != 3)
			throw new Error("invalid id!");;
		const signature = parts.reverse().join(".");
		
		const names = store.devices;
		if (!names)
			throw new Error(`no devices!`);
		const results = [];
		for (let name of names) {
			let gotDevice = false;
			let star = name.lastIndexOf("*");
			if (star >= 0) {
				star = name.slice(0, star) 
				for (let device of devices) {
					if (device.id.indexOf(star) == 0) {
						gotDevice = true;
						if (results.indexOf(device) < 0)
							results.push(device);
					}
					else if (device.platform.indexOf(star) == 0) {
						gotDevice = true;
						if (results.indexOf(device) < 0)
							results.push(device);
					}
				}
			}
			else {
				for (let device of devices) {
					if (device.id == name) {
						gotDevice = true;
						if (results.indexOf(device) < 0)
							results.push(device);
						break;
					}
					if (device.platform == name) {
						gotDevice = true;
						if (results.indexOf(device) < 0)
							results.push(device);
						break;
					}
				}
			}
			if (!gotDevice)
				throw new Error(`device not found: ${name}!`);
		}
		if (results.length == 0)
			throw new Error(`no devices!`);
			
		let icon = store.icon;
		if (!icon)
			icon = "./icon.png";
		let iconPath = this.resolveFilePath(icon);
		if (!iconPath)
			this.reportWarning(null, 0, `icon not found: ${icon}!`);
		
		let custom = store.custom;
		if (!custom)
			custom = "./custom";
		let customPath = this.resolveDirectoryPath(custom);
		if (customPath) {
			const directoryNames = this.enumerateDirectory(customPath);
			for (let directoryName of directoryNames) {
				const directory = customPath + "/" + directoryName;
				if (this.isDirectoryOrFile(directory) < 0) {
					const fileNames = this.enumerateDirectory(directory);
					let gotIcon = false;
					let gotIndex = false;
					for (let fileName of fileNames) {
						if (fileName == "icon.png")
							gotIcon = true;
						else if (fileName == "index.html")
							gotIndex = true;
						else if (fileName.indexOf('.') != 0)
							throw new Error(`unexpected file: ${custom}/${directoryName}/${fileName}!`);
					}
					if (!gotIcon)
						this.reportWarning(null, 0, `icon not found: ${custom}/${directoryName}/icon.png!`);
					if (!gotIndex)
						throw new Error(`missing file: ${custom}/${directoryName}/index.html!`);
				}
				else if (directoryName.indexOf('.') != 0)
					throw new Error(`unexpected file: ${custom}/${directoryName}!`);
			}
		}
		const outputPath = this.outputPath;
		let sourceESP32 = false;
		let sourceWASM = false;
		for (let result of results) {
			if (result.platform.indexOf("esp32") == 0)
				sourceESP32 = true;
			if (result.platform.indexOf("wasm") == 0)
				sourceWASM = true;
		}
		const build = this.debug ? "debug" : "release";
		const name = this.environment.NAME;
		const option = this.debug ? "-d" : "";
		const filePath = (this.windows) ? `${outputPath}\\${id}.bat` : `${outputPath}/${id}.sh`;
		const file = new ShellFile(filePath)
		if (!this.windows) {
			file.line("#!/bin/bash");
			file.line(`OUTPUT=${outputPath}/${id}`);
			file.line(`rm -R $OUTPUT`);
			file.line(`mkdir $OUTPUT`);
			if (sourceESP32)
				file.line(`source $IDF_PATH/export.sh`);
			if (sourceWASM)
				file.line(`source $EMSDK/emsdk_env.sh`);
			for (let result of results) {
				file.line(`echo "# ${result.id}"`);
				file.line(`mcconfig ${option} -m -p ${result.platform} -s ${signature} -t build`);
				file.line(`mkdir $OUTPUT/${result.id}`);
				for (let target of result.targets) {
					file.line(`cp $MODDABLE/build/bin/${result.platform}/${build}/${name}/${target} $OUTPUT/${result.id}/${target}`);
				}
			}
			if (iconPath)
				file.line(`cp ${iconPath} $OUTPUT/icon.png`);
			if (customPath) {
				file.line(`cp -R ${customPath} $OUTPUT`);
			}
			file.line(`rm -f $OUTPUT.zip`);
			file.line(`cd ${outputPath}`);
			file.line(`zip -r ${id}.zip ${id}`);
			file.close();
			if (this.make)
				this.then("bash", filePath);
		}
		else {
			file.line(`set OUTPUT=${outputPath}\\${id}`);
			file.line(`rmdir /s /q %OUTPUT%`);
			file.line(`mkdir %OUTPUT%`);
			if (sourceESP32)
				file.line(`call %IDF_PATH%\\export.bat`);
			if (sourceWASM)
				throw new Error("WASM mcbundle not yet supported on Windows");
			for (let result of results) {
				file.line(`echo "# ${result.id}"`);
				file.line(`call mcconfig ${option} -m -p ${result.platform} -s ${signature} -t build`);
				file.line(`mkdir %OUTPUT%\\${result.id}`);
				for (let target of result.targets) {
					file.line(`copy %MODDABLE%\\build\\bin\\${this.resolveSlash(result.platform)}\\${build}\\${name}\\${target} %OUTPUT%\\${result.id}\\${target}`);
				}
			}
			if (iconPath)
				file.line(`copy ${iconPath} %OUTPUT%\\icon.png`);
			if (customPath)
				file.line(`xcopy ${customPath} %OUTPUT%\\custom /E/H/I`);
				
			file.line(`del /f/q %OUTPUT%.zip`);
			file.line(`cd ${outputPath}`);
			file.line(`tar.exe -a -c -f ${id}.zip ${id}`);
			file.close();
			if (this.make)
				this.then(filePath);
		}
	}
}
