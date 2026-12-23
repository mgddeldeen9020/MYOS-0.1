#!/usr/bin/env python3
import hashlib
import importlib.util
import tempfile
import unittest
from pathlib import Path

MODULE_PATH = Path(__file__).with_name("create-update-manifest.py")
SPEC = importlib.util.spec_from_file_location("create_update_manifest", MODULE_PATH)
MODULE = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(MODULE)


class ManifestTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.iso = Path(self.temp.name) / "sample.iso"
        self.payload = b"MyOS test image bytes"
        self.iso.write_bytes(self.payload)

    def test_stable_manifest_has_real_digest_and_size(self):
        manifest = MODULE.build_manifest(
            self.iso, "v1.2.3", "mgddeldeen9020/MYOS-0.1"
        )
        artifact = manifest["artifacts"][0]
        self.assertEqual(manifest["channel"], "stable")
        self.assertEqual(artifact["sha256"], hashlib.sha256(self.payload).hexdigest())
        self.assertEqual(artifact["size"], len(self.payload))
        self.assertIn("/releases/download/v1.2.3/", artifact["url"])
        self.assertFalse(manifest["security"]["installation_allowed"])

    def test_prerelease_uses_beta_channel(self):
        manifest = MODULE.build_manifest(
            self.iso, "v1.2.3-beta.1", "mgddeldeen9020/MYOS-0.1"
        )
        self.assertEqual(manifest["channel"], "beta")

    def test_rejects_invalid_version_tag(self):
        with self.assertRaises(ValueError):
            MODULE.build_manifest(self.iso, "latest", "mgddeldeen9020/MYOS-0.1")

    def test_rejects_empty_iso(self):
        self.iso.write_bytes(b"")
        with self.assertRaises(ValueError):
            MODULE.build_manifest(self.iso, "v1.2.3", "mgddeldeen9020/MYOS-0.1")

    def test_rejects_invalid_repository(self):
        with self.assertRaises(ValueError):
            MODULE.build_manifest(self.iso, "v1.2.3", "not-a-repository")


if __name__ == "__main__":
    unittest.main()
