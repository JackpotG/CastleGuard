"""Local editor for campaign, progression, and monster balance tables."""

import argparse
import hashlib
import json
import math
import os
import plistlib
import re
import subprocess
import signal
from build_tree_router import runtime_path
from icon_atlas import ATLAS, PAGES, icon_frames
from campaign_schema import validate_campaign, MONSTER_TYPES
from codex_schema import describe as describe_codex, validate_codex
from modifier_schema import describe as describe_modifiers, validate_modifiers
from rating_schema import describe as describe_ratings, validate_ratings
from release_schema import validate_release
from oath_schema import describe_oath, validate_oath
from growth_lore import BUFFS, validate_caption, validate_captions
from campaign_generator import describe
from campaign_service import preview, review
from game_launcher import GameLauncher, GameLaunchError
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
from tempfile import NamedTemporaryFile


EDITOR_DIR = Path(__file__).resolve().parent
PROJECT_ROOT = EDITOR_DIR.parent.parent
CONFIG_PATHS = {
    "release": Path("code/axmol/CastleGuard/Content/config/release.json"),
    "oath": Path("code/axmol/CastleGuard/Content/config/oath.json"),
    "levels": Path("code/axmol/CastleGuard/Content/config/waves.json"),
    "tree": Path("code/axmol/CastleGuard/Content/config/upgrades.json"),
    "monsters": Path("code/axmol/CastleGuard/Content/config/monsters.json"),
    "modifiers": Path("code/axmol/CastleGuard/Content/config/modifiers.json"),
    "ratings": Path("code/axmol/CastleGuard/Content/config/ratings.json"),
}
MONSTER_CONFIG_PATH = CONFIG_PATHS["monsters"]
MONSTER_FIELD_LIMITS = {
    "maxHp": (1, 999, False),
    "speedMultiplier": (0.1, 10, False),
    "bodyScale": (0.25, 5, False),
    "actionPower": (0, 999, True),
    "actionInterval": (0.05, 60, False),
    "stopRatioMin": (0, 0.95, False),
    "stopRatioMax": (0, 0.95, False),
    "knockbackFactor": (0, 2, False),
    "coinDrop": (1, 100, True),
}
STATIC_FILES = {
    "/planner": ("index.html", "text/html; charset=utf-8"),
    "/chapter-editor.js": ("chapter-editor.js", "text/javascript; charset=utf-8"),
    "/generator-panel.js": ("generator-panel.js", "text/javascript; charset=utf-8"),
    "/modifier-editor.js": ("modifier-editor.js", "text/javascript; charset=utf-8"),
    "/codex-editor.js": ("codex-editor.js", "text/javascript; charset=utf-8"),
    "/rating-editor.js": ("rating-editor.js", "text/javascript; charset=utf-8"),
    "/planner-home.js": ("planner-home.js", "text/javascript; charset=utf-8"),
    "/tree-routing.js": ("tree-routing.js", "text/javascript; charset=utf-8"),
    "/": ("index.html", "text/html; charset=utf-8"),
    "/research-spells.js": ("research-spells.js", "text/javascript; charset=utf-8"),
    "/growth-lore.js": ("growth-lore.js", "text/javascript; charset=utf-8"),
    "/release-editor.js": ("release-editor.js", "text/javascript; charset=utf-8"),
    "/tower-growth.js": ("tower-growth.js", "text/javascript; charset=utf-8"),
    "/tower-inspector.js": ("tower-inspector.js", "text/javascript; charset=utf-8"),
    "/oath-tree.js": ("oath-tree.js", "text/javascript; charset=utf-8"),
    "/oath-workbench.js": ("oath-workbench.js", "text/javascript; charset=utf-8"),
    "/oath-editor.js": ("oath-editor.js", "text/javascript; charset=utf-8"),
    "/upgrade-editor.js": ("upgrade-editor.js", "text/javascript; charset=utf-8"),
    "/progression-icons.js": ("progression-icons.js", "text/javascript; charset=utf-8"),
    "/combat-abilities.js": ("combat-abilities.js", "text/javascript; charset=utf-8"),
    "/app.js": ("app.js", "text/javascript; charset=utf-8"),
    "/preview-model.js": ("preview-model.js", "text/javascript; charset=utf-8"),
    "/monster-visual.js": ("monster-visual.js", "text/javascript; charset=utf-8"),
    "/tree-position.js": ("tree-position.js", "text/javascript; charset=utf-8"),
    "/style.css": ("style.css", "text/css; charset=utf-8"),
}
MAX_BODY_BYTES = 4 * 1024 * 1024


