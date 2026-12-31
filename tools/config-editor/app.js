const $ = (selector) => document.querySelector(selector);
const escapeHtml = (value) => String(value ?? "").replace(/[&<>"']/g, (character) => ({
  "&": "&amp;", "<": "&lt;", ">": "&gt;", '"': "&quot;", "'": "&#39;",
})[character]);
const clone = (value) => structuredClone(value);
const modes = ["home", "chapters", "levels", "tree", "balance", "oath", "release"];
const state = {
  oathInfo: null, oathTab: "machine",
  mode: "levels", documents: {}, dirty: {levels: false, tree: false, monsters: false, modifiers: false, ratings: false, oath: false, release: false},
  modifierInfo: null, ratingInfo: null, modifier: {section: "affixes", id: "giant"},
  level: 0, wave: 0, group: 0, chapter: "", track: "bow", node: "arrow_damage", monster: "normal", levelMonsterById: {},
  balanceCategory: "monsters", baseUpgrade: "arrow_damage", search: "", routerReady: false,
  generatorInfo: null, generation: null, route: "defensive", generating: false,
};
const previewState = {open: false, wave: 0, time: 0, speed: 1, randomize: false, playing: false, frame: 0, lastFrame: 0, timeline: null};
const trackNames = {bow: "军械所", magic: "研究院", defense: "城防营", spells: "法术研习", ...OathTree.tracks};
const formationNames = {scatter: "散列", row: "横排", column: "长列"};
const originNames = {spawn: "战场上沿", left: "左侧翼", right: "右侧翼"};
// 怪物的显示名来自 monsters.json 每个怪物的 codex.name（游戏手记用同一份），这里不再另存一份。
// 三张表在 syncMonsterNames 里就地刷新，其他代码按原样读取。
const ordinaryMonsterNames = {};
const bossNames = {};
const monsterNames = {};
const bossIds = ["boss"];  // 与游戏里的 isBossMonster 一致
const isBoss = id => bossIds.includes(id);
function syncMonsterNames() {
  const monsters = state.documents.monsters?.data?.monsters;
  if (!monsters) return;
  for (const table of [ordinaryMonsterNames, bossNames, monsterNames])
    for (const key of Object.keys(table)) delete table[key];
  for (const [id, name] of Object.entries(CodexEditor.names(monsters)))
    (isBoss(id) ? bossNames : ordinaryMonsterNames)[id] = name;
  Object.assign(monsterNames, ordinaryMonsterNames, bossNames);
}
let toastTimer;
let autoIdNodes = new WeakSet();

