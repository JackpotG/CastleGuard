const test = require("node:test");
const assert = require("node:assert/strict");
const ChapterEditor = require("./chapter-editor.js");

function fixture() {
  const data = {levels: [
    {name: "一", waves: [{name: "波"}]},
    {name: "二", waves: [{name: "波"}]},
    {name: "三", waves: [{name: "波"}]},
  ]};
  ChapterEditor.normalize(data);
  return data;
}

test("legacy data normalizes once and preserves level content", () => {
  const data = fixture();
  assert.deepEqual(data.levels.map(level => level.id), ["c1-01", "c1-02", "c1-03"]);
  assert.ok(data.levels.every(level => level.locked));
  const before = structuredClone(data);
  ChapterEditor.normalize(data);
  assert.deepEqual(data, before);
  assert.equal(ChapterEditor.validate(data), "");
  assert.equal(ChapterEditor.rhythm(4, {waves: [{groups: [{type: "normal", count: 8}]}]}), "怪潮·资源");
  assert.equal(ChapterEditor.rhythm(4, {waves: [{groups: [{types: ["normal", "boss"]}]}]}), "Boss");
  assert.deepEqual(Array.from({length: 6}, (_, i) => ChapterEditor.rhythm(i)),
    ["引入·轻松", "检验·常规", "组合·挑战", "变体·轻松", "阶段挑战", "引入·轻松"]);
});

test("moving and reordering keeps identities and old wave data intact", () => {
  const data = fixture();
  ChapterEditor.addChapter(data, "chapter-b");
  assert.ok(ChapterEditor.moveLevel(data, "c1-01", "chapter-b"));
  assert.deepEqual(data.levels.map(level => level.id), ["c1-02", "c1-03", "c1-01"]);
  assert.ok(ChapterEditor.reorderLevel(data, "c1-03", -1));
  assert.deepEqual(data.levels.map(level => level.id), ["c1-03", "c1-02", "c1-01"]);
  assert.equal(ChapterEditor.removeChapter(data, "chapter-b"), false);
  assert.ok(ChapterEditor.moveLevel(data, "c1-01", "c1"));
  assert.ok(ChapterEditor.removeChapter(data, "chapter-b"));
  const copy = ChapterEditor.copyLevel(data, 0, "new-id");
  assert.equal(copy.id, "new-id");
  assert.equal(copy.locked, false);
  assert.deepEqual(copy.waves, data.levels[0].waves);
  assert.notEqual(copy.waves, data.levels[0].waves);
  assert.equal(ChapterEditor.validate(data), "");
});

test("invalid stable ids and dangling references cannot be saved", () => {
  const data = fixture();
  data.levels[1].id = data.levels[0].id;
  assert.match(ChapterEditor.validate(data), /重复/);
  data.levels[1].id = "c1-02";
  data.levels[1].chapter = "missing";
  assert.match(ChapterEditor.validate(data), /章节不存在/);
});

test("stage-specific numeric overrides validate and copy independently", () => {
  const data = fixture();
  data.levels[0].monsterOverrides = {boss: {maxHp: 800, coinDrop: 25, attackRange: 0}};
  assert.equal(ChapterEditor.validate(data), "");
  const copy = ChapterEditor.copyLevel(data, 0, "copy-id");
  copy.monsterOverrides.boss.maxHp = 900;
  assert.equal(data.levels[0].monsterOverrides.boss.maxHp, 800);
  assert.equal(copy.monsterOverrides.boss.attackRange, 0);
  copy.monsterOverrides.boss.attackRange = -1;
  assert.match(ChapterEditor.validate(data), /attackRange/);
  copy.monsterOverrides.boss.attackRange = 525.5;
  assert.equal(ChapterEditor.validate(data), "");
  copy.monsterOverrides.boss.coinDrop = 2.5;
  assert.match(ChapterEditor.validate(data), /coinDrop/);
});

test("story and tutorial presence follow the level ID and reject unknown values", () => {
  const data = fixture();
  data.levels[0].presence = "tutorial";
  data.levels[1].presence = "story";
  assert.equal(ChapterEditor.validate(data), "");
  data.levels.reverse();
  assert.equal(data.levels.find(level => level.id === "c1-01").presence, "tutorial");
  data.levels[0].presence = "boss";
  assert.equal(ChapterEditor.validate(data), "");
  for (const invalid of [false, "auto", null, ""]) {
    data.levels[0].presence = invalid;
    assert.match(ChapterEditor.validate(data), /亲征/);
  }
});