def revision(raw):
    return hashlib.sha256(raw).hexdigest()


def valid_number(value, minimum, maximum, integer=False):
    if integer:
        return type(value) is int and minimum <= value <= maximum
    return (type(value) in (int, float) and minimum <= value <= maximum and
            math.isfinite(value))


def validate_combat_abilities(owner, definitions, upgrade=False):
    if not isinstance(owner, dict):
        raise ValueError("能力所属对象格式无效")
    abilities = owner.get("abilities", [])
    if not isinstance(abilities, list):
        raise ValueError("能力须为列表")
    seen = set()
    for ability in abilities:
        definition = next((d for d in definitions if isinstance(ability, dict) and d["id"] == ability.get("id")), None)
        if definition is None or ability["id"] in seen:
            raise ValueError("能力无效或重复挂载")
        seen.add(ability["id"])
        allowed = {"id"} if upgrade else {"id", *(p["key"] for p in definition["parameters"])}
        if set(ability) - allowed:
            raise ValueError("能力参数无效")
        if not upgrade:
            for parameter in definition["parameters"]:
                if not valid_number(ability.get(parameter["key"], 0), parameter["minimum"], parameter["maximum"]):
                    raise ValueError(f"{parameter['name']} 超出允许范围")
    if upgrade and "abilities" in owner:
        for effect in owner.get("effects", []):
            if not isinstance(effect, dict):
                raise ValueError("能力效果格式无效")
            definition = next((d for d in definitions if any(p["attribute"] == effect.get("attribute") for p in d["parameters"])), None)
            if definition and definition["id"] not in seen:
                raise ValueError("反伤数值须先挂载反伤能力")


def validate_research(data):
    """Reject malformed typed research before it reaches the game fallback catalogue."""
    spell_ids = {"fireball", "glacial_spike", "lightning_strike", "meteor", "frost_nova", "thunder_storm", "armageddon", "ice_age", "ragnarok"}
    seen = set()
    for node in data["upgrades"]:
        costs = node.get("costs", [])
        initial = node.get("initialLevel", 0)
        if not isinstance(initial, int) or isinstance(initial, bool) or not 0 <= initial <= len(costs):
            raise ValueError("初始等级无效")
        spell = node.get("spell")
        if spell is None:
            continue
        if (not isinstance(spell, dict) or spell.get("id") not in spell_ids or spell["id"] in seen or
                node.get("track") != "magic" or node.get("levelMode", "finite") != "finite" or
                not isinstance(spell.get("levels"), list) or len(spell["levels"]) != len(costs) + 1):
            raise ValueError("法术身份、等级或所属分类无效")
        seen.add(spell["id"])
        for index, level in enumerate(spell["levels"]):
            fields = ("damage", "mana", "radius", "cooldown", "duration", "secondaryDamage", "pulseInterval", "castDelay")
            if (not isinstance(level, dict) or any(not valid_number(level.get(k), 0, 99999) for k in fields) or
                    not isinstance(level.get("pulses"), int) or isinstance(level["pulses"], bool) or not 1 <= level["pulses"] <= 16 or
                    level["pulseInterval"] < .05 or level["castDelay"] > 10 or
                    (index == 0 and (level["damage"] != 0 or level["secondaryDamage"] != 0)) or
                    (index > 0 and (level["damage"] <= 0 or level["mana"] <= 0 or level["radius"] <= 0 or level["cooldown"] < .1))):
                raise ValueError("法术战斗参数无效")
    experience = data.get("experience")
    if experience is not None:
        if not isinstance(experience, dict) or any(not isinstance(experience.get(k), int) or isinstance(experience[k], bool) or
                not (1 if k == "levelStep" else 0) <= experience[k] <= 99999 for k in ("perKill", "clearBonus", "levelStep")):
            raise ValueError("经验规则无效")
    if "enemyHealthMultiplier" in data and not valid_number(data["enemyHealthMultiplier"], .01, 1000):
        raise ValueError("怪物生命倍率无效")