function isTowerTree() { return state.mode === "tree" && Object.hasOwn(OathTree.tracks, state.track); }
function activeDocumentKind() {
  if (isTowerTree()) return "oath";
  if (state.mode === "balance") return state.balanceCategory;
  return state.mode === "chapters" ? "levels" : state.mode;
}
function documentData() { return state.documents[activeDocumentKind()]?.data; }
function currentChapter() { return state.documents.levels.data.chapters.find(chapter => chapter.id === state.chapter); }
function currentLevel() { return state.documents.levels.data.levels[state.level]; }
function currentWave() { return currentLevel().waves[state.wave]; }
function currentGroup() { return currentWave().groups[state.group]; }
function trackOf(upgrade) { return upgrade.track || "defense"; }
function usesResearchTree() { return state.documents.tree?.data.upgrades.some((node) => node.spell); }
function currentNode() {
  if(isTowerTree()) return documentData().tree.find(n=>n.id===state.node);
  const data = state.documents.tree.data;
  const list = state.track === "spells" ? data.skills : data.upgrades;
  return list.find((entry) => entry.id === state.node);
}
function currentBaseUpgrade() {
  return state.documents.tree.data.upgrades.find((entry) => entry.id === state.baseUpgrade);
}
function monsterSpeeds(level = null) {
  const data = state.documents.monsters.data;
  return Object.fromEntries(Object.entries(data.monsters).map(([type, attributes]) =>
    [type, Math.round(data.baseSpeed * (level?.monsterOverrides?.[type]?.speedMultiplier ?? attributes.speedMultiplier) * 10000) / 10000]));
}
function monsterTypes() {
  const types = new Set();
  for (const level of state.documents.levels.data.levels)
    for (const wave of level.waves)
      for (const group of wave.groups)
        for (const type of group.types || [group.type]) types.add(type);
  return [...types].filter(Boolean).sort();
}
function speedReferences(group) {
  const speeds = monsterSpeeds(currentLevel());
  return [...new Set(group.types || [group.type])].map((type) => ({
    type, speed: speeds[type],
  })).filter(({speed}) => positive(speed));
}
function groupSpeedLabel(group) {
  return group.useConfiguredSpeed ?
    positive(group.configuredSpeed) ? `${group.configuredSpeed} 像素/秒` : "指定移速待填写" : "类型速度";
}
function showToast(message, error = false) {
  const toast = $("#toast");
  toast.textContent = message;
  toast.className = `toast show${error ? " error" : ""}`;
  clearTimeout(toastTimer);
  toastTimer = setTimeout(() => { toast.className = "toast"; }, 3500);
}
function markDirty() {
  state.dirty[activeDocumentKind()] = true;
  if (activeDocumentKind() === "levels") state.generation = null;  // a preview describes the draft it was made from
  const dirty = Object.values(state.dirty).some(Boolean);
  $("#save-state").textContent = dirty ? "有未保存修改" : "已同步";
  $("#save-state").classList.toggle("dirty", dirty);
}
async function loadAll() {
  if (previewState.open) closePreview();
  const [levels, tree, monsters, attributes, icons, modifiers, ratings, oath, oathInfo, release] = await Promise.all(
    ["levels", "tree", "monsters", "attributes", "icons", "modifiers", "ratings", "oath", "oath/schema", "release"].map(async (kind) => {
      const response = await fetch(`/api/${kind}`);
      if (!response.ok) {
        const problem = await response.json().catch(() => ({}));
        throw new Error(problem.error || `${kind} 加载失败`);
      }
      return response.json();
    }),
  );
  state.oathInfo = oathInfo;
  OathWorkbench.normalize(oath.data, oathInfo);
  ChapterEditor.normalize(levels.data);
  const chapterError = ChapterEditor.validate(levels.data);
  if (chapterError) throw new Error(chapterError);
  const generatorResponse = await fetch("/api/campaign/generator");
  if (!generatorResponse.ok) throw new Error("关卡生成器说明加载失败");
  state.generatorInfo = await generatorResponse.json();
  const modifierResponse = await fetch("/api/modifiers/schema");
  if (!modifierResponse.ok) throw new Error("词缀与规则说明加载失败");
  state.modifierInfo = await modifierResponse.json();
  const codexResponse = await fetch("/api/codex/schema");
  if (!codexResponse.ok) throw new Error("图鉴文字说明加载失败");
  state.codexInfo = await codexResponse.json();
  const ratingResponse = await fetch("/api/ratings/schema");
  if (!ratingResponse.ok) throw new Error("通关评级说明加载失败");
  state.ratingInfo = await ratingResponse.json();
  UpgradeEditor.normalize(tree.data, attributes.data.abilities);
  for (const monster of Object.values(monsters.data.monsters)) CombatAbilityEditor.normalizeMonster(monster);
  state.abilityDefinitions = attributes.data.abilities;
  state.icons = icons.data.icons;
  ProgressionIconLibrary.useAtlas(icons.frames);
  autoIdNodes = new WeakSet();
  state.attributes = attributes.data.attributes;
  state.documents = {levels, tree, monsters, modifiers, ratings, oath, release};
  state.dirty = {levels: false, tree: false, monsters: false, modifiers: false, ratings: false, oath: false, release: false};
  state.level = 0; state.wave = 0; state.group = 0;
  state.chapter = levels.data.chapters?.[0]?.id;
  state.track = "bow"; state.node = tree.data.upgrades.find((item) => trackOf(item) === "bow")?.id;
  state.monster = "normal"; state.balanceCategory = "monsters"; state.baseUpgrade = "arrow_damage";
  markClean();
  applyLocation();
  $("#open-game-button").disabled = false;
}
function navigate(mode, track, updateHash = true) {
  if (!modes.includes(mode) || !state.documents.tree) return;
  if (previewState.open) closePreview();
  clearTimeout(toastTimer);
  $("#toast").className = "toast";
  state.mode = mode;
  if (track === "spells" && usesResearchTree()) track = "magic";
  if (mode === "tree" && track && Object.hasOwn(trackNames, track)) {
    state.track = track;
    state.node = track==="oath"?"machine":nodesForTrack()[0]?.id;
  }
  if (mode === "oath" && Object.hasOwn(OathWorkbench.pages, track)) state.oathTab = track;
  const section = mode === "tree" ? state.track : mode === "oath" ? state.oathTab : "";
  if (updateHash) history.replaceState(null, "", `#${mode}${section ? "/" + section : ""}`);
  if (["oath", "home", "release", "tree"].includes(mode)) {
    $("#main-content").scrollTop = 0;
    $("#inspector").scrollTop = 0;
  }
  render();
}
function applyLocation() {
  const [mode, track] = location.hash.slice(1).split("/");
  navigate(modes.includes(mode) ? mode : location.pathname === "/planner" ? "home" : "levels", track, false);
}
function markClean() {
  const dirty = Object.values(state.dirty).some(Boolean);
  $("#save-state").textContent = dirty ? "有未保存修改" : "已同步";
  $("#save-state").classList.toggle("dirty", dirty);
}
async function saveCurrent() {
  const errors = validateDraft();
  if (errors.length) { showToast(errors[0], true); return; }
  const kind = activeDocumentKind();
  const document = state.documents[kind];
  try {
    const response = await fetch(`/api/${kind}`, {
      method: "PUT", headers: {"Content-Type": "application/json"},
      body: JSON.stringify({revision: document.revision, data: document.data}),
    });
    const result = await response.json();
    if (!response.ok) throw new Error(result.error || "保存失败");
    document.revision = result.revision;
    state.dirty[kind] = false;
    if (kind === "tree" || kind === "oath") autoIdNodes = new WeakSet();
    markClean();
    showToast("配置已保存");
  } catch (error) { showToast(error.message, true); }
}
function saveFocused() {
  document.activeElement?.blur();
  if (state.mode !== "home" && documentData()) saveCurrent();
}
async function openGame() {
  document.activeElement?.blur();
  const button = $("#open-game-button");
  if (button.disabled) return;
  if (Object.values(state.dirty).some(Boolean)) {
    showToast("请先保存所有修改，再打开游戏", true);
    return;
  }
  button.disabled = true;
  button.textContent = "正在准备游戏…";
  button.setAttribute("aria-busy", "true");
  try {
    const response = await fetch("/api/game/launch", {
      method: "POST", headers: {"Content-Type": "application/json"}, body: "{}",
    });
    if (response.status === 501 && !response.headers.get("Content-Type")?.includes("application/json"))
      throw new Error("请先保存配置，再关闭并重新打开配置工具以启用打开游戏");
    const result = await response.json();
    if (!response.ok) throw new Error(result.error || "游戏未能打开，请稍后重试");
    showToast(result.message);
  } catch (error) { showToast(error.message, true); }
  finally {
    button.disabled = false;
    button.textContent = "打开游戏";
    button.removeAttribute("aria-busy");
  }
}
function positive(value) { return typeof value === "number" && Number.isFinite(value) && value > 0; }
function validateDraft() {
  const data = documentData();
  if (activeDocumentKind() === "monsters") {
    for (const [id, monster] of Object.entries(data.monsters)) {
      const error = CombatAbilityEditor.validateSlots(monster, state.abilityDefinitions);
      if (error) return [`${monsterNames[id]}：${error}`];
    }
    const codexError = CodexEditor.validate(data.monsters, state.codexInfo, (id) => monsterNames[id] ?? id);
    return codexError ? [codexError] : [];
  }
  if (activeDocumentKind() === "release") {
    const error = ReleaseEditor.validate(data);
    return error ? [error] : [];
  }
  if (activeDocumentKind() === "oath") {
    const error = OathWorkbench.validate(data, state.oathInfo);
    return error ? [error] : [];
  }
  if (activeDocumentKind() === "modifiers") {
    const error = ModifierEditor.validate(data, state.modifierInfo, Object.keys(monsterNames));
    return error ? [error] : [];
  }
  if (activeDocumentKind() === "ratings") {
    const error = RatingEditor.validate(data, state.ratingInfo);
    return error ? [error] : [];
  }
  if (activeDocumentKind() === "levels") {
    if (!data.levels.length) return ["至少需要一关"];
    const chapterError = ChapterEditor.validate(data);
    if (chapterError) return [chapterError];
    for (const [li, level] of data.levels.entries()) {
      const prefix = `第 ${li + 1} 关`;
      if (!level.name?.trim() || !Number.isInteger(level.clearCrystals) || level.clearCrystals < 0 || !level.waves.length)
        return [`${prefix}：名称、通关水晶或波次无效`];
      for (const [wi, wave] of level.waves.entries()) {
        if (!wave.name?.trim() || !wave.groups.length || (wave.restAfter !== undefined &&
            (!Number.isFinite(wave.restAfter) || wave.restAfter < 0)))
          return [`${prefix}第 ${wi + 1} 波无效`];
        for (const [gi, group] of wave.groups.entries()) {
          const where = `${prefix}第 ${wi + 1} 波第 ${gi + 1} 组`;
          const count = group.types ? group.types.length : group.count;
          if (!Number.isInteger(count) || count < 1 || (group.types ? !group.types.every(Boolean) : !group.type))
            return [`${where}怪物列表为空`];
          if (group.interval !== undefined && !positive(group.interval)) return [`${where}出怪间隔须大于 0`];
          if (group.delay !== undefined && (!Number.isFinite(group.delay) || group.delay < 0))
            return [`${where}延迟不能为负数`];
          if (group.lane !== undefined && (!Number.isInteger(group.lane) || group.lane < -1))
            return [`${where}起始车道无效`];
          if (group.formation === "row" && (count > 12 || (group.lane ?? -1) > 12 - count))
            return [`${where}横排超出 12 条车道`];
          if ((group.formation || "scatter") !== "scatter" && (group.from || "spawn") !== "spawn")
            return [`${where}编队只能从战场上沿出现`];
          if (group.configuredSpeed !== undefined && !positive(group.configuredSpeed))
            return [`${where}指定移速须大于 0`];
          if (group.useConfiguredSpeed && !positive(group.configuredSpeed))
            return [`${where}需要填写正数移速`];
          const eliteError = ModifierEditor.groupError(group, state.modifierInfo);
          if (eliteError) return [`${where}${eliteError}`];
        }
      }
      const modifierError = ModifierEditor.levelError(level, state.modifierInfo);
      if (modifierError) return [`${prefix}：${modifierError}`];
      const ratingError = RatingEditor.validateLevel(level, state.ratingInfo);
      if (ratingError) return [`${prefix}：${ratingError}`];
    }
    return [];
  }
  const upgradeError = UpgradeEditor.validate(data, state.attributes, state.abilityDefinitions, state.icons);
  if (upgradeError) return [upgradeError];
  const skillIds = new Set(data.skills.map((item) => item.id));
  const skillLayoutError = UpgradeEditor.validateLayout(data.skills);
  if (skillLayoutError) return [skillLayoutError];
  for (const node of data.skills) {
    if (!node.name?.trim() || !node.description?.trim() ||
        !Number.isInteger(node.unlockCost) || node.unlockCost < 0 ||
        !Number.isInteger(node.unlockStage) || node.unlockStage < 0 ||
        (node.defaultUnlocked && (node.unlockCost > 0 || node.unlockStage > 0)) ||
        (!node.defaultUnlocked && (node.unlockCost > 0) === (node.unlockStage > 0)))
      return [`${node.id} 的解锁条件或树位置无效`];
    const seen = new Set();
    for (const requirement of UpgradeEditor.requirements(node)) {
      const parent = data.skills.find((item) => item.id === requirement.id);
      if (!skillIds.has(requirement.id) || seen.has(requirement.id) || requirement.level !== 1 ||
          node.defaultUnlocked)
        return [`${node.id} 的前置法术无效（不可重复，且须在更早层）`];
      seen.add(requirement.id);
      if (node.unlockStage > 0 && !parent.defaultUnlocked && (parent.unlockStage <= 0 || parent.unlockStage > node.unlockStage))
        return [`${node.id} 的解锁关卡早于前置法术`];
    }
  }
  return [];
}
function options(values, selected, labels = {}) {
  return values.map((value) => `<option value="${escapeHtml(value)}"${String(value) === String(selected) ? " selected" : ""}>${escapeHtml(labels[value] || value)}</option>`).join("");
}
function field(scope, name, label, value, type = "text", extra = "") {
  const attribute = `data-scope="${scope}" data-field="${name}"`;
  if (type === "textarea") return `<div class="field ${extra}"><label>${label}</label><textarea ${attribute}>${escapeHtml(value)}</textarea></div>`;
  if (type === "select") return `<div class="field ${extra}"><label>${label}</label><select ${attribute}>${value}</select></div>`;
  return `<div class="field ${extra}"><label>${label}</label><input ${attribute} type="${type}" value="${escapeHtml(value)}" ${type === "number" ? 'step="any"' : ""}></div>`;
}
function monsterField(scope, name, label, value, minimum, maximum, step = "any") {
  return `<div class="field"><label for="monster-${scope}-${name}">${label}</label><input id="monster-${scope}-${name}" data-scope="${scope}" data-field="${name}" type="number" value="${escapeHtml(value)}" min="${minimum}" max="${maximum}" step="${step}" title="允许范围：${minimum}–${maximum}"></div>`;
}
function render() {
  syncMonsterNames();
  document.body.dataset.mode = state.mode;
  for (const button of document.querySelectorAll(".mode-button")) button.disabled = false;
  for (const mode of modes) $(`#mode-${mode}`).classList.toggle("active", state.mode === mode);
  $("#save-button").hidden = state.mode === "home";
  if (state.mode === "home") {
    $("#main-content").innerHTML = PlannerHome.render(state.documents, state.dirty);
    return;
  }
  if (!documentData()) return;
  renderSidebar();
  if (state.mode === "chapters") renderChapters();
  else if (state.mode === "levels") renderLevels();
  else if (state.mode === "tree") renderTree();
  else if (state.mode === "oath") renderOath();
  else if (state.mode === "release") renderRelease();
  else renderBalance();
}
function renderSidebar() {
  const head = $("#sidebar-head");
  const list = $("#sidebar-list");
  if (state.mode === "release") {
    head.innerHTML = '<p class="sidebar-title">发布配置</p>';
    list.innerHTML = '<div class="sidebar-item selected"><strong>守誓钟楼灰度</strong><small>开放比例 · 版本分组</small></div>';
    return;
  }
  if (state.mode === "oath") {
    head.innerHTML = '<p class="sidebar-title">自动机 · 守誓钟楼</p>';
    list.innerHTML = OathWorkbench.sidebar(state.oathTab);
    return;
  }
  if (state.mode === "chapters") {
    const data = documentData();
    head.innerHTML = '<div class="line"><p class="sidebar-title grow">章节 · ' + data.chapters.length + '</p><button class="small-button" data-action="add-chapter" title="新建章节" aria-label="新建章节">+</button></div>';
    list.innerHTML = data.chapters.map(chapter => `<button class="sidebar-item ${chapter.id === state.chapter ? "selected" : ""}" data-action="select-chapter" data-id="${escapeHtml(chapter.id)}"><strong>${escapeHtml(chapter.name)}</strong><small>${ChapterEditor.members(data, chapter.id).length} 关 · ${escapeHtml(chapter.id)}</small></button>`).join("");
    return;
  }
  if (state.mode === "levels") {
    const levels = documentData().levels;
    head.innerHTML = `<div class="line"><p class="sidebar-title grow">关卡 · ${levels.length}</p><button class="small-button" data-action="add-level" title="复制当前关卡" aria-label="复制当前关卡">+</button></div><input id="level-search" class="search-input" type="search" placeholder="搜索关卡" value="${escapeHtml(state.search)}">`;
    list.innerHTML = levels.map((level, index) => ({level, index})).filter(({level, index}) =>
      `${index + 1} ${level.name} ${level.id} ${level.chapter}`.toLowerCase().includes(state.search.toLowerCase())).map(({level, index}) => {
      const count = level.waves.reduce((sum, wave) => sum + wave.groups.reduce((part, group) => part + (group.types?.length || group.count || 0), 0), 0);
      const variation = ModifierEditor.levelSummary(level, state.documents.modifiers.data);
      return `<button class="sidebar-item ${index === state.level ? "selected" : ""}" data-action="select-level" data-index="${index}" title="${escapeHtml(variation)}"><strong>${String(index + 1).padStart(2, "0")} · ${escapeHtml(level.name)}</strong><small>${level.waves.length} 波 · ${count} 怪 · ${escapeHtml(level.id)}${variation ? " · 含战场规则" : ""}${level.rating ? " · 评级自定" : ""}</small></button>`;
    }).join("");
    return;
  }
  if (state.mode === "balance") {
    head.innerHTML = `<p class="sidebar-title">基础数值</p><div class="segment"><button data-action="select-balance-category" data-category="monsters" class="${state.balanceCategory === "monsters" ? "active" : ""}">怪物</button><button data-action="select-balance-category" data-category="tree" class="${state.balanceCategory === "tree" ? "active" : ""}">成长初始值</button><button data-action="select-balance-category" data-category="modifiers" class="${state.balanceCategory === "modifiers" ? "active" : ""}">词缀与规则</button><button data-action="select-balance-category" data-category="ratings" class="${state.balanceCategory === "ratings" ? "active" : ""}">通关评级</button></div>`;
    head.innerHTML += '<button class="sidebar-item" data-action="open-tool" data-mode="oath" data-category="oath"><strong>守誓钟楼 · 自动机 ↗</strong><small>机件 · 守城 · 神迹与归途 · 离线</small></button>';
    if (state.balanceCategory === "ratings") {
      list.innerHTML = '<div class="sidebar-item selected"><strong>通关评级</strong><small>三颗星 · 全局默认</small></div>';
    } else if (state.balanceCategory === "modifiers") {
      const data = documentData();
      let section = "";
      list.innerHTML = ModifierEditor.entries(state.modifierInfo).map(({section: kind, id}) => {
        const heading = kind !== section && kind !== "global" ? `<p class="sidebar-group-title">${ModifierEditor.sectionTitles[kind]}</p>` : "";
        section = kind;
        const global = kind === "global";
        const selected = state.modifier.section === kind && state.modifier.id === id;
        return `${heading}<button class="sidebar-item ${selected ? "selected" : ""}" data-action="select-modifier" data-section="${kind}" data-id="${id}"><strong>${escapeHtml(global ? "精英额外金币" : data[kind][id].name)}</strong><small>${escapeHtml(global ? "击杀精英时额外获得" : id)}</small></button>`;
      }).join("");
    } else if (state.balanceCategory === "monsters") {
      const speeds = monsterSpeeds();
      list.innerHTML = Object.entries(monsterNames).map(([id, name]) => `<button class="sidebar-item ${id === state.monster ? "selected" : ""}" data-action="select-monster" data-id="${id}"><strong>${name}</strong><small>${id} · ${speeds[id]} 像素/秒</small></button>`).join("");
    } else {
      const upgrades = documentData().upgrades;
      list.innerHTML = ["bow", "magic", "defense"].map((track) => `<p class="sidebar-group-title">${trackNames[track]}</p>${upgrades.filter((entry) => trackOf(entry) === track).map((entry) => `<button class="sidebar-item ${entry.id === state.baseUpgrade ? "selected" : ""}" data-action="select-base-upgrade" data-id="${escapeHtml(entry.id)}"><strong>${escapeHtml(entry.name)}</strong><small>初始 ${escapeHtml(entry.effects[0]?.values[0] ?? "—")}</small></button>`).join("")}`).join("");
    }
    return;
  }
  const data = documentData();
  head.innerHTML = `<p class="sidebar-title">成长体系</p><div class="segment">${Object.entries(trackNames).filter(([track]) => track !== "spells" || !usesResearchTree()).map(([track, label]) => `<button class="${track === state.track ? "active" : ""}" data-action="select-track" data-track="${track}">${label}</button>`).join("")}</div>`;
  if (isTowerTree()) {
    head.innerHTML += '<div class="toolbar"><button class="secondary-button" data-action="add-node">＋ 新建节点</button></div>';
    list.innerHTML = OathTree.sidebarOrder(nodesForTrack()).map(node => `<button class="sidebar-item ${node.id === state.node ? "selected" : ""}" data-action="select-node" data-id="${escapeHtml(node.id)}"><strong>${escapeHtml(node.name)}</strong><small>${escapeHtml(node.summary)} · 第 ${node.treeRow+1} 层</small></button>`).join("");
    return;
  }
  if (state.track !== "spells") head.innerHTML += '<div class="toolbar"><button class="secondary-button" data-action="add-node">＋ 新建节点</button></div>';
  const nodes = state.track === "spells" ? data.skills : data.upgrades.filter((item) => trackOf(item) === state.track);
  list.innerHTML = nodes.map((node) => `<button class="sidebar-item ${node.id === state.node ? "selected" : ""}" data-action="select-node" data-id="${escapeHtml(node.id)}"><strong>${escapeHtml(node.name)}</strong><small>${escapeHtml(node.id)}${node.treeRow >= 0 ? ` · 第 ${node.treeRow + 1} 层` : ""}</small></button>`).join("");
}
function renderChapters() {
  const data = documentData();
  const chapter = currentChapter();
  if (!chapter) return;
  const entries = ChapterEditor.members(data, chapter.id);
  const chapterNames = Object.fromEntries(data.chapters.map(item => [item.id, item.name]));
  const total = entries.reduce((sum, {level}) => sum + level.waves.length, 0);
  $("#main-content").innerHTML = `
    <div class="page-head"><div><p class="eyebrow">CAMPAIGN / ${escapeHtml(chapter.id)}</p><h1>${escapeHtml(chapter.name)}</h1><div class="meta-row"><span><strong>${entries.length}</strong> 关卡</span><span><strong>${total}</strong> 波次</span></div></div><button class="secondary-button danger-button" data-action="delete-chapter" ${entries.length || data.chapters.length <= 1 ? "disabled" : ""}>删除空章节</button></div>
    <div class="field-grid">${field("chapter", "name", "章节名称", chapter.name)}<label class="field"><span>稳定章节 ID</span><input value="${escapeHtml(chapter.id)}" readonly></label></div>
    ${renderGenerator(chapter, data)}
    <h2 class="section-title">关卡顺序与节奏</h2>
    ${entries.length ? entries.map(({level, index}, ordinal) => `
      <article class="chapter-level">
        <div class="chapter-level-order"><b>${String(index + 1).padStart(2, "0")}</b><span class="badge">${ChapterEditor.rhythm(ordinal, level)}</span></div>
        <button class="chapter-level-name" data-action="edit-chapter-level" data-index="${index}"><strong>${escapeHtml(level.name)}</strong><small>${escapeHtml(level.id)} · ${level.waves.length} 波 ${level.locked ? "· 锁定" : ""}${level.presence ? " · 必须亲征" : ""}</small></button>
        <div class="chapter-level-controls"><select aria-label="移动关卡到章节" data-action="move-level-chapter" data-id="${escapeHtml(level.id)}">${options(data.chapters.map(item => item.id), chapter.id, chapterNames)}</select>
        <button class="small-button" data-action="chapter-level-up" data-id="${escapeHtml(level.id)}" title="上移" aria-label="上移关卡" ${ordinal === 0 ? "disabled" : ""}>↑</button>
        <button class="small-button" data-action="chapter-level-down" data-id="${escapeHtml(level.id)}" title="下移" aria-label="下移关卡" ${ordinal === entries.length - 1 ? "disabled" : ""}>↓</button></div>
      </article>`).join("") : '<p class="muted">暂无关卡。可从其他章节移动关卡到这里。</p>'}
  `;
  $("#inspector").innerHTML = `<h2>章节编排</h2><div class="stack"><p class="muted">每五关有轻松、常规、挑战、轻松变体和阶段挑战的压力起伏。前 100 关在第 25、50、75、100 关安排 Boss，其他五关阶段关为资源怪潮。第 101 关起每十关安排 Boss。关卡顺序用于实际出征，稳定 ID 用于记录通关和首通奖励。</p>${Array.from({length: 5}, (_, index) => ChapterEditor.rhythm(index)).map((label, index) => `<div class="line"><span class="badge">${index + 1}</span><strong>${label}</strong></div>`).join("")}</div>`;
}
function generatorInput(generator, group, key, label, limit, fallback) {
  const explicit = group ? generator[group]?.[key] : generator[key];
  const attributes = `data-action="generator-param" data-group="${group || ""}" data-key="${key}"`;
  const step = limit.integer ? 1 : limit.max <= 1 ? 0.001 : "any";
  return `<div class="field"><label>${label}</label><input type="number" ${attributes} min="${limit.min}" max="${limit.max}" step="${step}" value="${escapeHtml(explicit ?? "")}" ${fallback === undefined ? "" : `placeholder="${escapeHtml(fallback)}"`}></div>`;
}
function renderGenerator(chapter, data) {
  const info = state.generatorInfo;
  const head = '<h2 class="section-title">批量生成</h2>';
  if (!chapter.generator)
    return `${head}<p class="muted">给章节添加生成器后，可按参数批量生成关卡。生成结果和手工关卡格式相同，锁定的关卡不会被覆盖。</p>
      <div class="toolbar"><button class="secondary-button" data-action="enable-generator">添加生成器</button></div>`;
  const generator = chapter.generator;
  const themes = new Set(GeneratorPanel.activeThemes(generator, info));
  const entries = ChapterEditor.members(data, chapter.id);
  const generated = entries.filter(({level}) => level.generated).length;
  const locked = entries.filter(({level}) => level.locked).length;
  return `${head}
    <p class="muted">本章现有 ${entries.length} 关，其中生成 ${generated} 关、锁定 ${locked} 关。重新生成只替换未锁定的生成关卡，锁定关和手工关保持原样。同一种子和参数得到完全相同的结果，配方 ${escapeHtml(info.recipe)}。</p>
    <div class="field-grid three">
      ${generatorInput(generator, "", "seed", "随机种子", info.seed)}
      ${generatorInput(generator, "", "levelCount", "生成关数", info.levelCount)}
      <div class="field"><label>养成路线（用于审计）</label><select data-action="generator-route">${options(["defensive", "balanced"], state.route, {defensive: "偏城防（较保守）", balanced: "均衡"})}</select></div>
    </div>
    <div class="theme-list">${info.themes.map(theme => `<label class="theme-chip"><input type="checkbox" data-action="generator-theme" data-id="${theme.id}" ${themes.has(theme.id) ? "checked" : ""}> ${escapeHtml(theme.name)}<small>${theme.specials.map(kind => monsterNames[kind]).join("、")}</small></label>`).join("")}</div>
    <div class="generator-groups">${GeneratorPanel.sections.map(section => `
      <fieldset><legend>${section.title}</legend>
        ${section.fields.map(([key, label]) => generatorInput(generator, section.group, key, label, info.limits[section.group][key], info.defaults[section.group][key])).join("")}
      </fieldset>`).join("")}</div>
    <div class="toolbar">
      <button class="primary-button" data-action="generator-preview" ${state.generating ? "disabled" : ""}>预览生成</button>
      <button class="secondary-button" data-action="generator-audit" ${state.generating || !generated && !locked ? "disabled" : ""}>检查本章现有关卡</button>
      <span class="spacer"></span>
      <button class="secondary-button danger-button" data-action="disable-generator">移除生成器</button>
    </div>
    ${renderGeneration(chapter)}`;
}
function renderGeneration(chapter) {
  const result = state.generation;
  if (!result || result.chapterId !== chapter.id) return "";
  const levels = state.documents.levels.data.levels;
  const chart = GeneratorPanel.chartModel(result.rows);
  const bars = chart.bars.map(bar => `<rect class="bar ${bar.encounter}${bar.flagged ? " flagged" : ""}" x="${bar.x}" y="${bar.y}" width="${bar.width}" height="${bar.height}"><title>${escapeHtml(bar.title)}</title></rect>`).join("");
  const open = (id) => levels.some(level => level.id === id) ? `<button class="small-button" data-action="open-generated-level" data-id="${escapeHtml(id)}">打开</button>` : "";
  const flagged = result.rows.filter(row => row.flags.length);
  const banner = result.kind === "generate" ? "预览：尚未写入草稿" : result.kind === "applied" ? "已写入草稿，保存后生效" : "对当前草稿的检查";
  return `<div class="generation">
    <p class="generation-banner"><strong>${banner}</strong>${result.report ? `<span>${escapeHtml(GeneratorPanel.reportLine(result.report))}</span>` : ""}</p>
    <p class="muted">${escapeHtml(GeneratorPanel.summaryLine(result.summary))}</p>
    <svg class="gen-chart" viewBox="0 0 ${chart.width} ${chart.height}" preserveAspectRatio="none" role="img" aria-label="每关峰值积压秒数">${bars}</svg>
    <p class="chart-legend"><span class="normal">普通</span><span class="resource_horde">资源怪潮</span><span class="boss">Boss</span><span class="flagged">有标记</span><em>纵轴：同屏积压清怪秒数，最高 ${chart.ceiling} 秒</em></p>
    <h3>抽检关卡</h3>
    ${result.samples.length ? result.samples.map(sample => `<div class="line"><span class="badge">${GeneratorPanel.reasonLabels[sample.reason]}</span><span class="grow">${escapeHtml(sample.name)}</span>${open(sample.id)}</div>`).join("") : '<p class="muted">没有可抽检的生成关卡。</p>'}
    <h3>需要查看的关卡（${flagged.length}）</h3>
    ${flagged.length ? flagged.map(row => `<div class="line"><span class="badge">${GeneratorPanel.encounterLabels[row.encounter]}</span><span class="grow">${escapeHtml(row.name)}<small class="flag-text">${row.flags.map(flag => GeneratorPanel.flagLabels[flag] ?? flag).join("、")}</small></span>${open(row.id)}</div>`).join("") : '<p class="muted">没有标记。</p>'}
    ${result.kind === "generate" ? '<div class="toolbar"><button class="primary-button" data-action="generator-apply">应用到草稿</button></div>' : ""}
  </div>`;
}
async function requestGeneration(kind) {
  const chapter = currentChapter();
  state.generating = true; render();
  try {
    const response = await fetch(`/api/campaign/${kind}`, {
      method: "POST", headers: {"Content-Type": "application/json"},
      body: JSON.stringify({data: state.documents.levels.data, chapterId: chapter.id, route: state.route}),
    });
    const body = await response.json().catch(() => ({}));
    if (!response.ok) throw new Error(body.error || "生成失败");
    state.generation = {chapterId: chapter.id, kind: kind === "audit" ? "audit" : "generate", ...body};
  } catch (error) {
    state.generation = null;
    showToast(error.message, true);
  } finally {
    state.generating = false; render();
  }
}
function applyGeneration() {
  const result = state.generation;
  if (result?.kind !== "generate") return;
  const selectedId = currentLevel()?.id;
  const {data, ...rest} = result;
  state.documents.levels.data = data;
  state.level = Math.max(0, data.levels.findIndex(level => level.id === selectedId));
  state.wave = 0; state.group = 0;
  markDirty();
  state.generation = {...rest, kind: "applied"};
  render();
}
function renderLevelModifiers(level) {
  const data = state.documents.modifiers.data;
  const info = state.modifierInfo;
  const problem = ModifierEditor.levelError(level, info);
  const ruleText = level.rule ? data.rules[level.rule]?.summary : "";
  return `<h2 class="section-title">战场规则</h2>
    <p class="muted">每关最多一条战场规则，战前向玩家展示。强度与文案在“基础数值 → 词缀与规则”里改。</p>
    <div class="field-grid">
      <label class="field"><span>战场规则</span><select data-scope="level-modifier" data-field="rule">${options(["", ...info.rules], level.rule || "", {"": "无", ...ModifierEditor.names(data, "rules")})}</select></label>
    </div>
    ${ruleText ? `<p class="info-note">${escapeHtml(ruleText)}</p>` : ""}
    ${problem ? `<p class="info-note warn" role="alert">${escapeHtml(problem)}</p>` : ""}`;
}
// 一条评级条件的一行：类型、取值、单位和删除。全局评级和本关自定共用，data-scope 区分写到哪里。
function ratingConditionRows(scope, star, conditions, boss) {
  const info = state.ratingInfo;
  const rows = conditions.map((condition, index) => {
    const limit = info.limits[condition.type];
    const types = RatingEditor.selectableTypes(info, conditions, index, {boss});
    if (!types.includes(condition.type)) types.unshift(condition.type);
    const attributes = `data-scope="${scope}" data-star="${star}" data-index="${index}"`;
    return `<div class="rating-row"><select ${attributes} data-field="type" aria-label="条件类型">${options(types, condition.type, RatingEditor.typeLabels)}</select>
      <input ${attributes} data-field="value" type="number" step="1" min="${limit.min}" max="${limit.max}" value="${escapeHtml(condition.value)}" aria-label="取值" title="允许范围：${limit.min}–${limit.max}">
      <span class="muted">${RatingEditor.unitLabels[condition.type]}</span>
      <button class="small-button danger-button" data-action="rating-remove" data-target="${scope === "rating" ? "global" : "level"}" data-star="${star}" data-index="${index}" title="删除这条条件" aria-label="删除这条条件">×</button></div>`;
  }).join("");
  const full = conditions.length >= info.conditionLimit || !RatingEditor.selectableTypes(info, conditions, -1, {boss}).length;
  return `${rows}<div class="toolbar"><button class="small-button" data-action="rating-add" data-target="${scope === "rating" ? "global" : "level"}" data-star="${star}" ${full ? "disabled" : ""}>＋ 添加条件</button></div>`;
}
function renderLevelRating(level) {
  const ratings = state.documents.ratings.data;
  const problem = RatingEditor.validateLevel(level, state.ratingInfo);
  const boss = RatingEditor.levelHasBoss(level);
  const plan = RatingEditor.effectivePlan(ratings, level);
  const stars = plan.map((star) => {
    const title = `第 ${star.number} 颗星 · ${escapeHtml(star.name)}`;
    if (star.number === 1) return `<div class="rating-star"><strong>${title}</strong><p class="info-note">固定为通关，不能按关修改。</p></div>`;
    const summary = star.offered ? RatingEditor.describeConditions(star.conditions) : "本关没有这颗星，结算页不显示。";
    const source = star.mode === "custom" ? "本关自定" : star.mode === "off" ? "不设" : "沿用全局";
    return `<div class="rating-star"><div class="field-grid"><label class="field"><span>${title}</span><select data-scope="level-rating" data-star="${star.number}" data-field="mode">${options(Object.keys(RatingEditor.modeLabels), star.mode, RatingEditor.modeLabels)}</select></label></div>
      <p class="info-note">${source}：${escapeHtml(summary)}</p>
      ${star.mode === "custom" ? ratingConditionRows("level-rating", star.number, star.conditions, boss) : ""}</div>`;
  }).join("");
  return `<h2 class="section-title">通关评级</h2>
    <p class="muted">每关最多三颗星，条件全部满足才拿到，拿到的星永久保留。默认值与文案在“基础数值 → 通关评级”里改。${boss ? "本关有首领，可以用“首领齐射不超过”。" : ""}</p>
    <div class="stack">${stars}</div>
    ${problem ? `<p class="info-note warn" role="alert">${escapeHtml(problem)}</p>` : ""}`;
}
function renderLevelMonsterOverrides(level) {
  const defaults = state.documents.monsters.data.monsters;
  const present = new Set(level.waves.flatMap(wave => wave.groups.flatMap(group => group.types || [group.type])));
  const kind = state.levelMonsterById[level.id] || ([...present].find(isBoss) || present.values().next().value || "normal");
  const current = level.monsterOverrides?.[kind] || {};
  const base = defaults[kind];
  const researchScale = usesResearchTree() ? state.documents.tree.data.enemyHealthMultiplier ?? 1 : 1;
  const baseline = {...base, maxHp: base.campaignMaxHp ?? base.maxHp * researchScale,
    attackRange: base.attackRange ?? "沿用驻足规则"};
  const labels = Object.fromEntries(Object.keys(defaults).map(id => [id, `${monsterNames[id]}${present.has(id) ? " · 本关出场" : ""}`]));
  return `<h2 class="section-title">本关怪物数值</h2>
    <p class="muted">空白自动继承全局闯关默认数值，输入后只影响这一关的该类型怪物。</p>
    <div class="field-grid">
      <label class="field"><span>怪物类型</span><select data-action="select-level-monster">${options(Object.keys(defaults), kind, labels)}</select></label>
      ${Object.entries(ChapterEditor.overrideFields).map(([key, rule]) =>
        `<div class="field"><label>${rule.label}</label><input aria-label="${rule.label}" type="number" data-scope="level-monster" data-id="${kind}" data-field="${key}" min="${rule.min}" max="${rule.max}" step="${rule.integer ? 1 : "any"}" value="${escapeHtml(current[key] ?? "")}" placeholder="${escapeHtml(baseline[key])}"><small class="muted">当前 ${escapeHtml(current[key] ?? baseline[key])} · 默认 ${escapeHtml(baseline[key])}</small></div>`).join("")}
    </div>`;
}
function renderLevels() {
  const level = currentLevel();
  const wave = currentWave();
  const count = level.waves.reduce((sum, item) => sum + item.groups.reduce((n, group) => n + (group.types?.length || group.count || 0), 0), 0);
  $("#main-content").innerHTML = `
    <div class="page-head"><div><p class="eyebrow">CAMPAIGN / ${String(state.level + 1).padStart(2, "0")}</p><h1>${escapeHtml(level.name)}</h1><div class="meta-row"><span><strong>${level.waves.length}</strong> 波次</span><span><strong>${count}</strong> 怪物</span><span><strong>${level.clearCrystals}</strong> 水晶</span></div></div><div class="line"><button class="primary-button" data-action="open-preview" type="button">预览关卡</button><button class="small-button danger-button" data-action="delete-level" title="删除当前关卡" aria-label="删除当前关卡">×</button></div></div>
    <div class="field-grid">${field("level", "name", "关卡名称", level.name)}${field("level", "clearCrystals", "通关水晶", level.clearCrystals, "number")}
    <label class="field"><span>稳定关卡 ID</span><input value="${escapeHtml(level.id)}" readonly></label>
    <label class="field"><span>所属章节</span><select data-action="move-level-chapter" data-id="${escapeHtml(level.id)}">${options(documentData().chapters.map(item => item.id), level.chapter, Object.fromEntries(documentData().chapters.map(item => [item.id, item.name])))}</select></label>
    <label class="field"><span>神明亲征</span><select data-scope="level" data-field="presence">${options(["", "tutorial", "story", "boss"], level.presence ?? "", {"":"允许派遣守军", tutorial:"新手教学 · 必须亲征", story:"关键剧情 · 必须亲征", boss:"首领演出 · 必须亲征"})}</select></label>
    <label class="line"><input type="checkbox" data-scope="level" data-field="locked" ${level.locked ? "checked" : ""}> 保留为手工关卡</label></div>
    ${renderLevelModifiers(level)}
    ${renderLevelRating(level)}
    ${renderLevelMonsterOverrides(level)}
    <h2 class="section-title">波次 <span class="section-actions"><button class="small-button" data-action="add-wave" title="添加波次" aria-label="添加波次">+</button></span></h2>
    <div class="wave-list">${level.waves.map((item, index) => `<button class="wave-tab ${index === state.wave ? "selected" : ""}" data-action="select-wave" data-index="${index}">${escapeHtml(item.name)}<small>${item.groups.length}</small></button>`).join("")}</div>
    <div class="field-grid">${field("wave", "name", "波次名称", wave.name)}${field("wave", "restAfter", "清场休整 · 秒", wave.restAfter ?? 3, "number")}</div>
    <div class="toolbar"><button class="small-button" data-action="move-wave-up" title="波次上移" aria-label="波次上移">↑</button><button class="small-button" data-action="move-wave-down" title="波次下移" aria-label="波次下移">↓</button><button class="small-button" data-action="copy-wave" title="复制波次" aria-label="复制波次">⧉</button><div class="spacer"></div><button class="small-button danger-button" data-action="delete-wave" title="删除波次" aria-label="删除波次">×</button></div>
    <h2 class="section-title">出怪组 <span class="section-actions"><button class="small-button" data-action="add-group" title="添加出怪组" aria-label="添加出怪组">+</button></span></h2>
    ${wave.groups.map((group, index) => `<button class="group-row ${index === state.group ? "selected" : ""}" data-action="select-group" data-index="${index}"><span class="group-index">${String(index + 1).padStart(2, "0")}</span><span><strong>${escapeHtml((group.types || [group.type]).map((type) => monsterNames[type] || type).join(" · "))}</strong><br><small>${formationNames[group.formation || "scatter"]} · ${group.types?.length || group.count} 只 · 延迟 ${group.delay ?? 0}s${group.elite ? ` · ${escapeHtml(ModifierEditor.eliteLabel(group, state.documents.modifiers.data))}` : ""}</small></span>${group.useConfiguredSpeed ? '<span class="badge speed">同速</span>' : '<span class="badge">类型速度</span>'}</button>`).join("")}
    <h2 class="section-title">编队预览</h2>${renderFormationPreview(currentGroup())}`;
  renderGroupInspector();
}
function renderFormationPreview(group) {
  const types = group.types || Array.from({length: Math.min(group.count || 0, 12)}, () => group.type);
  const formation = group.formation || "scatter";
  if (formation === "column") return `<div class="preview"><div class="muted">第 ${group.lane >= 0 ? group.lane + 1 : "随机"} 车道 · 间隔 ${group.interval ?? 1}s · ${groupSpeedLabel(group)}</div><div class="column-preview">${types.map((type, index) => `<span class="column-token">${escapeHtml(monsterNames[type] || type)}</span>${index < types.length - 1 ? '<span class="arrow">→</span>' : ""}`).join("")}</div></div>`;
  const start = group.lane >= 0 ? group.lane : Math.floor((12 - types.length) / 2);
  return `<div class="preview"><div class="muted">${formation === "row" ? "同帧横排" : "散列出生"} · ${groupSpeedLabel(group)}</div><div class="lane-grid">${Array.from({length: 12}, (_, lane) => {
    const index = formation === "row" ? lane - start : -1;
    return `<div><div class="lane ${index >= 0 && index < types.length ? "occupied" : ""}">${index >= 0 && index < types.length ? escapeHtml((monsterNames[types[index]] || types[index]).slice(0, 2)) : ""}</div><div class="lane-number">${lane + 1}</div></div>`;
  }).join("")}</div></div>`;
}
function renderGroupElite(group) {
  const data = state.documents.modifiers.data;
  const size = ModifierEditor.groupSize(group);
  const hasBoss = (group.types || [group.type]).some(isBoss);
  const problem = ModifierEditor.groupError(group, state.modifierInfo);
  const detail = group.elite ? data.affixes[group.elite.affix]?.summary : "";
  return `<h3>精英词缀</h3><div class="field-grid">
    <label class="field"><span>词缀</span><select data-scope="group-elite" data-field="affix" ${hasBoss && !group.elite ? "disabled" : ""}>${options(["", ...state.modifierInfo.affixes], group.elite?.affix || "", {"": "无", ...ModifierEditor.names(data, "affixes")})}</select></label>
    ${group.elite ? `<div class="field"><label for="elite-count">精英数量</label><input id="elite-count" type="number" data-scope="group-elite" data-field="count" min="1" max="${size}" step="1" value="${escapeHtml(group.elite.count)}"><small class="muted">1–${size}，在组内均匀分布</small></div>` : ""}</div>
    ${hasBoss && !group.elite ? '<p class="info-note">首领出怪组不能带精英词缀。</p>' : detail ? `<p class="info-note">${escapeHtml(detail)}</p>` : ""}
    ${problem ? `<p class="info-note warn" role="alert">${escapeHtml(problem)}</p>` : ""}`;
}
function renderGroupInspector() {
  const group = currentGroup();
  const mixed = Array.isArray(group.types);
  const typeOptions = monsterTypes();
  const references = speedReferences(group);
  const speedReference = references.length ? `<div class="speed-reference"><span>怪物基准移速 · 像素/秒</span><div>${references.map(({type, speed}) => `<span>${escapeHtml(monsterNames[type] || type)} <strong>${speed}</strong></span>`).join("")}</div></div>` : '<p class="info-note">怪物基准移速暂不可用</p>';
  $("#inspector").innerHTML = `<div class="line"><h2 class="grow">出怪组 ${state.group + 1}</h2><button class="small-button" data-action="move-group-up" title="出怪组上移" aria-label="出怪组上移">↑</button><button class="small-button" data-action="move-group-down" title="出怪组下移" aria-label="出怪组下移">↓</button><button class="small-button" data-action="copy-group" title="复制出怪组" aria-label="复制出怪组">⧉</button><button class="small-button danger-button" data-action="delete-group" title="删除出怪组" aria-label="删除出怪组">×</button></div>
    <div class="stack"><div class="field"><label>怪物构成</label><div class="segment"><button data-action="composition-single" class="${mixed ? "" : "active"}">同类</button><button data-action="composition-mixed" class="${mixed ? "active" : ""}">混合</button></div></div>
    ${mixed ? `<div class="field"><label>出场顺序</label><div class="chip-list">${group.types.map((type, index) => `<div class="token"><select data-action="type-at" data-index="${index}">${options(typeOptions, type, monsterNames)}</select><button data-action="remove-type" data-index="${index}" title="移除怪物" aria-label="移除怪物">×</button></div>`).join("")}</div><button class="secondary-button" data-action="add-type">+ 添加怪物</button></div>` : `<div class="field-grid">${field("group", "type", "怪物类型", options(typeOptions, group.type, monsterNames), "select")}${field("group", "count", "数量", group.count, "number")}</div>`}
    <div class="divider"></div><div class="field-grid">${field("group", "formation", "出怪形式", options(Object.keys(formationNames), group.formation || "scatter", formationNames), "select")}${field("group", "from", "进入方向", options(Object.keys(originNames), group.from || "spawn", originNames), "select")}${field("group", "lane", "起始车道 · -1 随机", group.lane ?? -1, "number")}${field("group", "delay", "延迟 · 秒", group.delay ?? 0, "number")}${field("group", "interval", "间隔 · 秒", group.interval ?? 1, "number")}</div>
    <div class="divider"></div>${renderGroupElite(group)}
    <div class="divider"></div>${speedReference}<div class="field"><label class="line"><input data-scope="group" data-field="useConfiguredSpeed" type="checkbox" ${group.useConfiguredSpeed ? "checked" : ""}> 使用指定移速</label></div>${group.useConfiguredSpeed ? field("group", "configuredSpeed", "整组移速 · 像素/秒", group.configuredSpeed ?? "", "number") : ""}
    </div>`;
}
function nodesForTrack() {
  const data = documentData();
  if (isTowerTree()) return OathTree.entries(state.track,data,state.oathInfo.layout);
  return state.track === "spells" ? data.skills : data.upgrades.filter((node) => trackOf(node) === state.track);
}
function renderTree() {
  const nodes = nodesForTrack();
  const selected = nodes.find((node) => node.id === state.node) || nodes[0];
  if (selected) state.node = selected.id;
  if (isTowerTree()) {
    const machine = state.track === "oath";
    const hint = machine ? "按解锁机阶分层，金线表示机件联动，青线表示升级前置。拖动节点可调整位置或互换。" :
      "选择上排入口展开分支，拖动卡片调整位置。降临、庇护、神罚可携带参战，归途只用于派遣。";
    const graph = renderTowerGraph(nodes,selected);
    $("#main-content").innerHTML = `<div class="page-head"><div><p class="eyebrow">技能树配置 · 守誓钟楼</p>
      <h1>${trackNames[state.track]}</h1><div class="meta-row">${nodes.length} 节点</div></div></div>
      <h2 class="section-title">节点关系<span class="section-actions">
        ${machine?'<button class="small-button" data-action="order-machine" title="按装配机阶和前置条件重新分层">按解锁分层</button>':""}
        <button class="small-button" data-action="align-board" title="对齐当前图中可见节点，保留层级和左右顺序">整理排布</button></span></h2>
      ${graph}<p class="info-note">${hint}</p>
      ${machine ? "" : '<button class="secondary-button" data-action="oath-tab" data-tab="faith">祈福与上供 →</button>'}`;
    $("#inspector").innerHTML = TowerInspector.render(selected,nodes,documentData(),state.oathInfo);
    $("#main-content").insertAdjacentHTML("beforeend",`<details class="icon-library"><summary>图标库 · ${state.icons.length}</summary>${renderIconLibrary(false)}</details>`);
    return;
  }
  $("#main-content").innerHTML = `<div class="page-head"><div><p class="eyebrow">PROGRESSION / ${state.track.toUpperCase()}</p><h1>${trackNames[state.track]}</h1><div class="meta-row"><span><strong>${nodes.length}</strong> 节点</span></div></div></div><h2 class="section-title">节点关系</h2>${renderGraph(nodes)}<h2 class="section-title">成长数值</h2>${state.track === "spells" ? `<p class="info-note">法术按关卡里程碑或水晶购买解锁。</p>` : `<p class="info-note">升级等级由价格与效果数组共同决定；每个价格对应下一等级。</p>`}`;
  renderNodeInspector(selected);
  drawTreeConnections();
  const captions = document.createElement("details");
  captions.className = "icon-library";
  captions.innerHTML = GrowthLore.renderOther(documentData(), (scope,key,name,value) =>
    field(scope,key,escapeHtml(name),value));
  $("#main-content").append(captions);
  const library = document.createElement("details");
  library.className = "icon-library";
  library.innerHTML = `<summary>图标库 · ${state.icons.length}</summary>${renderIconLibrary(false)}`;
  $("#main-content").append(library);
}
function renderRelease() {
  $("#main-content").innerHTML = ReleaseEditor.render(documentData(),field);
  $("#inspector").innerHTML = '<h2>按存档分组</h2><p class="info-note">两个功能独立开放，0 为关闭，100 为全开。每组权重合计 100。调整权重可能让旧存档换组。</p><h3>生效范围</h3><p class="info-note">仅保存到本地 release.json。重新构建并启动游戏后生效，不会发布到线上。关闭自主作战会终止进行中的出征并收回在途物资。</p>';
  showReleaseTotals();
}
function showReleaseTotals() {
  for (const [key,total] of Object.entries(ReleaseEditor.totals(documentData()))) {
    const label = $("#sum-"+key);
    label.textContent = "合计 " + total + "%";
    label.classList.toggle("invalid",total !== 100);
  }
}
function renderOath() {
  const data = documentData(), tab = state.oathTab;
  const [title, subtitle] = OathWorkbench.pages[tab];
  $("#main-content").innerHTML = `<div class="page-head"><div><p class="eyebrow">守誓钟楼 · 自动机</p>
    <h1>${title}</h1><span class="muted">${subtitle}</span></div></div>` +
    OathWorkbench.render(data, state.oathInfo, tab, field, options);
  renderOathInspector();
  if (tab === "lore") showLoreSample(data.lore?.["tier.1"]);
}
function renderOathInspector() {
  const track = ["machine","parts"].includes(state.oathTab) ? "oath" :
    ["faith","miracles","rules"].includes(state.oathTab) ? "miracles" : null;
  const treeLink = track ? `<button class="secondary-button" data-action="open-tool" data-mode="tree" data-track="${track}">打开${trackNames[track]}养成树 →</button>` : "";
  $("#inspector").innerHTML = treeLink + OathWorkbench.inspector(documentData(),state.oathTab,state.documents.levels.data.levels) +
    '<p class="oath-file">oath.json · 保存后重新构建并启动游戏生效</p>';
}
function renderBalance() {
  if (state.balanceCategory === "monsters") renderMonsters();
  else if (state.balanceCategory === "modifiers") renderModifiers();
  else if (state.balanceCategory === "ratings") renderRatings();
  else renderBaseUpgrades();
}
// How many levels use one affix or rule, so a strength change shows what it touches.
function modifierUsage(section, id) {
  const levels = state.documents.levels.data.levels;
  if (section === "affixes") return levels.filter((level) => level.waves.some((wave) => wave.groups.some((group) => group.elite?.affix === id))).length;
  if (section === "rules") return levels.filter((level) => level.rule === id).length;
  return levels.filter((level) => level.waves.some((wave) => wave.groups.some((group) => group.elite))).length;
}
const modifierUsageHint = {
  affixes: (id) => `在出怪组里写 "elite": {"affix": "${id}", "count": 数量}，精英按组内均匀分布，首领不会带词缀。`,
  rules: (id) => `在关卡里写 "rule": "${id}"，每关最多一条，战前会向玩家展示。`,
  global: () => "只要该关有带词缀的精英（含精英增援），击杀每只精英都会额外获得这些金币。",
};
function renderModifiers() {
  const data = documentData();
  const info = state.modifierInfo;
  if (state.modifier.section !== "global" && !data[state.modifier.section]?.[state.modifier.id])
    state.modifier = ModifierEditor.entries(info)[0];
  const {section, id} = state.modifier;
  const global = section === "global";
  const owner = global ? data : data[section][id];
  const title = global ? "精英额外金币" : owner.name;
  const pathOf = (key) => global ? key : `${section}.${id}.${key}`;
  const numberInput = (key, label) => {
    const limit = info.limits[pathOf(key)];
    return `<div class="field"><label for="modifier-${key}">${label}</label><input id="modifier-${key}" type="number" data-scope="modifier" data-section="${section}" data-id="${id}" data-field="${key}" min="${limit.min}" max="${limit.max}" step="${limit.integer ? 1 : "any"}" value="${escapeHtml(owner[key])}" title="允许范围：${limit.min}–${limit.max}"><small class="muted">允许范围 ${limit.min}–${limit.max}${limit.integer ? "，整数" : ""}</small></div>`;
  };
  const textInput = (key) => `<div class="field"><label for="modifier-${key}">${ModifierEditor.textLabels[key]}</label><input id="modifier-${key}" type="text" data-scope="modifier" data-section="${section}" data-id="${id}" data-field="${key}" value="${escapeHtml(owner[key])}"></div>`;
  const numeric = global ? [["eliteCoinBonus", "额外金币"]] :
    ModifierEditor.numericFields(info, section, id).map((key) => [key, ModifierEditor.fieldLabels[key]]);
  const monsterChoice = !global && section === "rules" && id === "reinforce" ?
    `<label class="field"><span>${ModifierEditor.fieldLabels.monster}</span><select data-scope="modifier" data-section="${section}" data-id="${id}" data-field="monster">${options(Object.keys(monsterNames).filter((type) => type !== info.reinforcementExcludes), owner.monster, monsterNames)}</select></label>` : "";
  const used = modifierUsage(section, id);
  $("#main-content").innerHTML = `<div class="page-head"><div><p class="eyebrow">BASE VALUES / ${global ? "ELITE" : section.toUpperCase()}</p><h1>${escapeHtml(title)}</h1><div class="meta-row"><span>${global ? "全局" : ModifierEditor.sectionTitles[section]}</span><span><strong>${used}</strong> 个关卡使用</span></div></div></div>
    ${global ? "" : `<h2 class="section-title">名称与说明</h2><div class="field-grid">${textInput("name")}${textInput("summary")}</div>`}
    <h2 class="section-title">强度</h2>
    <div class="field-grid">${numeric.map(([key, label]) => numberInput(key, label)).join("")}${monsterChoice}</div>`;
  $("#inspector").innerHTML = `<p class="eyebrow">MODIFIER / ${escapeHtml(global ? "eliteCoinBonus" : id)}</p><h2>${escapeHtml(title)}</h2><div class="stack"><h3>在关卡里怎么用</h3><p class="info-note">${escapeHtml(modifierUsageHint[section](id))}</p><p class="info-note">这里改的是全局强度，所有使用它的关卡一起生效；保存后重新打开游戏即可看到。</p></div>`;
}
// 基础数值 → 通关评级：三颗星的名称和全局默认条件。关卡可以在自己的“通关评级”里覆盖第 2、第 3 颗星。
function renderRatings() {
  const data = documentData();
  const info = state.ratingInfo;
  const levels = state.documents.levels.data.levels;
  const customised = levels.filter((level) => level.rating).length;
  const stars = data.stars.map((star, index) => {
    const number = index + 1;
    const nameInput = `<div class="field"><label for="rating-name-${number}">名称 · 最多 ${info.nameLimit} 字</label><input id="rating-name-${number}" type="text" data-scope="rating" data-star="${number}" data-field="name" value="${escapeHtml(star.name)}" maxlength="${info.nameLimit}"></div>`;
    const body = number === 1 ? '<p class="info-note">第 1 颗星固定为通关，条件不可修改。</p>'
      : `<p class="info-note">条件全部满足才拿到：${escapeHtml(RatingEditor.describeConditions(star.conditions))}</p>${ratingConditionRows("rating", number, star.conditions, false)}`;
    return `<h2 class="section-title">第 ${number} 颗星 · ${escapeHtml(star.name)}</h2><div class="field-grid">${nameInput}</div>${body}`;
  }).join("");
  $("#main-content").innerHTML = `<div class="page-head"><div><p class="eyebrow">BASE VALUES / RATINGS</p><h1>通关评级</h1><div class="meta-row"><span>全局默认</span><span><strong>${customised}</strong> 个关卡自定</span></div></div></div>${stars}`;
  $("#inspector").innerHTML = `<p class="eyebrow">RATINGS / stars</p><h2>通关评级</h2><div class="stack"><h3>在关卡里怎么用</h3><p class="info-note">每关通关后按这里的条件判定星数。关卡可以在“关卡配置 → 通关评级”里改第 2、第 3 颗星的条件，或本关不设。第 1 颗固定为通关。</p><p class="info-note">已经拿到的星永久保留。这里改条件不会撤销玩家已有的星，也不会补发，需要重打才会按新条件判定。</p><p class="info-note">“首领齐射不超过”只有带首领的关卡可以在本关评级里使用，全局默认里不提供。</p></div>`;
}
function renderBaseUpgrades() {
  const upgrades = documentData().upgrades;
  const ordered = ["bow", "magic", "defense"].flatMap((track) => upgrades.filter((entry) => trackOf(entry) === track));
  const selected = currentBaseUpgrade() || upgrades[0];
  if (selected) state.baseUpgrade = selected.id;
  $("#main-content").innerHTML = `<div class="page-head"><div><p class="eyebrow">BASE VALUES / PROGRESSION</p><h1>成长初始值</h1><div class="meta-row"><span><strong>${upgrades.length}</strong> 属性</span></div></div></div>
    <div class="monster-table-wrap"><table class="monster-table"><thead><tr><th>属性</th><th>所属</th><th>初始值</th><th>首次升级</th></tr></thead><tbody>${ordered.map((entry) => `<tr class="${entry.id === state.baseUpgrade ? "selected" : ""}"><th scope="row"><button data-action="select-base-upgrade" data-id="${escapeHtml(entry.id)}">${escapeHtml(entry.name)}<small>${escapeHtml(entry.id)}</small></button></th><td>${trackNames[trackOf(entry)]}</td><td>${escapeHtml(entry.effects[0]?.values[0] ?? "—")}</td><td>${escapeHtml(entry.effects[0]?.values[1] ?? "—")}</td></tr>`).join("")}</tbody></table></div>`;
  if (!selected) { $("#inspector").innerHTML = ""; return; }
  $("#inspector").innerHTML = `<p class="eyebrow">BASE / ${escapeHtml(selected.id)}</p><h2>${escapeHtml(selected.name)}</h2><div class="stack"><p class="info-note">${escapeHtml(selected.description)}</p>${selected.effects[0]?.operation === "set" ? field("base-upgrade", "baseValue", "初始值", selected.effects[0].values[0], "number") : `<p class="info-note">初始不提供额外加成</p>`}<div class="speed-reference"><span>首次升级后</span><div><strong>${escapeHtml(selected.effects[0]?.values[1] ?? "—")}</strong></div></div></div>`;
}
function codexTextField(field, value) {
  const limit = field === "name" ? state.codexInfo.nameLimit : state.codexInfo.lineLimit;
  return `<div class="field${field === "name" ? "" : " wide"}"><label for="codex-${field}">${CodexEditor.textLabels[field]} · 最多 ${limit} 字</label><input id="codex-${field}" data-scope="codex" data-field="${field}" type="text" value="${escapeHtml(value)}" maxlength="${limit}"></div>`;
}
// 手记里这只怪的三种样子：没遇见、只遇见、已收录。显示规则与游戏一致，见 CodexEditor.states。
function renderCodex(id, monster) {
  const codex = monster.codex ?? {name: "", tactic: "", note: ""};
  const reward = CodexEditor.reward(monster);
  const limit = state.codexInfo.rewardLimit;
  const cards = CodexEditor.states(monster).map((card) => `<div class="codex-card codex-${card.key}">
    <span class="codex-state">${card.title}</span>
    ${card.portrait ? `<canvas data-monster-art="${id}" width="48" height="48" aria-hidden="true"></canvas>` : '<span class="codex-lock" aria-hidden="true">？</span>'}
    <strong>${escapeHtml(card.name)}</strong><p>${escapeHtml(card.tactic)}</p><p class="codex-note">${escapeHtml(card.note)}</p></div>`).join("");
  return `<h3>图鉴文字</h3><div class="field-grid">${codexTextField("name", codex.name)}${codexTextField("tactic", codex.tactic)}${codexTextField("note", codex.note)}</div>
    <div class="codex-preview" role="group" aria-label="手记三种状态预览">${cards}</div>
    <h3>首次收录奖励</h3><div class="field-grid">${monsterField("codex-reward", "coins", "金币", reward.coins, 0, limit, 1)}${monsterField("codex-reward", "crystals", "水晶", reward.crystals, 0, limit, 1)}</div>
    <p class="info-note">通关一局并清完这种怪物后第一次发放，之后不再发。奖励数值后期各系统固定后整体安排，现在默认为 0，不改变现有经济。已收录的怪物不会补发新改的数值。</p>
    <div class="divider"></div>`;
}
function renderMonsters() {
  const data = documentData();
  const speeds = monsterSpeeds();
  const entries = Object.entries(monsterNames);
  const monstersTable = (heading, names) => {
    const rows = Object.entries(names).map(([id, name]) => {
      const v = data.monsters[id];
      return `<tr class="${id === state.monster ? "selected" : ""}" data-monster-row="${id}">
        <th scope="row"><button class="monster-name" data-action="select-monster" data-id="${id}">
          <canvas class="monster-thumb" data-monster-art="${id}" width="48" height="48" aria-hidden="true"></canvas>
          <span>${name}<small>${id}</small></span></button></th>
        <td>${v.campaignMaxHp ?? v.maxHp}</td><td>${speeds[id]}</td><td>${v.actionPower}</td>
        <td>${v.actionInterval}s</td><td>${v.coinDrop}</td></tr>`;
    });
    return `<h2 class="section-title">${heading} · ${rows.length}</h2><div class="monster-table-wrap">
      <table class="monster-table" aria-label="${heading}"><thead><tr><th>怪物</th><th>闯关生命</th>
        <th>移速</th><th>攻击</th><th>间隔</th><th>金币</th></tr></thead><tbody>${rows.join("")}</tbody></table></div>`;
  };
  $("#main-content").innerHTML = `<div class="page-head"><div><p class="eyebrow">BASE VALUES / MONSTERS</p><h1>怪物基础数值</h1><div class="meta-row"><span><strong>${entries.length}</strong> 类型</span><span>闯关生命优先使用本关覆盖值</span></div></div></div>
    <h2 class="section-title">全局基准</h2><div class="field-grid monster-global">${monsterField("monster-global", "baseSpeed", "基础移速 · 像素/秒", data.baseSpeed, 1, 500)}${monsterField("monster-global", "baseBodyRadius", "基础体型 · 半径像素", data.baseBodyRadius, 4, 48)}</div>
    <div class="monster-mobile-portrait"><strong>${monsterNames[state.monster]}</strong><canvas data-monster-art="${state.monster}" data-detail="true" width="256" height="180" role="img" aria-label="${monsterNames[state.monster]}怪物外形"></canvas></div>
    ${monstersTable("普通怪物", ordinaryMonsterNames)}
    ${monstersTable("首领", bossNames)}`;
  const monster = data.monsters[state.monster];
  $("#inspector").innerHTML = `<p class="eyebrow">MONSTER / ${escapeHtml(state.monster)}</p><h2>${monsterNames[state.monster]}</h2><div class="monster-portrait-stage"><canvas data-monster-art="${state.monster}" data-detail="true" width="256" height="180" role="img" aria-label="${monsterNames[state.monster]}怪物外形"></canvas></div><div class="stack">
    ${renderCodex(state.monster, monster)}
    <h3>战斗与掉落</h3><div class="field-grid">${monsterField("monster", "maxHp", "基础生命（其他模式）", monster.maxHp, 1, 999)}${monsterField("monster", "campaignMaxHp", "闯关默认实际生命", monster.campaignMaxHp ?? "", 1, 99999)}${monsterField("monster", "coinDrop", "击杀金币", monster.coinDrop, 1, 100, 1)}${monsterField("monster", "actionPower", "行动强度", monster.actionPower, 0, 999, 1)}${monsterField("monster", "actionInterval", "行动间隔 · 秒", monster.actionInterval, 0.05, 60)}</div>
    ${state.monster === "buckler" ? `<h3>木盾</h3><div class="field-grid">${monsterField("monster", "guardHits", "格挡普通射击次数", monster.guardHits, 1, 20, 1)}</div><p class="info-note">最后一次格挡后木盾碎裂，后续箭矢命中本体。魔法可穿透木盾。</p>` : ""}
    ${state.monster === "shield" ? '<p class="info-note">魔封持续时免疫物理伤害。伤害法术破除光障，同时伤及本体。</p>' : ""}
    ${renderAbilities(monster, false)}
    <div class="divider"></div><h3>移动与体型</h3><div class="field-grid">${monsterField("monster", "speedMultiplier", "移速倍率", monster.speedMultiplier, 0.1, 10)}${monsterField("monster", "bodyScale", "体型倍率", monster.bodyScale, 0.25, 5)}</div><div class="speed-reference"><span>当前基准移速</span><div><strong>${speeds[state.monster]} 像素/秒</strong></div></div>
    <div class="divider"></div><h3>行为</h3><div class="field-grid">${monsterField("monster", "attackRange", "攻击距离 · 像素", monster.attackRange ?? "", 0, 2000)}${monsterField("monster", "stopRatioMin", "驻足位置下限", monster.stopRatioMin, 0, 0.95)}${monsterField("monster", "stopRatioMax", "驻足位置上限", monster.stopRatioMax, 0, 0.95)}${monsterField("monster", "knockbackFactor", "受击退倍率", monster.knockbackFactor, 0, 2)}</div>
    <p class="info-note">攻击距离从脚底量到城墙目标，填 0 表示贴墙才起手。驻足比例决定首选位置，超出射程会继续靠近。留空沿用旧表的驻足规则。</p>
    </div>`;
  document.querySelectorAll("[data-monster-art]").forEach((canvas) => {
    const attributes = data.monsters[canvas.dataset.monsterArt];
    MonsterVisual.draw(canvas, canvas.dataset.monsterArt, data.baseBodyRadius,
      attributes.bodyScale, canvas.dataset.detail === "true");
  });
}
function renderGraph(nodes) {
  if (!nodes.length) return '<div class="tree-graph"><p class="empty">暂无节点</p></div>';
  const positions = new Map(nodes.map((node) => [node.id, {
    x: node.treeX,
    y: 75 + node.treeRow * 110,
  }]));
  const height = Math.max(350, ...[...positions.values()].map((position) => position.y + 120));
  return `<div class="tree-graph" style="height:${height}px"><svg aria-hidden="true"></svg>${nodes.map((node) => {
    const position = positions.get(node.id);
    const icon = ProgressionIconLibrary.svg(ProgressionIconLibrary.resolve(state.icons, node));
    return `<button class="tree-node ${node.id === state.node ? "selected" : ""} ${position.x > .55 ? "right-label" : ""}" style="left:${position.x * 100}%;top:${position.y}px" data-action="select-node" data-id="${escapeHtml(node.id)}" title="${escapeHtml(node.name)}">${icon}<span>${escapeHtml(node.name)}</span></button>`;
  }).join("")}</div>`;
}
function drawTreeConnections() {
  const graph = $(".tree-graph"), svg = graph?.querySelector(":scope > svg");
  if (!svg || isTowerTree() || state.mode !== "tree" || !state.documents.tree || !state.routerReady) return;
  const nodes = nodesForTrack(), origin = svg.getBoundingClientRect();
  const buttons = [...graph.querySelectorAll(".tree-node")];
  const rect = (box) => [box.left - origin.left, box.top - origin.top, box.right - origin.left, box.bottom - origin.top];
  const bodies = buttons.map((button) => rect(button.getBoundingClientRect()));
  const labels = buttons.map((button) => rect(button.querySelector("span").getBoundingClientRect()));
  const indices = new Map(nodes.map((node, index) => [node.id, index]));
  const links = nodes.flatMap((node, to) => UpgradeEditor.requirements(node).filter((r) => indices.has(r.id)).map((r) => ({from: indices.get(r.id), to})));
  const width = graph.clientWidth, height = graph.clientHeight;
  svg.setAttribute("viewBox", `0 0 ${width} ${height}`);
  const routes = TreeRouting.plan(bodies, links.map(({from,to}) => [from,to]), labels, [8,8,width-8,height-8], 6);
  svg.innerHTML = routes.map((route, index) => {
    const {from,to} = links[index];
    const path = route.strokes.map((points) => points.map(([x,y], i) => `${i ? "L" : "M"} ${x} ${y}`).join(" ")).join(" ");
    return `<path data-from="${escapeHtml(nodes[from].id)}" data-to="${escapeHtml(nodes[to].id)}" d="${path}"/>`;
  }).join("");
  graph.dataset.unrouted = routes.filter((route) => !route.points.length).length;
}
function prerequisiteCandidates(node) {
  const nodes = nodesForTrack();
  const dependsOn = (candidate, visited = new Set()) => {
    if (candidate.id === node.id) return true;
    if (visited.has(candidate.id)) return false;
    visited.add(candidate.id);
    return UpgradeEditor.requirements(candidate).some((r) => {
      const parent = nodes.find((item) => item.id === r.id);
      return parent && dependsOn(parent, visited);
    });
  };
  return nodes.filter((candidate) => !dependsOn(candidate));
}
function updatePrerequisiteRow(node) {
  const parents = nodesForTrack().filter((item) => UpgradeEditor.requirements(node).some((r) => r.id === item.id));
  node.treeRow = parents.length ? Math.max(...parents.map((item) => item.treeRow)) + 1 : 0;
}
function renderPrerequisites(node, isSkill) {
  const requirements = UpgradeEditor.requirements(node);
  const candidates = prerequisiteCandidates(node);
  const unused = candidates.filter((item) => !requirements.some((r) => r.id === item.id));
  return `<div class="divider"></div><div class="line"><h3 class="grow">前置条件 · 全部满足</h3><button class="small-button" data-action="add-prerequisite" aria-label="添加前置条件" title="添加前置条件" ${unused.length ? "" : "disabled"}>+</button></div>
    ${requirements.length ? requirements.map((requirement, index) => {
      const choices = candidates.filter((item) => item.id === requirement.id || !requirements.some((r) => r.id === item.id));
      return `<div class="prerequisite-row"><select data-action="prerequisite-id" data-index="${index}" aria-label="前置条件 ${index + 1} 节点">${options(choices.map((item) => item.id), requirement.id, Object.fromEntries(choices.map((item) => [item.id, item.name])))}</select>
        ${isSkill ? '<span>已解锁</span>' : `<label class="prerequisite-level"><input type="number" min="1" step="1" value="${escapeHtml(requirement.level)}" data-action="prerequisite-level" data-index="${index}" aria-label="前置条件 ${index + 1} 等级">级</label>`}
        <button class="small-button danger-button" data-action="delete-prerequisite" data-index="${index}" aria-label="删除前置条件 ${index + 1}">×</button></div>`;
    }).join("") : '<p class="info-note">无前置条件</p>'}`;
}
function abilityForAttribute(attribute) {
  return state.abilityDefinitions.find((definition) => definition.parameters.some((p) => p.attribute === attribute));
}
function renderIconLibrary(selectable) {
  return [...new Set(state.icons.map((i) => i.group))].map((group) => `<h3>${escapeHtml(group)}</h3><div class="icon-grid">${state.icons.filter((i) => i.group === group).map((icon) => `<button type="button" class="icon-tile ${currentNode()?.icon === icon.id ? "selected" : ""}" ${selectable ? `data-action="select-icon" data-id="${icon.id}"` : "disabled"} title="${escapeHtml(icon.reference || icon.name)}">${ProgressionIconLibrary.svg(icon)}<span>${escapeHtml(icon.name)}</span></button>`).join("")}</div>`).join("");
}
function renderIconPicker(node) {
  const selected = ProgressionIconLibrary.resolve(state.icons, node);
  return `<details class="icon-picker"><summary><span class="icon-preview">${ProgressionIconLibrary.svg(selected)}</span>图标 · ${escapeHtml(selected?.name ?? "通用")}<span>选择</span></summary><button class="secondary-button" data-action="reset-icon">自动匹配</button>${renderIconLibrary(true)}</details>`;
}
function renderEffectGrowth(node, effect, index) {
  if (node.levelMode !== "infinite") return "";
  return `<div class="field"><label>表后成长方式</label><select data-action="effect-growth-type" data-index="${index}" aria-label="效果 ${index + 1} 表后成长方式">${options(["linear", "exponential"], effect.growth?.type ?? "linear", {linear: "每级增加", exponential: "每级乘以"})}</select></div><div class="field"><label>表后每级成长值</label><input type="number" step="any" value="${escapeHtml(effect.growth?.value ?? 0)}" data-action="effect-growth-value" data-index="${index}" aria-label="效果 ${index + 1} 表后每级成长值"></div>`;
}
function renderAbilities(owner, upgrade) {
  const scope = upgrade ? "node" : "monster";
  const mounted = owner.abilities ?? [];
  const available = state.abilityDefinitions.filter((definition) => !mounted.some((a) => a.id === definition.id));
  let html = `<div class="divider"></div><h3>挂载能力</h3><div class="line"><select id="${scope}-ability-picker" aria-label="可挂载能力" ${available.length ? "" : "disabled"}>${available.length ? available.map((d) => `<option value="${escapeHtml(d.id)}">${escapeHtml(d.name)}</option>`).join("") : "<option>已挂载全部能力</option>"}</select><button data-action="add-ability" data-owner="${scope}" class="small-button" ${available.length ? "" : "disabled"}>添加能力</button></div>`;
  if (!mounted.length) html += `<p class="info-note">尚未挂载能力。${upgrade ? "挂载后可按等级配置，购买第 1 级时获得能力。" : "添加反伤后，此类型怪物受攻击时会反击城墙。"}</p>`;
  for (const [abilityIndex, ability] of mounted.entries()) {
    const definition = state.abilityDefinitions.find((d) => d.id === ability.id);
    if (!definition) continue;
    html += `<div class="effect-card"><div class="line"><strong class="grow">${escapeHtml(definition.name)}</strong><button class="small-button danger-button" data-action="remove-ability" data-owner="${scope}" data-id="${escapeHtml(ability.id)}">移除能力</button></div><p class="info-note">${escapeHtml(definition.description)}${upgrade ? " 未升级时不生效；下列数值随节点等级变化。" : ""}</p>`;
    for (const parameter of definition.parameters) {
      if (!upgrade) html += `<div class="field"><label>${escapeHtml(parameter.name)}</label><input type="number" step="any" min="${parameter.minimum}" max="${parameter.maximum}" value="${escapeHtml(ability[parameter.key] ?? 0)}" data-action="ability-parameter" data-index="${abilityIndex}" data-field="${parameter.key}" aria-label="${escapeHtml(parameter.name)}"></div>`;
      else {
        const index = owner.effects.findIndex((effect) => effect.attribute === parameter.attribute);
        const effect = owner.effects[index];
        if (!effect) continue;
        html += `<div class="field"><label>${escapeHtml(parameter.name)}</label><select data-action="effect-operation" data-index="${index}" aria-label="${escapeHtml(parameter.name)}计算方式">${options(["add", "multiply", "set"], effect.operation, {add: "增加数值", multiply: "乘以倍率", set: "设置基础值"})}</select></div>`;
        html += effect.values.slice(1).map((value, level) => `<div class="effect-value-row"><label>${level + 1} 级</label><input type="number" step="any" value="${escapeHtml(value)}" data-action="effect-value" data-index="${index}" data-level="${level + 1}" aria-label="${escapeHtml(parameter.name)} ${level + 1} 级"></div>`).join("");
        html += renderEffectGrowth(owner, effect, index);
      }
    }
    html += "</div>";
  }
  return html;
}
function renderResearchSpell(node) {
  if (node.track !== "magic") return "";
  let html = `<div class="field"><label>主动法术</label><select data-action="research-spell-type"><option value="">无</option>${options(Object.keys(ResearchSpells.names), node.spell?.id, ResearchSpells.names)}</select></div>`;
  if (node.spell) html += node.spell.levels.map((stats, level) => `<details><summary>${level === 0 ? "未学习" : `${level} 级`} · 伤害 ${stats.damage} · 耗蓝 ${stats.mana}</summary><div class="field-grid">${Object.entries(ResearchSpells.fields).map(([key, label]) => `<div class="field"><label>${label}</label><input type="number" step="any" data-action="research-spell-value" data-level="${level}" data-field="${key}" value="${escapeHtml(stats[key])}" aria-label="${level}级${label}"></div>`).join("")}</div></details>`).join("");
  if (node.id === "mana_research") {
    const data = state.documents.tree.data;
    html += `<details><summary>战斗与经验规则</summary>${Object.entries({perKill: "每击杀经验", clearBonus: "通关经验", levelStep: "升级经验基数"}).map(([key, label]) => `<div class="field"><label>${label}</label><input type="number" data-action="research-experience" data-field="${key}" value="${data.experience?.[key] ?? 0}"></div>`).join("")}<div class="field"><label>怪物生命适配倍率</label><input type="number" step="any" data-action="research-enemy-scale" value="${data.enemyHealthMultiplier ?? 1}"></div></details>`;
  }
  return html;
}
function renderNodeInspector(node) {
  if (!node) { $("#inspector").innerHTML = '<p class="info-note">新建节点开始配置</p>'; return; }
  const isSkill = state.track === "spells";
  let html = `<p class="eyebrow">${isSkill ? "SPELL" : "UPGRADE"} / ${escapeHtml(node.id)}</p><h2>${escapeHtml(node.name)}</h2><div class="stack">${field("node", "name", "名称", node.name)}${field("node", "description", "解锁后说明", node.description, "textarea")}${field("node", "lockedDescription", "未解锁说明（选填）", node.lockedDescription ?? "", "textarea")}`;
  html += field("node","lore","守城题记（选填，详情页脚）",node.lore ?? "");
  html += renderIconPicker(node);
  if (!isSkill) html += `<div class="line"><button class="secondary-button" data-action="add-child-node">＋ 子节点</button><button class="small-button danger-button" data-action="delete-node" aria-label="删除节点" title="删除节点">×</button></div>${field("node", "id", "节点 ID · 保存后保持稳定", node.id)}${field("node", "unlockStage", "可进入第几关时解锁 · 0 不限制", node.unlockStage ?? 0, "number")}`;
  if (isSkill) {
    html += `<div class="field-grid">${field("node", "unlockStage", "解锁关卡 · 0 不启用", node.unlockStage, "number")}${field("node", "unlockCost", "水晶价格 · 0 不启用", node.unlockCost, "number")}</div><div class="field"><label class="line"><input data-scope="node" data-field="defaultUnlocked" type="checkbox" ${node.defaultUnlocked ? "checked" : ""}> 默认解锁</label></div>`;
  } else {
    html += field("node", "initialLevel", "新存档初始等级", node.initialLevel ?? 0, "number");
    if (node.evidence) html += `<p class="info-note">考据：${escapeHtml(node.evidence.status)}</p>`;
    html += field("node", "currency", "货币", options(["coins", "crystals"], node.currency, {coins: "金币", crystals: "水晶"}), "select");
    html += field("node", "levelMode", "升级模式", options(["finite", "infinite"], node.levelMode ?? "finite", {finite: "有限等级", infinite: "无限升级"}), "select");
    if (node.levelMode === "infinite") html += field("node", "costIncrement", "表后每级费用增量", node.costIncrement, "number") +
      '<p class="info-note">逐级表内沿用原值；超过末级后，费用每级增加指定数额，效果按各自的成长方式延伸。最终战斗属性仍遵守属性目录范围。</p>';
  }
  html += renderPrerequisites(node, isSkill);
  {
    html += `<div class="field-grid">${field("node", "treeRow", "树层级 · 从 0 开始", node.treeRow, "number")}${field("node", "treeX", "横向位置 · 0–1", node.treeX, "number")}</div><div class="field"><input data-scope="node" data-field="treeX" type="range" min="0.12" max="0.88" step="0.01" value="${escapeHtml(node.treeX)}" aria-label="横向位置"></div>
      <div class="field"><label for="tree-position-preset">位置预设</label><select id="tree-position-preset" data-action="position-preset"><option value="">选择位置预设</option><option value="children-center" ${nodesForTrack().some((item) => UpgradeEditor.requirements(item).some((r) => r.id === node.id)) ? "" : "disabled"}>基于子节点居中</option><option value="row-distribute">同层级平均分配</option><option value="parent-align" ${UpgradeEditor.requirements(node).length ? "" : "disabled"}>对齐前置中心</option><option value="canvas-center">画布居中</option></select></div>`;
  }
  if (!isSkill) {
    html += `<div class="divider"></div><div class="line"><h3 class="grow">等级数值</h3><button class="small-button" data-action="add-upgrade-level" title="增加一级" aria-label="增加一级">+</button><button class="small-button danger-button" data-action="remove-upgrade-level" title="移除末级" aria-label="移除末级" ${node.costs.length <= 1 ? "disabled" : ""}>×</button></div>`;
    html += `<details ${node.costs.length <= 12 ? "open" : ""}><summary>逐级价格 · ${node.costs.length} 级</summary>` + node.costs.map((cost, index) => `<div class="level-row"><span>${index + 1} 级</span><input type="number" step="1" value="${escapeHtml(cost)}" data-action="edit-array" data-array="costs" data-index="${index}" aria-label="${index + 1} 级升级价格"><span>${node.currency === "coins" ? "金币" : "水晶"}</span></div>`).join("");
    html += "</details>";
    html += renderResearchSpell(node);
    html += `<div class="line"><h3 class="grow">升级效果</h3><button class="small-button" data-action="add-effect" aria-label="添加效果" title="添加效果">+</button></div>`;
    html += node.effects.map((effect, index) => abilityForAttribute(effect.attribute) ? "" : `<div class="effect-card"><div class="line"><strong class="grow">效果 ${index + 1}</strong><button class="small-button danger-button" data-action="delete-effect" data-index="${index}" ${node.effects.length === 1 && !node.spell ? "disabled" : ""} aria-label="删除效果">×</button></div><div class="field"><label>属性</label><select data-action="effect-attribute" data-index="${index}" aria-label="效果 ${index + 1} 属性">${options(state.attributes.filter((a) => !abilityForAttribute(a.id)).map((a) => a.id), effect.attribute, Object.fromEntries(state.attributes.map((a) => [a.id, a.name])))}</select></div><div class="field"><label>计算方式</label><select data-action="effect-operation" data-index="${index}" aria-label="效果 ${index + 1} 计算方式">${options(["add", "multiply", "set"], effect.operation, {add: "增加数值", multiply: "乘以倍率", set: "设置基础值"})}</select></div><details ${effect.values.length <= 13 ? "open" : ""}><summary>逐级效果 · ${effect.values.length - 1} 级</summary>${effect.values.map((value, level) => `<div class="effect-value-row"><label>${level === 0 ? "未升级" : `${level} 级`}</label><input type="number" step="any" value="${escapeHtml(value)}" data-action="effect-value" data-index="${index}" data-level="${level}" aria-label="效果 ${index + 1} ${level} 级数值" ${level === 0 && effect.operation !== "set" ? "readonly" : ""}></div>`).join("")}</details></div>`).join("");
    if (node.levelMode === "infinite") {
      html += '<h3>表后效果成长</h3>';
      for (const [index, effect] of node.effects.entries())
        if (!abilityForAttribute(effect.attribute)) html += `<div class="effect-card"><strong>${escapeHtml(state.attributes.find((a) => a.id === effect.attribute)?.name ?? effect.attribute)}</strong>${renderEffectGrowth(node, effect, index)}</div>`;
    }
  }
    html += !isSkill ? renderAbilities(node, true) : "";
  $("#inspector").innerHTML = html + "</div>";
}
function openPreview() {
  previewState.open = true;
  previewState.wave = state.wave;
  previewState.time = 0;
  previewState.playing = true;
  previewState.lastFrame = 0;
  document.body.classList.add("preview-open");
  $(".app-shell").inert = true;
  $("#level-preview").hidden = false;
  rebuildPreviewTimeline();
  renderPreview();
  $("#level-preview [data-action=close-preview]").focus();
  previewState.frame = requestAnimationFrame(previewTick);
}
function closePreview() {
  previewState.open = false;
  previewState.playing = false;
  cancelAnimationFrame(previewState.frame);
  $("#level-preview").hidden = true;
  $("#level-preview").innerHTML = "";
  document.body.classList.remove("preview-open");
  $(".app-shell").inert = false;
  $("[data-action=open-preview]")?.focus();
}
function rebuildPreviewTimeline() {
  const data = state.documents.monsters.data;
  previewState.timeline = PreviewModel.buildWave(currentLevel().waves[previewState.wave], {
    randomize: previewState.randomize,
    baseSpeed: data.baseSpeed,
    monsterSpeeds: monsterSpeeds(currentLevel()),
  });
}
function renderPreview() {
  if (!previewState.open) return;
  const level = currentLevel();
  const wave = level.waves[previewState.wave];
  const timeline = previewState.timeline;
  const groups = wave.groups;
  const count = timeline.events.length;
  $("#level-preview").innerHTML = `<div class="preview-panel">
    <header class="preview-header"><div><p class="eyebrow">CAMPAIGN / ${String(state.level + 1).padStart(2, "0")}</p><h2>${escapeHtml(level.name)}</h2><p class="preview-subtitle">出怪预览 · ${level.waves.length} 波 · 本波 ${count} 只</p></div><button class="preview-close" data-action="close-preview" type="button" title="关闭预览" aria-label="关闭预览">×</button></header>
    <div class="preview-body"><section class="preview-battle"><div class="preview-battle-head"><strong>${escapeHtml(wave.name)}</strong><span id="preview-count">0 / ${count}</span></div>
      <div class="preview-stage" aria-label="12 车道战场示意图"><div class="preview-ground"></div>${Array.from({length: 12}, (_, lane) => `<div class="preview-lane" style="left:${(lane + .5) / 12 * 100}%"><span>${lane + 1}</span></div>`).join("")}
      <div class="preview-spawn-line"></div><div class="preview-wall"><div class="preview-merlons"></div><div class="preview-gate"></div></div>
      ${timeline.events.map((event, index) => `<div class="preview-monster type-${monsterNames[event.type] ? escapeHtml(event.type) : "other"}" data-event-index="${index}" title="${escapeHtml(monsterNames[event.type] || event.type)} · 第 ${event.groupIndex + 1} 组 · ${event.time.toFixed(1)} 秒 · ${event.lane + 1} 车道 · ${event.configuredSpeed > 0 ? `${event.configuredSpeed} px/s` : event.baselineSpeed > 0 ? `${(event.baselineSpeed * event.speedFactor).toFixed(1)} px/s` : `${event.speedFactor.toFixed(2)} 倍个体速度`}" hidden>${escapeHtml((monsterNames[event.type] || event.type).slice(0, 1))}</div>`).join("")}</div>
      <div class="preview-controls"><button class="preview-control" data-action="preview-restart" type="button" title="重新播放" aria-label="重新播放">↺</button><button id="preview-play-button" class="preview-control play" data-action="preview-play" type="button" title="暂停" aria-label="暂停">Ⅱ</button><span id="preview-clock" class="preview-clock">0.0s</span><input id="preview-scrub" type="range" min="0" max="${timeline.duration}" step="0.05" value="${previewState.time}" aria-label="预览时间"><span class="preview-clock">${timeline.duration.toFixed(1)}s</span></div>
    </section><aside class="preview-detail"><div class="preview-detail-head"><span>预览设置</span></div><div class="preview-options"><label class="preview-random"><input id="preview-random" type="checkbox" ${previewState.randomize ? "checked" : ""}> 模拟随机</label><div class="preview-speed" aria-label="播放速度">${[1, 2, 4].map((speed) => `<button data-action="preview-speed" data-speed="${speed}" class="${previewState.speed === speed ? "selected" : ""}" type="button">${speed}×</button>`).join("")}</div></div>
      <div class="preview-detail-head"><span>波次</span><span>${level.waves.length} 波</span></div>
      <div class="preview-wave-list">${level.waves.map((item, index) => `<button data-action="preview-wave" data-index="${index}" class="preview-wave ${index === previewState.wave ? "selected" : ""}" type="button"><span>${String(index + 1).padStart(2, "0")} · ${escapeHtml(item.name)}</span><small>${item.groups.reduce((sum, group) => sum + (group.types?.length || group.count || 0), 0)}</small></button>`).join("")}</div>
      <div class="preview-detail-head group-head"><span>出怪组</span><span>已出 / 总数</span></div><div class="preview-group-list">${groups.map((group, index) => `<div class="preview-group"><div><strong>${String(index + 1).padStart(2, "0")} · ${escapeHtml((group.types || [group.type]).map((type) => monsterNames[type] || type).join(" / "))}</strong><span data-group-index="${index}">0 / ${group.types?.length || group.count || 0}</span></div><small>${formationNames[group.formation || "scatter"]} · 延迟 ${group.delay || 0}s · ${groupSpeedLabel(group)}${group.elite ? ` · ${escapeHtml(ModifierEditor.eliteLabel(group, state.documents.modifiers.data))}` : ""}</small></div>`).join("")}</div>
      <p class="preview-caveat" title="下一波会在场上怪物清零且休整结束后出现；预览使用怪物属性表的默认移速，战斗中的停步和游荡不在此模拟。">${previewState.randomize ? "随机抽样" : "固定示意"} · 波次衔接取决于实战清场</p>
    </aside></div></div>`;
  updatePreviewFrame();
}
function updatePreviewFrame() {
  if (!previewState.open || !previewState.timeline) return;
  const {events, duration} = previewState.timeline;
  const time = Math.min(previewState.time, duration);
  $("#preview-clock").textContent = `${time.toFixed(1)}s`;
  $("#preview-scrub").value = time;
  const button = $("#preview-play-button");
  button.textContent = previewState.playing ? "Ⅱ" : "▶";
  button.title = button.ariaLabel = previewState.playing ? "暂停" : "播放";
  let spawned = 0;
  const perGroup = new Array(currentLevel().waves[previewState.wave].groups.length).fill(0);
  $("#level-preview").querySelectorAll(".preview-monster").forEach((marker) => {
    const event = events[Number(marker.dataset.eventIndex)];
    const age = time - event.time;
    const travel = PreviewModel.travelDuration(event);
    marker.hidden = age < 0 || age > travel;
    if (!marker.hidden) {
      const progress = Math.max(0, age / travel);
      const {startX, startY, targetX, targetY} = PreviewModel.position(event);
      marker.style.left = `${(startX + (targetX - startX) * progress) * 100}%`;
      marker.style.top = `${(startY + (targetY - startY) * progress) * 100}%`;
    }
    if (age >= 0) { spawned++; perGroup[event.groupIndex]++; }
  });
  $("#preview-count").textContent = `${spawned} / ${events.length}`;
  $("#level-preview").querySelectorAll("[data-group-index]").forEach((element) => {
    const index = Number(element.dataset.groupIndex);
    const group = currentLevel().waves[previewState.wave].groups[index];
    element.textContent = `${perGroup[index]} / ${group.types?.length || group.count || 0}`;
  });
}
function previewTick(timestamp) {
  if (!previewState.open || !previewState.playing) return;
  if (previewState.lastFrame) previewState.time += Math.min(.1, (timestamp - previewState.lastFrame) / 1000) * previewState.speed;
  previewState.lastFrame = timestamp;
  if (previewState.time >= previewState.timeline.duration) {
    previewState.time = previewState.timeline.duration;
    previewState.playing = false;
  }
  updatePreviewFrame();
  if (previewState.playing) previewState.frame = requestAnimationFrame(previewTick);
}
function showLoreSample(text) {
  const preview = $("#lore-sample");
  if (preview) preview.textContent = GrowthLore.preview(text) || "不显示题记";
}
function editLore(input) {
  const {scope,field:key} = input.dataset;
  if (scope === "node" && key === "lore") currentNode().lore = input.value;
  else if (scope === "oath-lore") {
    if (!OathEditor.editLore(documentData(),key,input.value)) return false;
    showLoreSample(input.value);
  } else if (scope === "skill-lore" || scope === "buff-lore") {
    if (!GrowthLore.edit(documentData(),scope,key,input.value)) return false;
  } else return false;
  markDirty();
  return true;
}
function setCurrentField(input) {
  if (editLore(input)) return;
  const scope = input.dataset.scope;
  if (scope === "oath-cost") {
    const key = input.dataset.field;
    const error = OathEditor.setValue(documentData().costs,key,input.value);
    if (error) showToast(error,true);
    else {
      markDirty();
      if(isTowerTree() && key.startsWith("improve.") && key.includes(".costs")) {
        if(key.endsWith(".costs")) render();
        else {
          const part=key.split(".")[1];
          $('#inspector [data-field="improve.'+part+'.costs"]').value=documentData().costs.improve[part].costs.join(", ");
        }
      }
      return;
    }
    render(); return;
  }
  if (scope === "oath-tuning") {
    const error = OathWorkbench.editTuning(documentData(),state.oathInfo,input.dataset.field,input.value,showToast);
    if (error) {
      showToast(error,true);
      input.value = input.dataset.field.split(".").reduce((v,key) => v[key],documentData().tuning);
    } else {
      markDirty();
      if (isTowerTree() && input.dataset.field.startsWith("unlockTiers.")) render();
      if (state.mode === "oath" && ["machine","parts"].includes(state.oathTab)) renderOathInspector();
    }
    return;
  }
  if (scope === "oath" || scope === "release") {
    const data = scope === "release" ? documentData().oath : documentData();
    const [key,index] = input.dataset.field.split(".");
    const value = Number(input.value);
    if (!input.value.trim() || !Number.isInteger(value)) {
      showToast("请输入整数",true);
      input.value = index === undefined ? data[key] : data[key][index];
      return;
    }
    if (index === undefined) data[key] = value;
    else data[key][index] = value;
    markDirty();
    if (scope === "release") showReleaseTotals();
    return;
  }
  if (scope === "modifier") {
    const error = ModifierEditor.setValue(documentData(), state.modifierInfo, input.dataset.section, input.dataset.id, input.dataset.field, input.value);
    if (error) showToast(error, true); else markDirty();
    render(); return;
  }
  if (scope === "rating" || scope === "level-rating") {
    const level = scope === "level-rating" ? currentLevel() : null;
    const star = Number(input.dataset.star), index = Number(input.dataset.index);
    const info = state.ratingInfo;
    const conditions = level ? RatingEditor.levelConditions(level, star) : documentData().stars[star - 1]?.conditions;
    const boss = level ? RatingEditor.levelHasBoss(level) : false;
    const field = input.dataset.field;
    const error = field === "name" ? RatingEditor.setName(documentData(), star, input.value, info)
      : field === "mode" ? RatingEditor.setOverrideMode(level, star, input.value, state.documents.ratings.data, info)
      : field === "type" ? RatingEditor.setConditionType(conditions, index, input.value, info, {boss})
      : RatingEditor.setConditionValue(conditions, index, input.value, info);
    if (error) showToast(error, true); else markDirty();
    render(); return;
  }
  if (scope === "codex" || scope === "codex-reward") {
    const monster = documentData().monsters[state.monster];
    const error = scope === "codex" ? CodexEditor.setText(monster, input.dataset.field, input.value, state.codexInfo)
      : CodexEditor.setReward(monster, input.dataset.field, input.value, state.codexInfo);
    if (error) showToast(error, true); else markDirty();
    render(); return;
  }
  if (scope === "group-elite") {
    const group = currentGroup();
    const error = input.dataset.field === "affix" ? (ModifierEditor.setElite(group, input.value), "") : ModifierEditor.setEliteCount(group, input.value);
    if (error) showToast(error, true); else markDirty();
    render(); return;
  }
  if (scope === "level-modifier") {
    const level = currentLevel();
    ModifierEditor.setRule(level, input.value);
    markDirty();
    render(); return;
  }
  if (scope === "level-monster") {
    const level = currentLevel();
    const kind = input.dataset.id;
    const key = input.dataset.field;
    if (input.value.trim() === "") {
      if (level.monsterOverrides?.[kind]) {
        delete level.monsterOverrides[kind][key];
        if (!Object.keys(level.monsterOverrides[kind]).length) delete level.monsterOverrides[kind];
        if (!Object.keys(level.monsterOverrides).length) delete level.monsterOverrides;
      }
    } else {
      level.monsterOverrides ??= {};
      level.monsterOverrides[kind] ??= {};
      level.monsterOverrides[kind][key] = Number(input.value);
    }
    markDirty(); render(); return;
  }
  const target = scope === "chapter" ? currentChapter() : scope === "level" ? currentLevel() : scope === "wave" ? currentWave() :
    scope === "group" ? currentGroup() : scope === "monster-global" ? documentData() :
      scope === "monster" ? documentData().monsters[state.monster] :
        scope === "base-upgrade" ? currentBaseUpgrade() : currentNode();
  if (!target) return;
  let value = input.type === "checkbox" ? input.checked : input.type === "number" || input.type === "range" ? Number(input.value) : input.value;
  if (input.type === "number" && input.value.trim() === "") value = NaN;
  if (scope === "node" && input.dataset.field === "name" && autoIdNodes.has(target) && value !== target.name && value.trim()) {
    const suggestion = UpgradeEditor.suggestId(documentData(), target, value);
    if (suggestion.id) {
      const previousId = target.id;
      UpgradeEditor.renameId(documentData(), target, suggestion.id);
      if (state.baseUpgrade === previousId) state.baseUpgrade = suggestion.id;
      state.node = suggestion.id;
    } else if (suggestion.untranslated) showToast(`名称中的“${suggestion.untranslated}”未收录，请手动填写英文 ID`, true);
    else showToast("名称无法生成有效 ID，请手动填写英文 ID", true);
  }
  if (scope === "node" && input.dataset.field === "id") {
    const previousId = target.id;
    const id = UpgradeEditor.normalizeId(value);
    if (!id) {
      showToast("ID 须以英文字母开头，最多 64 字符，且不能包含中文", true); render(); return;
    }
    if (!UpgradeEditor.renameId(documentData(), target, id)) { showToast(`ID“${id}”已存在`, true); render(); return; }
    autoIdNodes.delete(target);
    if (state.baseUpgrade === previousId) state.baseUpgrade = id;
    state.node = id;
  }
  if (scope === "monster" && ["campaignMaxHp", "attackRange"].includes(input.dataset.field) && input.value.trim() === "") {
    delete target[input.dataset.field];
    markDirty(); render(); return;
  }
  if (scope === "level" && input.dataset.field === "presence" && !value) delete target.presence;
  else if (scope === "base-upgrade") target.effects[0].values[0] = value;
  else if (scope === "node" && input.dataset.field === "levelMode") UpgradeEditor.setLevelMode(target, value);
  else if (scope !== "node" || input.dataset.field !== "id") target[input.dataset.field] = value;
  if (scope === "group" && input.dataset.field === "useConfiguredSpeed" && value && !positive(target.configuredSpeed)) {
    const references = speedReferences(target);
    if (references.length === 1) target.configuredSpeed = references[0].speed;
    else delete target.configuredSpeed;
  }
  if (scope === "group" && input.dataset.field === "formation" && value !== "scatter")
    target.from = "spawn";
  markDirty();
  render();
}
function applyPositionPreset(preset) {
  if (!preset) return;
  const nodes = nodesForTrack();
  const result = TreePosition.plan(nodes, currentNode(), preset);
  if (result.error) { showToast(result.error, true); return; }
  for (const [id, x] of result.updates) nodes.find((node) => node.id === id).treeX = x;
  if (result.updates.length) markDirty();
  render();
}
function swap(array, first, second) {
  if (second < 0 || second >= array.length) return false;
  [array[first], array[second]] = [array[second], array[first]];
  return true;
}
const towerActions = new Set(["order-machine","align-board","add-node","add-child-node","delete-node","add-prerequisite","delete-prerequisite",
  "add-upgrade-level","remove-upgrade-level","add-effect","delete-effect","select-icon","reset-icon","reset-position"]);
