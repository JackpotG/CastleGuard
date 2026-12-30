"""实时素材馆测试，只用标准库。在临时项目里放文件，检查不改代码就能入库。"""
import http.client
import json
import os
import plistlib
import struct
import subprocess
import tempfile
import threading
import time
import unittest
import zlib
from pathlib import Path

import publish
import scan
import vault
from art import ART, CONTENT, HERE, SOURCE
from live import LiveLibrary
from serve import Server

ROOT = HERE.parents[1]


def png(width=4, height=4, shade=0):
    def chunk(name, data):
        return struct.pack(">I", len(data)) + name + data + struct.pack(">I", zlib.crc32(name + data))
    rows = b"".join(b"\0" + b"".join(bytes([shade, x, y, 255]) for x in range(width)) for y in range(height))
    return (b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", width, height, 8, 6, 0, 0, 0))
            + chunk(b"IDAT", zlib.compress(rows)) + chunk(b"IEND", b""))


def frame(x, y, w, h):
    return dict(textureRect=f"{{{{{x},{y}}},{{{w},{h}}}}}", textureRotated=False, spriteOffset="{0,0}",
                spriteSize=f"{{{w},{h}}}", spriteSourceSize=f"{{{w},{h}}}")


class LiveTest(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name).resolve()
        self.git("init", "-q")
        self.put("README.md", b"test")
        self.commit()
        self.library = LiveLibrary(self.root)

    def git(self, *args):
        subprocess.run(["git", "-c", "user.name=test", "-c", "user.email=test@localhost", "-c", "commit.gpgsign=false",
                        *args], cwd=self.root, check=True, stdout=subprocess.DEVNULL)

    def commit(self):
        self.git("add", ".")
        self.git("commit", "-qm", "test")

    def put(self, name, data, age=60):
        path = self.root/name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(data)
        when = time.time() - age
        os.utime(path, (when, when))
        return path

    def release(self, files, day="2026-12-30"):
        """按游戏内名称发布一批文件。"""
        paths = {name: self.put(f"tmp/{name}", data) for name, data in files.items()}
        return publish.release(self.root, paths, "test", "测试", day)

    def catalog(self):
        return json.loads(self.library.current()[1])

    def rows(self):
        return {r["path"]: r for r in self.catalog()["files"]}

    def test_new_files_appear(self):
        """目录开着时放入文件，数量随实际文件变化。"""
        self.assertEqual(self.catalog()["counts"].get("美术单图", 0), 0)
        self.put("generated/定稿/旗帜/新旗.png", png(shade=1))
        self.put("generated/废稿/火把/旧火把.png", png(shade=2))
        self.put("generated/待定/城门/新门.png", png(shade=5))
        self.put("generated/草图/随手画.png", png(shade=3))
        self.put("generated/散放.png", png(shade=4))
        self.put("generated/temp/云/试画.png", png(shade=12))
        self.put("docs/截图.png", png(shade=13))
        self.put("generated/定稿/人声.wav", b"not audio")
        data = self.catalog()
        rows = {r["path"]: r for r in data["files"]}
        expected = {
            "generated/定稿/旗帜/新旗.png": ("美术单图", "旗帜", "定稿"),
            "generated/废稿/火把/旧火把.png": (scan.ARCHIVE, "火把", "废稿"),
            "generated/待定/城门/新门.png": ("美术单图", "城门", "待定"),
            "generated/草图/随手画.png": ("美术单图", "草图", "待定"),
            "generated/散放.png": ("美术单图", scan.LOOSE, "待定"),
            "generated/temp/云/试画.png": ("美术单图", "云", "待定"),
            "generated/定稿/人声.wav": ("音效", scan.LOOSE, "定稿"),
        }
        for path, values in expected.items():
            self.assertEqual(tuple(rows[path][k] for k in ("category", "group", "state")), values, path)
        self.assertNotIn("docs/截图.png", rows)
        self.assertEqual(rows["generated/定稿/旗帜/新旗.png"]["size"], [4, 4])
        self.assertEqual([data["counts"][k] for k in ("美术单图", scan.ARCHIVE, "音效")], [5, 1, 1])
        for name, count in data["counts"].items():
            self.assertEqual(count, sum(r["category"] == name for r in [*data["files"], *data["motions"]]))
        (self.root/"generated/散放.png").unlink()
        self.assertEqual(self.catalog()["counts"]["美术单图"], 4)

    def test_new_atlas(self):
        """未登记中文名的图页照样拆图，坏帧只记提醒，不连累其他帧。"""
        self.release({
            "atlas/page.png": png(8, 8),
            "atlas/page.plist": plistlib.dumps(dict(
                metadata=dict(format=3, textureFileName="page.png"),
                frames={"good": frame(0, 0, 4, 4), "outside": frame(6, 6, 4, 4)})),
            "atlas/alone.png": png(shade=5),
            "atlas/broken.plist": b"nothing"})
        data = self.catalog()
        rows = {r["path"]: r for r in data["files"]}
        folder = publish.GAME + "/atlas/2026-12-30_test_"
        self.assertEqual(rows["单图/atlas/page/good.png"]["title"], "good")
        self.assertNotIn("单图/atlas/page/outside.png", rows)
        self.assertEqual(rows[folder + "page.png"]["category"], "整页图集")
        self.assertEqual(rows[folder + "alone.png"]["category"], "美术单图")
        for word in ("outside", "broken.plist"):
            self.assertEqual(sum(word in n for n in data["notices"]), 1, word)
        self.assertEqual(self.library.open("单图/atlas/page/good.png")[:4], b"\x89PNG")

    def test_replaced_game_art(self):
        """游戏素材换新版后，旧原件仍在历史里。"""
        old = png(shade=6)
        self.release({"atlas/icon.png": old})
        self.release({"atlas/icon.png": png(shade=7)})
        rows = {r["path"]: r for r in self.rows().values() if r["path"].endswith(".png")}
        folder = publish.GAME + "/atlas/2026-12-30_test_icon"
        self.assertEqual({p: (r["category"], r["state"]) for p, r in rows.items()},
                         {folder + ".png": (scan.ARCHIVE, "旧版"), folder + "_v2.png": ("美术单图", "游戏内")})
        self.assertEqual(self.library.open(folder + ".png").read_bytes(), old)

    def test_overwritten_script_stays(self):
        """未提交的画稿脚本被覆盖后，旧版仍在历史里。"""
        name = ART + "/icon.cjs"
        self.put(name, b"old")
        self.catalog()
        self.put(name, b"new", age=30)
        kept = [r for r in self.rows().values() if r.get("key") == name]
        self.assertEqual([r["state"] for r in kept], ["旧版"])
        self.assertEqual(self.library.open(kept[0]["path"]).read_bytes(), b"old")

    def test_settle(self):
        """刚写完的文件等稳定后留底，修改时间在未来的文件不会让程序一直等。"""
        now = self.put(ART + "/now.cjs", b"now", age=0)
        later = self.put(ART + "/later.cjs", b"later", age=-3600)
        self.library.current()
        self.assertIsNone(self.library.stamp)
        self.library.settle()
        names = {name for _, name in vault.kept(self.root)}
        self.assertEqual(names, {p.relative_to(self.root).as_posix() for p in (now, later)})

    def test_committed_versions(self):
        """搬迁前提交在旧位置的版本仍能找到。"""
        for name in (CONTENT + "/atlas/icon.png", "docs/references/city/shot.png", "素材/废稿/draft.png"):
            with self.subTest(name):
                old = png(shade=len(name))
                self.put(name, old)
                self.commit()
                (self.root/name).unlink()
                self.commit()
                past = [r for r in self.rows().values() if r["path"].startswith("往期/") and r["path"].endswith(name)]
                self.assertEqual(len(past), 1)
                self.assertEqual(self.library.open(past[0]["path"]).read_bytes(), old)

    def test_unchanged(self):
        self.put("generated/定稿/a.png", png())
        first = self.library.current()
        self.library.stamp = None
        self.assertEqual(self.library.current(), first)

    def test_server(self):
        self.put("generated/定稿/a.png", png())
        server = Server(0, self.library)
        threading.Thread(target=server.serve_forever, daemon=True).start()
        self.addCleanup(server.server_close)
        self.addCleanup(server.shutdown)

        def get(path, **headers):
            link = http.client.HTTPConnection("127.0.0.1", server.server_port, timeout=5)
            try:
                link.request("GET", path, headers=headers)
                reply = link.getresponse()
                return reply.status, reply.read(), reply.headers
            finally:
                link.close()

        asset = "/generated/%E5%AE%9A%E7%A8%BF/a.png"
        status, body, headers = get("/%E7%9B%AE%E5%BD%95.json")
        self.assertEqual(status, 200)
        self.assertIn("generated/定稿/a.png", {r["path"] for r in json.loads(body)["files"]})
        self.assertEqual(get("/%E7%9B%AE%E5%BD%95.json", **{"If-None-Match": headers["ETag"]})[0], 304)
        self.assertEqual(get(asset)[:2], (200, png()))
        self.assertEqual(get(asset, Range="bytes=1-3")[:2], (206, b"PNG"))
        for path in ("/README.md", "/../../etc/passwd", "/.git/config"):
            self.assertEqual(get(path)[0], 404, path)
        self.assertEqual(get("/", Host="example.com")[0], 403)


