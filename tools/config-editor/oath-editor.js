"use strict";
const OathEditor = (() => {
  const lore = typeof module !== "undefined" ? require("./growth-lore.js") : GrowthLore;
  const parts = {ring:"旋转齿盘", motor:"动力机构", brake:"制动器", winch:"拉弦绞盘", lens:"观测镜",
    tracker:"追踪机构", range:"测距仪", computer:"机械计算器", stabilizer:"稳定机构", command:"指挥中枢", core:"魔导核心"};
  const branches = {descent:"降临", shelter:"庇护", judgment:"神罚", return:"归途"};
  const nodes = {descent:["钟声止息","凝光","回响","黎明一箭"], shelter:["圣辉屏障","护城","固守","最后的救赎"],
    judgment:["裁决印记","破阵","肃清","天穹齐射"], return:["引路灯","护送","封库","万灯归城"]};
  const currencies = {coins:"金币", crystals:"水晶", faith:"信仰"};
  const tables = [
    ["promote","整机装配与进阶",["木制","青铜","精钢","精密","魔导","圣铸"]],
    ["repair","维修 · 按机件直接损伤",Array.from({length:8},(_,i)=>(i+1)*10+"%")],
    ["offer","上供",Object.values(branches)],
    ...Object.entries(parts).map(([id,name])=>["improve."+id,name,null]),
    ...Object.entries(branches).map(([id,name])=>["learn."+id,"研习 · "+name,nodes[id]])
  ];
  const chapters = [
    ["整机", tables[0][2].map((name,i)=>["tier."+(i+1), name+"自动机"])],
    ["机件", Object.entries(parts).map(([id,name])=>["part."+id,name])],
    ["祈福", [["prayer","祈福"]]],
    ...Object.entries(nodes).map(([id,names])=>[branches[id],names.map((name,i)=>["miracle."+id+"."+i,name])])
  ];
  const loreKeys = chapters.flatMap(([,rows])=>rows.map(([key])=>key));
  function renderLore(data,field) {
    return chapters.map(([chapter,rows])=>'<h2 class="section-title">'+chapter+'</h2><div class="stack">'+
      rows.map(([id,name])=>field("oath-lore",id,name,data.lore?.[id] ?? "")).join("")+'</div>').join("");
  }
  const validateLore = data => lore.validateTable(data.lore, loreKeys);
  function editLore(data,id,value) {
    if (!loreKeys.includes(id) || !lore.valid(value)) return false;
    (data.lore ??= {})[id] = value;
    return true;
  }
  const tableAt = (costs,path) => path.split(".").reduce((obj,key)=>obj?.[key],costs);
  const valid = v => Number.isInteger(v) && v>=0 && v<=1000000;
  function validate(costs) {
    if (!costs) return "缺少钟楼消费表";
    for (const [path,title,labels] of tables) {
      const t = tableAt(costs,path);
      if (!t || !Object.hasOwn(currencies,t.currency)) return title+"的货币无效";
      if (!Array.isArray(t.costs) || !t.costs.every(valid)) return title+"费用须为 0 至 1000000 的整数";
      if (labels && t.costs.length!==labels.length) return title+"应有 "+labels.length+" 个价格";
      if (!labels && (!t.costs.length || t.costs.length>59 || !valid(t.costIncrement))) return title+"需填 1 至 59 个价格及非负增量";
    }
    if (!valid(costs.mechanicalPercent) || costs.mechanicalPercent>100) return "机械路线支付比例需为 0 至 100 的整数";
    if (!valid(costs.prayerGain) || !costs.prayerGain) return "祈福所得需为 1 至 1000000 的整数";
    if (![costs.offerReduction,costs.learnReduction].every(valid)) return "神恩减免需为 0 至 1000000 的整数";
    return "";
  }
  function setValue(costs,path,raw) {
    const keys = path.split("."), key = keys.pop();
    const t = keys.length ? tableAt(costs,keys.join(".")) : costs;
    if (!t || !Object.hasOwn(t,key)) return "未知消费项";
    let value=raw;
    if (key==="costs") {
      const values=raw.split(/[,，]/).map(s=>s.trim());
      if (values.some(s=>!s)) return "请用逗号分隔每级价格，不能留空";
      value=values.map(Number);
    } else if (key!=="currency") {
      if (!raw.trim()) return "请输入整数";
      value=Number(raw);
    }
    const old=t[key];
    t[key]=value;
    const error=validate(costs);
    if (error) t[key]=old;
    return error;
  }
  function render(costs,page,field,options) {
    const number = (key,label,value=costs[key]) => field("oath-cost",key,label,value,"number");
    const table = ([path,title,labels]) => {
      const t=tableAt(costs,path);
      const currency=field("oath-cost",path+".currency","货币",options(Object.keys(currencies),t.currency,currencies),"select");
      const prices=labels ? labels.map((label,i)=>number(path+".costs."+i,label,t.costs[i])).join("") :
        field("oath-cost",path+".costs","从 1 升 2 起，逗号分隔",t.costs.join(", "))+
        number(path+".costIncrement","表后每级费用增量",t.costIncrement);
      return '<h2 class="section-title">'+title+'</h2><div class="field-grid three">'+currency+prices+'</div>';
    };
    if (page==="parts") return '<p class="info-note">机件等级从 1 级起算。整机提升到保底等级时不另收改良费用。例如填 7, 10，增量 2，升至 2 至 5 级依次支付 7、10、12、14。</p>'+
      tables.filter(([k])=>k.startsWith("improve.")).map(table).join("");
    if (page==="faith") return '<div class="field-grid three">'+number("prayerGain","每次祈福所得信仰")+
      number("offerReduction","神恩 · 每次上供减免")+number("learnReduction","神恩 · 每次研习减免")+'</div>'+
      tables.filter(([k])=>k==="offer" || k.startsWith("learn.")).map(table).join("");
    return '<div class="field-grid">'+number("mechanicalPercent","机械 · 进阶与改良支付比例 %")+'</div>'+
      tables.slice(0,2).map(table).join("");
  }
  return {validate,setValue,render,renderLore,validateLore,editLore,parts,branches,nodes,currencies,tiers:tables[0][2]};
})();
if (typeof module !== "undefined") module.exports = OathEditor;
