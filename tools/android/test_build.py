"""不需要 Android SDK 的构建回归检查。"""
import datetime as dt
import os
import subprocess
import tempfile
import unittest
import xml.etree.ElementTree as ET
from pathlib import Path
from unittest import mock

import apk
import build
import toolchain


class AndroidBuildTest(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name)

    def test_snapshot_separates_head_and_local_changes(self):
        def git(*args):
            return subprocess.check_output(["git", *args], cwd=self.root)

        git("init", "-q")
        game = self.root / build.GAME
        for name in build.INPUTS:
            file = game / name
            if not file.suffix and name != ".axproj":
                file = file / "example.txt"
            file.parent.mkdir(parents=True, exist_ok=True)
            file.write_bytes(b"original")
        git("add", "code")
        tree = git("write-tree").decode().strip()
        (game / "Content/example.txt").write_bytes(b"edited")
        (game / "Source/example.txt").unlink()
        (game / "Source/new file.cpp").write_bytes(b"new")
        with mock.patch.object(build, "ROOT", self.root):
            original = dict(build.snapshot(tree, False))
            current = dict(build.snapshot(tree, True))
        self.assertEqual(original["Content/example.txt"], b"original")
        self.assertEqual(current["Content/example.txt"], b"edited")
        self.assertNotIn("Source/example.txt", current)
        self.assertNotIn("Source/new file.cpp", original)
        self.assertEqual(current["Source/new file.cpp"], b"new")

    def test_incremental_copy_preserves_loader_and_removes_stale_inputs(self):
        files = [("Source/main.cpp", b"one")]
        build.sync_source(files + [("Content/old.png", b"old")], self.root)
        loader = self.root / build.LOADER
        loader.parent.mkdir(parents=True)
        loader.write_bytes(b"generated")
        source = self.root / "Source/main.cpp"
        os.utime(source, (1000000000, 1000000000))
        build.sync_source(files, self.root)
        self.assertEqual(source.stat().st_mtime, 1000000000)
        self.assertEqual(loader.read_bytes(), b"generated")
        self.assertFalse((self.root / "Content/old.png").exists())
        with self.assertRaises(RuntimeError):
            build.sync_source([("../bad.cpp", b"")], self.root)

    def test_sdk_without_optional_emulator(self):
        platform = self.root / "platforms/android-36.1"
        platform.mkdir(parents=True)
        (platform / "android.jar").touch()
        self.assertIsNone(toolchain.android_platform(self.root))
        (platform / "framework.aidl").touch()
        self.assertEqual(toolchain.android_platform(self.root), platform)
        with mock.patch.object(toolchain, "ROOT", self.root), mock.patch.dict(os.environ, ANDROID_NDK_HOME=""):
            ndk = self.root / "ndk" / toolchain.NDK_REV
            ndk.mkdir(parents=True)
            properties = ndk / "source.properties"
            properties.write_text("Pkg.Revision = 25")
            self.assertIsNone(toolchain.ndk_path(self.root))
            properties.write_text("Pkg.Revision = " + toolchain.NDK_REV)
            self.assertEqual(toolchain.ndk_path(self.root), ndk.resolve())

    def test_manifest_is_a_non_debuggable_phone_build(self):
        lib = self.root / "libaxmol"
        lib.mkdir()
        (lib / "AndroidManifest.xml").write_text("<manifest><application/></manifest>")
        target = self.root / "manifest.xml"
        with mock.patch.object(apk, "ANDROID", self.root):
            apk.manifest(build.ROOT / build.GAME, dt.datetime(2026, 12, 28, 9), target)
        root = ET.parse(target).getroot()
        ns = "{" + apk.NS + "}"
        self.assertEqual(root.get("package"), "dev.stark.castleguard.blind")
        self.assertGreater(int(root.get(ns + "versionCode")), 2026122401)
        self.assertEqual(root.find("application").get(ns + "debuggable"), "false")
        self.assertNotIn("android.permission.INTERNET", target.read_text())

    def test_all_runtime_assets_and_matching_shaders(self):
        builds = {abi: self.root / abi for abi in build.ABIS}
        for path in builds.values():
            shaders = path / "build/runtime/axslc"
            shaders.mkdir(parents=True)
            (shaders / "example").write_bytes(b"same")
        content = build.ROOT / build.GAME / "Content"
        files = dict(apk.assets(content, builds))
        for name in ("kingdom/layers.json", "kingdom/oath-bow.png", "audio/oath-bell.wav",
                     "config/waves.json", "axslc/example"):
            self.assertIn("assets/" + name, files)
        self.assertNotIn("assets/config/core-waves.json", files)
        self.assertNotIn("assets/fonts/NotoSansSC-Regular.ttf", files)
        (shaders / "example").write_bytes(b"different")
        with self.assertRaises(RuntimeError):
            list(apk.assets(content, builds))

    def test_signing_never_replaces_missing_or_partial_shared_keys(self):
        keys = self.root / "private"
        with mock.patch.dict(os.environ, CG_ANDROID_SIGNING_DIR=str(keys)):
            with self.assertRaises(RuntimeError):
                apk.signing_dir()
            self.assertFalse(keys.exists())
            keys.mkdir()
            (keys / "qa.p12").touch()
            with self.assertRaises(RuntimeError):
                apk.signing_dir()
            (keys / "secret").touch()
            self.assertEqual(apk.signing_dir(), keys.resolve())


if __name__ == "__main__":
    unittest.main()
