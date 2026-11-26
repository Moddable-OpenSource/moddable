# Gecko2 OTA slot test
Copyright 2026 Moddable Tech, Inc.<BR>
Revised: November 25, 2026

These two examples check that a gecko2 image can replace itself. `slot-image` is the firmware that should be running after the update. `slot-install` writes that firmware into the `nextota` partition, calls `complete()`, and restarts the chip.

Both examples include `$(EMBEDDED)/update`, so both link with the 8 KB stub at `0x08000000` and a slot A image at `0x08002000`. `complete()` rejects an image whose reset handler is not inside slot A. `slot-install` also includes `$(EMBEDDED)/system`. `device.system.restart({type: "hard"})` is `NVIC_SystemReset()`, which vectors through the stub. The stub checks the boot mark, copies slot B over slot A, erases the mark, and boots.

Build `slot-image` first and do not flash it. The commands below are a debug build for `gecko2/xg26`.

```shell
cd $MODDABLE/build/devices/gecko2/examples/update/slot-image
mcconfig -d -m -p gecko2/xg26 -t build
```

Turn that ELF into the slot bytes. `objcopy -O binary` starts at `0x08000000`, so the first 8 KB are the stub. `slot.bin` is everything after that. It is generated and is not committed.

```shell
ELF=$MODDABLE/build/bin/gecko2/xg26/debug/slot-image/xs_gecko2.elf
arm-none-eabi-objcopy -O binary "$ELF" /tmp/slot-image.bin
dd if=/tmp/slot-image.bin of=$MODDABLE/build/devices/gecko2/examples/update/slot-install/slot.bin bs=8192 skip=1
```

If `arm-none-eabi-objcopy` is not on `PATH`, use the `objcopy` next to the `arm-none-eabi-gcc` that Simplicity Studio installed.

Flash `slot-install` and leave xsdb connected:

```shell
cd $MODDABLE/build/devices/gecko2/examples/update/slot-install
mcconfig -dl -m -p gecko2/xg26
```

The trace `mark written` means the mark is stored. The device then resets. xsdb drops while the stub copies. When the new image connects, the trace is `slot image`.

If the console stays silent, the stub did not finish the copy. Reflash `helloworld` or `testmc`. A mark that fails the CRC check is erased, and the board boots the previous slot A image instead.
