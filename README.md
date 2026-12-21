# MyOS 0.7 — PC

MyOS is an independent x86_64 PC operating-system project for Intel and AMD systems. It is not a Linux distribution.

## Current milestone: MyOS 2026 desktop

The Limine-booted kernel initializes an RGB framebuffer and COM1 diagnostics, then draws a redesigned desktop combining:
- A macOS-inspired top menu/status bar.
- A blue-violet gradient wallpaper.
- Desktop app shortcuts with distinct simple icon glyphs.
- A centered desktop window with macOS-style traffic-light controls.
- A floating iOS-inspired Dock with rounded app icons.
- An App Library overlay.

A polling PS/2 mouse driver initializes the auxiliary port, reads three-byte mouse packets, moves a software cursor and detects left-button clicks. The Dock and desktop shortcuts open basic built-in placeholder views; the window controls close, minimize, and maximize the current window. The app views are still UI prototypes, not full filesystem, browser, media, or settings implementations.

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
- [x] macOS-style menu bar and window controls
- [x] iOS-inspired floating Dock and App Library overlay
- [x] PS/2 mouse initialization, pointer movement and left-click detection
- [x] Dock click toggles the App Library overlay
- [ ] USB HID mouse and keyboard support
- [ ] Keyboard input and shortcuts
- [ ] IDT, CPU exceptions and interrupt-driven input
- [ ] Real application launching and window management
- [ ] Physical/virtual memory management, PCI and ACPI
- [ ] Storage and filesystem drivers

## Limitations and safety

The ISO is for emulator testing first. The workflow does not write to a physical disk or change host boot settings. Mouse input currently depends on a PS/2-compatible controller or firmware/virtual-machine PS/2 emulation; native USB HID support is not implemented. App tiles are currently visual placeholders, and the built-in app views are prototypes rather than complete applications. The project is not yet a daily-use operating system.
