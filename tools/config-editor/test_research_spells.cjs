const test=require('node:test');const assert=require('node:assert/strict');const fs=require('node:fs');
const {normalize,validate}=require('./upgrade-editor.js');
const ResearchSpells=require('./research-spells.js');
const schema=JSON.parse(fs.readFileSync('code/axmol/CastleGuard/Content/config/upgrade-attributes.json'));
const load=()=>normalize(JSON.parse(fs.readFileSync('code/axmol/CastleGuard/Content/config/upgrades.json')),schema.abilities);
test('original tree saves twenty four nodes including high finite levels and nine typed spells',()=>{
 const data=load();assert.equal(validate(data,schema.attributes,schema.abilities),'');
 assert.equal(data.upgrades.length,24);assert.equal(data.upgrades.filter(n=>n.spell).length,9);
 assert.equal(data.upgrades.find(n=>n.id==='arrow_damage').costs.length,205);
 assert.deepEqual(load(),normalize(JSON.parse(JSON.stringify(data)),schema.abilities));
});
test('spell type, finite levels, initial level and every combat parameter are validated',()=>{
 const original=load(); const node=original.upgrades.find(n=>n.spell);
 for(const [field,value] of [['damage',-1],['pulses',1.5],['pulses',17],['castDelay',11],['mana',0],['cooldown',0],['pulseInterval',0]]) {
  const changed=structuredClone(node);changed.spell.levels[1][field]=value;
  assert.notEqual(ResearchSpells.validate(changed),'',field);
 }
 const data=load();const spell=data.upgrades.find(n=>n.spell);
 spell.initialLevel=999;assert.match(validate(data,schema.attributes,schema.abilities),/初始/);
 spell.initialLevel=0;spell.spell.levels.pop();assert.match(validate(data,schema.attributes,schema.abilities),/参数/);
});
test('duplicate spells and invalid experience rules cannot be saved',()=>{
 const data=load();const spells=data.upgrades.filter(n=>n.spell);
 spells[1].spell.id=spells[0].spell.id;assert.match(validate(data,schema.attributes,schema.abilities),/重复/);
 spells[1].spell.id='glacial_spike';data.experience.levelStep=0;
 assert.match(validate(data,schema.attributes,schema.abilities),/经验/);
});
