const assert = require('node:assert/strict');
const test = require('node:test');
const fs = require('node:fs');
const {resolve, svg} = require('./progression-icons.js');
const {normalize, validate} = require('./upgrade-editor.js');
const config = (file) => JSON.parse(fs.readFileSync(new URL('../../code/axmol/CastleGuard/Content/config/' + file, `file://${__filename}`)));
const icons = config('progression-icons.json').icons;
test('catalog covers all 24 researched original nodes and has valid reusable vector shapes', () => {
  const original = ['strength','agility','power_shot','poison_arrow','fatal_blow','multiple_arrows','senior_hunter',
    'mana_research','lightning_strike','thunder_storm','ragnarok','glacial_spike','frost_nova','ice_age','fireball','meteor','armageddon',
    'city_wall','magic_tower','magic_power','splash','lava_moat','burn','entangling_lava'];
  assert.equal(new Set(icons.map((i) => i.id)).size, icons.length);
  for (const id of original) assert.ok(icons.some((i) => i.id === id), id);
  const drawings = new Set();
  for (const icon of icons) {
    assert.match(icon.id, /^[a-z][a-z0-9_]{0,63}$/);
    for (const color of [icon.color, icon.highlight]) assert.match(color, /^#[0-9a-f]{6}$/i);
    assert.ok(Array.isArray(icon.aliases));
    assert.ok(icon.shapes.length > 0);
    for (const shape of icon.shapes) {
      assert.ok(['line','polygon','circle'].includes(shape.type));
      assert.ok(['main','light','shadow'].includes(shape.tone));
      for (const point of shape.points ?? [shape.center])
        assert.ok(point.length === 2 && point.every((v) => Number.isFinite(v) && Math.abs(v) <= 29));
      if (shape.type === 'circle') assert.ok(shape.radius > 0 && shape.radius <= 29);
    }
    drawings.add(JSON.stringify(icon.shapes));
    assert.match(svg(icon), /<svg/);
  }
  assert.equal(drawings.size, icons.length);
});
test('existing nodes resolve by stable key and configured icons persist independently of behavior', () => {
  const data = normalize(config('upgrades.json'));
  for (const node of [...data.upgrades, ...data.skills]) assert.notEqual(resolve(icons,node).id, 'generic', node.id);
  const node = data.upgrades.find((n) => n.id === 'magic_tower');
  assert.equal(resolve(icons,node).id, 'magic_tower');
  node.icon = 'ice_age';
  assert.equal(resolve(icons,node).id, 'ice_age');
  assert.equal(validate(data, config('upgrade-attributes.json').attributes, undefined, icons), '');
  assert.equal(normalize(JSON.parse(JSON.stringify(data))).upgrades.find((n) => n.id === node.id).icon, 'ice_age');
  node.icon = 'unknown_icon';
  assert.match(validate(data, config('upgrade-attributes.json').attributes, undefined, icons), /图标/);
  assert.equal(resolve(icons,node).id, 'magic_tower');
});
