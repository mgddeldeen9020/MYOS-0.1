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

for marker in \
  "MyOS 0.9: Limine handoff reached." \
  "MyOS: memory map validated." \
  "MyOS: memory map entries = " \
  "MyOS: usable regions = " \
  "MyOS: usable memory bytes = " \
  "MyOS: page allocator initialized. Free pages = " \
  "MyOS: page allocation self-test passed." \
  "MyOS: unowned-page rejection passed." \
  "MyOS: page release self-test passed." \
  "MyOS: double-free protection passed." \
  "MyOS: framebuffer initialized." \
  "MyOS 0.9: desktop starting."
do
  if ! grep -Fq "$marker" build/qemu-serial.log; then
    echo "Missing boot marker: $marker"
    cat build/qemu-serial.log || true
    exit 1
  fi
done

echo "QEMU boot, memory-map and page allocator smoke tests passed."
