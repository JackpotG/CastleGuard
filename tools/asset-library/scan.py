"""收录规则。扫描 generated/，给出素材馆的全部条目。实时浏览和离线打包共用这一份规则。

素材文件只从 generated/ 读取，放进去就会出现。画稿代码和文档作为出处附在素材后面。art.json、audio.json、motion.json 和 themes.json 只补充
中文名、主题与说明，缺少登记或个别文件有问题时记入提醒，不影响其他素材。
"""
import json
import os
import re
import subprocess
from pathlib import Path

import art
import media
import pixels
from art import ART, CONTENT, HERE, ICONS, SOURCE
from publish import CURRENT, GAME, HOME, ledger

REFS = HOME + "/references"
SHELF = "个人素材库"  # 本机的离线包和留底，体积过大，不当作素材重复收录
MEDIA = media.IMAGES | media.AV | {".svg"}
SCRIPTS = {".cjs", ".js", ".py", ".md", ".json"}
CODE = {".cpp", ".h", ".def"}
SKIP = {"node_modules", "__pycache__", "package-lock.json", SHELF}
# 上级目录决定状态。目录名不在表里时标为「待定」，照样入库。
STATES = {"定稿": "定稿", "废稿": "废稿", "待定": "待定", "temp": "待定"}
FORMER = [CONTENT, "docs/references", "素材"]  # 2026-12-30 以前的存放位置，仅用于读取 Git 历史
ARCHIVE = "历史与试稿"
LOOSE = "未分主题"
DOC_LINKS = re.compile(r"references/|kingdom-art|Content/(?:atlas|kingdom|audio)")
DRAWING = re.compile(r"(Art|Frames|Brush|Parts|Catalog|Archer|Strike)$|^(IconSheet|AtlasBake)")


def read_json(name):
    return json.loads((HERE/name).read_text(encoding="utf-8"))


def walk(root, directory):
    """逐层列出目录内的普通文件，跳过隐藏文件、依赖目录和符号链接。"""
    for folder, dirs, files in os.walk(root/directory):
        dirs[:] = sorted(d for d in dirs if not d.startswith(".") and d not in SKIP)
        for name in sorted(files):
            path = Path(folder)/name
            if not name.startswith(".") and name not in SKIP and not path.is_symlink():
                yield path.relative_to(root).as_posix()


def longest_prefix(table, name, default):
    keys = [k for k in table if name.startswith(k)]
    return table[max(keys, key=len)] if keys else default


def medium(name):
    """按文件类型归类。"""
    suffix = Path(name).suffix.lower()
    if suffix in media.IMAGES:
        return "美术单图"
    if suffix == ".svg":
        return "矢量与工具"
    if suffix in media.AUDIO:
        return "配乐" if suffix == ".ogg" or "配乐" in name or "/music/" in name else "音效"
    return "实拍与分镜" if suffix in media.VIDEO else "原稿与说明"


class Rules:
    """判断一个项目内路径是否属于素材，工作区和本地历史使用同一判断。"""

    def __init__(self, ignored=()):
        self.ignored = tuple(ignored)
        self.roots = [HOME, ART, *FORMER]

    def material(self, name):
        path = Path(name)
        if name.startswith(self.ignored) or any(p.startswith(".") or p in SKIP for p in path.parts):
            return False
        suffix = path.suffix.lower()
        if name.startswith(CONTENT + "/"):
            inner = path.relative_to(CONTENT).parts
            return (suffix in MEDIA or name == ICONS
                    or suffix in {".plist", ".json"} and len(inner) > 1 and inner[0] != "config")
        if name.startswith(ART + "/"):
            return suffix in SCRIPTS | MEDIA
        return name.startswith(tuple(r + "/" for r in self.roots))


class Collection:
    def __init__(self, root):
        self.root = root
        self.rows = {}
        self.files = {}
        self.texts = {}
        self.motions = []
        self.notices = []

    def add(self, path, category, group, title=None, file=None, text=None, **extra):
        if path in self.rows:
            return
        if text is not None:
            self.texts[path] = text
        elif "rect" not in extra:
            file = file or self.root/path
            if not file.stat().st_size:
                self.notices.append(f"{path} 是空文件，未收录")
                return
            self.files[path] = file
        self.rows[path] = dict(path=path, category=category, group=group, title=title or Path(path).stem,
                               ext=Path(path).suffix[1:].upper(), **extra)

    def finish(self):
        """去掉指向不存在文件的关联，保证留下的每条链接都能打开。"""
        for row in [*self.rows.values(), *self.motions]:
            for field in ("sources", "media"):
                if field not in row:
                    continue
                missing = [x for x in row[field] if x not in self.rows]
                row[field] = [x for x in row[field] if x in self.rows]
                if missing and "rect" not in row:
                    self.notices.append(f"「{row['title']}」登记的文件不存在 {'、'.join(missing)}")


