import json
import tempfile
import unittest
import xml.etree.ElementTree as ET
import zipfile
from pathlib import Path

from PIL import Image

from art import CONTENT, ICONS, export_art, png_crop
from build import PLANNER, REFERENCE_FOLDERS, REFS, ROOT, SOURCE, preserve_previous, read_json
from catalog import Library, checksum, package


class AssetTest(unittest.TestCase):
    def test_art(self):
        with tempfile.TemporaryDirectory() as folder:
            lib = Library(Path(folder), "test", "test")
            for family in ["kingdom", "atlas"]:
                for file in (ROOT/CONTENT/family).glob("*"):
                    if file.is_file() and not file.name.startswith("."):
                        lib.copy(file, file.relative_to(ROOT).as_posix())
            for name in [ICONS, *PLANNER]:
                lib.copy(ROOT/name, name)
            export_art(lib)
            frames = set()
            sheets = {}
            for item in lib.items.values():
                for source in item.get("sources", []):
                    self.assertTrue((ROOT/source).is_file(), source)
                if item["ext"] == "SVG":
                    ET.parse(lib.root/item["path"])
                if "rect" not in item:
                    continue
                self.assertNotEqual(item["key"], item["title"], item["key"])
                self.assertNotIn(item["key"], frames)
                frames.add(item["key"])
                sheet = item["sheet"]
                if sheet not in sheets:
                    with Image.open(ROOT/sheet) as image:
                        sheets[sheet] = image.convert("RGBA")
                x, y, w, h = item["rect"]
                original = sheets[sheet].crop((x, y, x+w, y+h))
                with Image.open(lib.root/item["path"]) as crop:
                    self.assertEqual(original.tobytes(), crop.tobytes(), item["key"])
            self.assertEqual({i["sheet"] for i in lib.items.values() if "sheet" in i},
                             {i["path"] for i in lib.items.values() if i["category"] == "整页图集"})
            self.assertEqual(len(frames), sum(i["category"] == "美术单图" for i in lib.items.values()))

    def test_links(self):
        audio = read_json("audio.json")
        self.assertEqual(set(audio), {p.name for p in (ROOT/CONTENT/"audio").glob("*") if not p.name.startswith(".")})
        for title, group, script, note in audio.values():
            self.assertTrue(title and group and note)
            if script:
                self.assertTrue((ROOT/script).is_file(), script)
        referenced = set()
        titles = set()
        for row in read_json("motion.json"):
            self.assertNotIn(row["title"], titles)
            titles.add(row["title"])
            self.assertTrue(row["description"] and row["sources"])
            for p in row["sources"]:
                self.assertTrue((ROOT/SOURCE/p).is_file(), p)
            for p in row["media"]:
                self.assertTrue((ROOT/REFS/p).is_file(), p)
                referenced.add(p)
        for folder in REFERENCE_FOLDERS:
            for p in (ROOT/REFS/folder).rglob("*"):
                animated = p.suffix in (".mp4", ".webm")
                if p.suffix in (".gif", ".webp"):
                    with Image.open(p) as im:
                        animated = im.is_animated
                if animated:
                    self.assertIn(p.relative_to(ROOT/REFS).as_posix(), referenced)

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
            png_crop(Image.new("RGBA", (2, 2)), [1, 0, 2, 2])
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
