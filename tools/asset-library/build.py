"""建立 CastleGuard 个人素材库。默认只读取当前项目及其本地历史。"""
import argparse
import datetime as dt
import hashlib
import json
import subprocess
import tempfile
from pathlib import Path

from art import ART, CONTENT, HERE, ICONS, SOURCE, export_art
from catalog import AV, IMAGES, Library, checksum, package

ROOT = HERE.parents[1]
REFS = "docs/references"
PREFIX = "[AssetLibrary]"
REFERENCE_FOLDERS = {
    "animation": "动作要点", "atlas-experiment": "图集实验", "monster-art": "怪物",
    "spells": "法术与神迹", "oath-tower": "守誓钟楼", "campaign-baseline": "闯关基准", "audio": "试听对照",
}
FORMAT = AV | IMAGES | {".html", ".svg", ".srt", ".md", ".txt", ".csv", ".cjs", ".js", ".py", ".json", ".plist"}
PRODUCTION = [CONTENT + "/" + d for d in ("atlas", "kingdom", "audio")]
PLANNER = ["tools/config-editor/progression-icons.js", "tools/config-editor/planner-home.js",
           "tools/planner-app/render-icon.swift"]
BATTLE_ART = {"BattleArt", "BattleFrames", "MonsterArt", "MonsterActionArt", "MonsterBrush",
              "MonsterParts", "MonsterCatalog", "PlayerArcher", "WallStrike"}


def git(*args):
    return subprocess.check_output(["git", "-c", "core.quotePath=false", *args], cwd=ROOT)


def read_json(name):
    return json.loads((HERE/name).read_text(encoding="utf-8"))


def project_files(directory, extensions):
    for f in sorted((ROOT/directory).iterdir()):
        if f.is_file() and not f.name.startswith(".") and f.suffix.lower() in extensions:
            yield f.relative_to(ROOT).as_posix()


def import_file(lib, name, category, group, **details):
    lib.copy(ROOT/name, name)
    lib.add(name, category, group, **details)


def source_material(lib):
    selected = set(PLANNER + [ICONS, "docs/configuration/个人素材库.md"])
    selected.update(project_files("tools/asset-library", {".py", ".txt", ".json"}))
    selected.update(project_files(ART, {".cjs", ".js", ".py", ".md", ".json"}))
    for folder in ["UI", "Scene", "Audio", "Battle", "App"]:
        for name in project_files(f"{SOURCE}/{folder}", {".cpp", ".h", ".def"}):
            if (folder in {"UI", "Scene", "Audio"} or Path(name).stem in BATTLE_ART
                    or Path(name).stem.startswith(("IconSheet", "AtlasBake"))):
                selected.add(name)
    for motion in lib.motions:
        for name in motion["sources"]:
            selected.add(name)
            header = Path(name).with_suffix(".h")
            if (ROOT/header).is_file():
                selected.add(header.as_posix())
    for name in sorted(selected):
        if name.endswith("package-lock.json"):
            continue
        group = "画稿与合成" if name.startswith(ART) else Path(name).parent.name
        if name.startswith("tools/asset-library/"):
            group = "归档工具"
        import_file(lib, name, "原稿与说明", group)
    for name in project_files("docs", {".md"}):
        if Path(name).name[:2] in ("16", "17", "18", "20", "21", "22", "24", "25", "26", "27", "28", "29"):
            import_file(lib, name, "原稿与说明", "项目记录")
    template = "tools/asset-library/gallery.html"
    lib.copy(ROOT/template, template)
    lib.add(template, "原稿与说明", "归档工具", "浏览页模板", description="制作原稿。浏览素材请打开根目录的 index.html。")
    planner = "游戏策划配置.app/Contents/Resources/Planner.icns"
    if (ROOT/planner).is_file():
        name = "矢量/工作台/Planner.icns"
        lib.copy(ROOT/planner, name)
        lib.add(name, "矢量与工具", "工作台", "策划配置应用图标", sources=[PLANNER[-1]], key=planner)