def workspace(root):
    themes = read_json("themes.json")
    found = Collection(root)
    rules = Rules(themes["ignore"])
    for row in read_json("motion.json"):
        found.motions.append({**row, "category": "动画导览",
                              "sources": [f"{SOURCE}/{s}" for s in row["sources"]],
                              "media": [f"{REFS}/{s}" for s in row["media"]]})
    collect_sources(found, rules)
    collect_game(found, rules, themes)
    collect_vectors(found, themes)
    for name in filter(rules.material, walk(root, REFS)):
        found.add(name, "实拍与分镜", longest_prefix(themes["references"], name[len(REFS)+1:], Path(name).parts[2]
                                                  if len(Path(name).parts) > 3 else LOOSE))
    guide = HOME + "/README.md"
    if (root/guide).is_file():
        found.add(guide, "原稿与说明", "项目记录", "素材原件目录说明")
    for name in filter(rules.material, walk(root, HOME)):
        if not name.startswith((GAME + "/", REFS + "/")):
            found.add(name, **dropped(name))
    found.finish()
    return found


def dropped(name):
    """generated/状态/主题/文件。省略状态或主题也能收录，新类型的目录名就是主题。"""
    folders = Path(name).parts[1:-1]
    known = bool(folders) and folders[0] in STATES
    state = STATES[folders[0]] if known else "待定"
    theme = folders[1:] if known else folders
    return dict(category=ARCHIVE if state == "废稿" else medium(name),
                group=theme[0] if theme else LOOSE, state=state)


def collect_sources(found, rules):
    root = found.root
    for name in filter(rules.material, walk(root, ART)):
        found.add(name, "原稿与说明", "画稿与合成")
    for name in walk(root, "tools/asset-library"):
        if name.endswith("gallery.html"):
            found.add(name, "原稿与说明", "归档工具", "浏览页模板", description="制作原稿，不能单独打开。")
        elif Path(name).suffix in {".py", ".txt", ".json"}:
            found.add(name, "原稿与说明", "归档工具")
    linked = {s for m in found.motions for s in m["sources"]}
    linked |= {str(Path(s).with_suffix(".h").as_posix()) for s in linked}
    for name in walk(root, SOURCE):
        path = Path(name)
        folder = path.relative_to(SOURCE).parts[0]
        if path.suffix in CODE and (name in linked or folder in {"UI", "Scene", "Audio"}
                                    or folder in {"Battle", "App"} and DRAWING.search(path.stem)):
            found.add(name, "原稿与说明", path.parent.name)
    for name in walk(root, "docs"):
        if name.endswith(".md") and DOC_LINKS.search((root/name).read_text("utf-8", errors="replace")):
            found.add(name, "原稿与说明", "项目记录")
    icon = "tools/planner-app/render-icon.swift"
    for name in (ICONS, art.RENDERER, art.HOME, icon):
        if (root/name).is_file():
            found.add(name, "原稿与说明", Path(name).parent.name)
    planner = "游戏策划配置.app/Contents/Resources/Planner.icns"
    if (root/planner).is_file():
        found.add("矢量/工作台/Planner.icns", "矢量与工具", "工作台", "策划配置应用图标",
                  file=root/planner, sources=[icon], key=planner)