function changeTower(action,value,index=0,id=state.node) {
  const data=documentData(),previous=data.tree.find(n=>n.id===id);
  if(action==="delete-node" && !confirm("删除这个扩展节点？已购记录仍按原 ID 保留。")) return;
  if(action==="select-icon" || action==="reset-icon") {
    value={key:"icon",raw:action==="select-icon"?value:""};
    action="field";
  }
  const change=TowerGrowth.change(data,state.oathInfo,id,action,value,index);
  if(change.unchanged) { showToast("当前节点已对齐"); return; }
  if(action==="align-board" && !change.error) showToast("已对齐当前图，层级和左右顺序不变");
  if(change.error) showToast(change.error,true);
  else {
    state.node=change.id;
    if(change.created || (action!=="rename" && autoIdNodes.has(previous))) autoIdNodes.add(currentNode());
    markDirty();
  }
  const scroll=$("#inspector").scrollTop;
  render();
  $("#inspector").scrollTop=change.created || action==="delete-node" || id!==state.node?0:scroll;
  if(change.created) {
    const name=$('#inspector [data-scope="tower"][data-field="name"]');
    name.focus();name.select();
  }
}

function renderTowerGraph(nodes,selected) {
  return OathTree.graph(nodes,selected,state.oathInfo.layout,
    node=>ProgressionIconLibrary.frame(node.frame),
    state.routerReady?TreeRouting.plan:null);
}
function previewTowerPosition(input) {
  const items=nodesForTrack(),selected=items.find(n=>n.id===state.node);
  if(!selected) return;
  selected.treeX=Number(input.value);
  $('#inspector input[type="number"][data-field="treeX"]').value=input.value;
  $(".oath-graph").outerHTML=renderTowerGraph(items,selected);
}
function enableTowerDrag() {
  let moving;
  document.addEventListener("dragstart",event=>{
    const card=event.target.closest(".oath-graph .tree-node");
    if(!card) return;
    moving=card.dataset.id;
    event.dataTransfer.setData("text/plain",moving);
    event.dataTransfer.effectAllowed="move";
  });
  document.addEventListener("dragend",()=>{ moving=null; });
  document.addEventListener("dragover",event=>{
    if(moving && event.target.closest(".oath-graph")) event.preventDefault();
  });
  document.addEventListener("drop",event=>{
    const graph=event.target.closest(".oath-graph");
    if(!moving || !graph || !isTowerTree()) return;
    event.preventDefault();
    const id=moving; moving=null;
    const target=event.target.closest(".tree-node")?.dataset.id;
    if(target) {
      if(target!==id) changeTower("swap",target,0,id);
      return;
    }
    const nodes=nodesForTrack(),selected=nodes.find(n=>n.id===state.node);
    const {height,top,rows,margin}=OathTree.board(nodes,selected,state.oathInfo.layout);
    const box=graph.getBoundingClientRect(),y=top-height*(event.clientY-box.top)/box.height;
    const treeRow=rows.reduce((best,v,k)=>Math.abs(y-v)<Math.abs(y-rows[best])?k:best,0);
    const width=state.oathInfo.layout.width;
    const x=((event.clientX-box.left)/box.width*width-margin)/(width-margin);
    const treeX=Math.round(1000*Math.min(.88,Math.max(.12,x)))/1000;
    changeTower("move",{treeRow,treeX},0,id);
  });
}
enableTowerDrag();


