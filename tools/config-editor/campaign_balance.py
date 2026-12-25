"""Offline estimates of campaign workload and affordable growth from the current tables.

This is a planning model: one victory per stage, no farming or bonus rewards,
85% of configured gold and the full clear crystal reward. It gives no credit
for critical hits, extra arrows, tower damage or offensive spell damage against
ordinary enemies. Shields are accounted for separately using the learned fireball.
"""

import argparse
import csv
import json
import math
import sys
from pathlib import Path

from campaign_schedule import encounter_kind
from modifier_schema import AFFIXES, elite_indexes

CONFIG = Path(__file__).resolve().parents[2] / "code/axmol/CastleGuard/Content/config"
KILL_INCOME_FRACTION = 0.85
HIT_FRACTION = 0.65
# Two plausible spending choices. Wall budget is reserved from the same gold.
BOW_BUDGET_FRACTIONS = {"balanced": 0.70, "defensive": 0.50}


def read_tables(config=CONFIG):
    return tuple(json.loads((config / name).read_text(encoding="utf-8"))
                 for name in ("waves.json", "monsters.json", "upgrades.json"))


def group_types(group):
    if "types" in group:
        return group["types"]
    return [group["type"]] * group["count"]


def read_modifiers(config=CONFIG):
    return json.loads((config / "modifiers.json").read_text(encoding="utf-8"))


def level_spawns(level, modifiers=None):
    """Every monster a level sends as (wave index, arrival second, kind, affix or None).

    Elites follow the game's spread rule. Reinforcements (rule "reinforce") arrive with their
    wave and rotate through the affixes. Without modifiers.json the affixes carry no weight.
    """
    spawns = []
    for wave_index, wave in enumerate(level["waves"]):
        for group in wave["groups"]:
            elites = elite_indexes(group)
            for index, kind in enumerate(group_types(group)):
                offset = 0 if group.get("formation") == "row" else index * group.get("interval", 1)
                affix = group["elite"]["affix"] if index in elites else None
                spawns.append((wave_index, group.get("delay", 0) + offset, kind, affix))
        if modifiers and level.get("rule") == "reinforce":
            reinforce = modifiers["rules"]["reinforce"]
            for slot in range(reinforce["perWave"]):
                spawns.append((wave_index, 0, reinforce["monster"], AFFIXES[(wave_index + slot) % len(AFFIXES)]))
    return spawns


def health_scale(affix, modifiers):
    return modifiers["affixes"]["giant"]["hpScale"] if modifiers and affix == "giant" else 1.0


class ProjectedPlayer:
    def __init__(self, upgrades, bow_fraction):
        self.nodes = {node["id"]: node for node in upgrades["upgrades"]}
        self.levels = {key: node.get("initialLevel", 0) for key, node in self.nodes.items()}
        self.bow_fraction = bow_fraction
        self.bow_coins = 0.0
        self.wall_coins = 0.0
        self.crystals = 0
        self.total_gold = 0
        self.total_crystals = 0
        self.experience = 0
        self.experience_rules = upgrades.get("experience", {"perKill": 1, "clearBonus": 10, "levelStep": 100})

    def value(self, key, attribute=None):
        node = self.nodes[key]
        effect = next(effect for effect in node["effects"] if effect["attribute"] == (attribute or key))
        return effect["values"][self.levels[key]]

    def price(self, key):
        node = self.nodes[key]
        level = self.levels[key]
        if level >= len(node["costs"]):
            return math.inf
        if any(self.levels[req["id"]] < req["level"] for req in node.get("prerequisites", [])):
            return math.inf
        return node["costs"][level]

    @property
    def arrow(self):
        return self.value("arrow_damage")

    @property
    def interval(self):
        return self.value("fire_rate", "fire_rate")

    @property
    def fireball(self):
        return self.nodes["fireball"]["spell"]["levels"][self.levels["fireball"]]

    @property
    def dps(self):
        return self.arrow * HIT_FRACTION / self.interval

    def settle(self, level, monsters, modifiers=None):
        gold = direct_gold(level, monsters, modifiers)
        earned = math.floor(gold * KILL_INCOME_FRACTION)
        self.bow_coins += earned * self.bow_fraction
        self.wall_coins += earned * (1 - self.bow_fraction)
        self.crystals += level["clearCrystals"]
        self.total_gold += earned
        self.total_crystals += level["clearCrystals"]
        count = len(level_spawns(level, modifiers))
        self.experience += math.floor(count * KILL_INCOME_FRACTION) * self.experience_rules["perKill"] + self.experience_rules["clearBonus"]
        while True:
            candidates = []
            for key, attribute in (("arrow_damage", "arrow_damage"), ("fire_rate", "fire_rate")):
                cost = self.price(key)
                if cost <= self.bow_coins:
                    effect = next(e for e in self.nodes[key]["effects"] if e["attribute"] == attribute)
                    now = effect["values"][self.levels[key]]
                    following = effect["values"][self.levels[key] + 1]
                    gain = following / now if key == "arrow_damage" else now / following
                    candidates.append(((gain - 1) / cost, key))
            if not candidates:
                break
            _, key = max(candidates)
            self.bow_coins -= self.price(key)
            self.levels[key] += 1
        while self.price("wall_health") <= self.wall_coins:
            self.wall_coins -= self.price("wall_health")
            self.levels["wall_health"] += 1
        # The defensive route can build its first tower before investing in spell damage.
        if self.bow_fraction <= .5 and self.levels["magic_tower"] == 0:
            cost = self.price("magic_tower")
            if cost <= self.crystals:
                self.crystals -= cost
                self.levels["magic_tower"] += 1
        while self.price("fireball") <= self.crystals:
            self.crystals -= self.price("fireball")
            self.levels["fireball"] += 1
        return earned


