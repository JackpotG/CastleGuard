"use strict";
// 题记随节点保存。旧技能和无尽增益与同名工坊节点分开编辑。
const GrowthLore = (() => {
  const buffs = {multi_shot:"分裂箭", rapid_fire:"疾风弦", critical:"致命瞄准", elemental_arrow:"元素箭"};
  const valid = line => typeof line === "string" && !/[\u0000\r\n]/.test(line);

  function validateTable(table, keys) {
    if (table === undefined) return "";
    if (!table || typeof table !== "object" || Array.isArray(table)) return "题记须按节点填写";
    for (const [id, text] of Object.entries(table)) {
      if (!keys.includes(id)) return "未知题记节点 " + id;
      if (!valid(text)) return id + " 的题记应为单行文字";
    }
    return "";
  }

  function renderOther(data, field) {
    const wrap = (title, rows) => '<h3>'+title+'</h3><div class="stack">'+rows.join("")+'</div>';
    return '<summary>守城题记 · 无尽增益与基础技能</summary>'+
      '<p class="info-note">每项一句。游戏内以淡色小字放在页脚，留空即可隐藏。工坊节点的题记在右侧详情中编辑。</p>'+
      wrap("无尽增益",Object.entries(buffs).map(([id,name])=>field("buff-lore",id,name,data.runBuffLore?.[id] ?? "")))+
      wrap("基础技能",data.skills.map((skill,index)=>field("skill-lore",index,skill.name,skill.lore ?? "")));
  }

  // 输入中不重绘整页，保留光标、输入法和展开状态。
  function edit(data, scope, key, text) {
    if (!valid(text)) return false;
    if (scope === "skill-lore" && data.skills?.[key]) data.skills[key].lore = text;
    else if (scope === "buff-lore" && Object.hasOwn(buffs,key)) (data.runBuffLore ??= {})[key] = text;
    else return false;
    return true;
  }
  function preview(text) {
    return (text ?? "").trim().replace(/^「(.*)」$/, "$1").replace(/。$/, "");
  }
  return {buffs,valid,preview,validateTable,renderOther,edit};
})();
if (typeof module !== "undefined") module.exports = GrowthLore;