def validate_monsters(data, definitions):
    if not valid_number(data.get("baseSpeed"), 1, 500):
        raise ValueError("基础移速须在 1–500 之间")
    if not valid_number(data.get("baseBodyRadius"), 4, 48):
        raise ValueError("基础体型半径须在 4–48 之间")
    monsters = data.get("monsters")
    if not isinstance(monsters, dict) or set(monsters) != MONSTER_TYPES:
        raise ValueError(f"怪物类型必须与游戏内的 {len(MONSTER_TYPES)} 种类型完全一致")
    for monster_id, attributes in monsters.items():
        if not isinstance(attributes, dict):
            raise ValueError(f"{monster_id} 属性格式无效")
        if monster_id == "buckler":
            if not valid_number(attributes.get("guardHits"), 1, 20, True):
                raise ValueError("持盾兵的木盾格挡次数必须是 1–20 的整数")
        elif "guardHits" in attributes:
            raise ValueError("只有持盾兵可以配置木盾格挡次数")
        for field, limits in MONSTER_FIELD_LIMITS.items():
            if not valid_number(attributes.get(field), *limits):
                raise ValueError(f"{monster_id} 的 {field} 超出游戏允许范围")
        if "attackRange" in attributes and not valid_number(attributes["attackRange"], 0, 2000):
            raise ValueError(f"{monster_id} 的攻击距离须在 0–2000 之间")
        if "campaignMaxHp" in attributes and not valid_number(attributes["campaignMaxHp"], 1, 99999):
            raise ValueError(f"{monster_id} 的闯关默认生命无效")
        validate_combat_abilities(attributes, definitions)
        if "abilities" in attributes and any(field in attributes for field in ("reflectionFlat", "reflectionRatio", "reflectionIncomingRatio")):
            raise ValueError("不能混用旧反伤字段和能力挂载")
        for field, maximum in (("reflectionFlat", 99999), ("reflectionRatio", 10), ("reflectionIncomingRatio", 10)):
            if not valid_number(attributes.get(field, 0), 0, maximum):
                raise ValueError(f"{monster_id} 的 {field} 超出游戏允许范围")
        if attributes["stopRatioMax"] < attributes["stopRatioMin"]:
            raise ValueError(f"{monster_id} 的驻足上限不能小于下限")
    validate_codex(monsters)


def monster_speeds(project_root):
    data = json.loads((project_root / MONSTER_CONFIG_PATH).read_text(encoding="utf-8"))
    base_speed = data["baseSpeed"]
    monsters = data["monsters"]
    if (not isinstance(base_speed, (int, float)) or isinstance(base_speed, bool) or
            not math.isfinite(base_speed) or base_speed <= 0 or not isinstance(monsters, dict)):
        raise ValueError("Invalid monster speed data")
    speeds = {}
    for monster_id, attributes in monsters.items():
        multiplier = attributes["speedMultiplier"]
        if (not isinstance(multiplier, (int, float)) or isinstance(multiplier, bool) or
                not math.isfinite(multiplier) or multiplier <= 0):
            raise ValueError("Invalid monster speed multiplier")
        speeds[monster_id] = round(base_speed * multiplier, 4)
    return {"baseSpeed": base_speed, "types": speeds}


