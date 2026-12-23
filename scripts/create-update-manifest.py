#!/usr/bin/env python3
"""Create MyOS release metadata from a built ISO; never signs or authorizes installs."""
import argparse
import hashlib
import json
import re
from pathlib import Path


def build_manifest(iso_path: Path, tag: str, repository: str) -> dict:
    if not re.fullmatch(r"v[0-9]+\\.[0-9]+\\.[0-9]+(?:[-+][0-9A-Za-z.-]+)?", tag):
        raise ValueError("tag must be a version such as v0.10.0 or v0.10.0-beta.1")
    if not re.fullmatch(r"[A-Za-z0-9_.-]+/[A-Za-z0-9_.-]+", repository):
        raise ValueError("repository must use owner/name form")
    if not iso_path.is_file() or iso_path.stat().st_size == 0:
        raise ValueError("ISO is missing or empty")

    digest = hashlib.sha256()
    with iso_path.open("rb") as stream:
        for chunk in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(chunk)

    version = tag[1:]
    channel = "beta" if ("-" in version or "+" in version) else "stable"
    artifact_name = "myos-x86_64.iso"
    return {
        "schema": 1,
        "product": "MyOS",
        "version": version,
        "channel": channel,
        "architecture": "x86_64",
        "boot_modes": ["bios", "uefi"],
        "minimum_bootloader": "9.2.3",
        "security": {
            "signed": False,
            "installation_allowed": False,
            "note": "Unsigned preview metadata. Verify a release signature before installation."
        },
        "artifacts": [{
            "name": artifact_name,
            "format": "iso",
            "sha256": digest.hexdigest(),
            "size": iso_path.stat().st_size,
            "url": f"https://github.com/{repository}/releases/download/{tag}/{artifact_name}"
        }],
        "release_notes": f"https://github.com/{repository}/releases/tag/{tag}"
    }


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("--iso", required=True, type=Path)
    parser.add_argument("--tag", required=True)
    parser.add_argument("--repository", required=True)
    parser.add_argument("--output", required=True, type=Path)
    args = parser.parse_args()

    manifest = build_manifest(args.iso, args.tag, args.repository)
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_text(json.dumps(manifest, indent=2, sort_keys=True) + "\\n", encoding="utf-8")
    print(f"Created {args.output}: {manifest['version']} ({manifest['channel']}), "
          f"{manifest['artifacts'][0]['size']} bytes, SHA-256 "
          f"{manifest['artifacts'][0]['sha256']}")


if __name__ == "__main__":
    main()
