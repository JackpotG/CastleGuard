const ChapterEditor = (() => {
  const rhythmNames = ["引入·轻松", "检验·常规", "组合·挑战", "变体·轻松", "阶段挑战"];
  const monsterTypes = ["normal", "fast", "ranged", "buckler", "shield", "bomber", "flyer", "healer", "splitter", "rager", "ghost", "summoner", "aegis", "boss"];
  const overrideFields = {
    maxHp: {label: "实际生命", min: 1, max: 99999},
    speedMultiplier: {label: "移速倍率", min: .1, max: 10},
    actionPower: {label: "行动强度", min: 0, max: 999, integer: true},
    actionInterval: {label: "行动间隔（秒）", min: .05, max: 60},
    attackRange: {label: "攻击距离（像素）", min: 0, max: 2000},
    coinDrop: {label: "击杀金币", min: 1, max: 100, integer: true},
    bodyScale: {label: "体型倍率", min: .25, max: 5},
    knockbackFactor: {label: "受击退倍率", min: 0, max: 2}
  };
  const validId = (id) => typeof id === "string" && /^[A-Za-z0-9_-]{1,64}$/.test(id);

  function normalize(data) {
    if (data.version !== undefined && data.version !== 1) return;
    data.version = 2;
    data.chapters = [{id: "c1", name: "第一章 · 城下试炼"}];
    data.levels.forEach((level, index) => {
      level.id = "c1-" + String(index + 1).padStart(2, "0");
      level.chapter = "c1";
      level.locked = true;
    });
  }

  function validate(data) {
    if (data.version !== 2 || !Array.isArray(data.chapters) || !data.chapters.length)
      return "章节配表需要版本 2 和至少一个章节";
    const chapters = new Set();
    for (const chapter of data.chapters) {
      if (!chapter || !validId(chapter.id) || chapters.has(chapter.id) || typeof chapter.name !== "string" || !chapter.name.trim())
        return "章节名称或 ID 无效，或 ID 重复";
      chapters.add(chapter.id);
    }
    if (!Array.isArray(data.levels) || !data.levels.length) return "至少需要一关";
    const levels = new Set();
    for (const level of data.levels) {
      if (!level || !validId(level.id) || levels.has(level.id)) return "关卡 ID 无效或重复";
      if (!chapters.has(level.chapter)) return "关卡所属章节不存在";
      if (level.presence !== undefined && !["tutorial", "story", "boss"].includes(level.presence)) return "亲征类型无效";
      if (level.locked !== undefined && typeof level.locked !== "boolean") return "关卡锁定状态无效";
      if (level.monsterOverrides !== undefined) {
        if (!level.monsterOverrides || typeof level.monsterOverrides !== "object" || Array.isArray(level.monsterOverrides))
          return "关卡怪物独立配置无效";
        for (const [kind, fields] of Object.entries(level.monsterOverrides)) {
          if (!monsterTypes.includes(kind) || !fields || typeof fields !== "object" || Array.isArray(fields))
            return "关卡怪物类型无效";
          for (const [key, value] of Object.entries(fields)) {
            const limits = overrideFields[key];
            if (!limits || !Number.isFinite(value) || value < limits.min || value > limits.max || (limits.integer && !Number.isInteger(value)))
              return `${kind} 的 ${key} 数值无效`;
          }
        }
      }
      levels.add(level.id);
    }
    return "";
  }

  function addChapter(data, id) {
    const chapter = {id, name: "新章节"};
    data.chapters.push(chapter);
    return chapter;
  }

  function removeChapter(data, id) {
    if (data.chapters.length <= 1 || data.levels.some(level => level.chapter === id)) return false;
    const index = data.chapters.findIndex(chapter => chapter.id === id);
    if (index < 0) return false;
    data.chapters.splice(index, 1);
    return true;
  }

  function members(data, id) {
    return data.levels.map((level, index) => ({level, index})).filter(({level}) => level.chapter === id);
  }

  function moveLevel(data, id, chapterId) {
    const index = data.levels.findIndex(level => level.id === id);
    const destination = data.chapters.findIndex(chapter => chapter.id === chapterId);
    if (index < 0 || destination < 0) return false;
    const level = data.levels[index];
    if (level.chapter === chapterId) return false;
    data.levels.splice(index, 1);
    level.chapter = chapterId;
    const last = members(data, chapterId).at(-1);
    const next = data.levels.findIndex(entry => data.chapters.findIndex(chapter => chapter.id === entry.chapter) > destination);
    const insertAt = last ? last.index + 1 : next < 0 ? data.levels.length : next;
    data.levels.splice(insertAt, 0, level);
    return true;
  }

  function reorderLevel(data, id, direction) {
    const level = data.levels.find(entry => entry.id === id);
    if (!level) return false;
    const entries = members(data, level.chapter);
    const index = entries.findIndex(entry => entry.level.id === id);
    const other = entries[index + direction];
    if (!other) return false;
    const left = entries[index].index;
    const right = other.index;
    [data.levels[left], data.levels[right]] = [data.levels[right], data.levels[left]];
    return true;
  }

  function copyLevel(data, index, id) {
    const copy = structuredClone(data.levels[index]);
    copy.id = id;
    copy.name = "新关卡";
    copy.locked = false;
    delete copy.generated;
    data.levels.splice(index + 1, 0, copy);
    return copy;
  }

  function rhythm(index, level) {
    const slot = index % rhythmNames.length;
    if (slot === 4 && level) {
      const hasBoss = level.waves.some(wave => wave.groups.some(group =>
        group.type === "boss" || group.types?.includes("boss")));
      return hasBoss ? "Boss" : "怪潮·资源";
    }
    return rhythmNames[slot];
  }

  return {overrideFields, normalize, validate, addChapter, removeChapter, members, moveLevel, reorderLevel, copyLevel, rhythm};
})();
if (typeof module !== "undefined") module.exports = ChapterEditor;
