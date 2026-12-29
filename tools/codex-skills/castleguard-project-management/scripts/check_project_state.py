#!/usr/bin/env python3
"""Validate CastleGuard's canonical task pointer and checklist ordering."""

from __future__ import annotations

import re
import subprocess
import sys
from collections import Counter
from pathlib import Path


TASK_ROW = re.compile(
    r"^\|\s*(CG-[A-Z0-9-]+)\s*\|\s*(DONE|NOW|NEXT|LATER|PAUSED)\s*\|"
)
CURRENT_TASK = re.compile(r"当前任务：\*\*(CG-[A-Z0-9-]+)\*\*")
CHECKBOX = re.compile(r"^\s*[-*] \[([ xX])\]\s+")
CHECKLIST_ID = re.compile(r"\*\*(CG-[A-Z0-9-]+)\*\*")
README_TASK = re.compile(r"当前任务[^\n]*\*\*(CG-[A-Z0-9-]+)\*\*")


def find_root(start: Path) -> Path:
    for candidate in (start, *start.parents):
        if (candidate / "AGENTS.md").is_file() and (candidate / "docs").is_dir():
            return candidate
    raise RuntimeError("CastleGuard repository root was not found")


def check_state(status: str, checklist: str, readme: str) -> tuple[list[str], str | None, int]:
    errors: list[str] = []

    if len(re.findall(r"^> Plan-Version: \d{4}-\d{2}-\d{2}$", status, re.MULTILINE)) != 1:
        errors.append("docs/00 must contain exactly one Plan-Version date")

    rows = [match.groups() for line in status.splitlines() if (match := TASK_ROW.match(line))]
    states = dict(rows)
    duplicates = sorted(task_id for task_id, count in Counter(task_id for task_id, _ in rows).items() if count > 1)
    if duplicates:
        errors.append(f"duplicate task IDs in docs/00: {', '.join(duplicates)}")

    now_ids = [task_id for task_id, state in rows if state == "NOW"]
    if len(now_ids) != 1:
        errors.append(f"docs/00 must have exactly one NOW task, found {len(now_ids)}")

    pointers = CURRENT_TASK.findall(status)
    current = pointers[0] if len(pointers) == 1 else None
    if current is None:
        errors.append("docs/00 must contain exactly one current-task pointer")
    elif now_ids != [current]:
        errors.append(f"current task {current} does not match the NOW task")

    open_tasks = []
    seen = set()
    for line in checklist.splitlines():
        checkbox = CHECKBOX.match(line)
        if not checkbox:
            continue
        is_open = checkbox.group(1) == " "
        task = CHECKLIST_ID.match(line, checkbox.end())
        if not task:
            if is_open:
                errors.append(f"open checkbox lacks a stable bold task ID: {line.strip()}")
            continue
        task_id = task.group(1)
        if task_id in seen:
            errors.append(f"duplicate checklist task: {task_id}")
        seen.add(task_id)
        if is_open:
            open_tasks.append(task_id)
        elif states.get(task_id) != "DONE":
            errors.append(f"checked task {task_id} must be DONE in docs/00")

    expected_open = [task_id for task_id, state in rows if state in ("NOW", "NEXT", "LATER")]
    if current and (not expected_open or expected_open[0] != current):
        errors.append(f"the active queue in docs/00 must start with {current}")
    if open_tasks != expected_open:
        errors.append(
            "open checklist tasks must match the active queue in docs/00, in order\n"
            f"       expected: {', '.join(expected_open)}\n"
            f"       found:    {', '.join(open_tasks)}"
        )

    readme_pointers = README_TASK.findall(readme)
    if len(readme_pointers) != 1:
        errors.append("README must contain exactly one current task ID")
    elif current and readme_pointers != [current]:
        errors.append(f"README current task {readme_pointers[0]} does not match docs/00 {current}")

    return errors, current, len(rows)


def main() -> int:
    root = find_root(Path.cwd().resolve())
    checklist_path = root / "docs" / "03-第一阶段-Cocos开发清单.md"
    readme_path = root / "README.md"
    errors, current, count = check_state(
        (root / "docs" / "00-项目状态与任务索引.md").read_text(encoding="utf-8"),
        checklist_path.read_text(encoding="utf-8"),
        readme_path.read_text(encoding="utf-8"),
    )

    for path in (root / "README.md", root / "docs" / "02-学习路线图.md", checklist_path):
        if "微信小程序" in path.read_text(encoding="utf-8"):
            errors.append(f"{path.relative_to(root)} uses 微信小程序; product target is 微信小游戏")

    if errors:
        for error in errors:
            print(f"ERROR: {error}")
        return 1

    workbench = root / "tools" / "config-editor" / "check_workbench.py"
    if subprocess.run([sys.executable, str(workbench)], cwd=root).returncode:
        return 1

    print(f"OK: {current} is the single current task; {count} normalized tasks checked")
    return 0


if __name__ == "__main__":
    sys.exit(main())
