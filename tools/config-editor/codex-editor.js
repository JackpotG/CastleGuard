const CodexEditor = (() => {
  // 守城手记的文字和首次收录奖励都存在 monsters.json 每个怪物的 codex 里。
  // 字数与奖励上限由服务端 GET /api/codex/schema 提供，页面不保存副本。
  const textLabels = {name: "名称", tactic: "战法", note: "见闻"};
  const rewardLabels = {coins: "金币", crystals: "水晶"};
  const unknownText = "？";
  const hiddenName = "？？？";

  const characters = (text) => [...String(text)].length;
  const limitOf = (info, field) => (field === "name" ? info.nameLimit : info.lineLimit);
  const isControl = (text) => [...text].some((character) => character.codePointAt(0) < 0x20 || character.codePointAt(0) === 0x7f);

  function textProblem(field, value, info) {
    if (typeof value !== "string") return `${textLabels[field]}必须是文字`;
    const limit = limitOf(info, field);
    if (characters(value) < 1 || characters(value) > limit) return `${textLabels[field]}须为 1 至 ${limit} 个字`;
    if (value.startsWith(" ") || value.endsWith(" ")) return `${textLabels[field]}首尾不能有空格`;
    if (isControl(value)) return `${textLabels[field]}不能含换行或控制字符`;
    return "";
  }

  function rewardProblem(field, value, info) {
    if (!Number.isInteger(value) || value < 0 || value > info.rewardLimit)
      return `首次收录的${rewardLabels[field]}须是 0 至 ${info.rewardLimit} 的整数`;
    return "";
  }

  // 整份校验，镜像 codex_schema.validate_codex。旧表没有 codex 的怪物不检查，游戏沿用内置文字。
  function validate(monsters, info, nameOf = (id) => id) {
    for (const [id, monster] of Object.entries(monsters)) {
      if (!("codex" in monster)) continue;
      const codex = monster.codex;
      const prefix = `${nameOf(id)}的图鉴：`;
      if (typeof codex !== "object" || !codex) return `${prefix}格式无效`;
      for (const field of info.textFields) {
        const problem = textProblem(field, codex[field], info);
        if (problem) return prefix + problem;
      }
      const extra = Object.keys(codex).filter((key) => !info.textFields.includes(key) && key !== "reward");
      if (extra.length) return `${prefix}多出未知字段 ${extra.join("、")}`;
      if ("reward" in codex) {
        const reward = codex.reward;
        if (typeof reward !== "object" || !reward || Object.keys(reward).sort().join() !== [...info.rewardFields].sort().join())
          return `${prefix}收录奖励必须恰好含有 coins 和 crystals`;
        for (const field of info.rewardFields) {
          const problem = rewardProblem(field, reward[field], info);
          if (problem) return prefix + problem;
        }
      }
    }
    return "";
  }

  // 编辑一段文字。越界时返回提示且不改文档。
  function setText(monster, field, raw, info) {
    if (!info.textFields.includes(field)) return "不支持修改该项";
    const value = String(raw);
    const problem = textProblem(field, value, info);
    if (problem) return problem;
    monster.codex ??= {name: "", tactic: "", note: ""};
    monster.codex[field] = value;
    return "";
  }

  function setReward(monster, field, raw, info) {
    if (!info.rewardFields.includes(field)) return "不支持修改该项";
    const text = String(raw).trim();
    const value = text === "" ? NaN : Number(text);
    const problem = rewardProblem(field, value, info);
    if (problem) return problem;
    monster.codex ??= {name: "", tactic: "", note: ""};
    monster.codex.reward ??= {coins: 0, crystals: 0};
    monster.codex.reward[field] = value;
    return "";
  }

  // 工作台各处显示的怪物名：优先用图鉴名称，旧表没有时退回 id。
  function names(monsters) {
    return Object.fromEntries(Object.entries(monsters).map(([id, monster]) => [id, monster.codex?.name || id]));
  }

  // 手记里同一只怪的三种样子，与游戏里 MonsterCatalog::lines 一致：
  // 没遇见只有锁定的空格；遇见过看得到样子，其余是问号；收录后才是完整记录。
  function states(monster) {
    const codex = monster.codex ?? {name: "", tactic: "", note: ""};
    return [
      {key: "unseen", title: "未见", portrait: false, name: "", tactic: "", note: ""},
      {key: "seen", title: "已遇见", portrait: true, name: hiddenName, tactic: unknownText, note: unknownText},
      {key: "collected", title: "已收录", portrait: true, name: codex.name, tactic: codex.tactic, note: codex.note},
    ];
  }

  function reward(monster) {
    return {coins: monster.codex?.reward?.coins ?? 0, crystals: monster.codex?.reward?.crystals ?? 0};
  }

  return {textLabels, rewardLabels, hiddenName, unknownText, characters, validate, setText, setReward, names, states, reward};
})();
if (typeof module !== "undefined") module.exports = CodexEditor;
