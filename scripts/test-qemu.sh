#!/usr/bin/env bash
set -euo pipefail

rm -f build/qemu-serial.log
set +e
timeout 15s qemu-system-x86_64 \
  -machine q35 -m 256M -cdrom build/myos.iso -boot d \
  -display none -serial file:build/qemu-serial.log \
  -no-reboot -no-shutdown
qemu_status=$?
set -e

if [[ "$qemu_status" -ne 124 && "$qemu_status" -ne 0 ]]; then
  echo "QEMU exited unexpectedly with status $qemu_status"
  cat build/qemu-serial.log || true
  exit 1
fi

grep -F "MyOS 0.3: Limine handoff reached." build/qemu-serial.log
grep -F "MyOS 0.3: framebuffer initialized." build/qemu-serial.log
grep -F "MyOS 0.5: iOS-style desktop and mouse loop starting." build/qemu-serial.log
echo "QEMU boot smoke test passed."
