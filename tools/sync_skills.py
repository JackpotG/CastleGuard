#!/usr/bin/env python3
"""Detect and repair drift between same-named CastleGuard skill copies.

One skill lives in several places: the repository's Codex source, the repository's
Claude Code copy, per-machine installs, and other git worktrees. A change made in
another development environment only reaches this machine once it is pulled and the
installed copies are refreshed. This script compares every copy and reports what is
stale. Nothing is written unless --apply or --stamp is passed.

Usage (from anywhere inside the repository):
    python3 tools/sync_skills.py            # report only; fetches the remote first
    python3 tools/sync_skills.py --no-fetch # skip the network step
    python3 tools/sync_skills.py --apply    # refresh installed copies proven stale
    python3 tools/sync_skills.py --stamp    # record the Codex source hash in the Claude copy

Exit code 0 means every copy agrees; 1 means something needs attention.
"""

from __future__ import annotations

import argparse
import hashlib
import os
import re
import shutil
import subprocess
import sys
from pathlib import Path

DEFAULT_SKILL = "castleguard-project-management"
CODEX_ROOT = "tools/codex-skills"
CLAUDE_ROOT = ".claude/skills"
SELF_PATH = "tools/sync_skills.py"

# The Claude copy is derived from the Codex SKILL.md. It records the hash of the Codex
# file it was last reconciled with, so a later change to the Codex source is detected.
DERIVED_STAMP = re.compile(r"<!--\s*derived-from:\s*(\S+)\s+sha256=([0-9a-f]{64})\s*-->")

IGNORED_NAMES = {"__pycache__", ".DS_Store", "Thumbs.db"}


def normalized_digest(data: bytes) -> str:
    """Hash content with CRLF folded to LF so Windows checkouts compare equal."""
    return hashlib.sha256(data.replace(b"\r\n", b"\n")).hexdigest()


def repo_root() -> Path:
    here = Path(__file__).resolve().parent.parent
    if (here / "AGENTS.md").is_file() and (here / "docs").is_dir():
        return here
    for candidate in (Path.cwd().resolve(), *Path.cwd().resolve().parents):
        if (candidate / "AGENTS.md").is_file() and (candidate / "docs").is_dir():
            return candidate
    raise SystemExit("CastleGuard repository root was not found")


def git(root: Path, *args: str, timeout: int = 30) -> tuple[int, bytes]:
    try:
        proc = subprocess.run(["git", *args], cwd=root, capture_output=True, timeout=timeout)
    except (OSError, subprocess.TimeoutExpired):
        return 127, b""
    return proc.returncode, proc.stdout


def git_text(root: Path, *args: str, timeout: int = 30) -> tuple[int, str]:
    code, out = git(root, *args, timeout=timeout)
    return code, out.decode("utf-8", errors="replace").strip()


def list_files(directory: Path) -> list[str]:
    found = []
    for path in sorted(directory.rglob("*")):
        relative = path.relative_to(directory)
        if path.is_file() and not (set(relative.parts) & IGNORED_NAMES) and path.suffix != ".pyc":
            found.append(relative.as_posix())
    return found


class History:
    """Hashes of every committed version of a file, for HEAD and for the upstream branch."""

    def __init__(self, root: Path, upstream: str | None) -> None:
        self.root = root
        self.upstream = upstream
        self._cache: dict[tuple[str, str], set[str]] = {}

    def versions(self, ref: str, path: str) -> set[str]:
        key = (ref, path)
        if key not in self._cache:
            hashes: set[str] = set()
            code, listing = git_text(self.root, "log", "--format=%H", ref, "--", path)
            if code == 0:
                for commit in listing.split():
                    blob_code, blob = git(self.root, "show", f"{commit}:{path}")
                    if blob_code == 0:
                        hashes.add(normalized_digest(blob))
            self._cache[key] = hashes
        return self._cache[key]

    def classify(self, path: str, digest: str) -> str:
        if digest in self.versions("HEAD", path):
            return "STALE"
        if self.upstream and digest in self.versions(self.upstream, path):
            return "UPSTREAM"
        return "DIVERGED"


