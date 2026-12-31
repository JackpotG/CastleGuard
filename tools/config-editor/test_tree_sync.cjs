// Boot the actual planner without a window, HTTP listener or WASM compiler.
const test = require("node:test");
const assert = require("node:assert/strict");
const {execFileSync} = require("node:child_process");
const {readFileSync} = require("node:fs");
const path = require("node:path");
const vm = require("node:vm");

const game = "../../code/axmol/CastleGuard";
const read = name => readFileSync(path.join(__dirname, name), "utf8");
const source = file => read(`${game}/Source/${file}`).replace(/\/\/.*|\/\*[\s\S]*?\*\//g, "");
const python = process.env.CG_PYTHON || (process.platform === "win32" ? "python" : "python3");
const {routes, scripts, schema, frames, codex} = JSON.parse(execFileSync(python, ["-c", `
import json
from server import CONFIG_PATHS, STATIC_FILES, describe_codex, describe_oath, icon_frames
print(json.dumps(dict(routes={k: str(v) for k, v in CONFIG_PATHS.items()},
                      scripts=list(STATIC_FILES), schema=describe_oath(), frames=icon_frames(), codex=describe_codex())))
`], {cwd: __dirname, encoding: "utf8"}));

function startPlanner(oath) {
  const elements = new Map(), writes = [];
  const element = () => ({
    classList: {toggle() {}}, addEventListener() {}, innerHTML: "",
    append(child) { this.innerHTML += child.innerHTML; },
    insertAdjacentHTML(_, html) { this.innerHTML += html; },
  });
  const querySelector = id => {
    if (id === ".tree-graph") return null;
    if (!elements.has(id)) elements.set(id, element());
    return elements.get(id);
  };
  const documents = Object.fromEntries(Object.entries(routes).map(([kind, file]) =>
    [kind, {data: JSON.parse(read("../../" + file))}]));
  if (oath) documents.oath.data = structuredClone(oath);
  const responses = {...documents, "oath/schema": schema,
    attributes: {data: JSON.parse(read(`${game}/Content/config/upgrade-attributes.json`))},
    icons: {data: JSON.parse(read(`${game}/Content/config/progression-icons.json`)), frames},
    "campaign/generator": {}, "modifiers/schema": {}, "codex/schema": codex};
  const context = vm.createContext({
    document: {body: {dataset: {}}, createElement: element, querySelector, querySelectorAll: () => [], addEventListener() {}},
    window: {addEventListener() {}}, location: {hash: "#tree/bow"}, ResizeObserver: class {observe() {}},
    createTreeConnectionRouter: () => new Promise(() => {}), structuredClone, setTimeout() {}, clearTimeout() {},
    async fetch(url, options) {
      const kind = url.slice("/api/".length);
      if (options?.method === "PUT") writes.push({kind, data: JSON.parse(options.body).data});
      return {ok: Object.hasOwn(responses, kind), json: async () => responses[kind]};
    },
  });
  for (const [, url] of read("index.html").matchAll(/<script src="(\/[^"]+)"/g)) {
    if (url === "/tree-router-runtime.js") continue;
    assert.ok(scripts.includes(url), `工作台未提供 ${url}`);
    vm.runInContext(read(url.slice(1)), context, {filename: url});
  }
  return {html: id => querySelector("#" + id).innerHTML, writes, ...vm.runInContext(
    "({state, navigate, renderTree, setCurrentField, saveCurrent, validateDraft, usesResearchTree, OathEditor, TowerGrowth})", context)};
}

function gameTracks() {
  const body = source("Progression/ProgressionTypes.h").match(/enum class UpgradeTrack[^{]*\{([^}]*)\}/);
  assert.ok(body, "请核对游戏技能树枚举与工作台入口");
  return body[1].split(",").map(s => s.split("=")[0].trim())
    .filter(name => name && name !== "None").map(name => name.toLowerCase());
}

function gameKeys(name) {
  const keys = source("Oath/OathCosts.h").match(new RegExp(name + "\\s*\\{([^}]*)\\}"));
  assert.ok(keys, `请核对游戏 ${name} 与工作台各分支`);
  return Array.from(keys[1].matchAll(/"([^"]+)"/g), m => m[1]);
}

