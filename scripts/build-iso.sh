#!/usr/bin/env bash
set -euo pipefail

BUILD_DIR="build"
ISO_ROOT="$BUILD_DIR/iso-root"
LIMINE_DIR="$BUILD_DIR/limine"
LIMINE_VERSION="v9.2.3"

rm -rf "$ISO_ROOT" "$LIMINE_DIR"
mkdir -p "$ISO_ROOT/boot/limine" "$ISO_ROOT/EFI/BOOT"

git clone --depth=1 --branch="${LIMINE_VERSION}-binary" \
  https://github.com/limine-bootloader/limine.git "$LIMINE_DIR"
make -C "$LIMINE_DIR"

cp "$BUILD_DIR/kernel.elf" "$ISO_ROOT/boot/kernel.elf"
cp limine.conf "$ISO_ROOT/limine.conf"
cp "$LIMINE_DIR/limine-bios.sys" "$ISO_ROOT/boot/limine/"
cp "$LIMINE_DIR/limine-bios-cd.bin" "$ISO_ROOT/boot/limine/"
cp "$LIMINE_DIR/limine-uefi-cd.bin" "$ISO_ROOT/boot/limine/"
cp "$LIMINE_DIR/BOOTX64.EFI" "$ISO_ROOT/EFI/BOOT/"

xorriso -as mkisofs \
  -b boot/limine/limine-bios-cd.bin \
  -no-emul-boot -boot-load-size 4 -boot-info-table \
  --efi-boot boot/limine/limine-uefi-cd.bin \
  -efi-boot-part --efi-boot-image --protective-msdos-label \
  "$ISO_ROOT" -o "$BUILD_DIR/myos.iso"

"$LIMINE_DIR/limine" bios-install "$BUILD_DIR/myos.iso"