class Report:
    def __init__(self) -> None:
        self.problems = 0

    def line(self, tag: str, message: str) -> None:
        print(f"{tag:<9} {message}")

    def problem(self, tag: str, message: str) -> None:
        self.problems += 1
        self.line(tag, message)


def other_worktrees(root: Path) -> list[Path]:
    code, listing = git_text(root, "worktree", "list", "--porcelain")
    if code != 0:
        return []
    paths = [Path(line.split(" ", 1)[1]) for line in listing.splitlines() if line.startswith("worktree ")]
    return [p for p in paths if p.resolve() != root.resolve() and p.is_dir()]


def installed_dirs(skill: str) -> dict[str, Path]:
    codex_home = Path(os.environ.get("CODEX_HOME") or Path.home() / ".codex")
    claude_home = Path(os.environ.get("CLAUDE_CONFIG_DIR") or Path.home() / ".claude")
    return {
        "Codex": codex_home / "skills" / skill,
        "Claude": claude_home / "skills" / skill,
    }


def check_remote(root: Path, skill: str, fetch: bool, report: Report) -> str | None:
    paths = [f"{CODEX_ROOT}/{skill}", f"{CLAUDE_ROOT}/{skill}", SELF_PATH]
    if fetch:
        code, _ = git(root, "fetch", "--quiet", timeout=45)
        if code != 0:
            report.line("WARN", "git fetch 失败（可能离线）；远端对比使用上次抓取的结果，规则可能不是最新")
    code, upstream = git_text(root, "rev-parse", "--abbrev-ref", "@{u}")
    if code != 0 or not upstream:
        report.line("WARN", "当前分支没有上游，无法判断其他环境是否改过 skill")
        return None

    _, behind = git_text(root, "rev-list", "--count", f"HEAD..{upstream}", "--", *paths)
    if behind not in ("", "0"):
        _, commits = git_text(root, "log", "--format=%h %s", f"HEAD..{upstream}", "--", *paths)
        report.problem("BEHIND", f"{upstream} 有 {behind} 个提交改动了 skill 文件，本机尚未拉取：")
        for entry in commits.splitlines():
            print(f"            {entry}")
        print("            处理：git status 确认无冲突后 git pull --ff-only，再重新运行本脚本")
    _, ahead = git_text(root, "rev-list", "--count", f"{upstream}..HEAD", "--", *paths)
    if ahead not in ("", "0"):
        report.line("NOTE", f"本机有 {ahead} 个改动 skill 的提交未推送，其他环境暂时看不到")
    _, dirty = git_text(root, "status", "--porcelain", "--", *paths)
    if dirty:
        report.line("NOTE", "skill 文件有未提交改动，其他环境暂时看不到：")
        for entry in dirty.splitlines():
            print(f"            {entry}")
    if behind in ("", "0"):
        report.line("OK", f"与 {upstream} 相比没有未拉取的 skill 改动")
    return upstream


def check_family(
    root: Path,
    family: str,
    skill: str,
    relative_root: str,
    history: History,
    installed: Path,
    apply: bool,
    report: Report,
) -> None:
    canonical = root / relative_root / skill
    if not canonical.is_dir():
        report.line("NOTE", f"{family}: 仓库内没有 {relative_root}/{skill}，跳过")
        return
    files = list_files(canonical)
    copies = [(f"worktree {path}", path / relative_root / skill, False) for path in other_worktrees(root)]
    copies.append((f"installed {installed}", installed, True))

    print(f"-- {family} 版（权威源：{relative_root}/{skill}，{len(files)} 个文件）")
    for label, directory, repairable in copies:
        if not directory.is_dir():
            if repairable:
                report.line("NOTE", f"{label} 未安装，使用仓库源（不是错误）")
            continue
        broken: list[str] = []
        for relative in files:
            source = canonical / relative
            target = directory / relative
            repo_path = f"{relative_root}/{skill}/{relative}"
            if not target.is_file():
                state = "MISSING"
            else:
                digest = normalized_digest(target.read_bytes())
                if digest == normalized_digest(source.read_bytes()):
                    continue
                state = history.classify(repo_path, digest)
            if state in ("MISSING", "STALE") and repairable and apply:
                target.parent.mkdir(parents=True, exist_ok=True)
                shutil.copyfile(source, target)
                report.line("FIXED", f"{label}: {relative} 已按仓库源刷新（原状态 {state}）")
            else:
                broken.append(f"{relative} [{state}]")
        if not broken:
            report.line("OK", f"{label} 与权威源一致")
            continue
        report.problem("OUTDATED", f"{label} 与权威源不一致：")
        for entry in broken:
            print(f"            {entry}")
        if repairable:
            print("            STALE/MISSING：加 --apply 刷新；DIVERGED：副本含来历不明的改动，不会被覆盖，请比对后决定")
            print(f"            比对：diff -ru {canonical} {directory}")
        else:
            print("            这是另一个工作树，请在该工作树内 git pull 或重新检出，不由本脚本改写")
        if any("[UPSTREAM]" in entry for entry in broken):
            print("            UPSTREAM：副本匹配远端的较新版本，先 git pull --ff-only 本仓库")