test("游戏每棵技能树都能从工作台进入、选中全部节点、编辑位置和图标并保存至原表", async () => {
  const app = startPlanner();
  await new Promise(setImmediate); // Let loadAll finish reading the local fixtures.
  const {state, html, writes} = app;
  for (const kind of Object.keys(routes)) assert.ok(state.documents[kind], `工作台未载入 ${kind}，${html("main-content").slice(0,180)}`);
  const tree = state.documents.tree.data, oath = state.documents.oath.data;
  assert.deepEqual(Object.keys(app.OathEditor.parts), gameKeys("PART_KEYS"));
  assert.deepEqual(Object.keys(app.OathEditor.branches), gameKeys("BRANCH_KEYS"));
  const tracks = new Set([...gameTracks(), ...tree.upgrades.map(n => n.track || "defense")]);
  const boards = [...tracks].map(track => [track, "tree", tree.upgrades.filter(n => (n.track || "defense") === track)]);
  if (!app.usesResearchTree()) boards.push(["spells", "tree", tree.skills]);
  boards.push(["oath", "oath", oath.tree.filter(n => app.TowerGrowth.group(n) === "machine")],
              ["miracles", "oath", oath.tree.filter(n => app.TowerGrowth.group(n) !== "machine")]);
  for (const [track, kind, nodes] of boards) {
    assert.ok(html("sidebar-head").includes(`data-track="${track}"`), `工作台缺少技能树入口 ${track}`);
    app.navigate("tree", track, false);
    assert.equal(state.track, track);
    assert.ok(nodes.length, `游戏分支 ${track} 尚无对应配表节点`);
    for (const node of nodes) {
      state.node = node.id;
      app.renderTree();
      const label = track + "/" + node.id;
      assert.equal(state.node, node.id, label);
      for (const region of ["sidebar-list", "main-content"])
        assert.ok(html(region).includes(`data-action="select-node" data-id="${node.id}"`), label + " 缺少节点 " + region);
      const controls = ['data-field="treeX" type="number"', 'data-field="treeX" type="range"',
                        'data-action="position-preset"', 'data-action="select-icon"'];
      if (kind !== "oath" || !app.TowerGrowth.isRoot(node)) controls.push('data-field="treeRow" type="number"');
      if (track === "miracles" && !node.track) {
        const dispatch = app.TowerGrowth.group(node) === "return";
        controls.push(dispatch ? 'data-tab="rules"' : 'data-tab="miracles"');
        assert.equal(html("inspector").includes('data-field="returnNodeMinutes"'), dispatch, label);
      }
      for (const control of controls) assert.ok(html("inspector").includes(control), label + " 缺少 " + control);
    }
    assert.equal(app.validateDraft().join("，"), "");
    await app.saveCurrent();
    const saved = writes.pop();
    assert.equal(saved?.kind, kind, track + " 保存目标");
    assert.deepEqual(saved.data, JSON.parse(JSON.stringify(state.documents[kind].data)));
  }
});

