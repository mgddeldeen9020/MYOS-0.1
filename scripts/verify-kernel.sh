#!/usr/bin/env bash
set -euo pipefail

elf="${1:-build/kernel.elf}"

if [[ ! -s "$elf" ]]; then
  echo "ERROR: kernel ELF is missing or empty: $elf" >&2
  exit 1
fi

header="$(readelf -h "$elf")"
grep -q 'ELF64' <<< "$header" || { echo "ERROR: expected ELF64"; exit 1; }
grep -q 'Advanced Micro Devices X86-64' <<< "$header" || { echo "ERROR: expected x86_64 machine"; exit 1; }
grep -q 'EXEC (Executable file)' <<< "$header" || { echo "ERROR: expected executable ELF"; exit 1; }

symbols="$(nm "$elf")"
grep -Eq '[[:space:]]_start$' <<< "$symbols" || { echo "ERROR: missing _start"; exit 1; }
grep -Eq '[[:space:]]kernel_main$' <<< "$symbols" || { echo "ERROR: missing kernel_main"; exit 1; }

undefined="$(nm -u "$elf")"
if [[ -n "$undefined" ]]; then
  echo "ERROR: kernel has unresolved symbols:" >&2
  echo "$undefined" >&2
  exit 1
fi

echo "MyOS kernel verification passed."
readelf -h "$elf" | grep -E 'Class:|Machine:|Entry point address:'