def make_handler(project_root=PROJECT_ROOT, game_launcher=None):
    launcher = game_launcher if game_launcher is not None else GameLauncher(project_root)

    class EditorHandler(BaseHTTPRequestHandler):
        def send_json(self, status, payload):
            body = json.dumps(payload, ensure_ascii=False, allow_nan=False).encode("utf-8")
            self.send_response(status)
            self.send_header("Content-Type", "application/json; charset=utf-8")
            self.send_header("Content-Length", str(len(body)))
            self.send_header("Cache-Control", "no-store")
            self.end_headers()
            self.wfile.write(body)

        def target(self):
            name = self.path.removeprefix("/api/")
            return project_root / CONFIG_PATHS[name] if name in CONFIG_PATHS else None

        def campaign_request(self):
            """Preview a chapter's generation, or audit it as it stands. Nothing is written to disk."""
            origin = self.headers.get("Origin")
            if origin and origin != f"http://{self.headers.get('Host')}":
                self.send_json(403, {"error": "只允许从当前配置工具生成关卡"})
                return
            try:
                if self.headers.get("Content-Type", "").split(";", 1)[0] != "application/json":
                    raise ValueError("请求格式不正确")
                size = int(self.headers.get("Content-Length", "0"))
                if not 0 < size <= MAX_BODY_BYTES:
                    raise ValueError("请求大小不正确")
                payload = json.loads(self.rfile.read(size))
                data, chapter_id = payload["data"], payload["chapterId"]
                if not isinstance(data, dict) or not isinstance(chapter_id, str):
                    raise ValueError("请求内容无效")
                monster_data = json.loads((project_root / CONFIG_PATHS["monsters"]).read_text(encoding="utf-8"))
                upgrades = json.loads((project_root / CONFIG_PATHS["tree"]).read_text(encoding="utf-8"))
                modifiers = json.loads((project_root / CONFIG_PATHS["modifiers"]).read_text(encoding="utf-8"))
                route = payload.get("route", "defensive")
                if self.path.endswith("/audit"):
                    validate_campaign(data)
                    result = review(data, chapter_id, monster_data, upgrades, route, modifiers)
                else:
                    result = preview(data, chapter_id, monster_data, upgrades, payload.get("generator"), route, modifiers)
            except (ValueError, KeyError, TypeError, json.JSONDecodeError) as error:
                message = str(error) if isinstance(error, ValueError) and not isinstance(error, json.JSONDecodeError) else "请求内容无效"
                self.send_json(400, {"error": message})
                return
            self.send_json(200, result)

        def do_POST(self):
            if self.path in ("/api/campaign/generate", "/api/campaign/audit"):
                self.campaign_request()
                return
            if self.path != "/api/game/launch":
                self.send_json(404, {"error": "Unknown action"})
                return
            # A game launch is a local user action; reject cross-site requests.
            origin = self.headers.get("Origin")
            if origin and origin != f"http://{self.headers.get('Host')}":
                self.send_json(403, {"error": "只允许从当前配置工具打开游戏"})
                return
            if self.headers.get("Content-Type", "").split(";", 1)[0] != "application/json":
                self.send_json(400, {"error": "打开游戏的请求格式不正确"})
                return
            try:
                size = int(self.headers.get("Content-Length", "0"))
                if not 0 < size <= 1024 or json.loads(self.rfile.read(size)) != {}:
                    raise ValueError("Invalid launch request")
            except (ValueError, UnicodeError):
                self.send_json(400, {"error": "打开游戏的请求格式不正确"})
                return
            try:
                self.send_json(200, launcher.launch())
            except GameLaunchError as error:
                self.log_error("[PlannerGame] %s", error)
                self.send_json(error.status, {"error": str(error)})

        def do_GET(self):
            if self.path == "/tree-router-runtime.js":
                try:
                    body = runtime_path().read_bytes()
                except (OSError, subprocess.SubprocessError) as error:
                    self.log_error("[Progression][Research] router build failed: %s", error)
                    self.send_json(503, {"error": "连线模块构建失败，请检查 emsdk 工具链"})
                    return
                self.send_response(200)
                self.send_header("Content-Type", "text/javascript; charset=utf-8")
                self.send_header("Content-Length", str(len(body)))
                self.send_header("Cache-Control", "no-store")
                self.end_headers()
                self.wfile.write(body)
                return
            if self.path == "/api/campaign/generator":
                self.send_json(200, describe())
                return
            if self.path == "/api/oath/schema":
                self.send_json(200, describe_oath())
                return
            if self.path == "/api/modifiers/schema":
                self.send_json(200, describe_modifiers())
                return
            if self.path == "/api/codex/schema":
                self.send_json(200, describe_codex())
                return
            if self.path == "/api/ratings/schema":
                self.send_json(200, describe_ratings())
                return
            if self.path == "/api/attributes":
                path = project_root / "code/axmol/CastleGuard/Content/config/upgrade-attributes.json"
                self.send_json(200, {"data": json.loads(path.read_text(encoding="utf-8"))})
                return
            if self.path == "/api/icons":
                path = project_root / "code/axmol/CastleGuard/Content/config/progression-icons.json"
                self.send_json(200, {"data": json.loads(path.read_text(encoding="utf-8")), "frames": icon_frames()})
                return
            if self.path in PAGES:
                body = (ATLAS / (PAGES[self.path]+".png")).read_bytes()
                self.send_response(200)
                self.send_header("Content-Type", "image/png")
                self.send_header("Content-Length", str(len(body)))
                self.send_header("Cache-Control", "no-cache")
                self.end_headers()
                self.wfile.write(body)
                return
            if self.path in ("/api/monster-art", "/monster-art.png", "/monster-veil.png"):
                # 固定资源白名单。手记和工作台都从游戏的实际图集取帧。
                content = (project_root / MONSTER_CONFIG_PATH).parent.parent
                try:
                    if self.path == "/api/monster-art":
                        frames = plistlib.loads((content / "atlas/monsters.plist").read_bytes())["frames"]
                        layers = json.loads((content / "kingdom/layers.json").read_text(encoding="utf-8"))
                        cells = {name.removeprefix("monster/"): [int(n) for n in re.findall(r"\d+", frame["textureRect"])]
                                 for name, frame in frames.items() if name.startswith("monster/")}
                        self.send_json(200, {"cells": cells, "veil": [layers["veil"], layers["veil-rune"]]})
                        return
                    file = "atlas/monsters.png" if self.path == "/monster-art.png" else "kingdom/parapet.png"
                    body = (content / file).read_bytes()
                except (OSError, ValueError, KeyError, plistlib.InvalidFileException):
                    self.send_json(404, {"error": "怪物图集缺失或未烘焙"})
                    return
                self.send_response(200)
                self.send_header("Content-Type", "image/png")
                self.send_header("Content-Length", str(len(body)))
                self.send_header("Cache-Control", "no-cache")
                self.end_headers()
                self.wfile.write(body)
                return
            if self.path == "/api/monster-speeds":
                try:
                    self.send_json(200, monster_speeds(project_root))
                except (ValueError, TypeError, KeyError, OSError) as error:
                    self.log_error("monster speeds unavailable: %s", error)
                    self.send_json(422, {"error": "怪物属性配置缺失或无效"})
                return
            target = self.target()
            if target is not None:
                raw = target.read_bytes()
                try:
                    data = json.loads(raw)
                except json.JSONDecodeError as error:
                    self.send_json(422, {"error": f"配置文件 JSON 格式错误：{error}"})
                    return
                self.send_json(200, {"data": data, "revision": revision(raw)})
                return
            static = STATIC_FILES.get(self.path)
            if static is None:
                if self.path.startswith("/api/"):
                    self.send_json(404, {"error": "Unknown config"})
                else:
                    self.send_error(404)
                return
            filename, mime = static
            body = (EDITOR_DIR / filename).read_bytes()
            self.send_response(200)
            self.send_header("Content-Type", mime)
            self.send_header("Content-Length", str(len(body)))
            self.send_header("Cache-Control", "no-store")
            self.end_headers()
            self.wfile.write(body)

        def do_PUT(self):
            target = self.target()
            if target is None or self.headers.get("Content-Type", "").split(";")[0] != "application/json":
                self.send_json(400, {"error": "Invalid config path or content type"})
                return
            origin = self.headers.get("Origin")
            if origin and origin != f"http://{self.headers.get('Host')}":
                self.send_json(403, {"error": "Only this editor can save files"})
                return
            try:
                size = int(self.headers.get("Content-Length", "0"))
                if not 0 < size <= MAX_BODY_BYTES:
                    raise ValueError("Invalid request size")
                payload = json.loads(self.rfile.read(size))
                data = payload["data"]
                if not isinstance(data, dict) or not isinstance(payload["revision"], str):
                    raise ValueError("Invalid document")
                if self.path == "/api/levels":
                    validate_campaign(data)
                if self.path == "/api/tree" and (
                    not isinstance(data.get("upgrades"), list) or not isinstance(data.get("skills"), list)
                ):
                    raise ValueError("Missing upgrades or skills")
                if self.path == "/api/release":
                    validate_release(data)
                if self.path == "/api/oath":
                    validate_oath(data, complete=True)
                if self.path == "/api/modifiers":
                    validate_modifiers(data, MONSTER_TYPES)
                if self.path == "/api/ratings":
                    validate_ratings(data)
                if self.path == "/api/monsters":
                    schema = json.loads((project_root / "code/axmol/CastleGuard/Content/config/upgrade-attributes.json").read_text(encoding="utf-8"))
                    validate_monsters(data, schema["abilities"])
                if self.path == "/api/tree":
                    validate_research(data)
                    validate_captions(data.get("runBuffLore", {}), BUFFS)
                    schema = json.loads((project_root / "code/axmol/CastleGuard/Content/config/upgrade-attributes.json").read_text(encoding="utf-8"))
                    for node in data["upgrades"] + data["skills"]:
                        if not isinstance(node, dict) or not isinstance(node.get("lockedDescription", ""), str):
                            raise ValueError("未解锁说明必须是文本")
                        validate_caption(node.get("lore", ""))
                    for node in data["upgrades"]:
                        validate_combat_abilities(node, schema["abilities"], upgrade=True)
                body = (json.dumps(data, ensure_ascii=False, indent=2, allow_nan=False) + "\n").encode("utf-8")
            except (ValueError, KeyError, TypeError, json.JSONDecodeError) as error:
                self.send_json(400, {"error": str(error)})
                return

            current = target.read_bytes()
            if payload["revision"] != revision(current):
                self.send_json(409, {"error": "文件已在其他位置修改，请重新载入"})
                return
            try:
                current_data = json.loads(current)
            except json.JSONDecodeError as error:
                self.send_json(422, {"error": f"配置文件 JSON 格式错误：{error}"})
                return
            if data == current_data:
                self.send_json(200, {"revision": revision(current)})
                return

            temporary = None
            try:
                with NamedTemporaryFile(dir=target.parent, prefix=".config-editor-", delete=False) as output:
                    temporary = Path(output.name)
                    output.write(body)
                    output.flush()
                    os.fsync(output.fileno())
                temporary.chmod(target.stat().st_mode & 0o777)
                os.replace(temporary, target)
            finally:
                if temporary and temporary.exists():
                    temporary.unlink()
            self.send_json(200, {"revision": revision(body)})

    return EditorHandler


