"""旧版与收藏。汇总本地 Git 历史、已打包的收藏，并在素材被覆盖前留底。"""
import hashlib
import json
import os
import shutil
import subprocess
import time
from pathlib import Path

import media
import scan
from art import ART, ICONS
from publish import CURRENT, HOME

SHELF = f"{HOME}/{scan.SHELF}"
KEPT = SHELF + "/留底"
CACHE = SHELF + "/.cache"
SETTLE = 2  # 刚写入不足两秒的文件可能还没写完，等下一轮再留底。


def git(root, *args, data=None):
    return subprocess.run(["git", "-c", "core.quotePath=false", *args], cwd=root, input=data,
                          stdout=subprocess.PIPE, stderr=subprocess.PIPE, check=True).stdout


def head(root):
    try:
        return git(root, "rev-parse", "HEAD").decode().strip()
    except (OSError, subprocess.CalledProcessError):
        return ""


def history(root, rules, revision="HEAD"):
    """由新到旧列出素材的每个历史版本 (提交, 日期, 路径, blob)。相同内容只列一次。"""
    log = git(root, "log", "--format=@%H %cs", "--raw", "--no-abbrev", "--no-renames", revision,
              "--", *rules.roots).decode("utf-8")
    seen = set()
    for line in log.splitlines():
        if line.startswith("@"):
            commit, date = line[1:].split()
        if not line.startswith(":"):
            continue
        fields, name = line.split("\t", 1)
        _, mode, _, blob, status = fields.split()
        # 登记表和生成记录随每次发布追加，旧内容都在新文件里。
        if name == CURRENT or name.startswith(HOME + "/") and name.endswith(".md"):
            continue
        if status != "D" and mode != "120000" and blob not in seen and rules.material(name):
            seen.add(blob)
            yield commit, date, name, blob


def history_group(name):
    if name.startswith(ART + "/"):
        return "合成与画稿"
    return "历版音频" if Path(name).suffix.lower() in media.AUDIO else "历版美术"


def digests(data):
    return {"sha256": hashlib.sha256(data).hexdigest(),
            "blob": hashlib.sha1(b"blob %d\0" % len(data) + data).hexdigest(), "bytes": len(data)}


class Cache:
    """哈希和媒体信息按路径、大小、修改时间复用，历史版本按内容编号复用。"""

    def __init__(self, root):
        self.folder = root/CACHE
        self.path = self.folder/"index.json"
        self.changed = False
        self.used = {}
        try:
            self.known = json.loads(self.path.read_text("utf-8"))
        except (OSError, ValueError):
            self.known = {}

    def recall(self, key, make):
        if key not in self.used:
            if key not in self.known:
                self.known[key] = make()
                self.changed = True
            self.used[key] = self.known[key]
        return dict(self.used[key])

    def sha(self, key):
        return self.known.get(key, {}).get("sha256")

    def describe(self, path):
        stat = path.stat()
        info = self.recall(f"{path}|{stat.st_size}|{stat.st_mtime_ns}",
                           lambda: {**digests(path.read_bytes()), **media.probe(path)})
        info["updated"] = int(stat.st_mtime)
        return info

    def save(self):
        if self.changed or len(self.used) != len(self.known):
            self.folder.mkdir(parents=True, exist_ok=True)
            spare = self.path.with_name(f"index.{os.getpid()}.tmp")
            spare.write_text(json.dumps(self.used, ensure_ascii=False), "utf-8")
            os.replace(spare, self.path)
        self.known, self.used, self.changed = self.used, {}, False


def extract(root, cache, versions):
    """把历史版本取到缓存目录，返回 blob 对应的文件。"""
    folder = cache.folder/"blobs"
    files = {blob: folder/(blob + Path(name).suffix.lower()) for _, _, name, blob in versions}
    wanted = [b for b, f in files.items() if not f.is_file()]
    if wanted:
        folder.mkdir(parents=True, exist_ok=True)
        stream = git(root, "cat-file", "--batch", data="\n".join(wanted).encode() + b"\n")
        at = 0
        for blob in wanted:
            end = stream.index(b"\n", at)
            size = int(stream[at:end].split()[2])
            spare = folder/f"{blob}.{os.getpid()}.tmp"
            spare.write_bytes(stream[end+1:end+1+size])
            os.replace(spare, files[blob])
            at = end + size + 2
    return files


def collections(root):
    """已解压的收藏目录，由新到旧。"""
    shelf = root/SHELF
    if not shelf.is_dir():
        return []
    return sorted((d for d in shelf.iterdir() if d.is_dir() and (d/"目录.json").is_file()),
                  key=lambda d: d.name, reverse=True)


def worth_keeping(name):
    """画稿脚本和图标表会原地修改，改动前留底。generated/ 每版一个文件，只增不删，不用再留底。"""
    return name.startswith(ART + "/") or name == ICONS


def keep(root, files, committed, describe):
    """复制尚未提交的素材。返回是否有文件因刚写入而推迟。"""
    waiting = False
    for name, path in files.items():
        if not worth_keeping(name):
            continue
        info = describe(path)
        if info["blob"] in committed:
            continue
        if 0 <= time.time() - path.stat().st_mtime < SETTLE:
            waiting = True
            continue
        target = kept_path(root, name, info["sha256"])
        if not target.exists():
            target.parent.mkdir(parents=True, exist_ok=True)
            spare = target.with_name(f".{target.name}.{os.getpid()}.tmp")
            shutil.copy2(path, spare)
            os.replace(spare, target)
    return waiting


def kept_path(root, name, sha):
    path = Path(name)
    return root/KEPT/path.parent/f"{path.stem}.{sha[:8]}{path.suffix}"


def kept(root):
    """留底文件及其原路径。"""
    base = root/KEPT
    for path in sorted(p for p in base.rglob("*") if p.is_file() and not p.name.startswith(".")):
        stem = path.stem.rpartition(".")[0] or path.stem
        yield path, (path.relative_to(base).parent/(stem + path.suffix)).as_posix()
