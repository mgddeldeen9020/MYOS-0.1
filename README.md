# MyOS 0.5 — PC

MyOS is an independent x86_64 PC operating-system project for Intel and AMD systems. It is not a Linux distribution.

## Current milestone: iOS-inspired graphical desktop

The Limine-booted kernel initializes an RGB framebuffer and COM1 diagnostics, then draws an iOS-inspired desktop: gradient wallpaper, app-style icons, a floating dock, a welcome panel and an app-library overlay.

A polling PS/2 mouse driver initializes the auxiliary port, reads three-byte mouse packets, moves a software cursor and detects left-button clicks. Clicking the dock toggles the app-library overlay. This is an early input milestone, not a complete desktop environment: the displayed app icons do not launch real applications yet.

## Build and test

Install Clang/LLD, NASM, GNU Make, Git, xorriso and QEMU.

```sh
make
make verify
make iso
bash scripts/test-qemu.sh
```

The kernel is written to `build/kernel.elf` and the bootable ISO to `build/myos.iso`.

## Automatic cloud validation

Every push to `main`, pull request, or manual workflow dispatch builds the kernel, packages a BIOS/UEFI ISO and runs a QEMU boot smoke test. The workflow uploads the ISO, kernel and logs as an artifact.

## Roadmap

- [x] Freestanding x86_64 kernel build and ELF verification
- [x] Limine boot protocol and BIOS/UEFI ISO
- [x] COM1 diagnostics and QEMU boot smoke test
- [x] RGB framebuffer desktop
- [x] iOS-inspired wallpaper, app icons, welcome panel and floating dock
- [x] PS/2 mouse initialization, pointer movement and left-click detection
- [x] Dock click toggles the app-library overlay
- [ ] USB HID mouse and keyboard support
- [ ] Keyboard input and shortcuts
- [ ] IDT, CPU exceptions and interrupt-driven input
- [ ] Real application launching and window management
- [ ] Physical/virtual memory management, PCI and ACPI
- [ ] Storage and filesystem drivers

## Limitations and safety

The ISO is for emulator testing first. The workflow does not write to a physical disk or change host boot settings. Mouse input currently depends on a PS/2-compatible controller or firmware/virtual-machine PS/2 emulation; native USB HID support is not implemented. App tiles are currently visual placeholders, and only the dock click toggles the app-library overlay. The project is not yet a daily-use operating system.
