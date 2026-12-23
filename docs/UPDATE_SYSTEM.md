# MyOS Update System — Foundation Plan

Status: release-feed foundation implemented on a feature branch. The feed publishes build metadata and checksums only; no client updater or safe installation path exists yet.

## Goals

MyOS updates must be safe, recoverable, verifiable, and usable without risking user files. The updater must never overwrite the only bootable system image.

## Release model

- Publish immutable, versioned releases (for example, `0.10.0`) with a machine-readable release manifest.
- Keep development builds separate from stable releases.
- Every release records the architecture, boot mode support, minimum bootloader/API requirements, artifact names, sizes, and SHA-256 digests.
- Stable releases must be built by CI from a tagged commit; artifacts must not be replaced after publication.

## Manifest format (proposed)

```json
{
  "schema": 1,
  "product": "MyOS",
  "version": "0.10.0",
  "channel": "stable",
  "architecture": "x86_64",
  "artifacts": [
    {
      "name": "myos-x86_64.iso",
      "format": "iso",
      "sha256": "REPLACE_WITH_RELEASE_DIGEST",
      "size": 0
    }
  ],
  "minimum_bootloader": "9.2.3",
  "release_notes": "https://github.com/mgddeldeen9020/MYOS-0.1/releases"
}
```

The example digest and size are placeholders. A release pipeline must generate real values; clients must reject placeholders.

## Update safety requirements

1. Download only from the official MyOS release endpoint over HTTPS.
2. Verify the manifest signature using a public key embedded in the trusted boot/update environment.
3. Verify the downloaded artifact digest and expected size before installation.
4. Never install an artifact for a different architecture or unsupported hardware/boot layout.
5. Use an A/B system partition or an equivalent inactive-slot strategy. Write the new image to the inactive slot while preserving the current bootable slot.
6. Mark the new slot as pending; switch only after all writes and verification succeed.
7. Require a successful boot health check before marking the new slot good.
8. Automatically roll back to the previous known-good slot after a failed or interrupted update.
9. Keep user data separate from the replaceable system image. Updates must not format user data.
10. Log update stages and failures, but never log secrets or private user data.

## Required components, in dependency order

- Persistent storage driver and partition parser.
- Read-only filesystem support, then a writable system/update staging area.
- Cryptographic hash implementation and signature verification.
- Trusted release manifest parser with strict bounds checking.
- Download/network stack (or an offline installer path first).
- A/B slot metadata and atomic boot-slot selection in the boot configuration.
- Recovery environment and rollback tests.
- User-facing updater UI with channel selection, progress, restart prompt, and update history.

## Rollout plan

### U0 — Release pipeline
Implemented as a tagged GitHub Actions workflow on the feature branch. A `v*` tag builds and verifies the kernel, creates the BIOS/UEFI ISO, boots it in QEMU, generates a JSON manifest with the real ISO size and SHA-256, and publishes the ISO plus manifest as a versioned GitHub Release. Manifest generator tests cover stable/beta channel selection, digest/size calculation, and invalid inputs.

Stable discovery endpoint after the first successful stable release:

`https://github.com/mgddeldeen9020/MYOS-0.1/releases/latest/download/myos-update.json`

A beta manifest is available from its exact prerelease tag:

`https://github.com/mgddeldeen9020/MYOS-0.1/releases/download/<tag>/myos-update.json`

The manifest deliberately sets `security.signed` and `security.installation_allowed` to `false`. This is a discovery/preview feed only. It must not be used to install or update a machine until a signing key, signature verification, and trusted client implementation are in place.

### U1 — Offline verified updater
From a recovery environment, install a locally supplied release image only after signature and digest verification. Preserve the current bootable slot.

### U2 — A/B update and rollback
Add inactive-slot writes, pending/known-good state, boot-attempt counters, health checks, and automatic rollback.

### U3 — Online update service
Add HTTPS manifest retrieval, stable/beta channels, download resume, bandwidth/error handling, and user consent before installation.

### U4 — Desktop integration
Add Settings → System → Updates, check-now action, release notes, download/install progress, restart scheduling, and update history.

## Current limitations

The current repository roadmap still lists persistent storage, filesystem support, networking, recovery, and security as unfinished. The tagged release pipeline can publish a checksummed ISO and update manifest, but that is not an update server capable of installing updates. The manifest is unsigned and explicitly disables installation. A safe online updater still requires signing-key management, signature verification in the trusted client, networking, storage, A/B slots, and rollback support.
