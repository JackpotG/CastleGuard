"""文件目录、媒体信息、快照校验。只处理调用方明确选中的文件。"""
import csv
import functools
import hashlib
import io
import json
import shutil
import subprocess
import zipfile
from collections import Counter
from pathlib import Path

from PIL import Image

import pixels
from media import AV, IMAGES

HERE = Path(__file__).resolve().parent
INDEXES = {"index.html", "目录.json", "清单.csv", "使用说明.txt", "SHA256SUMS"}


def digest(stream):
    sha = hashlib.sha256()
    while data := stream.read(1024 * 1024):
        sha.update(data)
    return sha.hexdigest()


def checksum(path):
    with path.open("rb") as f:
        return digest(f)


@functools.lru_cache(maxsize=1)
def load_sheet(path):
    with Image.open(path) as image:
        return image.convert("RGBA")


def crop_png(path, rect):
    sheet = load_sheet(path)
    pixels.check(rect, sheet.size)
    x, y, w, h = rect
    output = io.BytesIO()
    sheet.crop((x, y, x+w, y+h)).save(output, "PNG")
    return output.getvalue()


def media_info(file, thumb):
    suffix = file.suffix.lower()
    if suffix in IMAGES:
        with Image.open(file) as image:
            info = {"size": list(image.size)}
            if getattr(image, "is_animated", False):
                info["frames"] = image.n_frames
            if thumb:
                image.thumbnail((420, 300))
                image.convert("RGBA").save(thumb, quality=82)
            return info
    if suffix in AV:
        probe = json.loads(subprocess.check_output([
            "ffprobe", "-v", "error", "-show_entries",
            "format=duration:stream=codec_type,width,height,sample_rate,channels,bits_per_sample,codec_name", "-of", "json", file]))
        info = {"seconds": round(float(probe["format"]["duration"]), 4)}
        for stream in probe["streams"]:
            if stream["codec_type"] == "audio":
                info.update(rate=int(stream["sample_rate"]), channels=stream["channels"], codec=stream["codec_name"])
                if stream.get("bits_per_sample"):
                    info["bits"] = stream["bits_per_sample"]
            if stream["codec_type"] == "video":
                info["size"] = [stream["width"], stream["height"]]
        if thumb and "size" in info:
            subprocess.run(["ffmpeg", "-nostdin", "-v", "error", "-ss", str(min(1, info["seconds"]/3)),
                            "-i", file, "-frames:v", "1", "-vf",
                            "scale=420:300:force_original_aspect_ratio=decrease", "-y", thumb], check=True)
        return info
    return {}