def monster_stats(kind, level, monsters, world_multiplier):
    base = monsters[kind]
    return {**base, "maxHp": base.get("campaignMaxHp", base["maxHp"] * world_multiplier),
            **level.get("monsterOverrides", {}).get(kind, {})}


def direct_gold(level, monsters, modifiers=None):
    bonus = modifiers["eliteCoinBonus"] if modifiers else 0
    return sum(level.get("monsterOverrides", {}).get(kind, {}).get("coinDrop", monsters[kind]["coinDrop"])
               + (bonus if affix else 0) for _, _, kind, affix in level_spawns(level, modifiers))


def enemy_work(kind, level, monsters, world_multiplier, player, stage, scale=1.0):
    health = monster_stats(kind, level, monsters, world_multiplier)["maxHp"] * scale
    # 魔法第一击既破封也伤及本体，剩余血量可以补箭。
    seal_time = 0
    if kind == "shield":
        health = max(0, health - player.fireball["damage"])
        seal_time = player.fireball["cooldown"]
    hits = math.ceil(health / player.arrow - 1e-7)
    if kind == "buckler":
        hits += monsters[kind]["guardHits"]
    if kind == "aegis":
        hits += 1
    return seal_time + hits * player.interval / HIT_FRACTION


def estimate_wave(level, spawns, monsters, world_multiplier, player, stage, modifiers=None):
    arrivals = sorted((time, enemy_work(kind, level, monsters, world_multiplier, player, stage,
                                        health_scale(affix, modifiers)))
                      for _, time, kind, affix in spawns)
    queued = peak = total = previous_time = 0.0
    for time, work in arrivals:
        queued = max(0, queued - (time - previous_time)) + work
        peak = max(peak, queued)
        total += work
        previous_time = time
    return len(arrivals), total, peak


def estimate_campaign(waves, monster_data, upgrades, bow_fraction, modifiers=None):
    """Planning estimate per level. Pass modifiers.json to weigh elites and reinforcements."""
    monsters = monster_data["monsters"]
    player = ProjectedPlayer(upgrades, bow_fraction)
    multiplier = upgrades.get("enemyHealthMultiplier", 1)
    rows = []
    for stage, level in enumerate(waves["levels"], 1):
        spawns = level_spawns(level, modifiers)
        wave_estimates = [estimate_wave(level, [spawn for spawn in spawns if spawn[0] == index], monsters,
                                        multiplier, player, stage, modifiers)
                          for index in range(len(level["waves"]))]
        rows.append({
            "stage": stage, "id": level["id"],
            "planned_encounter": encounter_kind(stage),
            "strength": player.levels["arrow_damage"], "agility": player.levels["fire_rate"],
            "wall": player.value("wall_health"), "tower": player.levels["magic_tower"],
            "fireball_level": player.levels["fireball"], "arrow": player.arrow,
            "bow_dps": round(player.dps, 2),
            "enemies": sum(n for n, _, _ in wave_estimates),
            "direct_gold": direct_gold(level, monsters, modifiers),
            "clear_crystals": level["clearCrystals"],
            "direct_total_hp": round(sum(monster_stats(kind, level, monsters, multiplier)["maxHp"]
                                         * health_scale(affix, modifiers)
                                         for _, _, kind, affix in spawns), 2),
            "max_wave_enemies": max(n for n, _, _ in wave_estimates),
            "max_wave_seconds": round(max(work for _, work, _ in wave_estimates), 2),
            "peak_queued_seconds": round(max(peak for _, _, peak in wave_estimates), 2),
            "total_seconds": round(sum(work for _, work, _ in wave_estimates), 2),
        })
        rows[-1]["earned_coins"] = player.settle(level, monsters, modifiers)
        rows[-1].update({
            "cumulative_estimated_gold": player.total_gold,
            "cumulative_crystals": player.total_crystals,
            "gold_remaining": round(player.bow_coins + player.wall_coins, 2),
            "crystals_remaining": player.crystals,
            "end_strength": player.levels["arrow_damage"],
            "end_agility": player.levels["fire_rate"],
            "end_wall": player.value("wall_health"),
            "end_fireball_level": player.levels["fireball"],
            "end_tower": player.levels["magic_tower"],
            "end_bow_dps": round(player.dps, 2),
            "end_experience": player.experience,
        })
    return rows


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--config", type=Path, default=CONFIG)
    parser.add_argument("--route", choices=BOW_BUDGET_FRACTIONS, default="defensive")
    args = parser.parse_args()
    rows = estimate_campaign(*read_tables(args.config), BOW_BUDGET_FRACTIONS[args.route],
                             read_modifiers(args.config))
    writer = csv.DictWriter(sys.stdout, fieldnames=rows[0])
    writer.writeheader()
    writer.writerows(rows)


if __name__ == "__main__":
    main()
