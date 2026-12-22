"""Generation preview and command line for the campaign generator (CG-M2-CONTENT-02).

The preview never touches disk: it returns the regenerated document together with the
audit of its chapter, and the planner decides whether to keep it as the draft. The command
line is the batch path: ``--write`` bakes every generator chapter into ``waves.json`` and
``--check`` fails when the file no longer matches what the generators would produce.
"""

import argparse
import json
import sys
from pathlib import Path

from campaign_audit import audit_rows, pick_samples, summarize
from campaign_balance import BOW_BUDGET_FRACTIONS, CONFIG, read_modifiers
from campaign_generator import generate_chapter, normalize_generator
from campaign_schema import validate_campaign


def read_config(config=CONFIG):
    return tuple(json.loads((Path(config) / name).read_text(encoding="utf-8"))
                 for name in ("waves.json", "monsters.json", "upgrades.json"))


def render(data):
    """Canonical file text, identical to what the planner saves."""
    return json.dumps(data, ensure_ascii=False, indent=2, allow_nan=False) + "\n"


def review(data, chapter_id, monster_data, upgrades, route="defensive", modifiers=None):
    """Audit one chapter of ``data``: rows, summary and spot-check picks."""
    if route not in BOW_BUDGET_FRACTIONS:
        raise ValueError("未知的养成路线")
    chapter = next((item for item in data["chapters"] if item["id"] == chapter_id), None)
    if chapter is None:
        raise ValueError("章节不存在")
    rows = [row for row in audit_rows(data, monster_data, upgrades, route, modifiers) if row["chapter"] == chapter_id]
    seed = normalize_generator(chapter["generator"])["seed"] if "generator" in chapter else 0
    return {"rows": rows, "summary": summarize(rows), "samples": pick_samples(rows, chapter_id, seed)}


def preview(data, chapter_id, monster_data, upgrades, generator=None, route="defensive", modifiers=None):
    """Regenerate ``chapter_id`` in a copy of ``data`` and audit the result."""
    validate_campaign(data)
    result, report = generate_chapter(data, chapter_id, monster_data["monsters"], generator)
    validate_campaign(result)
    return {"data": result, "report": report, **review(result, chapter_id, monster_data, upgrades, route, modifiers)}


def generator_chapters(data):
    return [chapter["id"] for chapter in data["chapters"] if "generator" in chapter]


def regenerate_all(data, monsters, chapters=None):
    """Regenerate each chapter in order, since a chapter's stage numbers depend on those before it."""
    reports = []
    for chapter_id in chapters or generator_chapters(data):
        data, report = generate_chapter(data, chapter_id, monsters)
        reports.append(report)
    validate_campaign(data)
    return data, reports


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--config", type=Path, default=CONFIG)
    parser.add_argument("--chapter", action="append", help="只处理指定章节，可重复；默认处理所有带生成器的章节")
    parser.add_argument("--route", choices=BOW_BUDGET_FRACTIONS, default="defensive")
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--write", action="store_true", help="把生成结果写回 waves.json")
    mode.add_argument("--check", action="store_true", help="生成结果与 waves.json 不一致时返回 1")
    args = parser.parse_args(argv)
    data, monster_data, upgrades = read_config(args.config)
    modifiers = read_modifiers(args.config)
    result, reports = regenerate_all(data, monster_data["monsters"], args.chapter)
    for report in reports:
        print(f"{report['chapter']}: 第 {report['firstStage']} 关起，生成 {len(report['generated'])}，"
              f"保留锁定 {len(report['keptLocked'])}，保留手工 {len(report['keptHandMade'])}，移除 {len(report['removed'])}")
        summary = review(result, report["chapter"], monster_data, upgrades, args.route, modifiers)["summary"]
        print("   ", json.dumps(summary, ensure_ascii=False))
    if args.check:
        if result != data:
            print("waves.json 与生成器结果不一致，请运行 --write 或把手工改动的关卡锁定", file=sys.stderr)
            return 1
        print("waves.json 与生成器结果一致")
    elif args.write:
        (args.config / "waves.json").write_text(render(result), encoding="utf-8")
        print("已写入 waves.json")
    return 0


if __name__ == "__main__":
    sys.exit(main())
