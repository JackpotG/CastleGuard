"""Validator for the local Oath Tower progression and expedition economy."""
from oath_tree_schema import LAYOUT, validate_tree
from oath_tuning import TUNING, validate_tuning
from growth_lore import BRANCHES, PARTS, TOWER_CAPTIONS, validate_captions

LIMITS = {
    "version": (3, 3),
    "advancePercent": (1, 99), "repeatPercent": (1, 99), "deliveryInterval": (1, 50),
    "protectedCoins": (0, 1_000_000), "raidCap": (0, 1_000_000), "offlineMinutes": (1, 480),
}


def describe_oath():
    return {**TUNING, "layout": LAYOUT,
            "limits": {**LIMITS, "returnNodeMinutes": (0, 120), "regroupSeconds": (0, 3600)}}


def validate_oath(data, complete=False):
    if not isinstance(data, dict):
        raise ValueError("钟楼配置应为对象")
    extra = data.keys() - LIMITS.keys() - {"regroupSeconds", "returnNodeMinutes", "costs", "lore", "tuning", "tree"}
    if extra:
        raise ValueError("未知钟楼字段 " + ", ".join(sorted(extra)))
    if complete:
        missing = {"regroupSeconds", "returnNodeMinutes", "tuning"} - data.keys()
        if missing:
            raise ValueError("缺少钟楼字段 " + ", ".join(sorted(missing)))
    if complete or "tree" in data:
        validate_tree(data.get("tree"))
    validate_tuning(data.get("tuning", {}), complete)
    for key, (low, high) in LIMITS.items():
        n = data.get(key)
        if type(n) is not int or not low <= n <= high:
            raise ValueError(f"{key} 必须是 {low} 至 {high} 之间的整数")
    if data["repeatPercent"] > data["advancePercent"]:
        raise ValueError("非首通回收率不能高于首通回收率")
    if not amount(data.get("regroupSeconds", 30), 0, 3600):
        raise ValueError("整队搜集时间须为 0 至 3600 秒")
    if not amount(data.get("returnNodeMinutes", 0), 0, 120):
        raise ValueError("归途每节点延长时长须为 0 至 120 分钟")
    validate_costs(data.get("costs"))
    validate_captions(data.get("lore", {}), TOWER_CAPTIONS)


def amount(value, minimum=0, maximum=1_000_000):
    return type(value) is int and minimum <= value <= maximum


def validate_table(table, count):
    fields = {"currency", "costs"} if count else {"currency", "costs", "costIncrement"}
    if not isinstance(table, dict) or set(table) != fields or table["currency"] not in ("coins", "crystals", "faith"):
        raise ValueError("消费表字段或货币无效")
    prices = table["costs"]
    if not isinstance(prices, list) or not all(amount(v) for v in prices):
        raise ValueError("价格应为 0 至 1000000 的整数")
    if count and len(prices) != count:
        raise ValueError(f"需要 {count} 个价格")
    if not count and (not 1 <= len(prices) <= 59 or not amount(table["costIncrement"])):
        raise ValueError("机件需 1 至 59 个价格及非负表后增量")


def validate_costs(costs):
    keys = {"promote", "repair", "offer", "learn", "improve", "prayerGain",
            "mechanicalPercent", "offerReduction", "learnReduction"}
    if not isinstance(costs, dict) or set(costs) != keys:
        raise ValueError("请检查钟楼消费配置")
    for name, count in (("promote", 6), ("repair", 8), ("offer", 4)):
        validate_table(costs[name], count)
    for name, ids, count in (
        ("learn", BRANCHES, 4),
        ("improve", PARTS, 0),
    ):
        rows = costs[name]
        if not isinstance(rows, dict) or set(rows) != set(ids):
            raise ValueError(f"{name} 消费表条目不符")
        for table in rows.values():
            validate_table(table, count)
    if not (amount(costs["mechanicalPercent"], 0, 100) and amount(costs["prayerGain"], 1)
            and amount(costs["offerReduction"]) and amount(costs["learnReduction"])):
        raise ValueError("请检查路线折扣与祈福所得")