test("归途沿用旧钟楼表，在技能树编辑、保存后可从出征与离线重载", async () => {
  const old = JSON.parse(read("../../" + routes.oath));
  delete old.returnNodeMinutes;
  delete old.tuning;
  delete old.tree;
  const app = startPlanner(old);
  await new Promise(setImmediate);
  app.navigate("tree", "miracles", false);
  assert.match(app.html("main-content"), /神迹与归途/);
  assert.equal(app.state.documents.oath.data.returnNodeMinutes, 0);
  const set = (node, scope, field, value) => {
    app.state.node = "miracle.return." + node;
    app.renderTree();
    assert.ok(app.html("inspector").includes(`data-scope="${scope}" data-field="${field}"`), field);
    app.setCurrentField({dataset: {scope, field}, value: String(value)});
  };
  set(0, "oath-cost", "offer.costs.3", 23);
  set(0, "oath-tuning", "lampDivisor", 7);
  set(1, "oath-tuning", "escortDivisor", 9);
  set(2, "oath", "protectedCoins", 337);
  set(3, "oath", "returnNodeMinutes", 18);
  set(3, "oath-cost", "learn.return.costs.3", 31);
  await app.saveCurrent();
  assert.deepEqual(app.writes.map(write => write.kind), ["oath"]);
  const restored = startPlanner(app.writes[0].data);
  await new Promise(setImmediate);
  restored.navigate("oath", "rules", false);
  const data = restored.state.documents.oath.data;
  assert.equal(data.costs.offer.costs[3], 23);
  assert.equal(data.costs.learn.return.costs[3], 31);
  assert.equal(data.protectedCoins, 337);
  assert.equal(data.returnNodeMinutes, 18);
  assert.equal(data.tuning.lampDivisor, 7);
  assert.equal(data.tuning.escortDivisor, 9);
  assert.match(restored.html("main-content"), /data-field="protectedCoins"[^>]*value="337"/);
  assert.match(restored.html("inspector"), /万灯归城[^]*派遣战报[^]*在途金币[^]*继续出征/);
  restored.navigate("oath", "miracles", false);
  assert.doesNotMatch(restored.html("main-content"), /归途|lampDivisor|escortDivisor|protectedCoins|returnNodeMinutes/);
});

// Cover the raw document before normalization can discard new columns. The replica
// notes and evidence are read-only metadata. Legacy fields are migrated on load.
function check(object, allowed, location) {
  const keys = new Set(allowed.split(" "));
  for (const key of Object.keys(object ?? {}))
    assert.ok(keys.has(key), `工作台未核对技能树字段 ${location}.${key}`);
}

function checkFields(data) {
  check(data, "replicaVersion replicaNotes upgrades skills experience enemyHealthMultiplier runBuffLore", "upgrades.json");
  check(data.runBuffLore, Object.keys(require("./growth-lore.js").buffs).join(" "), "runBuffLore");
  check(data.experience, "perKill clearBonus levelStep", "experience");
  const common = "id name description lore lockedDescription icon treeRow treeX prerequisites requires requiredLevel";
  const spellFields = Object.keys(require("./research-spells.js").fields).join(" ");
  for (const [table, keys] of [
    ["upgrades", "track costs currency costIncrement initialLevel levelMode effects spell abilities values evidence"],
    ["skills", "defaultUnlocked unlockCost unlockStage"],
  ]) {
    for (const n of data[table]) {
      check(n, common + " " + keys, n.id);
      for (const p of n.prerequisites ?? []) check(p, "id level", n.id + ".prerequisites");
      for (const a of n.abilities ?? []) check(a, "id", n.id + ".abilities");
      for (const e of n.effects ?? []) {
        check(e, "attribute operation values growth", n.id + ".effects");
        check(e.growth, "type value", n.id + ".effects.growth");
      }
      check(n.spell, "id levels", n.id + ".spell");
      for (const level of n.spell?.levels ?? []) check(level, spellFields, n.id + ".spell.levels");
    }
  }
}

test("新配表字段须核对编辑和保存，包含新增嵌套效果", () => {
  const data = JSON.parse(read("../../" + routes.tree));
  checkFields(data);
  assert.throws(() => checkFields({...data, newTree: []}), /newTree/);
  assert.throws(() => checkFields({...data, upgrades: [{id: "test", effects: [{newTrigger: 1}]}]}), /test.effects.newTrigger/);
});

test("属性、挂载能力与图标目录新增字段也须核对工作台", () => {
  const attrs = JSON.parse(read(`${game}/Content/config/upgrade-attributes.json`));
  check(attrs, "attributes abilities", "upgrade-attributes.json");
  for (const attr of attrs.attributes) check(attr, "id name baseValue minimum maximum", attr.id);
  for (const ability of attrs.abilities) {
    check(ability, "id name description parameters", ability.id);
    for (const p of ability.parameters)
      check(p, "key name attribute minimum maximum defaultValue", ability.id + "." + p.key);
  }
  const library = JSON.parse(read(`${game}/Content/config/progression-icons.json`));
  check(library, "version icons", "progression-icons.json");
  for (const icon of library.icons) check(icon, "id name group aliases color highlight shapes reference", icon.id);
});
