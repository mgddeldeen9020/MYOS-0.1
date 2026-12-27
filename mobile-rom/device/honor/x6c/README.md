# HONOR X6c device porting intake

Target currently requested by the project owner: HONOR X6c, expected regional SKU NIC-LX2.

This directory is a research intake, not a working device tree. Do not add guessed partition definitions, kernel configs, proprietary blob lists, or flashing scripts.

## Required on-device evidence
Collect these values from the phone while Android is running, using read-only commands where possible:

```sh
adb shell getprop ro.product.manufacturer
adb shell getprop ro.product.model
adb shell getprop ro.product.device
adb shell getprop ro.build.fingerprint
adb shell getprop ro.build.version.release
adb shell getprop ro.build.version.sdk
adb shell getprop ro.build.version.security_patch
adb shell getprop ro.boot.slot_suffix
adb shell getprop ro.boot.verifiedbootstate
adb shell getprop ro.boot.flash.locked
adb shell getprop ro.boot.vbmeta.device_state
adb shell getprop ro.vendor.build.fingerprint
adb shell uname -a
```

These commands read system properties; they do not unlock the bootloader or modify partitions. Some properties may be empty or restricted.

## Bootloader status
From a computer with Android platform-tools installed, use only non-destructive queries:
```sh
adb reboot bootloader
fastboot getvar product
fastboot getvar unlocked
fastboot getvar current-slot
```
Not all HONOR bootloaders expose these variables. A missing variable is not proof of unlockability. Exit fastboot with the device's normal reboot option or `fastboot reboot`.

Do not run `fastboot flashing unlock`, erase, format, flash, or write commands during the research stage.

## Intake checklist
- [ ] Confirm model is NIC-LX2 (not NIC-LX1/NIC-LX3).
- [ ] Record complete build fingerprint and security patch.
- [ ] Record bootloader lock/unlock state.
- [ ] Identify official stock firmware for this exact regional SKU.
- [ ] Verify a tested restore path.
- [ ] Locate matching kernel source and device configuration.
- [ ] Identify required vendor components and licensing constraints.

See `mobile-rom/docs/PORTING_STATUS.md` before proceeding.
