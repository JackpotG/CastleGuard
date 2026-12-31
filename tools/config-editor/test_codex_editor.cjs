const test = require("node:test");
const assert = require("node:assert/strict");
const {execFileSync} = require("node:child_process");
const fs = require("node:fs");
const path = require("node:path");
const CodexEditor = require("./codex-editor.js");

// 真实的说明和真实的配表：表单按游戏实际执行的上限测试。
const python = process.env.CG_PYTHON || (process.platform === "win32" ? "python" : "python3");
const info = JSON.parse(execFileSync(python, ["-c",
  "import json; from codex_schema import describe; print(json.dumps(describe()))"],
  {cwd: __dirname, encoding: "utf8"}));
const production = JSON.parse(fs.readFileSync(
  path.join(__dirname, "../../code/axmol/CastleGuard/Content/config/monsters.json"), "utf8")).monsters;
const fresh = () => structuredClone(production);

test("the production table passes, every monster is named, and rewards are all zero for now", () => {
  assert.equal(CodexEditor.validate(production, info), "");
  assert.equal(Object.keys(production).length, 14);
  const names = CodexEditor.names(production);
  for (const [id, name] of Object.entries(names)) assert.ok(name && name !== id, id);
  assert.equal(names.buckler, "持盾兵");
  assert.equal(names.boss, "雾冠领主");
  for (const monster of Object.values(production)) assert.deepEqual(CodexEditor.reward(monster), {coins: 0, crystals: 0});
});

test("an old table without codex still validates and falls back to the id for names", () => {
  const old = fresh();
  for (const monster of Object.values(old)) delete monster.codex;
  assert.equal(CodexEditor.validate(old, info), "");
  assert.equal(CodexEditor.names(old).ghost, "ghost");
  assert.deepEqual(CodexEditor.reward(old.ghost), {coins: 0, crystals: 0});
});

test("text edits accept the character limit and refuse beyond it, leaving the document untouched", () => {
  for (const field of info.textFields) {
    const limit = field === "name" ? info.nameLimit : info.lineLimit;
    const data = fresh();
    assert.equal(CodexEditor.setText(data.normal, field, "字".repeat(limit), info), "", field);
    assert.equal(data.normal.codex[field].length, limit);
    for (const bad of ["", "字".repeat(limit + 1), " 字", "字 ", "第一行\n第二行"]) {
      const before = fresh();
      assert.notEqual(CodexEditor.setText(before.normal, field, bad, info), "", `${field}=${JSON.stringify(bad)}`);
      assert.deepEqual(before, production);
    }
  }
  assert.notEqual(CodexEditor.setText(fresh().normal, "title", "x", info), "");
});

test("reward edits accept the edges and refuse the rest", () => {
  for (const field of info.rewardFields) {
    for (const good of [0, 1, info.rewardLimit]) {
      const data = fresh();
      assert.equal(CodexEditor.setReward(data.ghost, field, String(good), info), "");
      assert.equal(CodexEditor.reward(data.ghost)[field], good);
    }
    for (const bad of ["", "abc", "-1", String(info.rewardLimit + 1), "1.5"]) {
      const data = fresh();
      assert.notEqual(CodexEditor.setReward(data.ghost, field, bad, info), "", `${field}=${bad}`);
      assert.deepEqual(data, production);
    }
  }
});

test("editing text on an old monster builds a codex that stays invalid until it is complete", () => {
  const old = fresh();
  delete old.fast.codex;
  assert.equal(CodexEditor.setText(old.fast, "name", "疾行者", info), "");
  assert.notEqual(CodexEditor.validate(old, info), "");
  assert.equal(CodexEditor.setText(old.fast, "tactic", "先拦它。", info), "");
  assert.equal(CodexEditor.setText(old.fast, "note", "一阵风。", info), "");
  assert.equal(CodexEditor.validate(old, info), "");
});

test("the document check mirrors the server and names the monster it found a fault in", () => {
  const data = fresh();
  data.ghost.codex.note = "";
  assert.match(CodexEditor.validate(data, info, (id) => CodexEditor.names(data)[id]), /幽灵怪/);
  const extra = fresh();
  extra.normal.codex.title = "x";
  assert.notEqual(CodexEditor.validate(extra, info), "");
  const badReward = fresh();
  badReward.normal.codex.reward.coins = -1;
  assert.notEqual(CodexEditor.validate(badReward, info), "");
  const partial = fresh();
  delete partial.normal.codex.reward.crystals;
  assert.notEqual(CodexEditor.validate(partial, info), "");
});

test("the preview shows the same three states as the game book", () => {
  const [unseen, seen, collected] = CodexEditor.states(production.buckler);
  assert.deepEqual([unseen.key, seen.key, collected.key], ["unseen", "seen", "collected"]);
  assert.equal(unseen.portrait, false);
  assert.equal(unseen.name + unseen.tactic + unseen.note, "");
  assert.equal(seen.portrait, true);
  assert.equal(seen.name, "？？？");
  assert.equal(seen.tactic, "？");
  assert.equal(seen.note, "？");
  for (const text of [production.buckler.codex.name, production.buckler.codex.tactic, production.buckler.codex.note])
    assert.ok(![seen.name, seen.tactic, seen.note].some((shown) => shown.includes(text)));
  assert.equal(collected.name, production.buckler.codex.name);
  assert.equal(collected.tactic, production.buckler.codex.tactic);
  assert.equal(collected.note, production.buckler.codex.note);
});
