#!/usr/bin/env python3
"""把 AGENTS.md 同步到其他 AI 工具读取的规则文件。

AGENTS.md 是唯一需要手写的一份。Claude Code 和 Gemini CLI 支持引用，各自的文件只写一行引用。
Cursor 和 Copilot 得到全文，相对链接按文件所在目录改写。

用法（仓库内任意目录，Windows 用 python）：
    python3 tools/sync_rules.py            # 按当前 AGENTS.md 更新各规则文件
    python3 tools/sync_rules.py --check    # 只检查，不写文件
    python3 tools/sync_rules.py --staged   # 提交钩子使用，按暂存的 AGENTS.md 更新并加入本次提交

退出码 0 表示一致，1 表示需要处理。被手工改过的规则文件不会被覆盖。
"""
import argparse
import hashlib
import os
import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
PREFIX = "[SyncRules]"
SOURCE = "AGENTS.md"
STAMP = re.compile(r"<!-- 由 tools/sync_rules\.py 从 AGENTS\.md 生成，请改 AGENTS\.md。sha256=([0-9a-f]{64}) -->\n\n")
# 指向仓库内文件的 Markdown 链接。跳过网址、页内锚点和绝对路径。
LINK = re.compile(r"(\]\(<?)(?![a-z][a-z0-9+.-]*:|#|/)")

CURSOR = "---\ndescription: CastleGuard 项目规则\nalwaysApply: true\n---\n"
# 规则文件: (文件头, 引用语句。没有引用语句时写入全文)
TARGETS = {
    "CLAUDE.md": ("", "@AGENTS.md\n"),
    "GEMINI.md": ("", "@./AGENTS.md\n"),
    ".cursor/rules/castleguard.mdc": (CURSOR, None),
    ".github/copilot-instructions.md": ("", None),
}


def digest(text):
    return hashlib.sha256(text.encode()).hexdigest()


def render(name, source):
    head, body = TARGETS[name]
    if body is None:
        body = LINK.sub(lambda m: m[1] + "../" * name.count("/"), source)
    return f"{head}<!-- 由 tools/sync_rules.py 从 AGENTS.md 生成，请改 AGENTS.md。sha256={digest(head + body)} -->\n\n{body}"


def untouched(text):
    """文件由本脚本生成，且之后没有被手工修改。"""
    found = STAMP.search(text)
    return bool(found) and digest(text[:found.start()] + text[found.end():]) == found[1]


def git(root, *args):
    return subprocess.run(["git", *args], cwd=root, check=True, stdout=subprocess.PIPE).stdout.decode("utf-8")


def read(path):
    """按统一换行读取，Windows 检出的 CRLF 不算改动。"""
    return path.read_bytes().decode("utf-8").replace("\r\n", "\n") if path.is_file() else None


def staged(root, name):
    listed = git(root, "ls-files", "--", name)
    return git(root, "show", ":" + name).replace("\r\n", "\n") if listed else None


def plan(source, load):
    """返回 (需要更新的 {文件: 内容}, 被手工改过的文件)。"""
    stale, edited = {}, []
    for name in TARGETS:
        now, wanted = load(name), render(name, source)
        if now == wanted:
            continue
        if now is not None and not untouched(now):
            edited.append(name)
        else:
            stale[name] = wanted
    return stale, edited


def write(root, files):
    for name, text in files.items():
        path = root/name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(text.encode())


def sync(root):
    stale, edited = plan(read(root/SOURCE), lambda name: read(root/name))
    if not edited:
        write(root, stale)
    return stale, edited


def sync_index(root):
    """更新暂存区和工作区。暂存区已经一致时什么都不动。"""
    source = staged(root, SOURCE)
    stale, edited = plan(source, lambda name: staged(root, name))
    # 工作区里还没暂存的手工改动同样不能丢。
    edited += [name for name in stale if name not in edited
               and (text := read(root/name)) is not None and not untouched(text)]
    if not stale or edited:
        return stale, edited
    # git commit <文件> 使用一次性的暂存区，钩子加进去的文件会让真正的暂存区落后。
    if Path(os.environ.get("GIT_INDEX_FILE", "")).name.startswith("next-index"):
        raise ValueError("只提交指定文件时不能自动更新规则文件。请先运行 python3 tools/sync_rules.py，"
                         "再用 git add 暂存后提交")
    write(root, stale)
    git(root, "add", "--", *stale)
    return stale, edited


def main(argv=None, root=ROOT):
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--check", action="store_true", help="只检查，不写文件")
    mode.add_argument("--staged", action="store_true", help="按暂存内容更新，并加入本次提交")
    args = parser.parse_args(argv)
    if args.check:
        stale, edited = plan(read(root/SOURCE), lambda name: read(root/name))
    else:
        stale, edited = (sync_index if args.staged else sync)(root)
    for name in edited:
        print(PREFIX, f"{name} 被手工改过，未覆盖。把要保留的内容移到 {SOURCE}，删除这个文件后重新运行", file=sys.stderr)
    if args.check:
        for name in stale:
            print(PREFIX, f"{name} 与 {SOURCE} 不一致，请运行 python3 tools/sync_rules.py", file=sys.stderr)
        failed = bool(stale or edited)
    else:
        failed = bool(edited)
        if not failed:
            for name in stale:
                print(PREFIX, "已更新", name)
    if not failed:
        print(PREFIX, "规则文件一致")
    return int(failed)


if __name__ == "__main__":
    try:
        sys.exit(main())
    except (OSError, ValueError, subprocess.CalledProcessError) as error:
        raise SystemExit(f"{PREFIX} {error}")
