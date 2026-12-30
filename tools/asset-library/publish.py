"""把生成结果存进 generated/，再复制到游戏目录。原件每版一个文件，只增加，不覆盖，不删除。"""
import argparse
import datetime as dt
import fnmatch
import functools
import json
import re
import shutil
import subprocess
import sys
from pathlib import Path, PurePosixPath

import media
from art import CONTENT, HERE

ROOT = HERE.parents[1]
PREFIX = "[AssetLibrary]"
HOME = "generated"
GAME = HOME + "/game"
CURRENT = GAME + "/current.json"
NOTES = "生成记录.md"
FAMILIES = ("kingdom", "atlas", "audio")
INDEXES = {".plist", ".json"}
MEDIA = media.IMAGES | media.AV | {".svg", ".psd", ".ai", ".tif", ".tiff", ".bmp", ".tga", ".avif", ".aseprite",
                                   ".blend", ".fbx", ".glb", ".aif", ".aiff"}
NAMED = re.compile(r"\d{4}-\d{2}-\d{2}_[^_/]+_[^/]+\.\w+")
# 引擎按固定位置读取的平台图标和启动图，不是美术原件的存放处。
PLATFORM = re.compile(r"code/[^/]+/[^/]+/proj\.[^/]+/")


def ledger(root):
    path = root/CURRENT
    return json.loads(path.read_text("utf-8")) if path.is_file() else {}


def same(a, b, name):
    """索引是文本，Windows 检出时换行可能不同，内容一致就算同一版。"""
    if Path(name).suffix in INDEXES:
        a, b = a.replace(b"\r\n", b"\n"), b.replace(b"\r\n", b"\n")
    return a == b


def version_path(root, name, source, day):
    """generated/game/类别/日期_来源_名称，同名时依次加 _v2、_v3。"""
    path = PurePosixPath(name)
    stem, number = f"{day}_{source}_{path.stem}", 1
    while True:
        tail = f"_v{number}" if number > 1 else ""
        target = f"{path.parent}/{stem}{tail}{path.suffix}"
        if not (root/GAME/target).exists():
            return target
        number += 1


def release(root, files, source, how, day=None):
    """files 为 {游戏内名称: 新文件}。返回有变化的 {游戏内名称: 原件}。"""
    if not re.fullmatch(r"[\w-]+", source) or "_" in source:
        raise ValueError(f"来源只用字母、数字和短横线 {source}")
    day = day or dt.date.today().isoformat()
    current = ledger(root)
    changed = {}
    # 先全部检查，再写文件，避免只发布一半。
    for name, path in sorted(files.items()):
        if PurePosixPath(name).parts[0] not in FAMILIES or len(PurePosixPath(name).parts) != 2:
            raise ValueError(f"游戏素材只分 {'、'.join(FAMILIES)} 三类 {name}")
        data = path.read_bytes()
        if not data:
            raise ValueError(f"空文件 {path}")
        old = (root/GAME/current[name]).read_bytes() if name in current else None
        live = root/CONTENT/name
        if live.is_file():
            used = live.read_bytes()
            if not same(used, data, name) and not (old and same(used, old, name)):
                raise ValueError(f"{CONTENT}/{name} 被直接改过，generated/ 里没有这一版。"
                                 "先用本命令单独发布它，再发布新版")
        if old is None or not same(old, data, name):
            changed[name] = data
    for name, data in changed.items():
        target = version_path(root, name, source, day)
        original = root/GAME/target
        original.parent.mkdir(parents=True, exist_ok=True)
        with original.open("xb") as f:
            f.write(data)
        changed[name] = current[name] = target
    if changed:
        record(root, changed, source, how, day)
        text = json.dumps(dict(sorted(current.items())), ensure_ascii=False, indent=2) + "\n"
        (root/CURRENT).write_bytes(text.encode())
    for name in files:
        original, live = root/GAME/current[name], root/CONTENT/name
        if not live.is_file() or not same(live.read_bytes(), original.read_bytes(), name):
            live.parent.mkdir(parents=True, exist_ok=True)
            shutil.copyfile(original, live)
    return changed


def record(root, changed, source, how, day):
    """在原件旁记下来源和参数。"""
    for family in FAMILIES:
        rows = [(n, p) for n, p in changed.items() if n.startswith(family + "/")]
        if not rows:
            continue
        notes = root/GAME/family/NOTES
        text = notes.read_text("utf-8") if notes.is_file() else f"# {family} 生成记录\n"
        text += f"\n## {day} · {source}\n\n{how.strip()}\n\n| 原件 | 游戏内名称 |\n|---|---|\n"
        text += "".join(f"| `{PurePosixPath(p).name}` | `{n}` |\n" for n, p in rows)
        notes.write_bytes(text.encode())


def git(root, *args, data=None):
    return subprocess.run(["git", "-c", "core.quotePath=false", *args], cwd=root, input=data, check=True,
                          stdout=subprocess.PIPE).stdout.decode("utf-8")


def listing(text, column):
    """从 git 的清单取 {路径: 内容编号}。"""
    rows = (line.split("\t", 1) for line in text.split("\0") if line)
    return {name: fields.split()[column] for fields, name in rows}


