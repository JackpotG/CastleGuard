const test = require("node:test");
const assert = require("node:assert/strict");
const {execFileSync} = require("node:child_process");
const fs = require("node:fs");
const path = require("node:path");
const ModifierEditor = require("./modifier-editor.js");

// The real description and the real file, so the form is tested against the numbers the game enforces.
const info = JSON.parse(execFileSync("python3", ["-c",
  "import json; from modifier_schema import describe; print(json.dumps(describe()))"],
  {cwd: __dirname, encoding: "utf8"}));
const production = JSON.parse(fs.readFileSync(
  path.join(__dirname, "../../code/axmol/CastleGuard/Content/config/modifiers.json"), "utf8"));
const monsterIds = ["normal", "fast", "ranged", "shield", "bomber", "flyer", "healer", "splitter", "rager",
  "ghost", "summoner", "aegis", "boss"];
const fresh = () => structuredClone(production);
const group = (extra = {}) => ({type: "normal", count: 4, ...extra});

test("the production file passes and every sidebar entry exists in it", () => {
  assert.equal(ModifierEditor.validate(production, info, monsterIds), "");
  for (const {section, id} of ModifierEditor.entries(info))
    assert.ok(section === "global" ? id in production : production[section][id], `${section}.${id}`);
  assert.equal(ModifierEditor.entries(info).length, 4 + 4 + 3 + 1);
});

test("every numeric field edits within its limits and refuses beyond them, leaving the document unchanged", () => {
  for (const [limitPath, limit] of Object.entries(info.limits)) {
    const parts = limitPath.split(".");
    const [section, id, key] = parts.length === 1 ? ["global", "", parts[0]] : parts;
    for (const edge of [limit.min, limit.max]) {
      const data = fresh();
      assert.equal(ModifierEditor.setValue(data, info, section, id, key, String(edge)), "", `${limitPath}=${edge}`);
    }
    const step = limit.integer ? 1 : 0.01;
    for (const bad of [limit.min - step, limit.max + step, "", "abc", ...(limit.integer ? [2.5] : [])]) {
      const data = fresh();
      assert.notEqual(ModifierEditor.setValue(data, info, section, id, key, String(bad)), "", `${limitPath}=${bad}`);
      assert.deepEqual(data, production);
    }
  }
});

test("text cannot be blanked and unknown targets are refused", () => {
  const data = fresh();
  assert.notEqual(ModifierEditor.setValue(data, info, "affixes", "giant", "name", "  "), "");
  assert.equal(ModifierEditor.setValue(data, info, "affixes", "giant", "name", " 庞然 "), "");
  assert.equal(data.affixes.giant.name, "庞然");
  assert.notEqual(ModifierEditor.setValue(data, info, "affixes", "tough", "name", "x"), "");
  assert.notEqual(ModifierEditor.setValue(data, info, "affixes", "giant", "colour", "1"), "");
  assert.deepEqual(production, fresh());
});

test("document validation agrees with the game's rules", () => {
  for (const mutate of [
    (d) => { d.affixes.giant.hpScale = 11; }, (d) => { d.rules.flank.every = 2.5; }, (d) => { d.eliteCoinBonus = -1; },
    (d) => { delete d.affixes.regen; }, (d) => { d.rules.flank.summary = ""; },
    (d) => { d.rules.reinforce.monster = "boss"; }, (d) => { d.rules.reinforce.monster = "dragon"; },
  ]) {
    const data = fresh();
    mutate(data);
    assert.notEqual(ModifierEditor.validate(data, info, monsterIds), "", JSON.stringify(data).slice(0, 80));
  }
});

test("elite spec rules match the game's loader", () => {
  assert.equal(ModifierEditor.groupError(group(), info), "");
  assert.equal(ModifierEditor.groupError(group({elite: {affix: "giant", count: 4}}), info), "");
  assert.equal(ModifierEditor.groupError({types: ["fast", "normal"], elite: {affix: "swift", count: 2}}, info), "");
  for (const bad of [{affix: "giant"}, {count: 1}, {affix: "tough", count: 1}, {affix: "giant", count: 0},
    {affix: "giant", count: 5}, {affix: "giant", count: 1.5}, {affix: "giant", count: 1, extra: 1}, null, "giant"])
    assert.notEqual(ModifierEditor.groupError(group({elite: bad}), info), "", JSON.stringify(bad));
  assert.notEqual(ModifierEditor.groupError({type: "boss", count: 1, elite: {affix: "giant", count: 1}}, info), "");
  assert.notEqual(ModifierEditor.groupError({types: ["normal", "boss"], elite: {affix: "giant", count: 1}}, info), "");
});