class Library:
    def __init__(self, root, revision, when):
        self.root = root
        self.revision = revision
        self.when = when
        self.items = {}
        self.motions = []
        self.originals = {}

    def target(self, name):
        path = Path(name)
        if path.is_absolute() or ".." in path.parts or any(c in name for c in "\n\r\\:"):
            raise ValueError(f"无效资源路径 {name}")
        target = self.root/path
        target.parent.mkdir(parents=True, exist_ok=True)
        return target

    def write(self, name, data):
        with self.target(name).open("xb") as f:
            f.write(data)

    def copy(self, path, name):
        if path.is_symlink() or self.target(name).exists():
            raise ValueError(f"不支持符号链接或重复路径 {name}")
        shutil.copy2(path, self.target(name))
        self.originals[name] = path

    def add(self, name, category, group, title=None, **fields):
        file = self.root/name
        if name in self.items or not file.stat().st_size:
            raise ValueError(f"空文件或重复记录 {name}")
        sha = checksum(file)
        ext = file.suffix.lower()
        item = dict(path=name, category=category, group=group, title=title or file.stem,
                    ext=ext[1:].upper(), sha256=sha, bytes=file.stat().st_size, **fields)
        preview = None
        if ext in {".mp4", ".webm", ".mov", ".icns", ".webp", ".gif"} or (
                ext in IMAGES and item["bytes"] > 250000):
            item["preview"] = f"预览/{sha}.webp"
            preview = self.target(item["preview"])
        try:
            item.update(media_info(file, preview))
        except (OSError, ValueError, KeyError, subprocess.CalledProcessError) as error:
            # 废稿里可能有残缺文件。原件照常归档，只是没有缩略图和媒体信息。
            print("[AssetLibrary] 无法读取媒体信息", name, error, flush=True)
            if preview and not preview.is_file():
                item.pop("preview")
        self.items[name] = item

    def validate(self):
        for row in [*self.items.values(), *self.motions]:
            for ref in row.get("sources", []) + row.get("media", []):
                if ref not in self.items:
                    raise ValueError(f"{row['title']} 缺少关联文件 {ref}")
            if "preview" in row and not (self.root/row["preview"]).is_file():
                raise ValueError(f"未生成缩略图 {row['path']}")
        for name, source in self.originals.items():
            if self.items[name]["sha256"] != checksum(source):
                raise ValueError(f"归档期间原件有变化，请重新生成 {name}")

    def export(self, kind):
        self.validate()
        counts = Counter(x["category"] for x in self.items.values())
        counts["动画导览"] = len(self.motions)
        data = dict(version=1, kind=kind, built=self.when, revision=self.revision,
                    counts=counts, files=list(self.items.values()), motions=self.motions)
        catalog = json.dumps(data, ensure_ascii=False, separators=(",", ":"))
        (self.root/"目录.json").write_text(catalog+"\n", "utf-8")
        template = (HERE/"gallery.html").read_text("utf-8")
        (self.root/"index.html").write_text(template.replace("/*CATALOG*/", catalog.replace("<", r"\u003c")), "utf-8")
        (self.root/"使用说明.txt").write_text(
            f"Stark 的个人素材库 · 城堡守卫 · {kind}\n{self.when}  工作区快照 · 基线 {self.revision}\n\n"
            + "　".join(f"{k} {v}" for k, v in counts.items())+"\n\n"
            + (HERE/"guide.txt").read_text("utf-8"), "utf-8")
        self.export_csv()
        names = set(self.items) | {x["preview"] for x in self.items.values() if "preview" in x}
        names.update(INDEXES - {"SHA256SUMS"})
        manifest = {n: self.items[n]["sha256"] if n in self.items else checksum(self.root/n)
                    for n in sorted(names)}
        (self.root/"SHA256SUMS").write_text("".join(f"{h}  {n}\n" for n, h in manifest.items()), "utf-8")
        manifest["SHA256SUMS"] = checksum(self.root/"SHA256SUMS")
        return manifest

    def export_csv(self):
        with (self.root/"清单.csv").open("w", encoding="utf-8-sig", newline="") as f:
            writer = csv.writer(f)
            writer.writerow("类别 主题 名称 格式 原始标识 包内路径 像素宽高 时长秒 采样率 声道 帧数 裁切XYWH 左上原点XY 密度 说明 关联原稿 关联媒体 字节 SHA256".split())
            for row in [*self.items.values(), *self.motions]:
                values = []
                for k in ("category group title ext key path size seconds rate channels frames rect origin density "
                          "description sources media bytes sha256").split():
                    v = row.get(k, "")
                    v = " | ".join(map(str, v)) if isinstance(v, list) else v
                    values.append("'" + v if isinstance(v, str) and v.startswith(("=", "+", "-", "@")) else v)
                writer.writerow(values)


def package(root, target, manifest):
    prefix = target.stem + "/"
    with zipfile.ZipFile(target, "x", allowZip64=True) as archive:
        for name in sorted(manifest):
            method = zipfile.ZIP_STORED if Path(name).suffix.lower() in IMAGES | AV else zipfile.ZIP_DEFLATED
            archive.write(root/name, prefix+name, compress_type=method)
    with zipfile.ZipFile(target) as archive:
        if sorted(archive.namelist()) != sorted(prefix+n for n in manifest):
            raise ValueError(f"归档目录不一致 {target}")
        for name, sha in manifest.items():
            with archive.open(prefix+name) as stream:
                if digest(stream) != sha:
                    raise ValueError(f"压缩包回读不一致 {name}")
    return checksum(target)
