"""实时目录。文件有变化时重新扫描，把工作区、留底、旧收藏和本地历史合成一份目录。"""
import datetime as dt
import hashlib
import json
import os
import subprocess
import threading
import time
from collections import Counter
from pathlib import Path

import media
import pixels
import scan
import vault
from scan import ARCHIVE

WATCHED = [scan.HOME, str(Path(scan.ICONS).parent.as_posix()), scan.SOURCE, "docs", "tools/asset-library", scan.ART,
           "tools/config-editor", vault.KEPT]


class LiveLibrary:
    def __init__(self, root):
        self.root = Path(root).resolve()
        self.cache = vault.Cache(self.root)
        self.lock = threading.Lock()
        self.stamp = None
        self.tag = ""
        self.body = b""
        self.found = None

    def current(self):
        """返回 (版本号, 目录 JSON)。没有变化时直接复用上一份。"""
        with self.lock:
            stamp = self.signature()
            if stamp != self.stamp:
                waiting = self.refresh()
                # 留底会新增文件，刷新后再取一次版本号。有文件尚未写完时，下次强制重扫。
                self.stamp = None if waiting else self.signature()
            return self.tag, self.body

    def settle(self):
        """等刚写入的文件稳定后全部留底。"""
        self.current()
        while self.stamp is None:
            time.sleep(vault.SETTLE)
            self.current()

    def signature(self):
        sha = hashlib.sha1(vault.head(self.root).encode())
        for directory in WATCHED:
            for name in scan.walk(self.root, directory):
                try:
                    stat = (self.root/name).stat()
                except FileNotFoundError:
                    continue
                sha.update(f"{name}|{stat.st_size}|{stat.st_mtime_ns}\n".encode())
        for folder in vault.collections(self.root):
            sha.update(f"{folder.name}|{(folder/'目录.json').stat().st_mtime_ns}\n".encode())
        return sha.hexdigest()

    def refresh(self):
        found = scan.workspace(self.root)
        rules = scan.Rules(scan.read_json("themes.json")["ignore"])
        try:
            versions = list(vault.history(self.root, rules))
        except (OSError, subprocess.CalledProcessError):
            versions = None
            found.notices.append("读取不到 Git 历史，往期版本暂不显示")
        waiting = False
        # 没有历史就无从判断哪些已经提交，此时不留底，免得整份素材都复制一遍。
        if versions is not None:
            waiting = vault.keep(self.root, found.files, {v[3] for v in versions}, self.cache.describe)
        for path, file in found.files.items():
            found.rows[path].update(self.cache.describe(file))
        for path, data in found.texts.items():
            found.rows[path].update(vault.digests(data))
        for row in found.rows.values():
            if "sheet" in row:
                row["updated"] = found.rows[row["sheet"]]["updated"]
        known = {}
        for row in found.rows.values():
            if "sha256" in row:
                known.setdefault(row["sha256"], []).append(row)
        self.add_collections(found, known, rules)
        self.add_kept(found, known)
        self.add_history(found, known, versions or [])
        found.finish()
        self.cache.save()
        self.found = found
        self.encode(found)
        return waiting

    def add_collections(self, found, known, rules):
        works = set()
        for folder in vault.collections(self.root):
            try:
                entries = json.loads((folder/"目录.json").read_text("utf-8"))["files"]
            except (OSError, ValueError, KeyError) as error:
                found.notices.append(f"旧收藏 {folder.name} 无法读取，{error}")
                continue
            for entry in entries:
                self.add_entry(found, known, works, rules, folder, entry)

    def add_entry(self, found, known, works, rules, folder, entry):
        name, sha = entry["path"], entry["sha256"]
        curated = name.startswith("作品/")
        private = curated or name.startswith("往期/")
        # 「作品」由人整理，各份收藏间只按路径和内容去重。其余条目与现有素材内容相同就不重复列出。
        fresh = (name, sha) not in works if curated else sha not in known
        if fresh and (private or rules.material(name)) and (folder/name).is_file():
            works.add((name, sha))
            path = f"收藏/{folder.name}/{name}"
            row = {k: v for k, v in entry.items() if k not in ("path", "ext", "preview")}
            row["updated"] = int((folder/name).stat().st_mtime)
            if not private:
                row.update(category=ARCHIVE, group="本地旧版", description="保存自旧收藏，工作区已换成新版。")
            if row["category"] == ARCHIVE:
                row["state"] = "试稿" if curated else "旧版"
            found.add(path, file=folder/name, **row)
            known.setdefault(sha, []).append(found.rows[path])
        # 视频和大图沿用旧收藏里已生成的缩略图。
        thumb = entry.get("preview")
        if thumb and sha in known and (folder/thumb).is_file():
            target = f"收藏/{folder.name}/{thumb}"
            found.files[target] = folder/thumb
            for row in known[sha]:
                row.setdefault("preview", target)

    def add_kept(self, found, known):
        for file, name in vault.kept(self.root):
            info = self.cache.describe(file)
            if info["sha256"] not in known:
                known[info["sha256"]] = []
                found.add(file.relative_to(self.root).as_posix(), ARCHIVE, vault.history_group(name),
                          Path(name).stem, file=file, key=name, state="旧版",
                          description="覆盖前自动留底，尚未提交过。", **info)

    def add_history(self, found, known, versions):
        present = {r.get("blob") for r in found.rows.values()}
        versions = [v for v in versions if v[3] not in present]
        # 先前算过且已收录的内容不必再从仓库取出。
        files = vault.extract(self.root, self.cache, [v for v in versions if self.cache.sha(v[3]) not in known])
        for commit, date, name, blob in versions:
            info = self.cache.recall(blob, lambda: {**vault.digests(files[blob].read_bytes()), **media.probe(files[blob])})
            if info["sha256"] in known or not info["bytes"]:
                if blob in files:
                    files[blob].unlink()
                continue
            known[info["sha256"]] = []
            info["updated"] = int(dt.datetime.fromisoformat(date).timestamp())
            found.add(f"往期/{date}-{commit[:8]}/{name}", ARCHIVE, vault.history_group(name), file=files[blob],
                      key=f"{commit}:{name}", state="旧版", description=f"{date} · {commit[:8]}，已被新版替换。", **info)

    def encode(self, found):
        rows = [{k: v for k, v in r.items() if k != "blob"} for r in found.rows.values()]
        counts = Counter(r["category"] for r in [*rows, *found.motions])
        data = dict(version=1, live=True, kind="实时目录", revision=vault.head(self.root), counts=counts,
                    notices=list(dict.fromkeys(found.notices)), files=rows, motions=found.motions)
        tag = hashlib.sha1(json.dumps(data, ensure_ascii=False).encode()).hexdigest()[:20]
        # 重扫后内容没变就沿用原目录，页面不会无故刷新。
        if tag != self.tag:
            self.tag = tag
            data["built"] = dt.datetime.now().astimezone().isoformat(timespec="seconds")
            self.body = json.dumps(data, ensure_ascii=False, separators=(",", ":")).encode()

    def open(self, path):
        """只交出目录里登记过的内容。返回文件路径或字节，没有时返回 None。"""
        with self.lock:
            found = self.found
            row = found.rows.get(path)
            if row and "rect" in row:
                return pixels.crop(self.root/row["sheet"], tuple(row["rect"]))
            if path in found.texts:
                return found.texts[path]
            return found.files.get(path)
