// Ability attachment editing. Numeric upgrade curves still use the shared effects protocol.
const CombatAbilityEditor = (() => {
  const reflectionId = "damage_reflection";
  const legacyFields = {flat: "reflectionFlat", ratio: "reflectionRatio", incomingRatio: "reflectionIncomingRatio"};
  const reflectionAttributes = ["reflection_flat", "reflection_ratio", "reflection_incoming_ratio"];
  function normalizeNode(node, definitions = []) {
    if (node.abilities === undefined && node.effects?.some((effect) => reflectionAttributes.includes(effect.attribute)))
      node.abilities = [{id: reflectionId}];
    for (const ability of node.abilities ?? []) {
      const definition = definitions.find((d) => d.id === ability.id);
      for (const parameter of definition?.parameters ?? [])
        if (!node.effects.some((effect) => effect.attribute === parameter.attribute))
          node.effects.push({attribute: parameter.attribute, operation: "add", values: [0, ...node.costs.map(() => 0)]});
    }
    return node;
  }
  function normalizeMonster(monster) {
    if (monster.abilities === undefined) {
      const parameters = Object.fromEntries(Object.entries(legacyFields).map(([key, field]) => [key, monster[field] ?? 0]));
      monster.abilities = Object.values(parameters).some((value) => value !== 0) ? [{id: reflectionId, ...parameters}] : [];
      for (const field of Object.values(legacyFields)) delete monster[field];
    }
    return monster;
  }
  function mount(owner, definition, upgrade = false) {
    owner.abilities ??= [];
    if (owner.abilities.some((ability) => ability.id === definition.id)) return false;
    owner.abilities.push(upgrade ? {id: definition.id} : {id: definition.id, ...Object.fromEntries(
      definition.parameters.map((parameter) => [parameter.key, parameter.defaultValue]))});
    if (upgrade) for (const parameter of definition.parameters) {
      if (!owner.effects.some((effect) => effect.attribute === parameter.attribute))
        owner.effects.push({attribute: parameter.attribute, operation: "add", values: [0, ...owner.costs.map(() => parameter.defaultValue)]});
    }
    return true;
  }
  function remove(owner, definition, upgrade = false) {
    owner.abilities = (owner.abilities ?? []).filter((ability) => ability.id !== definition.id);
    if (upgrade) owner.effects = owner.effects.filter((effect) => !definition.parameters.some((p) => p.attribute === effect.attribute));
  }
  function validateSlots(owner, definitions, upgrade = false) {
    if (owner.abilities !== undefined && !Array.isArray(owner.abilities)) return "能力须为列表";
    const seen = new Set();
    for (const ability of owner.abilities ?? []) {
      const definition = definitions.find((item) => item.id === ability?.id);
      if (!definition || seen.has(ability.id)) return "能力无效或重复挂载";
      seen.add(ability.id);
      const allowed = upgrade ? ["id"] : ["id", ...definition.parameters.map((p) => p.key)];
      if (Object.keys(ability).some((key) => !allowed.includes(key))) return "能力参数无效";
      if (!upgrade) for (const parameter of definition.parameters) {
        const value = ability[parameter.key] ?? 0;
        if (!Number.isFinite(value) || value < parameter.minimum || value > parameter.maximum) return `${parameter.name} 超出允许范围`;
      }
    }
    if (upgrade) for (const effect of owner.effects ?? []) {
      const definition = definitions.find((d) => d.parameters.some((p) => p.attribute === effect.attribute));
      if (definition && !seen.has(definition.id)) return "反伤数值须先挂载反伤能力";
    }
    return "";
  }
  function validateNode(node, definitions) {
    // Existing callers may only provide attributes. The known protocol ID stays valid in that API.
    return validateSlots(node, definitions ?? [{id: reflectionId, parameters: reflectionAttributes.map((attribute) => ({attribute}))}], true);
  }
  return {normalizeNode, normalizeMonster, mount, remove, validateSlots, validateNode};
})();
if (typeof module !== "undefined") module.exports = CombatAbilityEditor;
