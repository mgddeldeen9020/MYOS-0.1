# MyOS 0.9 — PC

MyOS is an independent x86_64 operating system for Intel and AMD PCs. The long-term target is a safe, daily-use desktop OS. It is not a Linux distribution.

## Current implementation

- Limine BIOS/UEFI boot and freestanding x86_64 kernel.
- RGB framebuffer desktop with a macOS-inspired menu bar, floating Dock, app shortcuts, App Library and basic window controls.
- Polling PS/2 mouse input and software cursor.
- Polling PS/2 keyboard input with desktop shortcuts (1–5, F1–F4, Tab and Escape); interrupt-driven input and text entry are not implemented yet.
- COM1 serial diagnostics.
- Limine physical memory-map validation and usable RAM reporting.
- A 4 KiB physical page-frame allocator using Limine's HHDM mapping and usable memory regions only.
- Boot-time allocation, release, accounting and double-free rejection self-tests.

The page allocator is an early kernel primitive. It is not a virtual-memory manager or general-purpose heap, and it does not yet provide process isolation. App views remain prototypes; the browser, media player, settings and file manager are not yet full applications.

## Build and test

Required tools: Clang/LLD, NASM, GNU Make, Git, xorriso and QEMU.

```sh
make
make verify
make iso
bash scripts/test-qemu.sh
```

Outputs: `build/kernel.elf` and `build/myos.iso`.

## Continuous integration

Every push to `main`, pull request and manual workflow dispatch builds and verifies the kernel, packages a BIOS/UEFI ISO, boots it in QEMU, and checks serial markers for the Limine handoff, validated memory map, page allocator initialization, allocation/release accounting, double-free rejection and framebuffer startup. Build logs and ISO artifacts are uploaded.

## Daily-use roadmap

1. [x] Freestanding x86_64 build, Limine boot, framebuffer and QEMU smoke test.
2. [x] Query and validate Limine physical memory map.
3. [x] Initial physical page-frame allocator (4 KiB pages) and boot self-tests.
4. [ ] Harden page ownership tracking and add allocator unit tests.
5. [ ] Kernel virtual memory and heap allocator.
6. [ ] GDT/IDT, exception handlers, PIC/APIC and timer interrupts.
7. [ ] Interrupt-driven PS/2 keyboard/mouse and USB xHCI/HID.
8. [ ] VFS and persistent disk driver (NVMe/AHCI), partition parsing and filesystem.
9. [ ] Process model, scheduler, user mode, syscalls and memory isolation.
10. [ ] Window manager, input focus, real apps and robust text rendering.
11. [ ] PCI/ACPI, networking, audio, power management and hardware drivers.
12. [ ] Installer, recovery environment, updates, security model and signed releases.
13. [ ] Physical-PC compatibility matrix, data safety and release qualification for MyOS 1.0.

## Safety and limitations

Test the ISO in an emulator first. CI never writes to a physical disk or changes host boot settings. Do not install on a machine containing important data until disk drivers, partition handling, installer safeguards, recovery and hardware testing are complete. MyOS is not currently suitable as a daily-use replacement for Windows or Linux.