function handleAction(button) {
  const action = button.dataset.action;
  const index = Number(button.dataset.index);
  if(isTowerTree() && (action==="add-part-price" || action==="remove-part-price")) {
    const prices=documentData().costs.improve[state.node.slice(5)].costs;
    if(action==="add-part-price" && prices.length<59) prices.push(prices.at(-1));
    if(action==="remove-part-price" && prices.length>1) prices.pop();
    markDirty();render();return;
  }
  if (isTowerTree() && towerActions.has(action)) { changeTower(action,button.dataset.id,index); return; }
  if (action === "select-chapter") { state.chapter = button.dataset.id; render(); return; }
  if (action === "add-chapter") {
    state.chapter = ChapterEditor.addChapter(documentData(), "chapter-" + crypto.randomUUID()).id;
    markDirty(); render(); return;
  }
  if (action === "delete-chapter") {
    if (!confirm("删除当前空章节？")) return;
    if (!ChapterEditor.removeChapter(documentData(), state.chapter)) return;
    state.chapter = documentData().chapters[0].id;
    markDirty(); render(); return;
  }
  if (action === "chapter-level-up" || action === "chapter-level-down") {
    const selectedId = currentLevel()?.id;
    if (ChapterEditor.reorderLevel(documentData(), button.dataset.id, action.endsWith("up") ? -1 : 1)) {
      state.level = documentData().levels.findIndex(level => level.id === selectedId);
      markDirty();
    }
    render(); return;
  }
  if (action === "enable-generator") {
    currentChapter().generator = GeneratorPanel.newGenerator(Math.floor(Math.random() * 1000000000));
    markDirty(); render(); return;
  }
  if (action === "disable-generator") {
    if (!confirm("移除生成器参数？已有的关卡不会被删除。")) return;
    delete currentChapter().generator;
    markDirty(); render(); return;
  }
  if (action === "generator-preview") { requestGeneration("generate"); return; }
  if (action === "generator-audit") { requestGeneration("audit"); return; }
  if (action === "generator-apply") { applyGeneration(); return; }
  if (action === "open-generated-level") {
    const found = documentData().levels.findIndex(level => level.id === button.dataset.id);
    if (found >= 0) { state.level = found; state.wave = 0; state.group = 0; navigate("levels"); }
    return;
  }
  if (action === "edit-chapter-level") {
    state.level = index; state.wave = 0; state.group = 0; navigate("levels"); return;
  }
  if (action === "open-preview") { openPreview(); return; }
  if (action === "close-preview") { closePreview(); return; }
  if (action === "preview-play" || action === "preview-restart") {
    cancelAnimationFrame(previewState.frame);
    const replay = action === "preview-restart" || (!previewState.playing && previewState.time >= previewState.timeline.duration);
    if (replay) {
      previewState.time = 0;
      if (previewState.randomize) { rebuildPreviewTimeline(); renderPreview(); }
    }
    previewState.playing = action === "preview-restart" || !previewState.playing;
    previewState.lastFrame = 0;
    updatePreviewFrame();
    if (previewState.playing) previewState.frame = requestAnimationFrame(previewTick);
    return;
  }
  if (action === "preview-wave") {
    cancelAnimationFrame(previewState.frame);
    previewState.wave = index; previewState.time = 0; previewState.playing = false;
    rebuildPreviewTimeline();
    renderPreview();
    return;
  }
  if (action === "preview-speed") { previewState.speed = Number(button.dataset.speed); renderPreview(); return; }
  if (action === "select-level") { state.level = index; state.wave = 0; state.group = 0; }
  else if (action === "select-wave") { state.wave = index; state.group = 0; }
  else if (action === "select-group") state.group = index;
  else if (action === "select-track") { navigate("tree", button.dataset.track); return; }
  else if (action === "select-node") {
    state.node = button.dataset.id;
    if (isTowerTree()) {
      render();
      $("#inspector").scrollTop = 0;
      if (matchMedia("(max-width: 850px)").matches) $("#inspector").scrollIntoView();
      else if (button.closest("#sidebar-list")) $(".tree-node.selected")?.scrollIntoView({block:"nearest"});
      else $("#sidebar-list .selected").scrollIntoView({block:"nearest"});
      return;
    }
  }
  else if (action === "select-icon") { currentNode().icon = button.dataset.id; markDirty(); }
  else if (action === "reset-icon") { delete currentNode().icon; markDirty(); }
  else if (action === "oath-tab") { navigate("oath", button.dataset.tab); return; }
  else if (action === "select-balance-category") state.balanceCategory = button.dataset.category;
  else if (action === "select-base-upgrade") state.baseUpgrade = button.dataset.id;
  else if (action === "select-monster") state.monster = button.dataset.id;
  else if (action === "select-modifier") state.modifier = {section: button.dataset.section, id: button.dataset.id};
  else if (action === "add-node" || action === "add-child-node") {
    const result = UpgradeEditor.create(documentData(), state.track, action === "add-child-node" ? currentNode() : null);
    if (result.error) { showToast(result.error, true); return; }
    documentData().upgrades.push(result.node); autoIdNodes.add(result.node); state.node = result.node.id; markDirty();
  } else if (action === "delete-node") {
    const node = currentNode();
    const children = documentData().upgrades.filter((item) => UpgradeEditor.requirements(item).some((r) => r.id === node.id));
    if (children.length) { showToast(`请先移除前置引用：${children.map((item) => item.name).join("、")}`, true); return; }
    if (!confirm(`删除“${node.name}”？`)) return;
    documentData().upgrades.splice(documentData().upgrades.indexOf(node), 1);
    state.node = nodesForTrack()[0]?.id; markDirty();
  } else if (action === "add-prerequisite") {
    const node = currentNode();
    const candidates = prerequisiteCandidates(node).filter((item) => !node.prerequisites.some((r) => r.id === item.id));
    const parent = candidates.find((item) => item.treeRow < node.treeRow) || candidates[0];
    if (!parent) return;
    node.prerequisites.push({id: parent.id, level: 1}); updatePrerequisiteRow(node); markDirty();
  } else if (action === "delete-prerequisite") {
    currentNode().prerequisites.splice(index, 1); updatePrerequisiteRow(currentNode()); markDirty();
  } else if (action === "add-ability" || action === "remove-ability") {
    const upgrade = button.dataset.owner === "node";
    const owner = upgrade ? currentNode() : documentData().monsters[state.monster];
    const id = action === "add-ability" ? $(`#${button.dataset.owner}-ability-picker`).value : button.dataset.id;
    const definition = state.abilityDefinitions.find((d) => d.id === id);
    if (!definition) return;
    if (action === "add-ability") CombatAbilityEditor.mount(owner, definition, upgrade);
    else CombatAbilityEditor.remove(owner, definition, upgrade);
    if (upgrade && owner.levelMode === "infinite") UpgradeEditor.prepareInfinite(owner);
    markDirty();
  } else if (action === "add-effect") {
    currentNode().effects.push({attribute: state.attributes[0].id, operation: "add", values: [0, ...currentNode().costs.map(() => 1)]}); markDirty();
    if (currentNode().levelMode === "infinite") UpgradeEditor.prepareInfinite(currentNode());
  } else if (action === "delete-effect") {
    if (currentNode().effects.length <= 1 && !currentNode().spell) return;
    currentNode().effects.splice(index, 1); markDirty();
  } else if (action === "add-level") {
    ChapterEditor.copyLevel(state.documents.levels.data, state.level, "level-" + crypto.randomUUID());
    state.level += 1;
    state.wave = 0; state.group = 0; markDirty();
  } else if (action === "delete-level") {
    if (state.documents.levels.data.levels.length <= 1 || !confirm("删除当前关卡？")) return;
    state.documents.levels.data.levels.splice(state.level, 1);
    state.level = Math.min(state.level, state.documents.levels.data.levels.length - 1);
    state.wave = 0; state.group = 0; markDirty();
  } else if (action === "add-wave" || action === "copy-wave") {
    const copy = action === "copy-wave" ? clone(currentWave()) : {name: "新波次", restAfter: 3, groups: [{type: "normal", count: 3, interval: 1, delay: 0, from: "spawn", formation: "scatter"}]};
    currentLevel().waves.splice(++state.wave, 0, copy);
    state.group = 0; markDirty();
  } else if (action === "delete-wave") {
    if (currentLevel().waves.length <= 1 || !confirm("删除当前波次？")) return;
    currentLevel().waves.splice(state.wave, 1); state.wave = Math.min(state.wave, currentLevel().waves.length - 1);
    state.group = 0; markDirty();
  } else if (action === "move-wave-up" || action === "move-wave-down") {
    const next = state.wave + (action.endsWith("up") ? -1 : 1);
    if (swap(currentLevel().waves, state.wave, next)) { state.wave = next; markDirty(); }
  } else if (action === "add-group" || action === "copy-group") {
    const copy = action === "copy-group" ? clone(currentGroup()) : {type: "normal", count: 3, interval: 1, delay: 0, from: "spawn", formation: "scatter"};
    currentWave().groups.splice(++state.group, 0, copy); markDirty();
  } else if (action === "delete-group") {
    if (currentWave().groups.length <= 1 || !confirm("删除当前出怪组？")) return;
    currentWave().groups.splice(state.group, 1); state.group = Math.min(state.group, currentWave().groups.length - 1); markDirty();
  } else if (action === "move-group-up" || action === "move-group-down") {
    const next = state.group + (action.endsWith("up") ? -1 : 1);
    if (swap(currentWave().groups, state.group, next)) { state.group = next; markDirty(); }
  } else if (action === "composition-single" && currentGroup().types) {
    const group = currentGroup(); group.type = group.types[0] || "normal"; group.count = group.types.length;
    delete group.types; markDirty();
  } else if (action === "composition-mixed" && !currentGroup().types) {
    const group = currentGroup(); group.types = Array.from({length: group.count}, () => group.type);
    delete group.type; delete group.count; markDirty();
  } else if (action === "add-type") { currentGroup().types.push(monsterTypes()[0] || "normal"); markDirty(); }
  else if (action === "remove-type") {
    if (currentGroup().types.length <= 1) return;
    currentGroup().types.splice(index, 1); markDirty();
  } else if (action === "rating-add" || action === "rating-remove") {
    const level = button.dataset.target === "level" ? currentLevel() : null;
    const star = Number(button.dataset.star);
    const conditions = level ? RatingEditor.levelConditions(level, star) : documentData().stars[star - 1].conditions;
    const error = action === "rating-add"
      ? RatingEditor.addCondition(conditions, state.ratingInfo, {boss: level ? RatingEditor.levelHasBoss(level) : false})
      : RatingEditor.removeCondition(conditions, index);
    if (error) { showToast(error, true); return; }
    markDirty();
  } else if (action === "add-upgrade-level") {
    const node = currentNode(); if (node.costs.length >= 4096) { showToast("逐级表最多配置 4096 级", true); return; } node.costs.push(Math.max(1, (node.costs.at(-1) || 1) * 2));
    for (const effect of node.effects) effect.values.push(effect.values.at(-1));
    if (node.spell) node.spell.levels.push(clone(node.spell.levels.at(-1))); markDirty();
  } else if (action === "remove-upgrade-level") {
    const node = currentNode(); if (node.costs.length <= 1) return;
    node.costs.pop(); for (const effect of node.effects) effect.values.pop();
    if (node.spell) node.spell.levels.pop();
    node.initialLevel = Math.min(node.initialLevel ?? 0, node.costs.length); markDirty();
  } else return;
  render();
  if (action === "add-node" || action === "add-child-node") {
    const nameInput = $("#inspector [data-scope='node'][data-field='name']");
    nameInput.focus();
    nameInput.select();
  }
  if (action === "select-monster" && matchMedia("(max-width: 850px)").matches)
    $(".monster-mobile-portrait").scrollIntoView({behavior: "smooth", block: "start"});
}

