# MyOS Mobile — AOSP ROM

MyOS Mobile is intended to become a complete Android-based operating system, not a launcher app.

## Target
- First device: HONOR X6c, regional model NIC-LX2 (confirm exact SKU before any device-specific work).
- Base: Android Open Source Project (AOSP).
- Product identity: MyOS Mobile, futuristic system UI and first-party apps.

## Important status
This repository currently contains the initial Android app prototype under `mobile/`. That prototype is not a ROM and cannot replace the installed operating system.

The HONOR X6c port is currently in **device research / feasibility assessment**. No verified device tree, vendor tree, kernel source package, boot image, recovery image, or flashable ROM has been produced.

## Porting workspaces
- `device/honor/x6c/`: device-specific research and porting notes.
- `docs/PORTING_STATUS.md`: compatibility findings, blockers, and evidence.
- `docs/BUILD_PLAN.md`: staged AOSP development plan.

## Safety
Do not flash generic images or images intended for another HONOR model. Do not unlock, erase, or write partitions until the exact model, firmware build, partition layout, bootloader state, and a recoverable stock-firmware path are verified. An incorrect image can permanently brick the phone or erase user data.