def collect_game(found, rules, themes):
    root = found.root
    sounds = read_json("audio.json")
    names = read_json("art.json")
    try:
        icons = json.loads((root/ICONS).read_text("utf-8"))["icons"]
        names.update({"progression/" + i["id"]: i["name"] for i in icons})
    except (OSError, ValueError, KeyError) as error:
        found.notices.append(f"养成图标表无法读取 {error}")
    # 键为游戏内名称，值为当前采用的原件。其余文件是往期版本。
    current = {name: f"{GAME}/{original}" for name, original in ledger(root).items()}
    for name, original in list(current.items()):
        if not (root/original).is_file():
            found.notices.append(f"{CURRENT} 登记的原件不存在 {original}")
            del current[name]
    pages = {}
    for name, original in current.items():
        if name.endswith(".plist") or Path(name).name == "layers.json":
            read_index(found, name, original, pages)
    for name, original in current.items():
        path = Path(name)
        folder = path.parent.as_posix()
        if path.suffix in {".plist", ".json"}:
            found.add(original, "原稿与说明", "图集与布局索引", path.stem, key=name)
        elif path.suffix.lower() in media.AV:
            title, group, script, note = sounds.get(path.name, [
                path.stem, "待命名", "", "尚未登记中文名和用途，可在 audio.json 补充。"])
            engine = [f"{SOURCE}/Audio/GameAudio.cpp", f"{SOURCE}/Audio/SoundMix.cpp"]
            found.add(original, medium(name), group, title, key=name, description=note, state="游戏内",
                      sources=([script] if script else []) + engine)
        elif name in pages:
            add_page(found, name, original, *pages.pop(name), names, themes["pages"])
        else:
            title = art.frame_name(path.stem, names)
            found.add(original, medium(name), themes["pages"].get(path.stem, folder), title, key=name,
                      state="游戏内", description="独立图片，没有图集索引。" + unnamed(title, path.stem))
    for name in pages:
        found.notices.append(f"索引提到的图页不存在 {name}")
    for name in filter(rules.material, walk(root, GAME)):
        if name in found.rows:
            continue
        if Path(name).suffix.lower() in MEDIA | {".plist"}:
            found.add(name, ARCHIVE, "历版音频" if Path(name).suffix.lower() in media.AUDIO else "历版美术", state="旧版",
                      description="已换成新版，原件保留。")
        else:
            found.add(name, "原稿与说明", "图集与布局索引" if name.endswith(".json") else "生成记录",
                      Path(name).parent.name + " 生成记录" if name.endswith(".md") else None)


def unnamed(title, key):
    return "尚未登记中文名，可在 art.json 补充。" if title == key else ""


def read_index(found, name, original, pages):
    """索引整体读不出时，图页仍作为独立图片收录。"""
    path = found.root/original
    page = str(Path(name).with_suffix(".png").name)
    folder = Path(name).parent.as_posix()
    try:
        if path.suffix == ".plist":
            rows = list(art.read_plist(path, page))
            pages[f"{folder}/{page}"] = (original, rows)
        else:
            for page, *row in art.read_layers(path):
                pages.setdefault(f"{folder}/{page}.png", (original, []))[1].append(row)
    except (OSError, ValueError, KeyError, TypeError) as error:
        found.notices.append(f"图集索引无法读取 {name}，{error}")


def add_page(found, name, original, index, frames, names, themes):
    path = Path(name)
    family = path.parent.as_posix()
    group = themes.get(path.stem, path.stem)
    size = media.probe(found.root/original).get("size")
    good = []
    for key, rect, extra, fault in frames:
        try:
            if fault or not size:
                raise ValueError(fault or "图页尺寸无法读取")
            pixels.check(rect, size)
            good.append((key, rect, extra))
        except ValueError as error:
            found.notices.append(f"{path.name} 的单图 {key} 未拆出，{error}")
    found.add(original, "整页图集", family, group, key=name, sources=[index], state="游戏内",
              description=f"含 {len(good)} 张单图")
    for key, rect, extra in good:
        title = art.frame_name(key, names)
        note = unnamed(title, key)
        if note:
            extra = {**extra, "description": note}
        found.add(f"单图/{family}/{path.stem}/{key}.png", "美术单图",
                  "养成图标" if key.startswith("progression/") else group, title,
                  key=key, rect=rect, size=rect[2:], sheet=original, state="游戏内",
                  sources=[original, index] + art.source_links(path.stem, key, family), **extra)


def collect_vectors(found, themes):
    root = found.root
    try:
        icons = json.loads((root/ICONS).read_text("utf-8"))["icons"]
        for icon, svg in art.progression_svgs(root, icons):
            found.add(f"矢量/养成/{icon['id']}.svg", "矢量与工具", "养成图标", icon["name"], text=svg,
                      sources=[ICONS, art.RENDERER])
        for key, svg in art.workbench_svgs(root):
            found.add(f"矢量/工作台/{key}.svg", "矢量与工具", "工作台", themes["workbench"].get(key), text=svg,
                      sources=[art.HOME], description="沿用首页线稿，独立文件采用固定绿色。")
    except (OSError, ValueError, KeyError, subprocess.CalledProcessError) as error:
        found.notices.append(f"矢量图未完整生成，{error}")
