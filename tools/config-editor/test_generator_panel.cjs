const test = require("node:test");
const assert = require("node:assert/strict");
const {execFileSync} = require("node:child_process");
const path = require("node:path");
const GeneratorPanel = require("./generator-panel.js");

// The real description from the server, so the form is tested against the numbers the game side enforces.
const python = process.env.CG_PYTHON || (process.platform === "win32" ? "python" : "python3");
const info = JSON.parse(execFileSync(python, ["-c",
  "import json; from campaign_generator import describe; print(json.dumps(describe()))"],
  {cwd: __dirname, encoding: "utf8"}));

test("blank restores the default and removes empty groups", () => {
  const generator = {seed: 3, levelCount: 50};
  assert.equal(GeneratorPanel.setParameter(generator, {group: "monsterHp", key: "perStage"}, "0.02", info), "");
  assert.deepEqual(generator.monsterHp, {perStage: 0.02});
  assert.equal(GeneratorPanel.setParameter(generator, {group: "monsterHp", key: "perStage"}, "  ", info), "");
  assert.equal("monsterHp" in generator, false);
  assert.equal(GeneratorPanel.effective(generator, {group: "monsterHp", key: "perStage"}, info), info.defaults.monsterHp.perStage);
});

test("values outside the game's limits are refused and leave the generator untouched", () => {
  const generator = {seed: 3, levelCount: 50};
  for (const [target, raw] of [
    [{group: "waveSize", key: "cap"}, "13"], [{group: "waveSize", key: "cap"}, "6.5"], [{group: "monsterHp", key: "relax"}, "1.5"],
    [{group: "monsterHp", key: "challenge"}, "abc"], [{group: "spawnInterval", key: "perStage"}, "-1"],
    [{group: "nothing", key: "x"}, "1"], [{key: "levelCount"}, "0"], [{key: "levelCount"}, "201"], [{key: "levelCount"}, "5.5"],
    [{key: "seed"}, "-1"], [{key: "seed"}, ""],
  ]) assert.notEqual(GeneratorPanel.setParameter(generator, target, raw, info), "", JSON.stringify([target, raw]));
  assert.deepEqual(generator, {seed: 3, levelCount: 50});
  assert.equal(GeneratorPanel.setParameter(generator, {key: "levelCount"}, "120", info), "");
  assert.equal(generator.levelCount, 120);
});

test("every field shown in the form exists in the server's defaults and limits", () => {
  for (const section of GeneratorPanel.sections) {
    assert.ok(info.defaults[section.group], section.group);
    assert.deepEqual(section.fields.map(([key]) => key).sort(), Object.keys(info.defaults[section.group]).sort(), section.group);
    for (const [key] of section.fields) assert.ok(info.limits[section.group][key], `${section.group}.${key}`);
  }
  assert.deepEqual(GeneratorPanel.sections.map(section => section.group).sort(), Object.keys(info.defaults).sort());
});

test("themes default to all, toggle in server order, and never go empty", () => {
  const generator = {seed: 1, levelCount: 5};
  const ids = info.themes.map(theme => theme.id);
  assert.deepEqual(GeneratorPanel.activeThemes(generator, info), ids);
  assert.equal(GeneratorPanel.toggleTheme(generator, ids[2], info), "");
  assert.deepEqual(generator.themes, ids.filter(id => id !== ids[2]));
  assert.equal(GeneratorPanel.toggleTheme(generator, ids[2], info), "");
  assert.equal("themes" in generator, false);
  assert.notEqual(GeneratorPanel.toggleTheme(generator, "nope", info), "");
  generator.themes = [ids[0]];
  assert.notEqual(GeneratorPanel.toggleTheme(generator, ids[0], info), "");
  assert.deepEqual(generator.themes, [ids[0]]);
});

test("chart bars are scaled to the worst level and mark flagged ones", () => {
  const rows = [
    {stage: 101, id: "a", name: "甲", encounter: "normal", enemies: 12, peak_queued_seconds: 3, flags: []},
    {stage: 102, id: "b", name: "乙", encounter: "boss", enemies: 14, peak_queued_seconds: 24, flags: ["queue-spike"]},
  ];
  const chart = GeneratorPanel.chartModel(rows, {width: 100, height: 100});
  assert.equal(chart.ceiling, 24);
  assert.deepEqual(chart.bars.map(bar => bar.height), [12.5, 100]);
  assert.deepEqual(chart.bars.map(bar => bar.y), [87.5, 0]);
  assert.deepEqual(chart.bars.map(bar => bar.flagged), [false, true]);
  assert.match(chart.bars[1].title, /第 102 关 乙.*Boss.*同屏积压时间偏高/);
  assert.equal(GeneratorPanel.chartModel([{...rows[0], peak_queued_seconds: 1}], {width: 10, height: 10}).ceiling, 12);
  assert.deepEqual(GeneratorPanel.chartModel([]).bars, []);
});

test("every audit flag and spot-check reason has a label", () => {
  const source = require("node:fs").readFileSync(path.join(__dirname, "campaign_audit.py"), "utf8");
  const flags = [...source.matchAll(/flags\.append\("([a-z-]+)"\)/g)].map(match => match[1]);
  assert.ok(flags.length >= 5);
  for (const flag of flags) assert.ok(GeneratorPanel.flagLabels[flag], flag);
  for (const reason of ["first", "first-boss", "hardest", "random"]) assert.ok(GeneratorPanel.reasonLabels[reason], reason);
});

test("report and summary lines describe the outcome", () => {
  assert.equal(GeneratorPanel.reportLine({firstStage: 101, generated: new Array(48), keptLocked: ["x"], keptHandMade: [], removed: ["y"]}),
    "第 101 关起：生成 48，保留锁定 1，保留手工 0，移除 1");
  assert.equal(GeneratorPanel.summaryLine({levels: 0}), "本章尚无生成关卡");
  assert.match(GeneratorPanel.summaryLine({levels: 50, boss: 5, horde: 5, peakQueueMedian: 2.8, peakQueueMax: 10.4, enemiesMax: 21, flagged: 2}), /50 关.*Boss 5.*中位 2.8.*2 关有标记/);
});
