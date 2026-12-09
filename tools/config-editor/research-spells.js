// Typed spell contract shared by the editor inspector and its validation.
const ResearchSpells = (() => {
  const names = {fireball: '火球', glacial_spike: '冰刺', lightning_strike: '闪电击', meteor: '陨石',
    frost_nova: '冰霜新星', thunder_storm: '雷暴', armageddon: '末日审判', ice_age: '冰河世纪', ragnarok: '诸神黄昏'};
  const fields = {damage: '单次伤害', mana: '法力消耗', radius: '范围半径', cooldown: '冷却秒数',
    duration: '控制／燃烧秒数', secondaryDamage: '燃烧每秒伤害', pulses: '打击次数', pulseInterval: '打击间隔秒数', castDelay: '首次延迟秒数'};
  function validate(node) {
    if (!node.spell) return '';
    const spell = node.spell;
    if (!Object.hasOwn(names, spell.id) || node.track !== 'magic' || node.levelMode === 'infinite' ||
        !Array.isArray(spell.levels) || spell.levels.length !== node.costs.length + 1) return '法术须在研究院中使用有限等级，参数数量须与等级一致';
    for (const [level, stats] of spell.levels.entries()) {
      if (!stats || Object.keys(fields).some((key) => !Number.isFinite(stats[key]) || stats[key] < 0 || stats[key] > 99999) ||
          !Number.isInteger(stats.pulses) || stats.pulses < 1 || stats.pulses > 16 || stats.pulseInterval < .05 || stats.castDelay > 10 ||
          (level === 0 && (stats.damage !== 0 || stats.secondaryDamage !== 0)) ||
          (level > 0 && (stats.damage <= 0 || stats.mana <= 0 || stats.radius <= 0 || stats.cooldown < .1))) return `${level} 级法术参数无效`;
    }
    return '';
  }
  function create(id, count) {
    return {id, levels: Array.from({length: count + 1}, (_, level) => ({damage: level ? 60 : 0, mana: 20, radius: 75,
      cooldown: 10, duration: 2, secondaryDamage: 0, pulses: 1, pulseInterval: .65, castDelay: 0}))};
  }
  return {names, fields, validate, create};
})();
if (typeof module !== 'undefined') module.exports = ResearchSpells;