class RegistryTest(unittest.TestCase):
    def test_registered_entries_exist(self):
        """登记表只补说明。允许新资源没有登记，已登记的条目必须指向真实文件。"""
        sounds = {Path(p).name for p in publish.ledger(ROOT)}
        for name, (title, group, script, note) in scan.read_json("audio.json").items():
            self.assertIn(name, sounds)
            self.assertTrue(title and group and note, name)
            self.assertTrue(not script or (ROOT/script).is_file(), script)
        titles = [r["title"] for r in scan.read_json("motion.json")]
        self.assertEqual(len(titles), len(set(titles)))
        for row in scan.read_json("motion.json"):
            self.assertTrue(row["description"] and row["sources"], row["title"])
            for file in [ROOT/SOURCE/s for s in row["sources"]] + [ROOT/scan.REFS/s for s in row["media"]]:
                self.assertTrue(file.is_file(), file)

    def test_project(self):
        found = scan.workspace(ROOT)
        assets = {p for p in scan.walk(ROOT, scan.HOME)
                  if scan.Rules(scan.read_json("themes.json")["ignore"]).material(p)}
        self.assertEqual(assets - set(found.rows), set())
        self.assertEqual(found.notices, [])
        for row in found.rows.values():
            for link in row.get("sources", []):
                self.assertIn(link, found.rows)


if __name__ == "__main__":
    unittest.main()
