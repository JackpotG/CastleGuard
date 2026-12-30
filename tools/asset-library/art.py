"""解析两种图集索引，给单图配名称和原稿出处。游戏中的素材 ID 和定位数据始终来自原索引。"""
import json
import os
import plistlib
import re
import shutil
import subprocess
from pathlib import Path

GAME = "code/axmol/CastleGuard"
CONTENT = GAME + "/Content"
SOURCE = GAME + "/Source"
ICONS = CONTENT + "/config/progression-icons.json"
ART = "tools/kingdom-art"
HERE = Path(__file__).resolve().parent
RENDERER = "tools/config-editor/progression-icons.js"
HOME = "tools/config-editor/planner-home.js"

# 图页对应的画稿。没有列出的图页仍会入库，关联到通用画稿。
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


def read_plist(path, page):
    """逐帧给出 (名称, 矩形, 附加数据, 问题)。page 是图页在游戏里的文件名，个别帧有问题时其余帧照常收录。"""
    data = plistlib.loads(path.read_bytes())
    meta = data["metadata"]
    if meta["format"] != 3 or meta["textureFileName"] != page:
        raise ValueError("图集版本或配图名称不匹配")
    for key, item in data["frames"].items():
        rect = list(map(int, re.findall(r"-?\d+", item["textureRect"])))
        fault = None
        if item["textureRotated"] or item["spriteSize"] != item["spriteSourceSize"] or item["spriteOffset"] != "{0,0}":
            fault = "旋转或裁边帧暂不能拆出"
        elif rect[2:] != list(map(int, re.findall(r"\d+", item["spriteSize"]))):
            fault = "索引中的两处尺寸不一致"
        yield key, rect, {}, fault


def read_layers(path):
    for key, (page, x, y, w, h, ax, ay, density) in json.loads(path.read_text("utf-8")).items():
        yield page, key, [x, y, w, h], {"origin": [ax, ay], "density": density}, None if density > 0 else "密度无效"


def find_node():
    """双击启动的窗口不一定带有终端里的 PATH，补查几个常见位置。"""
    extra = [str(Path.home()/".local/bin"), "/opt/homebrew/bin", "/usr/local/bin"]
    return shutil.which("node", path=os.pathsep.join([os.environ.get("PATH", ""), *extra]))


def progression_svgs(root, icons):
    """复用工作台矢量渲染入口，保持图形、颜色和坐标转换一致。"""
    node = find_node()
    if not node:
        raise ValueError("没有找到 Node.js，养成图标的矢量版暂不显示")
    code = """const art=require('./'+process.argv[1]),icons=require('./'+process.argv[2]).icons;
              process.stdout.write(JSON.stringify(icons.map(icon=>art.svg(icon))))"""
    vectors = json.loads(subprocess.check_output([node, "-e", code, RENDERER, ICONS], cwd=root))
    for icon, svg in zip(icons, vectors):
        yield icon, svg.replace("<svg ", '<svg xmlns="http://www.w3.org/2000/svg" ', 1).encode()


def workbench_svgs(root):
    head = ('<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 48 48" fill="none" '
            'stroke="#46967d" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round">')
    matches = re.findall(r"^    (\w+): '(<.+>)',", (root/HOME).read_text("utf-8"), re.M)
    if not matches:
        raise ValueError("没有定位到工作台首页图标")
    for key, body in matches:
        yield key, (head + body + "</svg>").encode()
