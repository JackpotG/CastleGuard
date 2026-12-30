"""从两种图集无损提取单图。游戏中的素材 ID 和定位数据始终来自原索引。"""
import io
import json
import plistlib
import re
import subprocess
from pathlib import Path

from PIL import Image

GAME = "code/axmol/CastleGuard"
CONTENT = GAME + "/Content"
SOURCE = GAME + "/Source"
ICONS = CONTENT + "/config/progression-icons.json"
ART = "tools/kingdom-art"
HERE = Path(__file__).parent

# 名称用于分类和检索，不参与游戏图集绘制。
SHEETS = {
    "court": "王城界面", "district": "街巷与林道", "field": "城外战场", "fountain": "喷泉",
    "insignia": "界面徽记", "light": "弓光与指引", "miracles": "神迹", "night": "旧城夜景",
    "oath-bow": "圣弓", "paper": "手记", "parapet": "城墙设施", "peoples": "建筑与车队",
    "relic": "机架与弓翼", "spells": "法术", "town": "旧城日景", "town-ground": "王城地面",
    "town-vigil": "王城灯火", "wall": "城墙", "welcome": "居民与天色", "city-art": "建筑",
    "field-art": "荒野与熔岩", "game-art": "战斗与界面", "ground-art": "地形",
    "moat-art": "护城河", "monster-action": "怪物动作部件", "monsters": "怪物立绘",
    "number-art": "数字", "oath-art": "钟楼与机件", "panel-art": "面板与按钮",
}
DRAW = {
    "oath-bow": "bow-art", "miracles": "miracle-art", "spells": "spell-art",
    "fountain": "fountain-art", "district": "district-art", "town-ground": "district-art",
    "town-vigil": "district-art", "light": "shot-art", "court": "court-art", "welcome": "welcome-art",
}
CPP = {
    "city": "UI/CityBuildingArt", "action": "Battle/MonsterActionArt", "monster": "Battle/MonsterArt",
    "field": "Scene/BattlefieldArt", "lava": "Scene/LavaArt", "moat": "Scene/MoatArt",
    "panel": "UI/PanelArt", "number": "UI/NumberView", "terrain": "Scene/GroundArt",
    "oath": "UI/OathArt", "hud": "UI/HudArt", "facility": "Scene/WallFacilityArt",
    "wall": "Scene/CastleWallArt", "crate": "Scene/WallSupplyArt", "ground": "Scene/BattlefieldArt",
    "status": "UI/UpgradeVisuals", "currency": "UI/UpgradeVisuals", "fx": "Battle/BattleArt",
    "weapon": "Battle/BattleArt", "projectile": "Battle/BattleArt",
}


def frame_name(key, names):
    if key in names:
        return names[key]
    for prefix in sorted((k[:-1] for k in names if k.endswith("*")), key=len, reverse=True):
        if key.startswith(prefix):
            return names[prefix + "*"] + " " + key[len(prefix):]
    return key


def source_links(page, key, family):
    if family == "kingdom":
        brush = {"gate-foot": "gate-foot", "guide-hand": "guide-hand"}.get(key, DRAW.get(page, "artwork"))
        links = [f"{ART}/{brush}.cjs", f"{ART}/artwork.cjs", SOURCE + "/UI/KingdomArt.cpp"]
        if key in {"home-moonlight", "home-dawn", "home-horizon"}:
            links[:1] = [f"{ART}/city-light.cjs", f"{ART}/city-sunlight.cjs"]
        if key.endswith("-court") or key.startswith(("cottage-", "stall-")):
            links.insert(0, f"{ART}/city-architecture.cjs")
        if key.startswith(("oak", "hedge")):
            links.insert(0, f"{ART}/city-grove.cjs")
        if key.startswith(("canal-", "lily")) or key in {"pennant", "flag-pole", "street-pole",
                                                        "wind-leaf", "hearth-smoke", "lantern-glow"}:
            links.insert(0, f"{ART}/scenery-art.cjs")
        if page == "oath-bow":
            links.insert(1, f"{ART}/oath-paint.js")
        return list(dict.fromkeys(links))
    category = key.split("/")[0]
    brush = CPP.get(category, "UI/IconArt")
    if key == "city/disc":
        brush = "Scene/CityGroundArt"
    if key == "city/oath-tower":
        brush = "UI/OathArt"
    if page == "game-art" and category == "monster":
        brush = "Battle/BattleArt"
    if category == "progression":
        brush = "UI/ProgressionIcons"
    return ([ICONS] if category == "progression" else []) + [
        f"{SOURCE}/{brush}.cpp", SOURCE + "/UI/IconSheet.cpp"]


