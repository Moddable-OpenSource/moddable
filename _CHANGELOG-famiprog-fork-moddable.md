# Changelog of the famiprog fork of Moddable

Changes vs. upstream Moddable. Each one is marked in the code w/ a `MODIF <n> by CS w/ Claude` comment, which holds the details.

# MODIF 1 by CS w/ Claude

[tools/mcconfig/nmake.esp32.mk](tools/mcconfig/nmake.esp32.mk), rule `$(SDKCONFIG_H)` (Windows build only). The ESP-IDF reconfigure (slow) ran on **every** build. 2 causes:
- the prerequisite `dependencies` is a phony target (no file), so `sdkconfig.h` was always out of date. Removed it from this rule; `dependencies` still runs before, via `precursor`.
- the "touch" `COPY /B $(SDKCONFIG_H)+,,` doesn't touch a file given w/ a path: it writes a copy in the current dir. Now it `pushd`s into the file's dir first.

NOTE: this issue doesn't seem to be in the Linux make file.

# MODIF 2 by CS w/ Claude

[tools/mcconfig/nmake.esp32.mk](tools/mcconfig/nmake.esp32.mk), after `$(XS_OBJ): $(XS_HEADERS)`. `xsHost.o`, `xsHosts.o`, `xsPlatform.o` include `mc.defines.h` (project defines, e.g. `MODDEF_XS_MODS`), but they are in the shared `LIB_DIR`. They weren't rebuilt when switching to a project w/ other defines (e.g. a mods host vs. a plain app). Now they depend on `$(TMP_DIR)\mc.defines.h`.

NOTE: this issue doesn't seem to be in the Linux make file.

# MODIF 3 by CS w/ Claude

[examples/drivers/m5stickc-imu/main.js](examples/drivers/m5stickc-imu/main.js). The example crashed at startup: it used `globalThis.button.a` / `.b`, which the `m5stick_c*` targets don't define (they define only `globalThis.button.power`, if `enablePowerButton`). Now it uses `device.peripheral.button.A` / `.B` (A = accelerometer, B = gyroscope).
