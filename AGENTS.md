# Instructions for AI contributors

## Project identity
- MyOS is an independent operating system, not a Linux distribution.
- Target architecture: x86_64, for Intel and AMD CPUs.
- Kernel code is freestanding C and x86_64 assembly.
- Keep bootloader code separate from the MyOS kernel. Limine is the planned bootloader.

## Engineering rules
- Inspect existing files before changing them.
- Make small, reviewable changes and preserve user work.
- Do not claim a feature works unless it has been built and tested.
- Keep the kernel freestanding: no hosted operating-system APIs or libc assumptions.
- Use explicit fixed-width types or compiler-provided primitive types; avoid relying on a host ABI.
- Keep the red zone disabled in kernel code.
- Treat compiler warnings as errors in CI.
- Document architecture assumptions and known limitations.

## Build and validation
- `make` must build `build/kernel.elf`.
- `make clean` may remove only the generated `build/` directory.
- GitHub Actions must validate the kernel build on every push and pull request.
- Add emulator tests only when the boot path is actually implemented.

## Safety and security
- Never write to physical disks or modify host boot settings.
- Never add secrets, tokens, passwords, or private keys to the repository.
- Do not run destructive commands outside generated build directories.
- Do not silently change repository visibility or security settings.
