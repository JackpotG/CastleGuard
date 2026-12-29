"""Read the exact, unrotated icon cells used by IconSheet and the tower cards."""
import plistlib
import re

from oath_layout import SOURCE

ATLAS = SOURCE.parent / "Content/atlas"
PAGES = {"/game-art.png": "game-art", "/oath-art.png": "oath-art"}


def icon_frames():
    frames = {}
    for url, name in PAGES.items():
        sheet = plistlib.loads((ATLAS / (name+".plist")).read_bytes())
        size = [int(v) for v in re.findall(r"\d+", sheet["metadata"]["size"])]
        for key, cell in sheet["frames"].items():
            if not key.startswith(("progression/", "choice/", "result/", "oath/")):
                continue
            rect = [int(v) for v in re.findall(r"\d+", cell["textureRect"])]
            if len(rect) != 4 or len(size) != 2 or cell["textureRotated"]:
                raise ValueError(f"不支持的图标图集帧 {key}")
            frames[key] = dict(url=url, size=size, rect=rect)
    return frames


def check_icons(names):
    frames = icon_frames()
    missing = set(names).difference(frames)
    for name in PAGES.values():
        if not (ATLAS / (name+".png")).is_file():
            missing.add(name+".png")
    if missing:
        raise ValueError("游戏图集缺少图标，请重新烘焙 " + ", ".join(sorted(missing)))
    return frames
