const RatingEditor = (() => {
  // 通关评级：全局默认在 ratings.json，关卡可在 rating 里改第 2、第 3 颗星。
  // 条件类型、取值范围和字数上限由服务端 GET /api/ratings/schema 提供，页面不保存副本。
  // 星号从 1 数起，与 waves.json 里 rating 的键一致。
  const typeLabels = {
    clear: "通关", wallAtLeast: "城墙剩余不低于", leaksAtMost: "漏到城墙的快速怪不超过", bossVolleysAtMost: "首领齐射不超过",
  };
  const unitLabels = {wallAtLeast: "%", leaksAtMost: "只", bossVolleysAtMost: "轮"};
  const modeLabels = {default: "沿用全局", custom: "本关自定", off: "本关不设"};
  const defaultValues = {wallAtLeast: 60, leaksAtMost: 0, bossVolleysAtMost: 0};

  const characters = (text) => [...String(text)].length;
  const isControl = (text) => [...text].some((character) => character.codePointAt(0) < 0x20 || character.codePointAt(0) === 0x7f);
  const isObject = (value) => typeof value === "object" && value !== null && !Array.isArray(value);
  const sameKeys = (object, keys) => Object.keys(object).sort().join() === [...keys].sort().join();

  function levelHasBoss(level) {
    return (level.waves ?? []).some((wave) => (wave.groups ?? []).some((group) =>
      (Array.isArray(group.types) ? group.types : [group.type]).includes("boss")));
  }

  function rangeText(info, type) {
    const limit = info.limits[type];
    return `须是 ${limit.min} 至 ${limit.max} 的整数`;
  }

  function nameProblem(value, info, label) {
    if (typeof value !== "string") return `${label}的名称必须是文字`;
    if (characters(value) < 1 || characters(value) > info.nameLimit) return `${label}的名称须为 1 至 ${info.nameLimit} 个字`;
    if (value.startsWith(" ") || value.endsWith(" ")) return `${label}的名称首尾不能有空格`;
    if (isControl(value)) return `${label}的名称不能含换行或控制字符`;
    return "";
  }

  function conditionProblem(condition, info, label, allowBoss) {
    if (!isObject(condition)) return `${label}的条件格式无效`;
    if (typeof condition.type !== "string" || !info.conditions.includes(condition.type)) return `${label}含有未知的条件类型`;
    if (condition.type === "clear") return sameKeys(condition, ["type"]) ? "" : `${label}的通关条件不能带取值`;
    if (!sameKeys(condition, ["type", "value"])) return `${label}的 ${condition.type} 必须恰好含有 type 和 value`;
    if (!Number.isInteger(condition.value) || condition.value < info.limits[condition.type].min || condition.value > info.limits[condition.type].max)
      return `${label}的${typeLabels[condition.type]}${rangeText(info, condition.type)}`;
    if (info.bossOnly.includes(condition.type) && !allowBoss) return `${label}不能使用“${typeLabels[condition.type]}”，只有带首领的关卡可以在本关评级里用它`;
    return "";
  }

  // 第 2、第 3 颗星的条件列表：1 至 conditionLimit 条，互不重复，没有通关。
  function optionalConditionsProblem(conditions, info, label, allowBoss) {
    if (!Array.isArray(conditions)) return `${label}的条件必须是列表`;
    if (conditions.length < 1 || conditions.length > info.conditionLimit) return `${label}须有 1 至 ${info.conditionLimit} 条条件`;
    const seen = new Set();
    for (const condition of conditions) {
      const problem = conditionProblem(condition, info, label, allowBoss);
      if (problem) return problem;
      if (condition.type === "clear") return `${label}不能使用通关，通关只属于第一颗星`;
      if (seen.has(condition.type)) return `${label}重复使用了“${typeLabels[condition.type]}”`;
      seen.add(condition.type);
    }
    return "";
  }

  // 整份校验，镜像 rating_schema.validate_ratings。返回问题描述，没有问题返回空串。
  function validate(data, info) {
    if (!isObject(data) || !("stars" in data) || Object.keys(data).some((key) => key !== "stars" && key !== "_comment"))
      return "评级配置必须含有 stars，且不能有不认识的顶层字段";
    if ("_comment" in data && typeof data._comment !== "string") return "_comment 必须是文字";
    if (!Array.isArray(data.stars) || data.stars.length !== info.starCount) return `评级必须恰好有 ${info.starCount} 颗星`;
    for (const [index, star] of data.stars.entries()) {
      const label = `第 ${index + 1} 颗星`;
      if (!isObject(star) || !sameKeys(star, ["name", "conditions"])) return `${label}必须恰好含有 name 和 conditions`;
      const problem = nameProblem(star.name, info, label);
      if (problem) return problem;
      if (index === 0) {
        if (!Array.isArray(star.conditions) || star.conditions.length !== 1 || !isObject(star.conditions[0]) ||
            !sameKeys(star.conditions[0], ["type"]) || star.conditions[0].type !== "clear") return "第 1 颗星的条件固定为通关";
      } else {
        const conditionsProblem = optionalConditionsProblem(star.conditions, info, label, false);
        if (conditionsProblem) return conditionsProblem;
      }
    }
    return "";
  }

  // 关卡自己的 rating，镜像 rating_schema.validate_level_rating。
  function validateLevel(level, info) {
    if (!("rating" in level)) return "";
    const rating = level.rating;
    if (!isObject(rating)) return "本关评级必须是对象";
    const allowed = info.overridable.map(String);
    if (Object.keys(rating).some((key) => !allowed.includes(key))) return "本关评级只能改第 2、第 3 颗星，第 1 颗固定为通关";
    const boss = levelHasBoss(level);
    for (const [key, entry] of Object.entries(rating)) {
      const label = `本关第 ${key} 颗星`;
      if (!isObject(entry)) return `${label}的评级必须是对象`;
      if (sameKeys(entry, ["off"])) {
        if (entry.off !== true) return `${label}的 off 只能是 true`;
      } else if (sameKeys(entry, ["conditions"])) {
        const problem = optionalConditionsProblem(entry.conditions, info, label, boss);
        if (problem) return problem;
      } else return `${label}必须恰好是 {"off": true} 或 {"conditions": [...]}`;
    }
    return "";
  }

  // ---- 全局评级的编辑 ----
  function setName(data, number, raw, info) {
    const star = data.stars?.[number - 1];
    if (!star) return "找不到这颗星";
    const problem = nameProblem(String(raw), info, `第 ${number} 颗星`);
    if (problem) return problem;
    star.name = String(raw);
    return "";
  }

  // 一条条件的类型下拉框里能选什么：已被同一颗星别的条件占用的不再出现；首领类型只有带首领的关卡才给。
  function selectableTypes(info, conditions, index, options = {}) {
    const taken = new Set(conditions.filter((_, other) => other !== index).map((condition) => condition.type));
    return info.conditions.filter((type) => type !== "clear" && !taken.has(type) &&
      (options.boss || !info.bossOnly.includes(type)));
  }

  function setConditionType(conditions, index, type, info, options = {}) {
    if (!conditions[index]) return "找不到这条条件";
    if (!selectableTypes(info, conditions, index, options).includes(type)) return "这个条件类型现在不能选用";
    const limit = info.limits[type];
    conditions[index] = {type, value: Math.min(Math.max(defaultValues[type] ?? limit.min, limit.min), limit.max)};
    return "";
  }

  function setConditionValue(conditions, index, raw, info) {
    const condition = conditions[index];
    if (!condition || condition.type === "clear") return "找不到这条条件";
    const limit = info.limits[condition.type];
    const text = String(raw).trim();
    const value = text === "" ? NaN : Number(text);
    if (!Number.isInteger(value) || value < limit.min || value > limit.max)
      return `${typeLabels[condition.type]}${rangeText(info, condition.type)}`;
    condition.value = value;
    return "";
  }

  function addCondition(conditions, info, options = {}) {
    if (conditions.length >= info.conditionLimit) return `每颗星最多 ${info.conditionLimit} 条条件`;
    const type = selectableTypes(info, conditions, -1, options)[0];
    if (!type) return "可用的条件类型都已加入";
    const limit = info.limits[type];
    conditions.push({type, value: Math.min(Math.max(defaultValues[type] ?? limit.min, limit.min), limit.max)});
    return "";
  }

  function removeCondition(conditions, index) {
    if (!conditions[index]) return "找不到这条条件";
    if (conditions.length <= 1) return "至少保留一条条件";
    conditions.splice(index, 1);
    return "";
  }

  // ---- 关卡评级的编辑 ----
  function overrideMode(level, number) {
    const entry = level.rating?.[String(number)];
    if (!entry) return "default";
    return entry.off ? "off" : "custom";
  }

  // 切换第 number 颗星在本关的处理方式。自定时从全局条件复制一份起步。
  function setOverrideMode(level, number, mode, data, info) {
    if (!info.overridable.includes(number)) return "第 1 颗星固定为通关，不能按关修改";
    if (!(mode in modeLabels)) return "未知的评级处理方式";
    const key = String(number);
    if (mode === "default") {
      if (level.rating) {
        delete level.rating[key];
        if (!Object.keys(level.rating).length) delete level.rating;
      }
      return "";
    }
    level.rating ??= {};
    if (mode === "off") level.rating[key] = {off: true};
    else if (overrideMode(level, number) !== "custom")
      level.rating[key] = {conditions: structuredClone(data.stars[number - 1].conditions)
        .filter((condition) => !info.bossOnly.includes(condition.type) || levelHasBoss(level))};
    return "";
  }

  function levelConditions(level, number) {
    return level.rating?.[String(number)]?.conditions ?? null;
  }

  // 本关实际生效的三颗星：全局默认叠上本关覆盖。
  function effectivePlan(data, level) {
    return data.stars.map((star, index) => {
      const number = index + 1;
      const mode = number === 1 ? "default" : overrideMode(level, number);
      return {
        number, name: star.name, mode, offered: mode !== "off",
        conditions: mode === "custom" ? level.rating[String(number)].conditions : mode === "off" ? [] : star.conditions,
      };
    });
  }

  function describeCondition(condition) {
    if (condition.type === "clear") return "通关";
    const value = condition.value;
    if (condition.type === "wallAtLeast") return value >= 100 ? "城墙满生命" : `城墙剩余 ≥ ${value}%`;
    if (condition.type === "leaksAtMost") return value === 0 ? "没有快速怪漏到城墙" : `漏到城墙的快速怪 ≤ ${value} 只`;
    if (condition.type === "bossVolleysAtMost") return value === 0 ? "首领齐射前被击破" : `首领齐射 ≤ ${value} 轮时被击破`;
    return String(condition.type);
  }

  function describeConditions(conditions) {
    return conditions.map(describeCondition).join(" · ");
  }

  return {
    typeLabels, unitLabels, modeLabels, levelHasBoss, validate, validateLevel,
    setName, selectableTypes, setConditionType, setConditionValue, addCondition, removeCondition,
    overrideMode, setOverrideMode, levelConditions, effectivePlan, describeCondition, describeConditions,
  };
})();
if (typeof module !== "undefined") module.exports = RatingEditor;
