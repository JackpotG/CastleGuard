const test = require("node:test");
const assert = require("node:assert/strict");
const {validate,setValue,render} = require("./oath-editor.js");
const defaults = require("../../code/axmol/CastleGuard/Content/config/oath.json").costs;

test("clock tower tabs bind each price, currency and incremental fee to its own row",()=>{
  const fields=[];
  for (const name of ["machine","parts","faith"]) {
    const html=render(defaults,name,(scope,path)=>{ fields.push(path);return ""; },()=>"");
    assert.match(html,/section-title/);
  }
  assert.equal(new Set(fields).size,fields.length);
  assert.equal(fields.filter(k=>k.endsWith(".currency")).length,18);
  assert.equal(fields.filter(k=>k.endsWith(".costIncrement")).length,11);
  assert.ok(fields.includes("learn.return.costs.3"));
  assert.ok(fields.includes("promote.costs.5"));
  assert.ok(fields.includes("repair.costs.7"));
});

test("clock tower editing rejects partial prices without overwriting a valid draft",()=>{
  const draft=structuredClone(defaults);
  assert.equal(validate(draft),"");
  assert.equal(setValue(draft,"improve.winch.currency","crystals"),"");
  assert.equal(setValue(draft,"improve.winch.costs","5，7, 19"),"");
  assert.equal(setValue(draft,"improve.winch.costIncrement","0"),"");
  assert.equal(setValue(draft,"offer.costs.1","0"),"");
  assert.deepEqual(draft.improve.winch,{currency:"crystals",costs:[5,7,19],costIncrement:0});
  const snapshot=structuredClone(draft);
  for (const [key,bad] of [["improve.winch.costs","5,7,"],["improve.winch.costs","3.5"],["improve.winch.currency","mana"],
      ["promote.costs.0","-1"],["prayerGain","0"],["learn.judgment.costs.2",""],["mechanicalPercent","101"]]) {
    assert.ok(setValue(draft,key,bad));
    assert.deepEqual(draft,snapshot);
  }
});