document.addEventListener("click", (event) => {
  if (event.target.id === "level-preview") { closePreview(); return; }
  const button = event.target.closest("[data-action]");
  if (button?.dataset.action === "open-tool") { navigate(button.dataset.mode, button.dataset.track); return; }
  if (button && button.tagName === "BUTTON") handleAction(button);
});
document.addEventListener("change", (event) => {
  const input = event.target;
  if (input.id === "preview-random") {
    cancelAnimationFrame(previewState.frame);
    previewState.randomize = input.checked;
    previewState.time = 0; previewState.playing = false; previewState.lastFrame = 0;
    rebuildPreviewTimeline(); renderPreview();
    $("#preview-random").focus();
    return;
  }
  if (input.id === "level-search") { state.search = input.value; renderSidebar(); return; }
  if (input.dataset.action === "select-level-monster") {
    state.levelMonsterById[currentLevel().id] = input.value;
    render(); return;
  }
  if (input.dataset.action === "move-level-chapter") {
    const data = state.documents.levels.data;
    const selectedId = currentLevel()?.id;
    if (ChapterEditor.moveLevel(data, input.dataset.id, input.value)) {
      state.level = data.levels.findIndex(entry => entry.id === selectedId);
      markDirty();
    }
    render(); return;
  }
  if (input.dataset.action === "generator-param") {
    const problem = GeneratorPanel.setParameter(currentChapter().generator,
      {group: input.dataset.group || undefined, key: input.dataset.key}, input.value, state.generatorInfo);
    if (problem) showToast(problem, true); else markDirty();
    render(); return;
  }
  if (input.dataset.action === "generator-theme") {
    const problem = GeneratorPanel.toggleTheme(currentChapter().generator, input.dataset.id, state.generatorInfo);
    if (problem) showToast(problem, true); else markDirty();
    render(); return;
  }
  if (input.dataset.action === "generator-route") { state.route = input.value; state.generation = null; render(); return; }
  if (isTowerTree()) {
    if(input.dataset.scope==="tower") {
      const key=input.dataset.field;
      if(key==="id") changeTower("rename",input.value);
      else changeTower("field",{key,raw:input.value,numeric:["range","number"].includes(input.type),autoId:autoIdNodes.has(currentNode())});
      return;
    }
    if(["position-preset","swap"].includes(input.dataset.action)) {
      if(input.value) changeTower(input.dataset.action,input.value);
      return;
    }
  }
  if (input.dataset.action === "position-preset") { applyPositionPreset(input.value); return; }
  if (input.dataset.action?.startsWith("prerequisite-")) {
    const node = currentNode(), requirement = node.prerequisites[Number(input.dataset.index)];
    if (input.dataset.action === "prerequisite-id") {
      requirement.id = input.value; requirement.level = 1; updatePrerequisiteRow(node);
    } else requirement.level = input.value.trim() === "" ? NaN : Number(input.value);
    markDirty(); render(); return;
  }
  if (input.dataset.scope) { setCurrentField(input); return; }
  if (input.dataset.action === "ability-parameter") {
    documentData().monsters[state.monster].abilities[Number(input.dataset.index)][input.dataset.field] = input.value.trim() === "" ? NaN : Number(input.value);
    markDirty(); render(); return;
  }
  if (input.dataset.action === "type-at") { currentGroup().types[Number(input.dataset.index)] = input.value; markDirty(); render(); return; }
  if (input.dataset.action === "research-spell-type") {
    const node = currentNode();
    if (input.value) node.spell = ResearchSpells.create(input.value, node.costs.length);
    else delete node.spell;
    markDirty(); render(); return;
  }
  if (input.dataset.action === "research-spell-value") {
    currentNode().spell.levels[Number(input.dataset.level)][input.dataset.field] = input.value.trim() === "" ? NaN : Number(input.value);
    markDirty(); return;
  }
  if (input.dataset.action === "research-experience") {
    state.documents.tree.data.experience[input.dataset.field] = Number(input.value); markDirty(); return;
  }
  if (input.dataset.action === "research-enemy-scale") {
    state.documents.tree.data.enemyHealthMultiplier = Number(input.value); markDirty(); return;
  }
  if (input.dataset.action?.startsWith("effect-")) {
    const effect = currentNode().effects[Number(input.dataset.index)];
    if (input.dataset.action === "effect-growth-type") effect.growth = {type: input.value, value: input.value === "linear" ? 0 : 1};
    else if (input.dataset.action === "effect-growth-value") effect.growth.value = input.value.trim() === "" ? NaN : Number(input.value);
    else if (input.dataset.action === "effect-value") effect.values[Number(input.dataset.level)] = input.value.trim() === "" ? NaN : Number(input.value);
    else if (input.dataset.action === "effect-attribute") effect.attribute = input.value;
    else {
      effect.operation = input.value;
      const attribute = state.attributes.find((item) => item.id === effect.attribute);
      effect.values = effect.values.map(() => input.value === "multiply" ? 1 : input.value === "set" ? attribute.baseValue : 0);
    }
    markDirty(); render(); return;
  }
  if (input.dataset.action === "edit-array") {
    currentNode()[input.dataset.array][Number(input.dataset.index)] = Number(input.value);
    markDirty(); render();
  }
});
document.addEventListener("focusin", (event) => {
  if (event.target.dataset?.scope === "oath-lore") showLoreSample(event.target.value);
});
document.addEventListener("input", (event) => {
  if (event.target.dataset?.scope==="tower" && event.target.type==="range") {previewTowerPosition(event.target);return;}
  if (event.target.dataset && editLore(event.target)) return;
  if (event.target.id === "level-search") { state.search = event.target.value; renderSidebar(); $("#level-search").focus(); }
  if (event.target.id === "preview-scrub") { previewState.time = Number(event.target.value); previewState.lastFrame = 0; updatePreviewFrame(); }
});
document.addEventListener("keydown", (event) => {
  if (event.key === "Escape" && previewState.open) closePreview();
  if ((event.metaKey || event.ctrlKey) && event.key.toLowerCase() === "s") {
    event.preventDefault();
    saveFocused();
  }
});
for (const mode of modes)
  $(`#mode-${mode}`).addEventListener("click", () => navigate(mode));
