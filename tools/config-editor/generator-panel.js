const GeneratorPanel = (() => {
  // Field labels live here; defaults, limits and themes come from /api/campaign/generator so they cannot drift.
  const sections = [
    {group: "waveSize", title: "普通关每波敌人数", fields: [["start", "第 101 关"], ["perStage", "每关增加"], ["cap", "上限"]]},
    {group: "hordeSize", title: "资源怪潮每波敌人数", fields: [["start", "第 101 关"], ["perStage", "每关增加"], ["cap", "上限"]]},
    {group: "spawnInterval", title: "出怪间隔（秒）", fields: [["base", "第 101 关"], ["floor", "下限"], ["perStage", "每关缩短"]]},
    {group: "monsterHp", title: "怪物生命（相对全局默认）", fields: [
      ["anchorStage", "基准关"], ["perStage", "每关增长"], ["bossPerStage", "Boss 每关增长"],
      ["relax", "轻松关系数"], ["challenge", "挑战关系数"]]},
  ];
  const flagLabels = {
    "stale-stage": "关序已变化，需重新生成",
    "encounter-mismatch": "Boss 安排与赛程不符",
    "relief-not-one-shot": "轻松关普通怪一箭杀不死",
    "queue-spike": "同屏积压时间偏高",
    "work-jump": "清怪量比同位置前几关陡增",
  };
  const reasonLabels = {first: "首关", "first-boss": "首个 Boss", hardest: "压力最高", random: "随机抽检"};
  const encounterLabels = {normal: "普通", resource_horde: "资源怪潮", boss: "Boss"};

  function newGenerator(seed) {
    return {seed, levelCount: 50};
  }

  function check(value, limit) {
    if (!Number.isFinite(value) || value < limit.min || value > limit.max || (limit.integer && !Number.isInteger(value)))
      return `须在 ${limit.min} 至 ${limit.max} 之间${limit.integer ? "的整数" : ""}`;
    return "";
  }

  // target is {key} for seed and levelCount, or {group, key} for a tunable. Blank restores the default.
  function setParameter(generator, target, raw, info) {
    const blank = String(raw).trim() === "";
    if (!target.group) {
      if (blank) return "该项不能为空";
      const value = Number(raw);
      const problem = check(value, {...info[target.key], integer: true});
      if (problem) return problem;
      generator[target.key] = value;
      return "";
    }
    const limit = info.limits[target.group]?.[target.key];
    if (!limit) return "不支持的参数";
    if (blank) {
      if (generator[target.group]) {
        delete generator[target.group][target.key];
        if (!Object.keys(generator[target.group]).length) delete generator[target.group];
      }
      return "";
    }
    const value = Number(raw);
    const problem = check(value, limit);
    if (problem) return problem;
    generator[target.group] ??= {};
    generator[target.group][target.key] = value;
    return "";
  }

  function activeThemes(generator, info) {
    return generator.themes ?? info.themes.map(theme => theme.id);
  }

  function toggleTheme(generator, themeId, info) {
    const all = info.themes.map(theme => theme.id);
    if (!all.includes(themeId)) return "未知主题";
    const current = new Set(activeThemes(generator, info));
    if (current.has(themeId)) current.delete(themeId); else current.add(themeId);
    if (!current.size) return "至少保留一个主题";
    const ordered = all.filter(id => current.has(id));
    if (ordered.length === all.length) delete generator.themes; else generator.themes = ordered;
    return "";
  }

  function effective(generator, target, info) {
    return generator[target.group]?.[target.key] ?? info.defaults[target.group][target.key];
  }

  // Bars for the peak backlog of every level in a chapter; the ceiling never drops below a comfortable band.
  function chartModel(rows, {width = 720, height = 120, floorCeiling = 12} = {}) {
    const ceiling = Math.max(floorCeiling, ...rows.map(row => row.peak_queued_seconds));
    const step = rows.length ? width / rows.length : width;
    const bars = rows.map((row, index) => {
      const barHeight = Math.max(1, Math.round(row.peak_queued_seconds / ceiling * height * 100) / 100);
      return {
        x: Math.round(index * step * 100) / 100, width: Math.round(step * 80) / 100,
        y: Math.round((height - barHeight) * 100) / 100, height: barHeight,
        encounter: row.encounter, flagged: row.flags.length > 0, id: row.id,
        title: `第 ${row.stage} 关 ${row.name}｜${encounterLabels[row.encounter]}｜敌 ${row.enemies}｜峰值 ${row.peak_queued_seconds} 秒` +
          (row.flags.length ? `｜${row.flags.map(flag => flagLabels[flag] ?? flag).join("、")}` : ""),
      };
    });
    return {bars, ceiling, width, height};
  }

  function reportLine(report) {
    return `第 ${report.firstStage} 关起：生成 ${report.generated.length}，保留锁定 ${report.keptLocked.length}，` +
      `保留手工 ${report.keptHandMade.length}，移除 ${report.removed.length}`;
  }

  function summaryLine(summary) {
    if (!summary.levels) return "本章尚无生成关卡";
    return `${summary.levels} 关（Boss ${summary.boss}、怪潮 ${summary.horde}）｜峰值积压中位 ${summary.peakQueueMedian} 秒、最高 ${summary.peakQueueMax} 秒｜` +
      `单关最多 ${summary.enemiesMax} 只｜${summary.flagged} 关有标记`;
  }

  return {sections, flagLabels, reasonLabels, encounterLabels, newGenerator, setParameter, activeThemes, toggleTheme,
    effective, chartModel, reportLine, summaryLine};
})();
if (typeof module !== "undefined") module.exports = GeneratorPanel;
