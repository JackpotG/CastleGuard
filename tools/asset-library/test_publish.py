"""发布与统一入口检查的测试，只用标准库和 Git。"""
import json
import subprocess
import tempfile
import unittest
from pathlib import Path

import publish
from art import CONTENT
from publish import CURRENT, GAME, NOTES

DAY = "2026-12-30"


class PublishTest(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name).resolve()
        self.git("init", "-q")
        self.release(b"one")
        self.commit()

    def git(self, *args):
        subprocess.run(["git", "-c", "user.name=test", "-c", "user.email=test@localhost", "-c", "commit.gpgsign=false",
                        *args], cwd=self.root, check=True, stdout=subprocess.DEVNULL)

    def commit(self):
        self.git("add", ".")
        self.git("commit", "-qm", "test")

    def put(self, name, data):
        path = self.root/name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(data)
        return path

    def release(self, data, name="audio/coin.wav"):
        with tempfile.TemporaryDirectory() as stage:
            file = Path(stage)/"new"
            file.write_bytes(data)
            return publish.release(self.root, {name: file}, "synth", "参数甲", DAY)

    def problems(self, word, staged=False):
        found = publish.check(self.root, staged)
        self.assertEqual(len(found), 1, found)
        self.assertIn(word, found[0])

    def test_versions(self):
        """换新版时另存一份，旧原件不动，游戏目录得到新内容。"""
        first = self.root/GAME/f"audio/{DAY}_synth_coin.wav"
        self.assertEqual(self.release(b"one"), {})
        self.assertEqual(self.release(b"two"), {"audio/coin.wav": f"audio/{DAY}_synth_coin_v2.wav"})
        self.release(b"three")
        self.assertEqual(first.read_bytes(), b"one")
        self.assertEqual(publish.ledger(self.root)["audio/coin.wav"], f"audio/{DAY}_synth_coin_v3.wav")
        self.assertEqual((self.root/CONTENT/"audio/coin.wav").read_bytes(), b"three")
        notes = (self.root/GAME/"audio"/NOTES).read_text("utf-8")
        self.assertEqual([notes.count(w) for w in ("参数甲", f"`{DAY}_synth_coin_v2.wav`")], [3, 1])
        self.assertEqual(publish.check(self.root), [])

    def test_unknown_edit_is_not_lost(self):
        """有人直接改了游戏目录时停下，把那一版先发布后才能继续。"""
        live = self.put(CONTENT + "/audio/coin.wav", b"hand made")
        with self.assertRaises(ValueError):
            self.release(b"two")
        self.assertEqual(live.read_bytes(), b"hand made")
        self.problems("不一致")
        self.release(b"hand made")
        self.release(b"two")
        self.assertEqual(publish.check(self.root), [])

    def test_invalid(self):
        for name, data in (("fonts/a.ttf", b"x"), ("audio/deep/a.wav", b"x"), ("audio/a.wav", b"")):
            with self.assertRaises(ValueError):
                self.release(data, name)

    def test_append_only(self):
        original = self.root/GAME/f"audio/{DAY}_synth_coin.wav"
        self.release(b"two")
        original.write_bytes(b"other")
        self.problems("不覆盖")
        original.unlink()
        self.problems("只增不删")
        original.write_bytes(b"one")
        self.assertEqual(publish.check(self.root), [])

    def test_one_place(self):
        for name in ("docs/shot.png", "assets/a.wav", "tools/art/draft.psd"):
            file = self.put(name, b"x")
            self.problems("素材只能放进")
            file.unlink()
        self.put("code/axmol/CastleGuard/proj.android/icon.png", b"x")
        self.assertEqual(publish.check(self.root), [])
        self.put(CONTENT + "/audio/loose.wav", b"x")
        self.problems("没有原件")

    def test_names_and_notes(self):
        folder = "generated/unit/"
        bad = self.put(folder + "knight.png", b"knight")
        self.put(folder + "说明.md", "提示词 knight.png，`2026-12-30_model_step-*.png`".encode())
        self.problems("文件名应为")
        bad.unlink()
        self.put(folder + "2026-12-30_model_step-1.png", b"step")
        self.assertEqual(publish.check(self.root), [])
        self.put(folder + "2026-12-30_model_knight.png", b"knight")
        self.problems("没有写明")

    def test_moved_files_keep_names(self):
        self.put("docs/references/old name.png", b"old shot")
        self.commit()
        (self.root/"generated/references").mkdir(parents=True)
        (self.root/"docs/references/old name.png").rename(self.root/"generated/references/old name.png")
        self.assertEqual(publish.check(self.root), [])

    def test_staged(self):
        """提交前只看暂存区，漏加原件会被拦下。"""
        self.release(b"two")
        self.git("add", CONTENT, CURRENT)
        self.assertEqual(publish.check(self.root), [])
        self.assertTrue(any("原件不存在" in p for p in publish.check(self.root, staged=True)))
        self.git("add", ".")
        self.assertEqual(publish.check(self.root, staged=True), [])
        self.assertEqual(json.loads((self.root/CURRENT).read_text("utf-8")).keys(), {"audio/coin.wav"})


if __name__ == "__main__":
    unittest.main()
