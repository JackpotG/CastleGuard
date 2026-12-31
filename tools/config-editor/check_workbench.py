"""Catch unregistered tables and exercise real tower and release forms during project checks."""
import argparse
import json
import os
import shutil
import subprocess
import sys
from pathlib import Path

from oath_schema import validate_oath
from release_schema import validate_release
from server import CONFIG_PATHS, PROJECT_ROOT
from icon_atlas import check_icons
from oath_tree_schema import LAYOUT, ICONS

# Only non-editable sources belong here. Editable files come from the actual save routes.
OTHER_TABLES = {
    "core-waves.json": "开发用战斗巡检",
    "endless-waves.json": "独立无尽模式 V1",
    "progression-icons.json": "技能树共享图标目录",
    "upgrade-attributes.json": "成长属性和挂载能力目录",
}


def check_tables(directory):
    registered = {path.relative_to(CONFIG_PATHS["oath"].parent).as_posix() for path in CONFIG_PATHS.values()}
    actual = {path.relative_to(directory).as_posix() for path in directory.rglob("*.json")}
    missing = registered - actual
    extra = actual - registered - OTHER_TABLES.keys()
    if missing:
        raise ValueError("工作台配表缺失 " + ", ".join(sorted(missing)))
    if extra:
        raise ValueError("新增配表尚未核对工作台入口 " + ", ".join(sorted(extra)))
    check_icons([*LAYOUT["frames"].values(), *("progression/"+key for key in ICONS)])
    validate_oath(json.loads((directory / "oath.json").read_text(encoding="utf-8")), complete=True)
    validate_release(json.loads((directory / "release.json").read_text(encoding="utf-8")))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--require-node", action="store_true", help="提交或持续集成时必须运行前端校验")
    args = parser.parse_args()
    try:
        check_tables((PROJECT_ROOT / CONFIG_PATHS["oath"]).parent)
    except (OSError, ValueError) as error:
        print(f"[PlannerWorkbench] {error}", file=sys.stderr)
        return 1
    node = shutil.which("node")
    if not node and args.require_node:
        print("[PlannerWorkbench] 需要 Node.js 18 或更高版本来检查技能树入口、表单和保存。", file=sys.stderr)
        return 1
    if not node:
        print("[PlannerWorkbench] 配表已检查。未安装 Node，未运行前端表单校验。")
        return 0
    tests = ["test_tree_sync.cjs", "test_oath_workbench.cjs", "test_upgrade_editor.cjs",
             "test_tree_position.cjs", "test_oath_editor.cjs", "test_codex_editor.cjs",
             "test_rating_editor.cjs"]
    result = subprocess.run([node, "--test", *tests],
                            cwd=Path(__file__).parent, env={**os.environ, "CG_PYTHON": sys.executable},
                            stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    if result.returncode:
        print("[PlannerWorkbench] 工作台表单校验失败")
        print(result.stdout.decode("utf-8", errors="replace"))
        return 1
    print("[PlannerWorkbench] 配表登记、技能树入口与逐节点编辑保存、自动机参数和独立发布配置校验通过")
    return 0


if __name__ == "__main__":
    sys.exit(main())