test("rule and challenge rules match the game's loader, including commandFirst needing a commander", () => {
  const level = (extra) => ({waves: [{groups: [group({elite: {affix: "command", count: 1}})]}], ...extra});
  assert.equal(ModifierEditor.levelError(level(), info), "");
  for (const rule of info.rules) assert.equal(ModifierEditor.levelError(level({rule}), info), "");
  for (const challenge of [{kind: "spellLimit", target: 0}, {kind: "spellLimit", target: 20}, {kind: "timeLimit", target: 30},
    {kind: "timeLimit", target: 900}, {kind: "commandFirst"}, {kind: "commandFirst", target: 0}])
    assert.equal(ModifierEditor.levelError(level({challenge}), info), "", JSON.stringify(challenge));
  for (const challenge of [{kind: "spellLimit", target: 21}, {kind: "timeLimit", target: 29}, {kind: "timeLimit"},
    {kind: "spellLimit", target: 1.5}, {kind: "commandFirst", target: 1}, {kind: "mystery", target: 1}, {target: 5},
    {kind: "spellLimit", target: 1, extra: 1}])
    assert.notEqual(ModifierEditor.levelError(level({challenge}), info), "", JSON.stringify(challenge));
  assert.notEqual(ModifierEditor.levelError(level({rule: "tornado"}), info), "");
  const withoutCommander = {waves: [{groups: [group()]}], challenge: {kind: "commandFirst"}};
  assert.notEqual(ModifierEditor.levelError(withoutCommander, info), "");
});

test("form edits keep the data valid", () => {
  const target = group();
  ModifierEditor.setElite(target, "giant");
  assert.deepEqual(target.elite, {affix: "giant", count: 1});
  assert.equal(ModifierEditor.setEliteCount(target, "3"), "");
  ModifierEditor.setElite(target, "swift");  // changing the affix keeps the count
  assert.deepEqual(target.elite, {affix: "swift", count: 3});
  for (const bad of ["0", "5", "1.5", ""]) assert.notEqual(ModifierEditor.setEliteCount(target, bad), "", bad);
  assert.equal(target.elite.count, 3);
  target.count = 2;  // shrinking the group is the form's problem to repair; setElite clamps when the affix is touched again
  ModifierEditor.setElite(target, "regen");
  assert.equal(target.elite.count, 2);
  ModifierEditor.setElite(target, "");
  assert.equal("elite" in target, false);
  assert.notEqual(ModifierEditor.setEliteCount(target, "1"), "");

  const level = {waves: [{groups: [group({elite: {affix: "command", count: 1}})]}]};
  ModifierEditor.setRule(level, "flank");
  assert.equal(level.rule, "flank");
  ModifierEditor.setRule(level, "");
  assert.equal("rule" in level, false);
  ModifierEditor.setChallengeKind(level, "timeLimit", info);
  assert.deepEqual(level.challenge, {kind: "timeLimit", target: 30});
  assert.equal(ModifierEditor.setChallengeTarget(level, "120", info), "");
  ModifierEditor.setChallengeKind(level, "spellLimit", info);  // switching keeps the number inside the new range
  assert.deepEqual(level.challenge, {kind: "spellLimit", target: 20});
  for (const bad of ["21", "-1", "2.5", ""]) assert.notEqual(ModifierEditor.setChallengeTarget(level, bad, info), "", bad);
  ModifierEditor.setChallengeKind(level, "commandFirst", info);
  assert.deepEqual(level.challenge, {kind: "commandFirst"});
  assert.notEqual(ModifierEditor.setChallengeTarget(level, "1", info), "");
  assert.equal(ModifierEditor.levelError(level, info), "");
  ModifierEditor.setChallengeKind(level, "", info);
  assert.equal("challenge" in level, false);
});

test("labels read the names and summaries from modifiers.json", () => {
  assert.equal(ModifierEditor.eliteLabel(group({elite: {affix: "giant", count: 2}}), production), "巨化 ×2");
  assert.equal(ModifierEditor.eliteLabel(group(), production), "");
  assert.deepEqual(ModifierEditor.names(production, "rules"),
    {flank: "双翼夹击", manaSurge: "魔力涌动", headwind: "逆风弹道", reinforce: "精英增援"});
  assert.equal(ModifierEditor.levelSummary({rule: "flank", challenge: {kind: "timeLimit", target: 120}}, production),
    "双翼夹击 · 在 120 秒内通关");
  assert.equal(ModifierEditor.levelSummary({}, production), "");
});