$("#save-button").addEventListener("click", saveCurrent);
$("#open-game-button").addEventListener("click", openGame);
$("#reload-button").addEventListener("click", () => {
  if (Object.values(state.dirty).some(Boolean) && !confirm("放弃未保存的修改并重新载入？")) return;
  // Reload scripts and the shared router too; fetching configs leaves old code in memory.
  for (const kind of Object.keys(state.dirty)) state.dirty[kind] = false;
  location.reload();
});
window.addEventListener("beforeunload", (event) => {
  if (Object.values(state.dirty).some(Boolean)) event.preventDefault();
});
window.addEventListener("hashchange", () => { if (state.documents.tree) applyLocation(); });
window.PlannerApp = {
  hasUnsavedChanges: () => Object.values(state.dirty).some(Boolean),
  navigate,
  save: saveFocused,
};
loadAll().catch((error) => {
  $("#main-content").innerHTML = `<p role="alert">${escapeHtml(error.message)}。请点击右上角重新载入。</p>`;
  showToast(error.message, true);
});
TreeRouting.ready().then(() => {
  state.routerReady = true;
  if (isTowerTree()) renderTree();
  else if (state.mode === "tree") drawTreeConnections();
}).catch(() => showToast("技能连线加载失败，请重新打开配置工具。其他配置仍可使用。", true));

let treeResizeFrame;
new ResizeObserver(() => {
  cancelAnimationFrame(treeResizeFrame);
  treeResizeFrame = requestAnimationFrame(() => { if (state.mode === "tree") drawTreeConnections(); });
}).observe($("#main-content"));
