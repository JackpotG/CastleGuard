const test = require("node:test");
const assert = require("node:assert/strict");
const {execFileSync} = require("node:child_process");
const fs = require("node:fs");
const path = require("node:path");
const RatingEditor = require("./rating-editor.js");

// 真实的说明和真实的配表：表单按游戏实际执行的上限测试。
const python = process.env.CG_PYTHON || (process.platform === "win32" ? "python" : "python3");
const info = JSON.parse(execFileSync(python, ["-c",
  "import json; from rating_schema import describe; print(json.dumps(describe()))"],
  {cwd: __dirname, encoding: "utf8"}));
const config = path.join(__dirname, "../../code/axmol/CastleGuard/Content/config");
const production = JSON.parse(fs.readFileSync(path.join(config, "ratings.json"), "utf8"));
const levels = JSON.parse(fs.readFileSync(path.join(config, "waves.json"), "utf8")).levels;
const fresh = () => structuredClone(production);
const wall = (value) => ({type: "wallAtLeast", value});
const plain = (rating) => ({id: "p", waves: [{groups: [{type: "normal", count: 2}]}], ...(rating ? {rating} : {})});
const bossy = (rating) => ({id: "b", waves: [{groups: [{type: "normal", count: 2}, {types: ["normal", "boss"], count: 2}]}], ...(rating ? {rating} : {})});

test("the production ratings and every production level pass", () => {
  assert.equal(RatingEditor.validate(production, info), "");
  for (const level of levels) assert.equal(RatingEditor.validateLevel(level, info), "", level.id);
  assert.equal(production.stars.length, info.starCount);
  assert.ok(levels.some(RatingEditor.levelHasBoss));
});

test("the document check mirrors the server rules", () => {
  const bad = (mutate) => { const data = fresh(); mutate(data); return RatingEditor.validate(data, info); };
  assert.notEqual(bad((d) => d.stars.pop()), "");
  assert.notEqual(bad((d) => d.stars.push(structuredClone(d.stars[2]))), "");
  assert.notEqual(bad((d) => { d.extra = 1; }), "");
  assert.notEqual(bad((d) => { d._comment = 3; }), "");
  assert.notEqual(bad((d) => { d.stars[1].extra = 1; }), "");
  assert.notEqual(bad((d) => { d.stars[0].conditions = [wall(60)]; }), "");
  assert.notEqual(bad((d) => { d.stars[0].conditions = [{type: "clear"}, wall(60)]; }), "");
  assert.notEqual(bad((d) => { d.stars[0].conditions = [{type: "clear", value: 1}]; }), "");
  assert.notEqual(bad((d) => { d.stars[1].conditions = []; }), "");
  assert.notEqual(bad((d) => { d.stars[1].conditions = [{type: "clear"}]; }), "");
  assert.notEqual(bad((d) => { d.stars[1].conditions = [wall(50), wall(60)]; }), "");
  assert.notEqual(bad((d) => { d.stars[1].conditions = [{type: "wallAtLeast"}]; }), "");
  assert.notEqual(bad((d) => { d.stars[1].conditions = [{type: "nonsense", value: 1}]; }), "");
  const data = fresh();
  delete data._comment;
  assert.equal(RatingEditor.validate(data, info), "");
});

test("name and value edges match the limits from the server", () => {
  for (const good of ["守", "字".repeat(info.nameLimit)]) {
    const data = fresh();
    assert.equal(RatingEditor.setName(data, 2, good, info), "");
    assert.equal(data.stars[1].name, good);
  }
  for (const bad of ["", "字".repeat(info.nameLimit + 1), " 稳", "稳 ", "稳\n固"]) {
    const data = fresh();
    assert.notEqual(RatingEditor.setName(data, 2, bad, info), "", JSON.stringify(bad));
    assert.deepEqual(data, production);
  }
  assert.notEqual(RatingEditor.setName(fresh(), 4, "x", info), "");
  for (const [type, {min, max}] of Object.entries(info.limits)) {
    for (const good of [min, max]) {
      const conditions = [{type, value: min === good ? max : min}];
      assert.equal(RatingEditor.setConditionValue(conditions, 0, String(good), info), "", `${type}=${good}`);
      assert.equal(conditions[0].value, good);
    }
    for (const bad of ["", "abc", String(min - 1), String(max + 1), "1.5"]) {
      const conditions = [{type, value: min}];
      assert.notEqual(RatingEditor.setConditionValue(conditions, 0, bad, info), "", `${type}=${bad}`);
      assert.deepEqual(conditions, [{type, value: min}]);
    }
  }
  assert.notEqual(RatingEditor.setConditionValue([{type: "clear"}], 0, "1", info), "");
});

