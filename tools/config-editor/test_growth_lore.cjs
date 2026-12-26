"use strict";
const test = require("node:test");
const assert = require("node:assert/strict");
const lore = require("./growth-lore.js");
const tower = require("./oath-editor.js");
const workshop = require("../../code/axmol/CastleGuard/Content/config/upgrades.json");
const clock = require("../../code/axmol/CastleGuard/Content/config/oath.json");

test("every growth caption has a distinct editing field and matches its game entry", () => {
  const texts = workshop.upgrades.map(item => item.lore);
  const fields = new Map();
  const collect = (scope,key,name,value) => {
    const id = scope + "/" + key;
    assert.ok(!fields.has(id));
    assert.ok(name);
    fields.set(id,value);
    texts.push(value);
    return "";
  };
  lore.renderOther(workshop,collect);
  tower.renderLore(clock,collect);
  assert.equal(texts.length,66);
  assert.equal(new Set(texts).size,texts.length);
  assert.ok(texts.every(line => lore.valid(line) && line.trim() && !/[「」]/.test(line)));
  assert.equal(tower.validateLore(clock),"");
  assert.equal(lore.validateTable(workshop.runBuffLore,Object.keys(lore.buffs)),"");
  for (const [key,line] of Object.entries(clock.lore)) assert.equal(fields.get("oath-lore/"+key),line);
  for (const [key,line] of Object.entries(workshop.runBuffLore)) assert.equal(fields.get("buff-lore/"+key),line);
  workshop.skills.forEach((skill,i)=>assert.equal(fields.get("skill-lore/"+i),skill.lore));
});

test("caption edits leave prices, skill IDs and the other fireball untouched", () => {
  const tree = structuredClone(workshop), oath = structuredClone(clock);
  const i = tree.skills.findIndex(skill => skill.id==="fireball");
  assert.ok(i>=0);
  assert.equal(lore.edit(tree,"skill-lore",i,"焰火起来了。"),true);
  assert.equal(tree.skills[i].lore,"焰火起来了。");
  assert.equal(lore.edit(tree,"buff-lore","rapid_fire",""),true);
  assert.equal(tree.runBuffLore.rapid_fire,"");
  assert.deepEqual(tree.upgrades,workshop.upgrades);
  assert.deepEqual(tree.skills.map(s=>s.id),workshop.skills.map(s=>s.id));
  assert.equal(tower.editLore(oath,"miracle.return.2","家书。"),true);
  assert.equal(oath.lore["miracle.return.2"],"家书。");
  assert.equal(tower.validateLore(oath),"");
  assert.deepEqual(oath.costs,clock.costs);
});

test("missing and blank captions are optional, invalid input never overwrites the draft", () => {
  const tree = {skills:[{name:"旧技能"}]}, oath = {};
  assert.equal(tower.validateLore(oath),"");
  assert.equal(lore.validateTable(undefined,[]),"");
  assert.equal(lore.edit(tree,"buff-lore","multi_shot",""),true);
  assert.equal(tower.editLore(oath,"prayer",""),true);
  for (const bad of [null,3,["x"],"x\ny","a\rb","A\0B"]) {
    assert.equal(lore.edit(tree,"skill-lore",0,bad),false);
    assert.equal(tower.editLore(oath,"prayer",bad),false);
    assert.notEqual(tower.validateLore({lore:{prayer:bad}}),"");
  }
  assert.equal(tower.editLore(oath,"miracle.return.9","x"),false);
  assert.equal(lore.edit(tree,"buff-lore","missing","x"),false);
  assert.notEqual(tower.validateLore({lore:{"tier.7":"x"}}),"");
  assert.deepEqual(tree,{skills:[{name:"旧技能"}],runBuffLore:{multi_shot:""}});
  assert.deepEqual(oath,{lore:{prayer:""}});
});

test("preview strips only the surrounding quotes and final full stop", () => {
  assert.equal(lore.preview(" 「雨停了。灯还亮着。」 "), "雨停了。灯还亮着");
  assert.equal(lore.preview("谁在敲门？"), "谁在敲门？");
  assert.equal(lore.preview("   "), "");
  assert.equal(lore.preview(undefined), "");
});
