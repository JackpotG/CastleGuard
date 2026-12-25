const UpgradeEditor = (() => {
  const lore = typeof module !== "undefined" ? require("./growth-lore.js") : GrowthLore;
  const abilityEditor = typeof module !== "undefined" ? require("./combat-abilities.js") : CombatAbilityEditor;
  const researchSpells = typeof module !== "undefined" ? require("./research-spells.js") : ResearchSpells;
  const layout = Object.freeze({minX: .12, maxX: .88, minGap: .18, maxRow: 16});
  const englishTerms = Object.freeze({
    "强力一击": "heavy_strike", "坚固城墙": "wall_health", "奥术专注": "spell_efficiency",
    "法力回路": "mana_flow", "城墙护甲": "wall_armor", "多重箭": "multi_shot",
    "鹰眼": "eagle_eye", "火球": "fireball", "冰冻": "freeze", "箭雨": "arrow_rain",
    "闪电": "lightning", "力量": "strength", "敏捷": "agility", "强化": "boost",
    "升级": "upgrade", "精准": "precision", "射击": "shot", "箭矢": "arrow",
    "弓箭": "bow", "城墙": "wall", "法术": "spell", "魔法": "magic",
    "伤害": "damage", "攻击": "attack", "生命": "health", "法力": "mana",
    "护甲": "armor", "速度": "speed", "暴击": "critical", "击退": "knockback",
    "回蓝": "mana_regen", "耗蓝": "mana_cost", "穿透": "pierce", "连锁": "chain",
    "召唤": "summon", "治疗": "heal", "爆炸": "explosion", "范围": "area",
    "防御": "defense", "冰霜": "frost", "火焰": "fire", "雷电": "thunder",
    "毒素": "poison", "减速": "slow", "加速": "haste", "护盾": "shield",
    "弹射": "ricochet", "分裂": "split", "恢复": "recovery", "专注": "focus",
    "持续": "duration", "间隔": "interval", "等级": "level", "增幅": "boost",
    "增益": "bonus", "强化版": "enhanced", "新": "new", "一击": "strike",
    "荆棘": "thorn", "尖刺": "spike", "反伤": "reflection",
    "箭": "arrow", "火": "fire", "冰": "ice", "雷": "lightning",
  });
  const sortedTerms = Object.keys(englishTerms).sort((a, b) => b.length - a.length);
  const validId = (id) => /^[a-z][a-z0-9_]{0,63}$/.test(id);
  const termAt = (name, index) => sortedTerms.find((term) => name.startsWith(term, index));
  const separator = (character) => /^[\s_\-·，。、：:（）()]$/u.test(character);
  function prepareInfinite(node) {
    node.costIncrement ??= 0;
    for (const effect of node.effects) effect.growth ??= {type: "linear", value: 0};
  }
  function setLevelMode(node, mode) {
    node.levelMode = mode;
    if (mode === "infinite") prepareInfinite(node);
  }
  function requirements(node) {
    return node.prerequisites ?? (node.requires ? [{id: node.requires, level: node.requiredLevel ?? 1}] : []);
  }
  function normalize(data, abilities) {
    for (const node of [...data.upgrades, ...data.skills]) {
      node.prerequisites = requirements(node);
      delete node.requires;
      delete node.requiredLevel;
    }
    for (const node of data.upgrades) {
      if (!node.effects && Array.isArray(node.values)) node.effects = [{attribute: node.id, operation: "set", values: node.values}];
      if (node.spell) node.effects ??= [];
      delete node.values;
      abilityEditor.normalizeNode(node, abilities);
      node.track ??= "defense";
    }
    migrateLegacyLayout(data.upgrades);
    return data;
  }
  // Compatibility for old defense catalogues; new nodes always store explicit layout.
  function migrateLegacyLayout(nodes) {
    const legacy = nodes.filter((node) => node.track === "defense" && node.treeX === undefined && (node.treeRow === undefined || node.treeRow === -1));
    const rows = new Map(), visiting = new Set();
    const resolve = (node) => {
      if (!legacy.includes(node)) return node.treeRow;
      if (rows.has(node)) return rows.get(node);
      if (visiting.has(node)) throw new Error("旧城防配置的前置关系存在循环");
      visiting.add(node);
      const parents = requirements(node).map((r) => nodes.find((parent) => parent.id === r.id));
      if (parents.some((parent) => !parent)) throw new Error("旧城防配置缺少前置节点");
      const row = parents.length ? Math.max(...parents.map(resolve)) + 1 : 0;
      rows.set(node, row); visiting.delete(node);
      return row;
    };
    for (const node of legacy) node.treeRow = resolve(node);
    const sorted = [...legacy].sort((a, b) => a.id < b.id ? -1 : a.id > b.id ? 1 : 0);
    const placed = nodes.filter((node) => !legacy.includes(node));
    for (const node of sorted) {
      const count = nodes.filter((other) => other.track === node.track && other.treeRow === node.treeRow).length;
      const preferred = count === 1 ? [.5] : count === 2 ? [.27, .73] :
        Array.from({length: count}, (_, i) => Number((.12 + i * .76 / (count - 1)).toFixed(6)));
      const candidates = [...preferred, ...Array.from({length: 77}, (_, i) => Number((.12 + i * .01).toFixed(6)))];
      node.treeX = candidates.find((x) => placed.every((other) => other.track !== node.track || other.treeRow !== node.treeRow || Math.abs(other.treeX - x) >= .18 - 1e-6));
      if (node.treeX === undefined) throw new Error("旧城防配置同层节点过多，请调整布局");
      placed.push(node);
    }
  }
  function validate(data, attributes, abilities, icons) {
    const error = lore.validateTable(data.runBuffLore, Object.keys(lore.buffs));
    if (error) return error;
    if (data.upgrades.length > 4096) return "升级节点数量过多";
    for (const node of [...data.upgrades, ...data.skills]) {
      if (node.icon !== undefined && (typeof node.icon !== "string" || !validId(node.icon) ||
          (icons && !icons.some((icon) => icon.id === node.icon)))) return `${node.id} 的图标无效`;
      if (node.lore !== undefined && !lore.valid(node.lore)) return node.id + " 的题记应为单行文字";
      if (node.lockedDescription !== undefined && typeof node.lockedDescription !== "string")
        return `${node.id} 的未解锁说明必须是文本`;
    }
    const ids = new Set();
    const setters = new Set();
    const spells = new Set();
    if (data.experience && (!Number.isInteger(data.experience.perKill) || data.experience.perKill < 0 || data.experience.perKill > 99999 ||
        !Number.isInteger(data.experience.clearBonus) || data.experience.clearBonus < 0 || data.experience.clearBonus > 99999 ||
        !Number.isInteger(data.experience.levelStep) || data.experience.levelStep < 1 || data.experience.levelStep > 99999)) return "经验规则无效";
    if (data.enemyHealthMultiplier !== undefined && (!Number.isFinite(data.enemyHealthMultiplier) || data.enemyHealthMultiplier < .01 || data.enemyHealthMultiplier > 1000)) return "战斗生命倍率无效";
    for (const node of data.upgrades) {
      if (!validId(node.id) || ids.has(node.id)) return "节点 ID 无效或重复";
      ids.add(node.id);
      if (!node.name?.trim() || !node.description?.trim() || !["coins", "crystals"].includes(node.currency) ||
          !node.costs?.length || node.costs.length > 4096 || !node.costs.every((v) => Number.isInteger(v) && v > 0 && v <= 2147483647))
        return `${node.id} 的名称、说明、货币或价格无效`;
      if (!["finite", "infinite"].includes(node.levelMode ?? "finite")) return `${node.id} 的升级模式无效`;
      if ((node.levelMode === "infinite" || node.costIncrement !== undefined) &&
          (!Number.isInteger(node.costIncrement) || node.costIncrement < 0 || node.costIncrement > 2147483647))
        return `${node.id} 的每级费用增量须为非负整数`;
      if (!Number.isInteger(node.unlockStage ?? 0) || (node.unlockStage ?? 0) < 0 || (node.unlockStage ?? 0) > 2147483647) return "解锁关卡须为非负整数";
      const abilityError = abilityEditor.validateNode(node, abilities);
      if (abilityError) return `${node.id}：${abilityError}`;
      if (!Number.isInteger(node.initialLevel ?? 0) || (node.initialLevel ?? 0) < 0 || (node.initialLevel ?? 0) > node.costs.length) return "初始等级无效";
      const spellError = researchSpells.validate(node);
      if (spellError) return `${node.id}：${spellError}`;
      if (node.spell) {
        if (spells.has(node.spell.id)) return "同一法术不能重复挂载";
        spells.add(node.spell.id);
      }
      if (!node.effects?.length && !node.spell) return "每个节点至少需要一个效果";
      for (const effect of node.effects) {
        if (node.levelMode === "infinite" && !effect.growth) return `${node.id} 的无限效果缺少成长配置`;
        if (effect.growth) {
          const {type, value} = effect.growth;
          if (!["linear", "exponential"].includes(type) || !Number.isFinite(value) || Math.abs(value) > 99999 ||
              (type === "exponential" && value <= 0) ||
              (node.levelMode === "infinite" && type === "linear" && effect.operation === "multiply" && value < 0))
            return `${node.id} 的无限效果成长无效；递减倍率请使用正数倍乘`;
        }
        const attribute = attributes.find((item) => item.id === effect.attribute);
        if (!attribute || !["set", "add", "multiply"].includes(effect.operation) ||
            effect.values?.length !== node.costs.length + 1 || effect.values.some((v) => !Number.isFinite(v) || Math.abs(v) > 99999 ||
              (effect.operation === "multiply" && v <= 0) || (effect.operation === "set" && (v < attribute.minimum || v > attribute.maximum))))
          return `${node.id} 的效果类型或等级数值无效`;
        if (effect.operation === "set") {
          if (setters.has(effect.attribute)) return `${attribute.name} 只能有一个设置基础值的效果`;
          setters.add(effect.attribute);
        }
        if ((effect.operation === "add" && effect.values[0] !== 0) || (effect.operation === "multiply" && effect.values[0] !== 1))
          return "未升级时，加值须为 0、倍率须为 1";
      }
      const track = node.track || "defense";
      if (!["bow", "magic", "defense"].includes(track)) return "节点所属设施无效";
      const parents = requirements(node);
      if (!Array.isArray(parents)) return "前置条件须为列表";
      const seen = new Set();
      for (const requirement of parents) {
        const parent = data.upgrades.find((item) => item.id === requirement?.id);
        if (!parent || parent === node || seen.has(parent.id) || !Number.isInteger(requirement.level) ||
            requirement.level < 1 || requirement.level > 2147483647 ||
            (parent.levelMode !== "infinite" && requirement.level > parent.costs.length) || (parent.track || "defense") !== track)
          return `${node.id} 的前置节点或等级无效（不可重复）`;
        seen.add(parent.id);
      }
    }
    const visited = new Map();
    const visit = (node) => {
      if (visited.has(node.id)) return visited.get(node.id) === 2;
      visited.set(node.id, 1);
      if (!requirements(node).every((r) => visit(data.upgrades.find((p) => p.id === r.id)))) return false;
      visited.set(node.id, 2);
      return true;
    };
    if (!data.upgrades.every(visit)) return "前置关系存在循环";
    for (const track of ["bow", "magic", "defense"]) {
      const error = validateLayout(data.upgrades.filter((node) => (node.track || "defense") === track));
      if (error) return error;
    }
    return "";
  }
  function validateLayout(nodes) {
    for (const node of nodes) {
      if (!Number.isInteger(node.treeRow) || node.treeRow < 0 || node.treeRow > layout.maxRow ||
          !Number.isFinite(node.treeX) || node.treeX < layout.minX || node.treeX > layout.maxX)
        return `${node.id} 的树位置无效`;
      if (!requirements(node).length && node.treeRow !== 0) return "没有前置节点的节点须位于首层";
      if (nodes.some((other) => other !== node && other.treeRow === node.treeRow && Math.abs(other.treeX - node.treeX) < layout.minGap - 1e-6))
        return `${node.id} 与同层节点过近`;
      for (const requirement of requirements(node)) {
        const parent = nodes.find((other) => other.id === requirement.id);
        if (!parent || parent.treeRow >= node.treeRow) return `${node.id} 的前置节点须在更早层`;
      }
    }
    return "";
  }
  function create(data, track, parent) {
    let serial = 1;
    while (data.upgrades.some((node) => node.id === `${track}_upgrade_${serial}`)) serial++;
    let row = parent ? parent.treeRow + 1 : 0;
    let x;
    while (row <= layout.maxRow) {
      const siblings = data.upgrades.filter((node) => node.track === track && node.treeRow === row);
      x = [.5, .27, .73, layout.minX, layout.maxX].find((value) => siblings.every((node) => Math.abs(node.treeX - value) >= layout.minGap - 1e-6));
      if (x !== undefined) break;
      if (!parent) return {error: "首层已满，请先调整节点位置或添加子节点"};
      row++;
    }
    if (row > layout.maxRow) return {error: "已达到最大树层级"};
    return {node: {
      id: `${track}_upgrade_${serial}`, name: "新升级", description: "配置升级效果", currency: "coins", costs: [10],
      effects: [{attribute: track === "magic" ? "mana_flow" : track === "defense" ? "wall_health" : "arrow_damage", operation: "add", values: [0, 1]}],
      track, treeRow: row, treeX: x,
      prerequisites: parent ? [{id: parent.id, level: 1}] : [], unlockStage: 0,
    }};
  }
  function suggestId(data, node, name) {
    const source = name.normalize("NFKC").trim();
    const words = [];
    for (let index = 0; index < source.length;) {
      const ascii = /^[a-z0-9]+/i.exec(source.slice(index));
      if (ascii) { words.push(ascii[0].toLowerCase()); index += ascii[0].length; continue; }
      const term = termAt(source, index);
      if (term) { words.push(englishTerms[term]); index += term.length; continue; }
      if (separator(source[index])) { index++; continue; }
      let end = index + 1;
      while (end < source.length && !termAt(source, end) && !separator(source[end]) && !/^[a-z0-9]/i.test(source[end])) end++;
      return {untranslated: source.slice(index, end)};
    }
    const stem = words.join("_").replace(/_+/g, "_").slice(0, 64).replace(/_+$/, "");
    if (!validId(stem)) return {};
    let id = stem, serial = 2;
    while (data.upgrades.some((other) => other !== node && other.id === id)) {
      const suffix = `_${serial++}`;
      id = `${stem.slice(0, 64 - suffix.length).replace(/_+$/, "")}${suffix}`;
    }
    return {id};
  }
  function normalizeId(value) {
    const source = value.normalize("NFKC").trim().toLowerCase();
    if (/[^\x00-\x7f]/.test(source)) return null;
    const id = source.replace(/[^a-z0-9]+/g, "_").replace(/^_+|_+$/g, "");
    return validId(id) ? id : null;
  }
  function renameId(data, node, id) {
    if (!validId(id) || data.upgrades.some((other) => other !== node && other.id === id)) return false;
    for (const other of data.upgrades)
      for (const requirement of requirements(other)) if (requirement.id === node.id) requirement.id = id;
    node.id = id;
    return true;
  }
  return {normalize, validate, validateLayout, create, requirements, suggestId, normalizeId, renameId, layout,
    setLevelMode, prepareInfinite};
})();
if (typeof module !== "undefined") module.exports = UpgradeEditor;
