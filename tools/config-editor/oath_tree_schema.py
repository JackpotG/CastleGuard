"""Validate the editable card layout, unlock graph and purchased extensions."""
import json
import re

from growth_lore import BRANCHES
from oath_layout import SOURCE, describe_layout
from oath_tuning import TUNING

LAYOUT = describe_layout()
NATIVE = {n["id"] for n in LAYOUT["defaults"]}
ICONS = {i["id"] for i in json.loads((SOURCE.parent / "Content/config/progression-icons.json").read_text(encoding="utf-8"))["icons"]}
COMMON = {"id", "treeX", "treeRow", "any", "prerequisites", "name", "description", "lockedDescription",
          "icon", "unlockStage", "initialLevel"}
EXTRA = {"track", "lore", "levelMode", "costs", "currency", "costIncrement", "effects"}


def integer(value, low, high):
    return type(value) is int and low <= value <= high


def track(node):
    key = node["id"]
    if key not in NATIVE:
        return node["track"]
    return key.split(".")[1] if key.startswith("miracle.") else "machine"


def cap(node):
    key = node["id"]
    if key not in NATIVE:
        return 1000000 if node["levelMode"] == "infinite" else len(node["costs"])
    return 6 if key == "machine" else 60 if key.startswith("part.") else 1


def validate_extension(node, setters):
    if (not re.fullmatch("[a-z][a-z0-9_]{0,63}", node["id"]) or not node.get("name", "").strip() or
            node.get("track") not in ["machine", *BRANCHES] or node.get("currency") not in ("coins", "crystals", "faith")
            or node.get("levelMode") not in ("finite", "infinite") or not integer(node.get("costIncrement"), 0, 1000000)):
        raise ValueError("请检查扩展节点身份、货币和升级模式")
    prices = node.get("costs")
    if not isinstance(prices, list) or not 1 <= len(prices) <= 4096 or not all(integer(n, 0, 1000000) for n in prices):
        raise ValueError("扩展节点需要 1 至 4096 个逐级价格")
    effects = node.get("effects")
    if not isinstance(effects, list) or not effects:
        raise ValueError("扩展节点至少需要一种升级效果")
    seen = set()
    for effect in effects:
        if (not isinstance(effect, dict) or set(effect) - {"growth", "operation"} != {"attribute", "values", "increment"} or
                effect["attribute"] not in LAYOUT["bonuses"] or effect["attribute"] in seen or
                not isinstance(effect["values"], list) or len(effect["values"]) != len(prices)):
            raise ValueError("升级属性重复、未知或曲线长度不符")
        seen.add(effect["attribute"])
        operation, growth = effect.get("operation", "add"), effect.get("growth", "linear")
        if operation not in ("set", "add", "multiply") or growth not in ("linear", "exponential"):
            raise ValueError("未知效果计算或成长方式")
        values, amount = effect["values"], effect["increment"]
        spec = TUNING["fields"][effect["attribute"]]
        if not all(type(v) in (int, float) and -1000000 <= v <= 1000000 for v in [*values, amount]):
            raise ValueError("升级效果类型或范围无效")
        if operation != "multiply" and spec["kind"] == "INT" and (
                any(type(v) is not int for v in values) or (growth == "linear" and type(amount) is not int)):
            raise ValueError("整数属性必须使用整数")
        if operation == "set":
            if effect["attribute"] in setters or any(not spec["low"] <= v <= spec["high"] for v in values):
                raise ValueError("基础值越界或存在重复设置")
            setters.add(effect["attribute"])
        if operation == "multiply" and (amount < 0 or min(values) <= 0):
            raise ValueError("倍率须为正数，表后增量不得为负")
        if growth == "exponential" and amount <= 0:
            raise ValueError("表后成长倍率须为正数")


def validate_tree(nodes):
    if not isinstance(nodes, list) or not len(NATIVE) <= len(nodes) <= 68:
        raise ValueError("钟楼技能树节点数量不符")
    by_id, setters = {}, set()
    for node in nodes:
        if not isinstance(node, dict) or not isinstance(node.get("id"), str) or node["id"] in by_id:
            raise ValueError("技能树节点 ID 无效或重复")
        key = node["id"]
        by_id[key] = node
        for field, size in (("name", 12), ("description", 120), ("lockedDescription", 120), ("lore", 100), ("icon", 64)):
            value = node.get(field, "")
            if not isinstance(value, str) or len(value) > size or re.search(r"[\r\n\x00]", value):
                raise ValueError(f"{key} 的 {field} 应为 {size} 字内单行文字")
        if node.get("icon") and node["icon"] not in ICONS:
            raise ValueError("未知钟楼图标")
        if node.keys() - COMMON - (EXTRA if key not in NATIVE else set()):
            raise ValueError("未知钟楼节点字段")
        if key not in NATIVE:
            validate_extension(node, setters)
        if (not integer(node.get("treeRow"), 0, LAYOUT["machineRows"]-1 if track(node) == "machine" else 3) or type(node.get("treeX")) not in (float, int) or
                not .12 <= node["treeX"] <= .88 or type(node.get("any")) is not bool or
                not isinstance(node.get("prerequisites"), list) or not integer(node.get("unlockStage", 0), 0, 99999)
                or not integer(node.get("initialLevel", 0), 0, cap(node))):
            raise ValueError(f"{key} 位置、关卡、初始等级或前置条件无效")
        if track(node) != "machine":
            root = key.endswith(".0")
            if root != (node["treeRow"] == 0) or (not root and not node["prerequisites"]):
                raise ValueError("神迹与归途的入口须在首层，下级节点须有前置条件")
            if key in NATIVE and node.get("initialLevel", 0):
                raise ValueError("神迹与归途的内置节点需在上供后研习")
        if key == "machine" and node["prerequisites"]:
            raise ValueError("整机装配不能依赖其他节点")
    if not NATIVE.issubset(by_id):
        raise ValueError("不能移除绑定游戏行为的钟楼节点")
    for i, node in enumerate(nodes):
        group = track(node)
        for other in nodes[:i]:
            if node["treeRow"] != other["treeRow"]:
                continue
            shared = node["treeRow"] == 0 and "machine" not in (group, track(other))
            if (group == track(other) or shared) and abs(node["treeX"]-other["treeX"]) < .21-1e-6:
                raise ValueError(f'{node["id"]} 与 {other["id"]} 同层距离不足')
        seen = set()
        for req in node["prerequisites"]:
            if not isinstance(req, dict) or set(req) != {"id", "level"} or not isinstance(req["id"], str):
                raise ValueError("前置条件格式有误")
            parent = by_id.get(req["id"])
            if (not parent or req["id"] in seen or track(parent) != group or parent["treeRow"] >= node["treeRow"]
                    or not integer(req["level"], 1, cap(parent))):
                raise ValueError("前置须在同一树枝的上层，且等级有效、节点不重复")
            seen.add(req["id"])