def import_game(lib):
    for row in read_json("motion.json"):
        lib.motions.append({**row, "category": "动画导览",
                            "sources": [f"{SOURCE}/{s}" for s in row["sources"]],
                            "media": [f"{REFS}/{s}" for s in row["media"]]})
    source_material(lib)
    for directory in PRODUCTION:
        allowed = AV if directory == PRODUCTION[2] else {".png", ".json", ".plist"}
        unknown = [p.name for p in (ROOT/directory).iterdir()
                   if not p.name.startswith(".") and (not p.is_file() or p.suffix.lower() not in allowed)]
        if unknown:
            raise ValueError(f"请确认新资源类型并登记 {directory} {unknown}")
    for directory in PRODUCTION[:2]:
        for name in project_files(directory, {".png", ".json", ".plist"}):
            lib.copy(ROOT/name, name)
            if not name.endswith(".png"):
                lib.add(name, "原稿与说明", "图集与布局索引")
    export_art(lib)
    sounds = read_json("audio.json")
    for name in project_files(PRODUCTION[2], AV):
        file = Path(name)
        title, group, script, desc = sounds.get(file.name, [file.stem, "待命名", "", ""])
        links = ([script] if script else []) + [SOURCE+"/Audio/GameAudio.cpp", SOURCE+"/Audio/SoundMix.cpp"]
        import_file(lib, name, "配乐" if file.suffix == ".ogg" else "音效", group,
                    title=title, description=desc, sources=links)


def import_references(lib):
    for folder, label in REFERENCE_FOLDERS.items():
        for file in sorted((ROOT/REFS/folder).rglob("*")):
            if not file.is_file() or file.suffix.lower() not in FORMAT:
                continue
            group = label
            if folder == "oath-tower":
                if file.parent.name == "study":
                    group = "圣弓分镜"
                elif file.parent.name == "field":
                    group = {"city": "王城", "bow": "圣弓", "watch": "守城实战", "planner": "工作台",
                             "spacing": "节点排布", "tiers": "机件分层"}.get(file.stem.split("-")[0], "闯关实拍")
                else:
                    group = "早期方案"
            import_file(lib, file.relative_to(ROOT).as_posix(), "实拍与分镜", group)


def import_history(lib):
    # 按提交保存差异版本，工作区已经有的同内容文件无需再拷贝。
    roots = [*PRODUCTION, ICONS, ART, *[f"{REFS}/{d}" for d in REFERENCE_FOLDERS]]
    seen = set()
    current = {i["sha256"] for i in lib.items.values()}
    log = git("log", "--format=@%H %cs", "--raw", "--no-abbrev", "--no-renames",
              lib.revision, "--", *roots).decode("utf-8")
    for line in log.splitlines():
        if line.startswith("@"):
            commit, date = line[1:].split()
        if not line.startswith(":"):
            continue
        fields, name = line.split("\t", 1)
        _, target_mode, _, blob, status = fields.split()
        if (status == "D" or blob in seen or target_mode == "120000"
                or Path(name).suffix.lower() not in FORMAT | {".js"}):
            continue
        seen.add(blob)
        data = git("cat-file", "blob", blob)
        if hashlib.sha256(data).hexdigest() in current:
            continue
        target = f"往期/{date}-{commit[:8]}/{name}"
        lib.write(target, data)
        group = "合成与画稿" if name.startswith(ART) else "历版音频" if Path(name).suffix in AV else "历版美术"
        lib.add(target, "历史与试稿", group, key=f"{commit}:{name}", description=f"{date} · {commit[:8]}，仅归档变化文件。")


