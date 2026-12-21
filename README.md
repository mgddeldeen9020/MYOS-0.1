# MyOS 0.2

MyOS is an independent operating-system project targeting x86_64 PCs with Intel and AMD processors.

## Current stage

**Milestone 0.2 — kernel diagnostics foundation**

The repository currently builds a freestanding 64-bit kernel ELF. The kernel initializes the legacy COM1 serial port and writes a startup message to serial output and VGA text memory.

This is **not yet a bootable ISO**. A compatible bootloader handoff (planned: Limine), memory-map setup, and emulator boot test are still required before the kernel can be launched as a complete system.

## Build locally

Requirements: Clang/LLVM with LLD, NASM, GNU binutils, and Make.

```sh
make
make verify
```

The kernel ELF is written to `build/kernel.elf`.

## Automatic cloud validation

GitHub Actions runs on pushes to `main`, pull requests, and manual dispatch. It compiles the kernel, verifies the ELF architecture and required symbols, rejects unresolved symbols, and uploads the kernel ELF and build log as artifacts.

Open the **Actions** tab to inspect the latest run and download its artifact.

## Roadmap

- [x] Establish x86_64 freestanding kernel build
- [x] Add COM1 serial initialization and kernel startup logging
- [x] Verify ELF type, architecture, entry symbols, and unresolved symbols in CI
- [ ] Integrate Limine boot protocol
- [ ] Produce a bootable ISO
- [ ] Add QEMU boot smoke test and serial-log assertion
- [ ] Add memory management and CPU exception handling
- [ ] Add framebuffer graphics and keyboard input
- [ ] Add PCI/ACPI and hardware drivers
- [ ] Build the MyOS desktop environment

## Safety

Build and test in emulators first. Never write an image to a physical disk unless the user explicitly requests it and confirms the target device.
