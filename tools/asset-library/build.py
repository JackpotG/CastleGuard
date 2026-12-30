"""建立 CastleGuard 个人素材库。默认只读取当前项目及其本地历史。"""
import argparse
import datetime as dt
import hashlib
import json
import shutil
import subprocess
import tempfile
from pathlib import Path

import scan
import vault
from art import HERE
from catalog import Library, checksum, crop_png, package
from media import AV

ROOT = HERE.parents[1]
PREFIX = "[AssetLibrary]"
FORMAT = scan.MEDIA | {".html", ".srt", ".md", ".txt", ".csv", ".cjs", ".js", ".py", ".json", ".plist"}
JOURNAL = ("开发日志", "录制备选", "开发日志制作稿")


def git(*args):
    return vault.git(ROOT, *args)


def rules():
    return scan.Rules(scan.read_json("themes.json")["ignore"])


def import_workspace(lib):
    """收录范围和实时素材馆相同，见 scan.py。"""
    found = scan.workspace(ROOT)
    for notice in found.notices:
        print(PREFIX, "提醒", notice, flush=True)
    for path, file in found.files.items():
        lib.copy(file, path)
    for path, data in found.texts.items():
        lib.write(path, data)
    for path, row in found.rows.items():
        if "rect" in row:
            lib.write(path, crop_png(lib.root/row["sheet"], row["rect"]))
        details = {k: v for k, v in row.items() if k not in ("path", "ext", "size")}
        lib.add(path, **details)
    lib.motions.extend(found.motions)


def import_history(lib):
    # 按提交保存差异版本，工作区已经有的同内容文件无需再拷贝。
    current = {i["sha256"] for i in lib.items.values()}
    for commit, date, name, blob in vault.history(ROOT, rules(), lib.revision):
        data = git("cat-file", "blob", blob)
        sha = hashlib.sha256(data).hexdigest()
        if sha in current or not data:
            continue
        current.add(sha)
        target = f"往期/{date}-{commit[:8]}/{name}"
        lib.write(target, data)
        lib.add(target, scan.ARCHIVE, vault.history_group(name), key=f"{commit}:{name}", state="旧版",
                description=f"{date} · {commit[:8]}，仅归档变化文件。")
    for file, name in vault.kept(ROOT):
        sha = checksum(file)
        if sha in current:
            continue
        current.add(sha)
        target = f"往期/留底/{Path(name).parent.as_posix()}/{file.name}"
        lib.copy(file, target)
        lib.add(target, scan.ARCHIVE, vault.history_group(name), Path(name).stem, key=name, state="旧版",
                description="覆盖前自动留底，尚未提交过。")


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
        if group in JOURNAL:
            category = "开发日志"
            if group == "开发日志" and len(local.parts) > 2:
                group = local.parts[1].removeprefix("城堡守卫-")
        elif group.endswith("试稿"):
            category = scan.ARCHIVE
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
    material = rules().material
    for entry in catalog["files"]:
        path = entry["path"]
        if not material(path) or entry["sha256"] in seen:
            continue
        source = (previous/path).resolve()
        if not source.is_relative_to(previous) or checksum(source) != entry["sha256"]:
            raise ValueError(f"上版原件已变化 {path}")
        group = "弓声试稿" if source.name.startswith(("bow-", "divine-")) and source.suffix in (".wav", ".cjs") else "本地试稿"
        name = f"作品/{group}/{stamp}/{path}"
        lib.copy(source, name)
        lib.add(name, scan.ARCHIVE, group, key=path, description=f"保存自 {stamp} 的素材库")
        seen.add(entry["sha256"])


def build(output, extras, previous):
    missing = [tool for tool in ("node", "ffprobe", "ffmpeg") if not shutil.which(tool)]
    if missing:
        raise ValueError(f"打包需要先安装 {'、'.join(missing)}，只浏览请打开 素材馆.command")
    revision = git("rev-parse", "HEAD").decode().strip()
    now = dt.datetime.now().astimezone()
    name = "Stark-CastleGuard-" + now.strftime("%Y%m%d-%H%M%S")
    output.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=output, prefix=".building-") as tmp:
        directory = Path(tmp)/name
        lib = Library(directory, revision, now.isoformat(timespec="seconds"))
        import_workspace(lib)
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
    parser.add_argument("--output", type=Path, default=ROOT/vault.SHELF)
    parser.add_argument("--extras", type=Path, help="仅指定已整理的项目作品文件夹，附加打包完整版")
    parser.add_argument("--previous", type=Path, help="上一版素材库目录，保留已有作品及被替换的原件")
    args = parser.parse_args()
    try:
        build(args.output.resolve(), args.extras and args.extras.resolve(),
              args.previous and args.previous.resolve())
    except (OSError, ValueError, KeyError, subprocess.CalledProcessError) as error:
        raise SystemExit(f"{PREFIX} {error}")
