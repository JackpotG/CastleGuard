"""规则同步脚本的测试，只用标准库和 Git。"""
import contextlib
import io
import os
import shutil
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

import sync_rules
from sync_rules import ROOT, SOURCE, TARGETS

COPILOT = ".github/copilot-instructions.md"
CURSOR = ".cursor/rules/castleguard.mdc"
TEXT = "# 规则\n\n看[规范](docs/a.md#节)、[网站](https://example.com)和[下文](#规则)。\n"


class SyncRulesTest(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name).resolve()
        self.write(SOURCE, TEXT)

    def write(self, name, text):
        path = self.root/name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(text.encode())

    def read(self, name):
        return (self.root/name).read_bytes().decode()

    def run_sync(self, *args):
        with contextlib.redirect_stdout(io.StringIO()), contextlib.redirect_stderr(io.StringIO()):
            return sync_rules.main(args, self.root)

    def git(self, *args, check=True):
        env = {k: v for k, v in os.environ.items() if not k.startswith("GIT_")}
        return subprocess.run(["git", "-c", "user.name=test", "-c", "user.email=test@localhost",
                               "-c", "commit.gpgsign=false", *args],
                              cwd=self.root, check=check, env=env, capture_output=True, text=True)

    def test_sync(self):
        self.assertEqual(self.run_sync("--check"), 1)
        self.assertFalse((self.root/"CLAUDE.md").exists())
        self.assertEqual(self.run_sync(), 0)
        self.assertEqual(self.run_sync("--check"), 0)
        self.assertTrue(self.read("CLAUDE.md").endswith("\n@AGENTS.md\n"))
        self.assertTrue(self.read(CURSOR).startswith("---\n"))
        self.assertIn("](../../docs/a.md#节)", self.read(CURSOR))
        self.assertIn("](../docs/a.md#节)、[网站](https://example.com)和[下文](#规则)", self.read(COPILOT))
        self.write(SOURCE, TEXT + "新规则\n")
        self.assertEqual(self.run_sync("--check"), 1)
        self.assertEqual(self.run_sync(), 0)
        self.assertIn("新规则", self.read(COPILOT))

    def test_manual_edits_are_kept(self):
        """有一份被手工改过时，全部不写，留给人处理。"""
        self.run_sync()
        old = self.read(CURSOR)
        for text in (self.read(COPILOT) + "手写\n", "原有规则\n"):
            self.write(COPILOT, text)
            self.write(SOURCE, TEXT + "新规则\n")
            self.assertEqual(self.run_sync(), 1)
            self.assertEqual(self.run_sync("--check"), 1)
            self.assertEqual((self.read(COPILOT), self.read(CURSOR)), (text, old))

    def test_windows_newlines(self):
        self.run_sync()
        for name in (SOURCE, *TARGETS):
            self.write(name, self.read(name).replace("\n", "\r\n"))
        self.assertEqual(self.run_sync("--check"), 0)

    def hook(self):
        (self.root/"tools").mkdir()
        shutil.copy(ROOT/"tools/sync_rules.py", self.root/"tools")
        self.git("init", "-q")
        hook = self.root/".git/hooks/pre-commit"
        hook.parent.mkdir(exist_ok=True)
        hook.write_text(f'#!/bin/sh\nexec "{Path(sys.executable).as_posix()}" tools/sync_rules.py --staged\n')
        hook.chmod(0o755)
        self.git("add", ".")
        self.git("commit", "-qm", "one")

    def test_commit(self):
        """提交 AGENTS.md 时，规则文件进入同一次提交，未暂存的草稿不进去。"""
        self.hook()
        self.assertEqual(self.git("status", "--porcelain").stdout, "")
        self.write(SOURCE, TEXT + "新规则\n")
        self.git("add", SOURCE)
        self.write(SOURCE, TEXT + "新规则\n草稿\n")
        self.git("commit", "-qm", "two")
        committed = self.git("show", "HEAD:" + COPILOT).stdout
        self.assertIn("新规则", committed)
        self.assertNotIn("草稿", committed)
        self.git("commit", "-qam", "three")
        self.assertIn("草稿", self.git("show", "HEAD:" + COPILOT).stdout)
        self.assertEqual(self.git("status", "--porcelain").stdout, "")

    def test_commit_stops(self):
        """手工改动和只提交指定文件时停下，不丢内容。"""
        self.hook()
        self.write(SOURCE, TEXT + "新规则\n")
        self.assertNotEqual(self.git("commit", "-qm", "two", SOURCE, check=False).returncode, 0)
        mine = self.read(COPILOT) + "手写\n"
        self.write(COPILOT, mine)
        self.git("add", SOURCE)
        self.assertNotEqual(self.git("commit", "-qm", "two", check=False).returncode, 0)
        self.assertEqual(self.read(COPILOT), mine)

    def test_project(self):
        """仓库里的规则文件一致，改写后的链接都能打开。"""
        with contextlib.redirect_stdout(io.StringIO()):
            self.assertEqual(sync_rules.main(["--check"]), 0)
        for name in (SOURCE, CURSOR, COPILOT):
            text = (ROOT/name).read_text("utf-8")
            for link in sync_rules.re.findall(r"\]\(<?([^)#>]+)", text):
                if ":" not in link:
                    self.assertTrue(((ROOT/name).parent/link).exists(), f"{name} {link}")


if __name__ == "__main__":
    unittest.main()
