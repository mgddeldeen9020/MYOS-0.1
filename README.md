# MyOS 0.4 — PC

MyOS is an independent operating-system project for x86_64 PCs with Intel and AMD processors. It is not a Linux distribution.

## Current milestone: Limine boot and framebuffer bring-up

The kernel now requests the Limine base protocol and an RGB framebuffer, initializes COM1 serial diagnostics, and renders a first desktop shell through the framebuffer, including desktop shortcuts, a welcome window, taskbar, Start menu preview and search area. The Limine bootloader is kept separate from the kernel.

GitHub Actions builds the freestanding kernel, creates a BIOS/UEFI bootable ISO using the pinned Limine v9.2.3 binary release, and boots that ISO in QEMU. The smoke test checks the kernel's serial messages to confirm that the bootloader handoff and framebuffer initialization were reached.

## Build locally

Install Clang/LLD, NASM, GNU Make, Git, xorriso and QEMU.

```sh
make
make verify
make iso
bash scripts/test-qemu.sh
```

The kernel is written to `build/kernel.elf` and the bootable ISO to `build/myos.iso`.

## Automatic cloud validation

Every push to `main`, pull request, or manual workflow dispatch runs the build and QEMU smoke test. The workflow uploads the kernel, ISO and logs as a downloadable artifact.

## Roadmap

- [x] Freestanding x86_64 kernel build
- [x] COM1 serial diagnostics
- [x] ELF architecture and symbol verification
- [x] Limine boot protocol request and handoff
- [x] BIOS/UEFI ISO packaging
- [x] QEMU boot smoke test with serial assertions
- [x] Initial RGB framebuffer startup screen
- [x] First graphical desktop shell with desktop icons, taskbar and Start menu preview
- [ ] Mouse and keyboard input for clickable controls
- [ ] CPU exception and interrupt handling (IDT)
- [ ] Physical and virtual memory management
- [ ] Keyboard and mouse input
- [ ] PCI and ACPI discovery
- [ ] Graphics subsystem, window manager and desktop shell
- [ ] Storage and filesystem drivers

## Safety and limitations

The ISO is intended for emulator testing first. No workflow writes to a physical disk or changes host boot settings. The current desktop is a visual first milestone: the Start, Search, app shortcuts and window controls are drawn but are not interactive yet. Keyboard/mouse drivers, window management, applications, storage and filesystem support are still future work. Hardware-specific drivers and native installation are not implemented yet.
