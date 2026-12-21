# MyOS 0.8 — PC

MyOS is an independent x86_64 operating system for Intel and AMD PCs. The long-term target is a safe, daily-use desktop OS. It is not a Linux distribution.

## Current implementation

- Limine BIOS/UEFI boot and freestanding x86_64 kernel.
- RGB framebuffer desktop with a macOS-inspired menu bar, floating Dock, app shortcuts, App Library and basic window controls.
- Polling PS/2 mouse input and software cursor.
- COM1 serial diagnostics.
- Limine physical memory-map request, validation and reporting of usable RAM regions/bytes.

The memory-map milestone is **discovery and validation only**. It does not yet allocate/free physical pages, establish a kernel heap, or provide process isolation. App views remain prototypes; the browser, media player, settings and file manager are not yet full applications.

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

Every push to `main`, pull request and manual workflow dispatch builds and verifies the kernel, packages a BIOS/UEFI ISO, boots it in QEMU, and checks serial markers for the Limine handoff, validated memory map, usable RAM summary and framebuffer startup. Build logs and ISO artifacts are uploaded.

## Daily-use roadmap

1. [x] Freestanding x86_64 build, Limine boot, framebuffer and QEMU smoke test.
2. [x] Query and validate Limine physical memory map.\n3. [x] Physical page allocator (4 KiB free-list pages) with allocation/release boot self-test.\n4. [ ] Kernel virtual memory and heap allocator.
3. [ ] Physical page-frame allocator with reserved-region safety and unit tests.
4. [ ] Kernel virtual memory and heap allocator.
5. [ ] GDT/IDT, exception handlers, PIC/APIC and timer interrupts.
6. [ ] Interrupt-driven PS/2 keyboard/mouse and USB xHCI/HID.
7. [ ] VFS and persistent disk driver (NVMe/AHCI), partition parsing and filesystem.
8. [ ] Process model, scheduler, user mode, syscalls and memory isolation.
9. [ ] Window manager, input focus, real apps and robust text rendering.
10. [ ] PCI/ACPI, networking, audio, power management and hardware drivers.
11. [ ] Installer, recovery environment, updates, security model and signed releases.
12. [ ] Physical-PC compatibility matrix, data safety and release qualification for MyOS 1.0.

## Safety and limitations

Test the ISO in an emulator first. CI never writes to a physical disk or changes host boot settings. Do not install on a machine containing important data until disk drivers, partition handling, installer safeguards, recovery and hardware testing are complete. MyOS is not currently suitable as a daily-use replacement for Windows or Linux.