def append_works(lib, directory):
    if not directory.is_dir() or lib.root.is_relative_to(directory):
        raise ValueError("补充原稿目录无效，或包含输出目录")
    for file in sorted(directory.rglob("*")):
        local = file.relative_to(directory)
        if file.is_symlink() or any(p.startswith(".") for p in local.parts):
            continue
        if not file.is_file() or file.suffix.lower() not in FORMAT:
            continue
        group = local.parts[0] if len(local.parts) > 1 else "补充素材"
        category = "补充作品"
        if group in ("开发日志", "录制备选", "开发日志制作稿"):
            category = "开发日志"
            if group == "开发日志" and len(local.parts) > 2:
                group = local.parts[1].removeprefix("城堡守卫-")
        elif group.endswith("试稿"):
            category = "历史与试稿"
        target = "作品/" + local.as_posix()
        lib.copy(file, target)
        lib.add(target, category, group, key=local.as_posix())


def preserve_previous(lib, previous):
    """衔接上一份个人收藏，包括来不及进入 Git 的成品和画稿。"""
    catalog = json.loads((previous/"目录.json").read_text("utf-8"))
    if (previous/"作品").is_dir():
        append_works(lib, previous/"作品")
    seen = {x["sha256"] for x in lib.items.values()}
    stamp = dt.datetime.fromisoformat(catalog["built"]).strftime("%Y%m%d-%H%M%S")
    roots = tuple(p + "/" for p in [*PRODUCTION, ART, *[f"{REFS}/{d}" for d in REFERENCE_FOLDERS]])
    for entry in catalog["files"]:
        path = entry["path"]
        if not (path.startswith(roots) or path == ICONS) or entry["sha256"] in seen:
            continue
        source = (previous/path).resolve()
        if not source.is_relative_to(previous) or checksum(source) != entry["sha256"]:
            raise ValueError(f"上版原件已变化 {path}")
        group = "弓声试稿" if source.name.startswith(("bow-", "divine-")) and source.suffix in (".wav", ".cjs") else "本地试稿"
        name = f"作品/{group}/{stamp}/{path}"
        lib.copy(source, name)
        lib.add(name, "历史与试稿", group, key=path, description=f"保存自 {stamp} 的素材库")
        seen.add(entry["sha256"])


def build(output, extras, previous):
    revision = git("rev-parse", "HEAD").decode().strip()
    now = dt.datetime.now().astimezone()
    name = "Stark-CastleGuard-" + now.strftime("%Y%m%d-%H%M%S")
    output.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=output, prefix=".building-") as tmp:
        directory = Path(tmp)/name
        lib = Library(directory, revision, now.isoformat(timespec="seconds"))
        import_game(lib)
        import_references(lib)
        import_history(lib)
        kinds = [("游戏素材", "Game")]
        if extras or previous:
            kinds.append(("完整收藏", "Full"))
        results = []
        for label, suffix in kinds:
            if suffix == "Full":
                if previous:
                    preserve_previous(lib, previous)
                if extras:
                    append_works(lib, extras)
            archive = Path(tmp)/(name+"-"+suffix+".zip")
            manifest = lib.export(label)
            sha = package(directory, archive, manifest)
            results.append((archive, sha))
            print(PREFIX, label, len(lib.items), "份文件", len(lib.motions), "条动画导览", archive.name, flush=True)
        if any((output/p.name).exists() for p in [directory, *(x[0] for x in results)]):
            raise ValueError("本次命名已存在，请稍后重新生成")
        directory.rename(output/name)
        for archive, sha in results:
            archive.rename(output/archive.name)
            (output/(archive.name+".sha256")).write_text(f"{sha}  {archive.name}\n", "utf-8")
        print(PREFIX, output/name/"index.html")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output", type=Path, default=ROOT/"个人素材库")
    parser.add_argument("--extras", type=Path, help="仅指定已整理的项目作品文件夹，附加打包完整版")
    parser.add_argument("--previous", type=Path, help="上一版素材库目录，保留已有作品及被替换的原件")
    args = parser.parse_args()
    try:
        build(args.output.resolve(), args.extras and args.extras.resolve(),
              args.previous and args.previous.resolve())
    except (OSError, ValueError, KeyError, subprocess.CalledProcessError) as error:
        raise SystemExit(f"{PREFIX} {error}")