def snapshot(root, staged):
    """{路径: 内容编号}。提交前检查暂存区，平时检查工作区。"""
    if staged:
        return listing(git(root, "ls-files", "-s", "-z"), 1)
    names = [n for n in git(root, "ls-files", "-co", "--exclude-standard", "-z").split("\0")
             if n and (root/n).is_file() and not (root/n).is_symlink()]
    names = sorted(set(names))
    if any("\n" in n for n in names):
        raise ValueError("文件名不能换行")
    ids = git(root, "hash-object", "--stdin-paths", data="\n".join(names).encode()).split()
    return dict(zip(names, ids))


def check(root, staged=False):
    """返回违反「生成素材统一入口」的问题。"""
    now = snapshot(root, staged)
    try:
        before = listing(git(root, "ls-tree", "-r", "-z", "HEAD"), 2)
    except subprocess.CalledProcessError:
        before = {}

    @functools.lru_cache(maxsize=None)
    def text(name):
        return git(root, "show", ":" + name) if staged else (root/name).read_text("utf-8")

    ignored = tuple(json.loads((HERE/"themes.json").read_text("utf-8"))["ignore"])
    problems = []
    current = json.loads(text(CURRENT)) if CURRENT in now else {}
    for name, original in current.items():
        used, kept = now.get(f"{CONTENT}/{name}"), now.get(f"{GAME}/{original}")
        if not kept:
            problems.append(f"{CURRENT} 登记的原件不存在 {original}")
        elif used != kept:
            problems.append(f"{CONTENT}/{name} 与原件 {original} 不一致，请用 publish.py 发布")
    for name in now:
        path = PurePosixPath(name)
        suffix = path.suffix.lower()
        if name.startswith(HOME + "/"):
            continue
        if name.startswith(CONTENT + "/"):
            inner = name[len(CONTENT)+1:]
            game = suffix in MEDIA or suffix in INDEXES and inner.split("/")[0] in FAMILIES
            if game and inner not in current and not name.startswith(ignored):
                problems.append(f"{name} 没有原件，请用 publish.py 发布")
        elif suffix in MEDIA and not PLATFORM.match(name):
            problems.append(f"素材只能放进 {HOME}/，请移走 {name}")
    migrated = set(before.values())
    for name in sorted(n for n in {*now, *before} if n.startswith(HOME + "/")):
        path = PurePosixPath(name)
        index = name.startswith(GAME + "/") and path.suffix in INDEXES and name != CURRENT
        if path.suffix.lower() not in MEDIA and not index:
            continue
        if name in before:
            if name not in now:
                problems.append(f"{HOME}/ 只增不删，请恢复 {name}")
            elif now[name] != before[name]:
                problems.append(f"{HOME}/ 不覆盖旧版，请恢复 {name}，新版另存为 _v2")
        elif now[name] not in migrated or name.startswith(GAME + "/"):
            if not NAMED.fullmatch(path.name):
                problems.append(f"文件名应为 日期_来源_名称 {name}")
            notes = [n for n in now if n.endswith(".md") and PurePosixPath(n).parent == path.parent]
            if not any(mentions(text(n), path.name) for n in notes):
                problems.append(f"同目录的 .md 没有写明提示词、模型或参数 {name}")
    return problems


def mentions(text, name):
    """写出完整文件名，或用反引号包住带星号的成组名称。"""
    groups = re.findall(r"`(\d{4}-\d{2}-\d{2}_[^_*`\n]+_[^`\n]*\*[^`\n]*)`", text)
    return name in text or any(fnmatch.fnmatchcase(name, p) for p in groups)


def collect(paths, family):
    """目录按 kingdom、atlas、audio 子目录读取。指定类别后，目录或文件直接归入该类。"""
    files = {}
    for path in paths:
        if path.is_dir():
            found = [p for p in sorted(path.rglob("*")) if p.is_file() and not p.name.startswith(".")]
            files.update({f"{family}/{p.name}" if family else p.relative_to(path).as_posix(): p for p in found})
        elif path.is_file() and family:
            files[f"{family}/{path.name}"] = path
        else:
            raise ValueError(f"找不到文件，或单个文件没有用 --family 指定类别 {path}")
    if not files:
        raise ValueError("没有可发布的文件")
    return files


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("paths", nargs="*", type=Path, help="生成结果所在目录或文件，文件名就是游戏内名称")
    parser.add_argument("--family", choices=FAMILIES)
    parser.add_argument("--source", help="生成工具或模型，例如 kingdom-art")
    parser.add_argument("--how", help="命令、提示词、模型和参数，写入同目录的 " + NOTES)
    parser.add_argument("--check", action="store_true", help="检查素材是否都在 generated/，且与游戏目录一致")
    parser.add_argument("--staged", action="store_true", help="检查即将提交的内容，供提交钩子使用")
    args = parser.parse_args()
    if args.check or args.staged:
        problems = check(ROOT, args.staged)
        for line in problems:
            print(PREFIX, line, file=sys.stderr)
        print(PREFIX, f"素材检查发现 {len(problems)} 个问题" if problems else "素材检查通过")
        return bool(problems)
    if not (args.paths and args.source and args.how):
        parser.error("发布时需要文件、--source 和 --how")
    changed = release(ROOT, collect(args.paths, args.family), args.source, args.how)
    for name, original in changed.items():
        print(PREFIX, name, "←", f"{GAME}/{original}")
    print(PREFIX, f"发布 {len(changed)} 个新版本" if changed else "内容没有变化，沿用现有版本")
    return 0


if __name__ == "__main__":
    try:
        sys.exit(main())
    except (OSError, ValueError, subprocess.CalledProcessError) as error:
        raise SystemExit(f"{PREFIX} {error}")
