"""Release cohorts are stored independently of gameplay tables."""


def validate_release(data):
    if (not isinstance(data, dict) or set(data) != {"version", "oath"}
            or type(data["version"]) is not int or data["version"] != 1):
        raise ValueError("发布配置版本或字段无效")
    groups = data["oath"]
    if not isinstance(groups, dict) or set(groups) != {
        "autonomyPercent", "castingPercent", "worldWeights", "ritualWeights"
    }:
        raise ValueError("请检查守誓钟楼发布分组")
    for key in ("autonomyPercent", "castingPercent"):
        n = groups[key]
        if type(n) is not int or not 0 <= n <= 100:
            raise ValueError(f"{key} 须为 0 至 100 的整数")
    for key in ("worldWeights", "ritualWeights"):
        weights = groups[key]
        if (not isinstance(weights, list) or len(weights) != 3
                or any(type(w) is not int or not 0 <= w <= 100 for w in weights) or sum(weights) != 100):
            raise ValueError(f"{key} 的三项权重应为非负整数且合计 100")