def main():
    parser = argparse.ArgumentParser(description="CastleGuard config editor")
    parser.add_argument("--port", type=int, default=8780)
    parser.add_argument("--ready-file", type=Path, help="Write the bound address for the desktop app")
    args = parser.parse_args()
    launcher = GameLauncher(PROJECT_ROOT)
    server = ThreadingHTTPServer(("127.0.0.1", args.port), make_handler(game_launcher=launcher))

    def stop_server(_signal, _frame):
        raise KeyboardInterrupt

    signal.signal(signal.SIGTERM, stop_server)
    if hasattr(signal, "SIGBREAK"):
        signal.signal(signal.SIGBREAK, stop_server)
    try:
        # Port 0 lets the OS choose a free port without a probe/bind race.
        if args.ready_file:
            temporary = None
            try:
                with NamedTemporaryFile(dir=args.ready_file.parent, mode="w", encoding="utf-8", delete=False) as output:
                    temporary = Path(output.name)
                    json.dump({"port": server.server_port, "pid": os.getpid()}, output)
                os.replace(temporary, args.ready_file)
            finally:
                if temporary and temporary.exists():
                    temporary.unlink()
        print(f"CastleGuard config editor: http://127.0.0.1:{server.server_port}", flush=True)
        server.serve_forever()
    except KeyboardInterrupt:
        pass
    finally:
        launcher.close()
        server.server_close()
        if args.ready_file:
            args.ready_file.unlink(missing_ok=True)


if __name__ == "__main__":
    main()
