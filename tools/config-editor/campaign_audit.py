"""Batch audit and spot-check picks for generated campaign levels (CG-M2-CONTENT-02).

Reuses the planning model in ``campaign_balance`` (one victory per stage, no farming) so a
generated chapter is judged against the growth the player can actually afford. Flags point
at levels worth opening in the game; they are not pass/fail verdicts on playability.
"""

import argparse
import json
import math
import statistics
import sys
from collections import Counter
from pathlib import Path

from campaign_balance import BOW_BUDGET_FRACTIONS, CONFIG, estimate_campaign, monster_stats, read_modifiers
from campaign_generator import Rng, group_kinds
from campaign_schedule import encounter_kind

KEY_PICK = 3
QUEUE_LIMIT = 25.0          # seconds of work waiting on screen at the worst moment
RELAX_QUEUE_LIMIT = 8.0     # relief stages should stay comfortable
JUMP_RATIO = 2.5            # total work against the median of the three previous stages with the same role
RELIEF_ROLES = (0, 3)


def hits_to_kill(level, kind, monsters, multiplier, arrow):
    health = monster_stats(kind, level, monsters, multiplier)["maxHp"]
    return max(1, math.ceil(health / arrow - 1e-7))


def audit_rows(data, monster_data, upgrades, route="defensive", modifiers=None):
    """One row per level in ``data`` with the planning estimate and review flags.

    ``modifiers`` (modifiers.json) makes elites and reinforcements count in the estimate."""
    monsters = monster_data["monsters"]
    multiplier = upgrades.get("enemyHealthMultiplier", 1)
    estimates = estimate_campaign(data, monster_data, upgrades, BOW_BUDGET_FRACTIONS[route], modifiers)
    rows, history = [], {}
    for index, (level, estimate) in enumerate(zip(data["levels"], estimates)):
        stage, role = estimate["stage"], (estimate["stage"] - 1) % 5
        counts = Counter(kind for wave in level["waves"] for group in wave["groups"] for kind in group_kinds(group))
        kinds = set(counts)
        # The most numerous type is the level's rank and file; ties go to the alphabetically first.
        filler = min(counts, key=lambda kind: (-counts[kind], kind))
        row = {
            "stage": stage, "id": level["id"], "chapter": level["chapter"], "name": level["name"],
            "locked": bool(level.get("locked", False)), "generated": "generated" in level,
            "encounter": encounter_kind(stage), "enemies": estimate["enemies"],
            "max_wave_enemies": estimate["max_wave_enemies"], "direct_total_hp": estimate["direct_total_hp"],
            "direct_gold": estimate["direct_gold"], "arrow": estimate["arrow"], "bow_dps": estimate["bow_dps"],
            "peak_queued_seconds": estimate["peak_queued_seconds"], "total_seconds": estimate["total_seconds"],
            "filler_hits": hits_to_kill(level, filler, monsters, multiplier, estimate["arrow"]),
            "boss_hits": (hits_to_kill(level, "boss", monsters, multiplier, estimate["arrow"])
                          if "boss" in kinds else 0),
            "flags": [],
        }
        flags = row["flags"]
        if "generated" in level and level["generated"].get("stage") != stage:
            flags.append("stale-stage")
        if row["encounter"] != "boss" and "boss" in kinds or row["encounter"] == "boss" and "boss" not in kinds:
            flags.append("encounter-mismatch")
        relief = row["encounter"] == "resource_horde" or (row["encounter"] == "normal" and role in RELIEF_ROLES)
        if relief and row["filler_hits"] > 1:
            flags.append("relief-not-one-shot")
        if row["peak_queued_seconds"] > (RELAX_QUEUE_LIMIT if relief else QUEUE_LIMIT):
            flags.append("queue-spike")
        if row["encounter"] == "normal":
            # Compare like with like: a challenge stage is meant to outweigh the relief stage before it.
            recent = history.setdefault(role, [])[-3:]
            if len(recent) == 3 and row["total_seconds"] > JUMP_RATIO * statistics.median(recent):
                flags.append("work-jump")
            history[role].append(row["total_seconds"])
        rows.append(row)
    return rows


def pick_samples(rows, chapter, seed):
    """Spot-checks for one chapter: its first level, first Boss, hardest by queue, and one seeded random level."""
    members = [row for row in rows if row["chapter"] == chapter and row["generated"]]
    if not members:
        return []
    chosen = [("first", members[0])]
    boss = next((row for row in members if row["encounter"] == "boss"), None)
    if boss:
        chosen.append(("first-boss", boss))
    chosen.append(("hardest", max(members, key=lambda row: (row["peak_queued_seconds"], -row["stage"]))))
    chosen.append(("random", members[Rng(seed, KEY_PICK, len(members)).integer(0, len(members) - 1)]))
    picks, seen = [], set()
    for reason, row in chosen:
        if row["id"] not in seen:
            seen.add(row["id"])
            picks.append({"reason": reason, "id": row["id"], "stage": row["stage"], "name": row["name"]})
    return picks


def summarize(rows):
    generated = [row for row in rows if row["generated"]]
    if not generated:
        return {"levels": 0}
    peaks = [row["peak_queued_seconds"] for row in generated]
    return {
        "levels": len(generated), "flagged": sum(1 for row in generated if row["flags"]),
        "peakQueueMax": max(peaks), "peakQueueMedian": round(statistics.median(peaks), 2),
        "enemiesMax": max(row["enemies"] for row in generated),
        "boss": sum(1 for row in generated if row["encounter"] == "boss"),
        "horde": sum(1 for row in generated if row["encounter"] == "resource_horde"),
    }


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--config", type=Path, default=CONFIG)
    parser.add_argument("--route", choices=BOW_BUDGET_FRACTIONS, default="defensive")
    parser.add_argument("--chapter", help="只输出该章节")
    parser.add_argument("--flagged", action="store_true", help="只输出有标记的关卡")
    args = parser.parse_args()
    data, monsters, upgrades = (json.loads((args.config / name).read_text(encoding="utf-8"))
                                for name in ("waves.json", "monsters.json", "upgrades.json"))
    rows = audit_rows(data, monsters, upgrades, args.route, read_modifiers(args.config))
    if args.chapter:
        rows = [row for row in rows if row["chapter"] == args.chapter]
    shown = [row for row in rows if row["flags"]] if args.flagged else rows
    for row in shown:
        print(f"{row['stage']:>4} {row['id']:<16} {row['encounter']:<14} 敌 {row['enemies']:>3} "
              f"箭 {row['arrow']:>5} 普怪{row['filler_hits']}箭 峰值 {row['peak_queued_seconds']:>6} "
              f"总 {row['total_seconds']:>7} 金 {row['direct_gold']:>3} {','.join(row['flags'])}")
    print(json.dumps(summarize(rows), ensure_ascii=False), file=sys.stderr)


if __name__ == "__main__":
    main()