def read_plist(path):
    data = plistlib.loads(path.read_bytes())
    meta = data["metadata"]
    if meta["format"] != 3 or meta["textureFileName"] != path.with_suffix(".png").name:
        raise ValueError(f"图集版本或配图不匹配 {path}")
    for key, item in data["frames"].items():
        rect = list(map(int, re.findall(r"-?\d+", item["textureRect"])))
        if item["textureRotated"] or item["spriteSize"] != item["spriteSourceSize"] or item["spriteOffset"] != "{0,0}":
            raise ValueError(f"需先适配旋转或裁边帧 {key}")
        if rect[2:] != list(map(int, re.findall(r"\d+", item["spriteSize"]))):
            raise ValueError(f"尺寸不一致 {key}")
        yield key, rect, {}


def read_kingdom(path):
    for key, (page, x, y, w, h, ax, ay, density) in json.loads(path.read_text("utf-8")).items():
        if density <= 0:
            raise ValueError(key)
        yield page, key, [x, y, w, h], {"origin": [ax, ay], "density": density}


def png_crop(sheet, rect):
    x, y, w, h = rect
    if min(x, y) < 0 or min(w, h) <= 0 or x+w > sheet.width or y+h > sheet.height:
        raise ValueError(f"裁切越界 {rect} / {sheet.size}")
    output = io.BytesIO()
    sheet.crop((x, y, x+w, y+h)).save(output, "PNG")
    return output.getvalue()


def export_art(lib):
    icons = json.loads((lib.root / ICONS).read_text("utf-8"))["icons"]
    names = json.loads((HERE / "art.json").read_text("utf-8"))
    names.update({"progression/" + i["id"]: i["name"] for i in icons})
    frames = {}
    index = f"{CONTENT}/kingdom/layers.json"
    for page, key, rect, extra in read_kingdom(lib.root / index):
        frames.setdefault(("kingdom", page), []).append((key, rect, extra))
    for path in sorted((lib.root / CONTENT / "atlas").glob("*.plist")):
        frames["atlas", path.stem] = list(read_plist(path))
    sheets = {p.relative_to(lib.root).as_posix() for f in ["atlas", "kingdom"]
              for p in (lib.root / CONTENT / f).glob("*.png")}
    indexed = {f"{CONTENT}/{family}/{page}.png" for family, page in frames}
    if sheets != indexed:
        raise ValueError(f"图集与索引不匹配 {sheets ^ indexed}")
    for (family, page), rows in frames.items():
        filename = f"{CONTENT}/{family}/{page}.png"
        group = SHEETS.get(page, page)
        meta = index if family == "kingdom" else filename[:-4] + ".plist"
        lib.add(filename, "整页图集", family, group, sources=[meta], description=f"含 {len(rows)} 张单图")
        with Image.open(lib.root / filename) as image:
            sheet = image.convert("RGBA")
        for key, rect, extra in rows:
            target = f"单图/{family}/{page}/{key}.png"
            lib.write(target, png_crop(sheet, rect))
            lib.add(target, "美术单图", "养成图标" if key.startswith("progression/") else group,
                    frame_name(key, names), key=key, rect=rect, sheet=filename,
                    sources=[filename, meta] + source_links(page, key, family), **extra)
    export_vectors(lib, icons)


def export_vectors(lib, icons):
    # 复用工作台矢量渲染入口，保持图形、颜色和坐标转换一致。
    renderer = "tools/config-editor/progression-icons.js"
    code = """const art=require('./'+process.argv[1]),icons=require('./'+process.argv[2]).icons;
              process.stdout.write(JSON.stringify(icons.map(icon=>art.svg(icon))))"""
    vectors = json.loads(subprocess.check_output(["node", "-e", code, renderer, ICONS], cwd=lib.root))
    for icon, svg in zip(icons, vectors, strict=True):
        name = "矢量/养成/" + icon["id"] + ".svg"
        lib.write(name, svg.replace("<svg ", '<svg xmlns="http://www.w3.org/2000/svg" ', 1).encode())
        lib.add(name, "矢量与工具", "养成图标", icon["name"], sources=[ICONS, renderer])
    home = "tools/config-editor/planner-home.js"
    labels = dict(chapters="章节", levels="关卡", tree="技能树", release="发布", oath="自动机", balance="平衡")
    matches = re.findall(r"^    (\w+): '(<.+>)',", (lib.root/home).read_text("utf-8"), re.M)
    if not matches:
        raise ValueError("无法定位工作台图标")
    for key, body in matches:
        name = f"矢量/工作台/{key}.svg"
        svg = ('<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 48 48" fill="none" '
               'stroke="#46967d" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round">')
        lib.write(name, (svg + body + "</svg>").encode())
        lib.add(name, "矢量与工具", "工作台", labels.get(key, key), sources=[home],
                description="沿用首页线稿，独立文件采用固定绿色。")
