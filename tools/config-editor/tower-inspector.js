"use strict";
const TowerInspector=(()=>{
  const control=(key,label,value,type="text")=>field("tower",key,label,value,type);
  const select=(key,label,values,value,labels)=>control(key,label,options(values,value,labels),"select");
  const button=(action,label,index=0,disabled=false)=>`<button class="small-button" data-action="${action}" data-index="${index}" ${disabled?"disabled":""}>${label}</button>`;
  const number=(key,label,value)=>control(key,label,value,"number");
  function placement(node,items,maxRow) {
    const current=node.config;
    const available=items.filter(n=>n!==node && TowerGrowth.visible(n,node) && TowerGrowth.isRoot(n)===TowerGrowth.isRoot(node));
    const root=TowerGrowth.isRoot(node);
    return `<h3>节点位置</h3><div class="field-grid">
      ${root?'<div class="field"><label>树层级</label><input disabled value="0 · 枝系入口"></div>':number("treeRow","树层级 · 0–"+maxRow,current.treeRow)}
      ${number("treeX","横向位置 · 0.12–0.88",Number(current.treeX.toFixed(6)))}</div>
      <div class="field"><input data-scope="tower" data-field="treeX" type="range" min=".12" max=".88" step=".001" value="${current.treeX}" aria-label="横向位置"></div>
      <div class="field-grid"><div class="field"><label for="tree-position-preset">位置预设</label>
      <select id="tree-position-preset" data-action="position-preset"><option value="">选择预设</option>
      <option value="children-center">基于子节点居中</option><option value="row-distribute">同层级平均分配</option>
      <option value="parent-align">对齐前置中心</option><option value="canvas-center">画布居中</option></select></div>
      <div class="field"><label for="tower-swap">互换位置</label><select id="tower-swap" data-action="swap">
      <option value="">选择节点</option>${options(available.map(n=>n.id),"",Object.fromEntries(available.map(n=>[n.id,n.name])))}</select></div></div>
      ${node.track?"":button("reset-position","恢复此节点默认位置")}`;
  }
  function gates(node,items) {
    const nativeMiracle=node.branch && !node.track;
    const prerequisite=items.filter(n=>TowerGrowth.group(n)===TowerGrowth.group(node) && n.treeRow<node.treeRow);
    const unused=prerequisite.filter(n=>!node.sources.includes(n.id));
    let html=`<h3>解锁条件</h3><div class="field-grid">${number("unlockStage","解锁关卡 · 0 不限制",node.unlockStage??0)}
      ${nativeMiracle?"":number("initialLevel",node.part?"新档机件初始等级":"新档初始等级",node.initialLevel??0)}</div>`;
    if(node.part) html+='<small class="muted">关卡和前置限制付费改良。装配按解锁机阶和整机保底执行。</small>';
    if (node.id==="machine" || TowerGrowth.isRoot(node)) return html;
    html+=`<div class="line"><strong class="grow">前置条件</strong>${button("add-prerequisite","＋ 添加前置",0,!unused.length)}</div>`;
    if(!node.prerequisites.length) html+='<small class="muted">未设前置。可选择上层节点。</small>';
    if(node.prerequisites.length>1) html+=select("any","前置关系",["all","any"],node.any?"any":"all",{all:"全部满足",any:"任选其一"});
    node.prerequisites.forEach((req,i)=>{
      const choices=prerequisite.filter(n=>n.id===req.id || unused.includes(n));
      const parent=choices.find(n=>n.id===req.id);
      html+=`<div class="prerequisite-row">
        ${select("prerequisites."+i+".id","节点",choices.map(n=>n.id),req.id,Object.fromEntries(choices.map(n=>[n.id,n.name])))}
        ${parent && TowerGrowth.cap(parent)===1?"<span>已研习</span>":number("prerequisites."+i+".level","等级",req.level)}
        ${button("delete-prerequisite","×",i,!!node.branch && node.prerequisites.length===1)}</div>`;
    });
    return html;
  }
  function extension(node,schema) {
    let html=`<h3>成长数值</h3><div class="field-grid">${select("currency","货币",Object.keys(OathEditor.currencies),node.currency,OathEditor.currencies)}
      ${select("levelMode","升级模式",["finite","infinite"],node.levelMode,{finite:"有限等级",infinite:"无限升级"})}</div>`;
    const infinite=node.levelMode==="infinite";
    if(infinite) html+=number("costIncrement","表后每级费用增量",node.costIncrement);
    html+=`<div class="line"><strong class="grow">逐级价格 · ${node.costs.length} 级</strong>
      ${button("add-upgrade-level","＋",0,node.costs.length>=4096)}${button("remove-upgrade-level","×",0,node.costs.length<2)}</div>
      <div class="field-grid">${node.costs.map((v,i)=>number("costs."+i,(i+1)+" 级",v)).join("")}</div>
      <div class="line"><h3 class="grow">升级效果</h3>${button("add-effect","＋ 添加效果")}</div>
      <small class="muted">0 级不生效。已购效果常驻，先设置基础值，再求和，最后应用倍率。整数属性在汇总后取整。</small>`;
    const labels=Object.fromEntries(schema.layout.bonuses.map(k=>[k,schema.fields[k].label]));
    node.effects.forEach((effect,i)=>{
      const key="effects."+i+".", spec=schema.fields[effect.attribute];
      const available=schema.layout.bonuses.filter(k=>k===effect.attribute || !node.effects.some(e=>e.attribute===k));
      html+=`<div class="effect-card stack"><div class="line"><strong class="grow">效果 ${i+1}</strong>${button("delete-effect","×",i,node.effects.length===1)}</div>
        ${select(key+"attribute","属性",available,effect.attribute,labels)}
        ${select(key+"operation","计算方式",["set","add","multiply"],effect.operation??"add",{set:"设置基础值",add:"增加数值",multiply:"乘以倍率"})}
        <small class="muted">${spec.section} · ${spec.kind==="INT"?"整数":"可填小数"} · 生效范围 ${spec.low}–${spec.high}</small>
        <div class="field-grid">${effect.values.map((v,j)=>number(key+"values."+j,(j+1)+" 级",v)).join("")}</div>
        ${infinite?select(key+"growth","表后效果成长",["linear","exponential"],effect.growth??"linear",
           {linear:"每级增加",exponential:"每级乘以"})+number(key+"increment",effect.growth==="exponential"?"表后每级倍率":"表后每级增量",effect.increment):""}</div>`;
    });
    return html;
  }
  function render(node,items,data,schema) {
    const n=node.config;
    const custom=n.track;
    const icon=ProgressionIconLibrary.frame(node.frame);
    const iconName=state.icons.find(i=>i.id===n.icon)?.name||"游戏默认";
    const maxRow=TowerGrowth.maxRow(n,schema.layout);
    const growth=custom?extension(node,schema):OathTree.inspector(node,data,schema,field,options);
    return `<p class="eyebrow">${escapeHtml(n.id)} · ${escapeHtml(node.summary)}</p><h2>${escapeHtml(node.name)}</h2>
      <div class="stack tower-inspector">
      <div class="line">${button("add-child-node","＋ 子节点",0,n.treeRow>=maxRow)}${custom?button("delete-node","删除节点"):""}</div>
      <details class="icon-picker"><summary><span class="icon-preview">${icon}</span>图标 · ${escapeHtml(iconName)}<span>选择</span></summary>
      ${button("reset-icon","恢复默认图标")}${renderIconLibrary(true)}</details>
      ${placement(node,items,maxRow)}
      ${control("name","名称",node.name)}
      ${custom?control("id","节点 ID · 保存后保持稳定",n.id):""}
      ${control("description","解锁后说明",node.description??"")}
      ${control("lockedDescription","未解锁说明（选填）",n.lockedDescription??"")}
      ${custom?control("lore","守城题记",n.lore??""):""}
      ${gates(node,items)}
      ${growth}
      </div>`;
  }
  return {render};
})();
