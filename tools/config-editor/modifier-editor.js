const ModifierEditor = (() => {
  // Chinese labels live here; ids, fields and limits come from /api/modifiers/schema so they cannot drift from the game.
  const fieldLabels = {
    hpScale: "生命倍率", bodyScale: "体型倍率", speedScale: "移速倍率", intervalScale: "行动间隔倍率",
    idleSeconds: "未受伤多久后开始回血 · 秒", healPerSecond: "每秒回血 · 占最大生命的比例",
    radius: "号令半径 · 像素", powerScale: "伤害倍率",
    every: "每隔几只有一只从侧翼入场", regenScale: "魔力回复倍率", arrowSpeedScale: "箭矢速度倍率",
    perWave: "每波增援数量", monster: "增援怪物类型",
  };
  const sectionTitles = {affixes: "精英词缀", rules: "战场规则"};
  const textLabels = {name: "名称", summary: "说明"};

  const isInteger = (value) => Number.isInteger(value);
  const outOfRange = (limit, value) =>
    typeof value !== "number" || !Number.isFinite(value) || value < limit.min || value > limit.max || (limit.integer && !isInteger(value));
  const rangeText = (limit) => `须在 ${limit.min} 至 ${limit.max} 之间${limit.integer ? "的整数" : ""}`;

  // Sidebar entries in display order: every affix and rule, then the one global value.
  function entries(info) {
    return [
      ...info.affixes.map((id) => ({section: "affixes", id})),
      ...info.rules.map((id) => ({section: "rules", id})),
      {section: "global", id: "eliteCoinBonus"},
    ];
  }

  function numericFields(info, section, id) {
    return (info.fields[section]?.[id] ?? []).filter((key) => info.limits[`${section}.${id}.${key}`]);
  }

  function limitOf(info, path) {
    return info.limits[path];
  }

  // Document-wide check, mirroring modifier_schema.validate_modifiers; returns "" when fine.
  function validate(data, info, monsterIds) {
    for (const [section, ids] of [["affixes", info.affixes], ["rules", info.rules]]) {
      if (typeof data[section] !== "object" || !data[section]) return `缺少 ${section}`;
      for (const id of ids) {
        const entry = data[section][id];
        if (!entry) return `缺少 ${id}`;
        for (const key of ["name", "summary"])
          if (typeof entry[key] !== "string" || !entry[key].trim()) return `${id} 的${textLabels[key]}不能为空`;
        for (const key of numericFields(info, section, id)) {
          const limit = limitOf(info, `${section}.${id}.${key}`);
          if (outOfRange(limit, entry[key])) return `${id} 的${fieldLabels[key]}${rangeText(limit)}`;
        }
      }
    }
    if (outOfRange(limitOf(info, "eliteCoinBonus"), data.eliteCoinBonus))
      return `精英额外金币${rangeText(limitOf(info, "eliteCoinBonus"))}`;
    const monster = data.rules.reinforce.monster;
    if (!monsterIds.includes(monster) || monster === info.reinforcementExcludes) return "精英增援的怪物必须是已知的非首领类型";
    return "";
  }

  // Applies one edit from the form. Returns an error text and leaves the document untouched when refused.
  function setValue(data, info, section, id, key, raw) {
    const owner = section === "global" ? data : data[section]?.[id];
    if (!owner) return "找不到该配置项";
    if (key === "name" || key === "summary") {
      if (!String(raw).trim()) return `${textLabels[key]}不能为空`;
      owner[key] = String(raw).trim();
      return "";
    }
    if (key === "monster") {
      owner.monster = raw;
      return "";
    }
    const path = section === "global" ? key : `${section}.${id}.${key}`;
    const limit = limitOf(info, path);
    if (!limit) return "不支持修改该项";
    const value = String(raw).trim() === "" ? NaN : Number(raw);
    if (outOfRange(limit, value)) return rangeText(limit);
    owner[key] = value;
    return "";
  }

  // The monsters a group will really spawn, to size the elite count and spot a Boss.
  function groupSize(group) {
    return Array.isArray(group.types) ? group.types.length : group.count;
  }

  function groupError(group, info) {
    if (!("elite" in group)) return "";
    const elite = group.elite;
    if (typeof elite !== "object" || !elite || Object.keys(elite).sort().join() !== "affix,count") return "精英配置不完整";
    if (!info.affixes.includes(elite.affix)) return "未知的精英词缀";
    const size = groupSize(group);
    if (!isInteger(size) || size < 1 || !isInteger(elite.count) || elite.count < 1 || elite.count > size)
      return "精英数量须在 1 至该组数量之间";
    if ((group.types || [group.type]).includes("boss")) return "首领出怪组不能带精英词缀";
    return "";
  }

  function levelError(level, info) {
    if ("rule" in level && !info.rules.includes(level.rule)) return "未知的战场规则";
    return "";
  }

  // Form edits. An empty affix removes the elite; the count is kept inside the group's size.
  function setElite(group, affix) {
    if (!affix) { delete group.elite; return; }
    const size = groupSize(group) || 1;
    group.elite = {affix, count: Math.min(Math.max(1, group.elite?.count ?? 1), size)};
  }

  function setEliteCount(group, raw) {
    if (!group.elite) return "先选择精英词缀";
    const value = Number(raw);
    const size = groupSize(group);
    if (!isInteger(value) || value < 1 || value > size) return `精英数量须在 1 至 ${size} 之间`;
    group.elite.count = value;
    return "";
  }

  function setRule(level, rule) {
    if (rule) level.rule = rule; else delete level.rule;
  }

  const names = (data, section) => Object.fromEntries(Object.entries(data[section]).map(([id, entry]) => [id, entry.name]));

  function eliteLabel(group, data) {
    return group.elite ? `${data.affixes[group.elite.affix]?.name ?? group.elite.affix} ×${group.elite.count}` : "";
  }

  // The level's battlefield rule name, as shown in the level list; empty when the level has none.
  function levelSummary(level, data) {
    return level.rule ? data.rules[level.rule]?.name ?? level.rule : "";
  }

  return {fieldLabels, sectionTitles, textLabels, entries, numericFields, validate, setValue, groupSize, groupError,
    levelError, setElite, setEliteCount, setRule, names, eliteLabel, levelSummary};
})();
if (typeof module !== "undefined") module.exports = ModifierEditor;