test("the global editor never offers the boss condition and refuses it", () => {
  const conditions = [wall(60)];
  assert.deepEqual(RatingEditor.selectableTypes(info, conditions, 0), ["wallAtLeast", "leaksAtMost"]);
  assert.deepEqual(RatingEditor.selectableTypes(info, conditions, 0, {boss: true}), ["wallAtLeast", "leaksAtMost", "bossVolleysAtMost"]);
  assert.notEqual(RatingEditor.setConditionType(conditions, 0, "bossVolleysAtMost", info), "");
  assert.deepEqual(conditions, [wall(60)]);
  while (!RatingEditor.addCondition(conditions, info));  // fills the global list
  assert.ok(conditions.every((condition) => condition.type !== "bossVolleysAtMost"));
  assert.deepEqual(conditions.map((condition) => condition.type), ["wallAtLeast", "leaksAtMost"]);
  const data = fresh();
  data.stars[2].conditions = [wall(100), {type: "bossVolleysAtMost", value: 0}];
  assert.match(RatingEditor.validate(data, info), /首领/);
});

test("type changes give a sensible starting value, and duplicates are refused", () => {
  const conditions = [wall(60), {type: "leaksAtMost", value: 3}];
  assert.notEqual(RatingEditor.setConditionType(conditions, 0, "leaksAtMost", info), "");
  assert.notEqual(RatingEditor.setConditionType(conditions, 0, "clear", info), "");
  assert.notEqual(RatingEditor.setConditionType(conditions, 5, "wallAtLeast", info), "");
  const one = [wall(60)];
  assert.equal(RatingEditor.setConditionType(one, 0, "leaksAtMost", info), "");
  assert.deepEqual(one, [{type: "leaksAtMost", value: 0}]);
  assert.equal(RatingEditor.setConditionType(one, 0, "wallAtLeast", info), "");
  assert.deepEqual(one, [wall(60)]);
  assert.equal(RatingEditor.setConditionType(one, 0, "bossVolleysAtMost", info, {boss: true}), "");
  assert.deepEqual(one, [{type: "bossVolleysAtMost", value: 0}]);
});

test("conditions can be added and removed but never emptied or past the limit", () => {
  const conditions = [wall(60)];
  assert.equal(RatingEditor.addCondition(conditions, info), "");
  assert.deepEqual(conditions.map((condition) => condition.type), ["wallAtLeast", "leaksAtMost"]);
  assert.notEqual(RatingEditor.addCondition(conditions, info), "");
  assert.equal(RatingEditor.removeCondition(conditions, 0), "");
  assert.notEqual(RatingEditor.removeCondition(conditions, 0), "");
  assert.notEqual(RatingEditor.removeCondition(conditions, 3), "");
  assert.deepEqual(conditions.map((condition) => condition.type), ["leaksAtMost"]);
  const limited = {...info, conditionLimit: 1};
  assert.notEqual(RatingEditor.addCondition([wall(60)], limited), "");
});

test("a level override starts from the global conditions and cleans up after itself", () => {
  const data = fresh();
  const level = plain();
  assert.equal(RatingEditor.overrideMode(level, 3), "default");
  assert.equal(RatingEditor.setOverrideMode(level, 3, "custom", data, info), "");
  assert.equal(RatingEditor.overrideMode(level, 3), "custom");
  assert.deepEqual(level.rating["3"].conditions, data.stars[2].conditions);
  level.rating["3"].conditions[0].value = 90;
  assert.equal(data.stars[2].conditions[0].value, 100, "the global table is not edited through the level");
  assert.equal(RatingEditor.setOverrideMode(level, 3, "custom", data, info), "");
  assert.equal(level.rating["3"].conditions[0].value, 90, "choosing custom again keeps the edit");
  assert.equal(RatingEditor.setOverrideMode(level, 2, "off", data, info), "");
  assert.deepEqual(level.rating["2"], {off: true});
  assert.equal(RatingEditor.validateLevel(level, info), "");
  assert.equal(RatingEditor.setOverrideMode(level, 3, "default", data, info), "");
  assert.deepEqual(Object.keys(level.rating), ["2"]);
  assert.equal(RatingEditor.setOverrideMode(level, 2, "default", data, info), "");
  assert.equal("rating" in level, false, "an empty rating object is dropped");
  assert.equal(RatingEditor.setOverrideMode(level, 2, "default", data, info), "", "default on a clean level is a no-op");
  assert.equal("rating" in level, false);
  assert.notEqual(RatingEditor.setOverrideMode(level, 1, "off", data, info), "");
  assert.notEqual(RatingEditor.setOverrideMode(level, 4, "off", data, info), "");
  assert.notEqual(RatingEditor.setOverrideMode(level, 2, "maybe", data, info), "");
  assert.equal("rating" in level, false);
});

