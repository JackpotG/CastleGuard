"""离线打包测试，需要 Pillow。实时素材馆的测试在 test_live.py。"""
import json
import tempfile
import unittest
import xml.etree.ElementTree as ET
import zipfile
from pathlib import Path

from PIL import Image

import media
import pixels
import scan
from art import ICONS
from build import ROOT, preserve_previous
from catalog import Library, checksum, crop_png, package


class AssetTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.found = scan.workspace(ROOT)

    def test_art(self):
        """拆出的单图与图页逐像素一致，实时裁切和打包裁切结果相同。"""
        sheets = {}
        frames = [r for r in self.found.rows.values() if "rect" in r]
        self.assertTrue(frames)
        for row in frames:
            sheet = ROOT/row["sheet"]
            if sheet not in sheets:
                with Image.open(sheet) as image:
                    sheets[sheet] = image.convert("RGBA")
            x, y, w, h = row["rect"]
            original = sheets[sheet].crop((x, y, x+w, y+h))
            with Image.open(self.temp(crop_png(sheet, row["rect"]))) as crop:
                self.assertEqual(original.tobytes(), crop.tobytes(), row["path"])
        for sheet in sheets:
            rects = [r["rect"] for r in frames if ROOT/r["sheet"] == sheet]
            for rect in (rects[0], rects[-1]):
                x, y, w, h = rect
                with Image.open(self.temp(pixels.crop(sheet, tuple(rect)))) as crop:
                    self.assertEqual(sheets[sheet].crop((x, y, x+w, y+h)).tobytes(), crop.convert("RGBA").tobytes())

    def temp(self, data):
        file = tempfile.NamedTemporaryFile(suffix=".png")
        self.addCleanup(file.close)
        file.write(data)
        file.flush()
        return Path(file.name)

    def test_vectors(self):
        vectors = [t for p, t in self.found.texts.items() if p.endswith(".svg")]
        self.assertTrue(vectors)
        for text in vectors:
            ET.fromstring(text)

    def test_sizes(self):
        """自写的文件头解析与 Pillow 读数一致。"""
        for file in self.found.files.values():
            if file.suffix.lower() in media.IMAGES - {".icns"}:
                with Image.open(file) as image:
                    self.assertEqual(media.probe(file).get("size"), list(image.size), file)

    def test_previous_edition(self):
        with tempfile.TemporaryDirectory() as tmp:
            base = Path(tmp).resolve()
            old = Library(base/"old", "test", "2026-12-30T16:00:00")
            old.write("作品/光影试稿/01.txt", b"notes")
            old.write(ICONS, b"old")
            old.add(ICONS, "图标", "画稿")
            old.write("目录.json", json.dumps(dict(built=old.when, files=list(old.items.values()))).encode())
            lib = Library(base/"new", "test", "test")
            lib.write(ICONS, b"new")
            lib.add(ICONS, "图标", "画稿")
            preserve_previous(lib, old.root)
            lib.validate()
            self.assertEqual((lib.root/ICONS).read_bytes(), b"new")
            self.assertEqual((lib.root/"作品/光影试稿/01.txt").read_bytes(), b"notes")
            self.assertEqual((lib.root/"作品/本地试稿/20261230-160000"/ICONS).read_bytes(), b"old")
            (old.root/ICONS).write_bytes(b"changed")
            with self.assertRaises(ValueError):
                preserve_previous(Library(base/"bad", "test", "test"), old.root)

    def test_boundaries(self):
        with self.assertRaises(ValueError):
            pixels.check([1, 0, 2, 2], [2, 2])
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder)/"archive"
            lib = Library(root, "test", "test")
            with self.assertRaises(ValueError):
                lib.write("../outside", b"text")
            lib.write("文档.txt", b"test")
            lib.add("文档.txt", "记录", "资料", sources=["missing"])
            with self.assertRaises(ValueError):
                lib.validate()
            manifest = {"文档.txt": checksum(root/"文档.txt")}
            archive = root.with_suffix(".zip")
            package(root, archive, manifest)
            with zipfile.ZipFile(archive) as result:
                self.assertEqual(result.read("archive/文档.txt"), b"test")
            lib.write("other.txt", b"more")
            with self.assertRaises(FileExistsError):
                package(root, archive, manifest)