def check_derived(root: Path, skill: str, stamp: bool, report: Report) -> None:
    codex_skill = root / CODEX_ROOT / skill / "SKILL.md"
    claude_skill = root / CLAUDE_ROOT / skill / "SKILL.md"
    if not codex_skill.is_file() or not claude_skill.is_file():
        return
    current = normalized_digest(codex_skill.read_bytes())
    # Decode bytes directly so the file's own line endings survive a rewrite.
    text = claude_skill.read_bytes().decode("utf-8")
    match = DERIVED_STAMP.search(text)
    source = f"{CODEX_ROOT}/{skill}/SKILL.md"
    print("-- Claude 版是否跟上 Codex 源")
    if stamp:
        replacement = f"<!-- derived-from: {source} sha256={current} -->"
        if match:
            text = text[: match.start()] + replacement + text[match.end():]
        else:
            report.problem("STAMP", "Claude SKILL.md 缺少 derived-from 标记，请先在正文开头手工加入占位行")
            return
        claude_skill.write_bytes(text.encode("utf-8"))
        report.line("STAMPED", f"已记录 Codex 源哈希 {current[:12]}；仅在确认两份规则已对齐后使用")
        return
    if not match:
        report.problem("DRIFT", "Claude SKILL.md 没有 derived-from 标记，无法判断是否落后于 Codex 源")
    elif match.group(2) != current:
        report.problem("DRIFT", f"Codex 源 {source} 在上次对齐后变了（记录 {match.group(2)[:12]}，现在 {current[:12]}）")
        print("            处理：读 Codex 源的新规则，合并进 Claude 版（保留其独有章节），再运行 --stamp")
    else:
        report.line("OK", "Claude 版与 Codex 源的记录哈希一致")


def main() -> int:
    if hasattr(sys.stdout, "reconfigure"):
        sys.stdout.reconfigure(encoding="utf-8", errors="replace")
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--skill", default=DEFAULT_SKILL, help="skill name to check (default: %(default)s)")
    parser.add_argument("--no-fetch", action="store_true", help="do not contact the remote")
    parser.add_argument("--apply", action="store_true", help="refresh installed copies proven to be old versions")
    parser.add_argument("--stamp", action="store_true", help="record the current Codex SKILL.md hash in the Claude copy")
    args = parser.parse_args()

    root = repo_root()
    report = Report()
    print(f"skill: {args.skill}   repo: {root}")

    print("-- 远端")
    upstream = check_remote(root, args.skill, not args.no_fetch, report)
    history = History(root, upstream)
    installs = installed_dirs(args.skill)
    check_family(root, "Codex", args.skill, CODEX_ROOT, history, installs["Codex"], args.apply, report)
    check_family(root, "Claude", args.skill, CLAUDE_ROOT, history, installs["Claude"], args.apply, report)
    check_derived(root, args.skill, args.stamp, report)

    if report.problems:
        print(f"RESULT: {report.problems} 项需要处理，规则可能不是最新，先处理再继续开发")
        return 1
    print("RESULT: 所有同名 skill 副本一致")
    return 0


if __name__ == "__main__":
    sys.exit(main())
