# MyOS 0.1

MyOS is an independent operating-system project targeting x86_64 PCs with Intel and AMD processors.

## Current stage

**Milestone 0.1 — kernel foundation**

This first milestone establishes a freestanding 64-bit kernel build, a reproducible linker layout, and cloud CI validation. It is not yet a bootable ISO and does not yet include hardware drivers or a graphical desktop.

## Build locally

Requirements: Clang/LLVM with LLD and NASM.

```sh
make
```

The kernel ELF is written to `build/kernel.elf`.

## Cloud build

GitHub Actions runs on pushes and pull requests, compiles the kernel, and uploads the ELF and build log as workflow artifacts when successful.

Open the **Actions** tab to inspect a build. Download artifacts from a completed run.

## Roadmap

- [x] Establish x86_64 freestanding kernel build
- [ ] Add Limine boot protocol and bootable ISO
- [ ] Add serial logging and QEMU boot smoke test
- [ ] Add memory management and CPU exception handling
- [ ] Add framebuffer graphics and input
- [ ] Add PCI/ACPI and hardware drivers
- [ ] Build the MyOS desktop environment

## Safety

Build and test in emulators first. Never write an image to a physical disk unless the user explicitly requests it and confirms the target device.