test("switching from off to custom brings the global conditions back", () => {
  const data = fresh();
  const level = plain({"3": {off: true}});
  assert.equal(RatingEditor.setOverrideMode(level, 3, "custom", data, info), "");
  assert.deepEqual(level.rating["3"], {conditions: data.stars[2].conditions});
});

test("the boss condition is only legal on a level with a boss group", () => {
  const boss = {type: "bossVolleysAtMost", value: 0};
  assert.equal(RatingEditor.validateLevel(bossy({"3": {conditions: [wall(100), boss]}}), info), "");
  assert.match(RatingEditor.validateLevel(plain({"3": {conditions: [wall(100), boss]}}), info), /首领/);
  assert.equal(RatingEditor.levelHasBoss(plain()), false);
  assert.equal(RatingEditor.levelHasBoss(bossy()), true);
  const conditions = [wall(100)];
  assert.notEqual(RatingEditor.setConditionType(conditions, 0, "bossVolleysAtMost", info, {boss: RatingEditor.levelHasBoss(plain())}), "");
  assert.equal(RatingEditor.setConditionType(conditions, 0, "bossVolleysAtMost", info, {boss: RatingEditor.levelHasBoss(bossy())}), "");
});

test("level documents mirror the server on odd shapes", () => {
  for (const rating of [[], "x", 3, {"1": {off: true}}, {"4": {off: true}}, {"2": {}}, {"2": {off: false}},
    {"2": {off: true, conditions: [wall(50)]}}, {"2": {conditions: []}}, {"2": "off"}, {"2": {conditions: [{type: "clear"}]}}])
    assert.notEqual(RatingEditor.validateLevel({...plain(), rating}, info), "", JSON.stringify(rating));
  assert.equal(RatingEditor.validateLevel(plain({}), info), "");
  assert.notEqual(RatingEditor.validateLevel({...plain(), rating: null}, info), "");
});

test("the effective plan shows what each star will use on a level", () => {
  const data = fresh();
  const level = plain({"2": {off: true}, "3": {conditions: [wall(80)]}});
  const [first, second, third] = RatingEditor.effectivePlan(data, level);
  assert.equal(first.mode, "default");
  assert.equal(first.name, "通关");
  assert.equal(second.offered, false);
  assert.equal(second.mode, "off");
  assert.deepEqual(third.conditions, [wall(80)]);
  assert.equal(third.mode, "custom");
  const plan = RatingEditor.effectivePlan(data, plain());
  assert.deepEqual(plan.map((star) => star.mode), ["default", "default", "default"]);
  assert.deepEqual(plan[2].conditions, data.stars[2].conditions);
  assert.ok(plan.every((star) => star.offered));
});

test("condition wording is short and readable", () => {
  assert.equal(RatingEditor.describeCondition({type: "clear"}), "通关");
  assert.equal(RatingEditor.describeCondition(wall(60)), "城墙剩余 ≥ 60%");
  assert.equal(RatingEditor.describeCondition(wall(100)), "城墙满生命");
  assert.equal(RatingEditor.describeCondition({type: "leaksAtMost", value: 0}), "没有快速怪漏到城墙");
  assert.equal(RatingEditor.describeCondition({type: "leaksAtMost", value: 2}), "漏到城墙的快速怪 ≤ 2 只");
  assert.equal(RatingEditor.describeCondition({type: "bossVolleysAtMost", value: 0}), "首领齐射前被击破");
  assert.equal(RatingEditor.describeCondition({type: "bossVolleysAtMost", value: 2}), "首领齐射 ≤ 2 轮时被击破");
  assert.equal(RatingEditor.describeConditions(production.stars[2].conditions), "城墙满生命 · 没有快速怪漏到城墙");
  for (const type of info.conditions) assert.ok(RatingEditor.typeLabels[type], type);
});
