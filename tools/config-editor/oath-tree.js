"use strict";
// Render the clock tower's actual purchases as skill trees, without cloning upgrades.json nodes.
const OathTree = (() => {
  const editor = typeof module !== "undefined" ? require("./oath-editor.js") : OathEditor;
  const {tiers,parts,branches,nodes,currencies} = editor;
  const partInfo = {
    ring:["提高转速，驱动绞盘",["turnBase","turnGain","strainedRatio"]],
    motor:["加快起转",["accelBase","accelGain"]],
    brake:["缩短反向制动时间",["brakeBase","brakeGain"]],
    winch:["缩短自动装填间隔",["reloadBase","reloadGain","reloadMin"]],
    lens:["提高测速频率，辅助预瞄",["scanBase","scanGain"]],
    tracker:["延长目标锁定",["lockBase","lockGain"]],
    range:["延长预瞄距离",["leadBase","leadGain","leadMax"]],
    computer:["提高提前量精度",["qualityBase","qualityGain"]],
    stabilizer:["转向时更快稳定放箭",["stableBase","stableGain","aimTolerance","aimMargin"]],
    command:["魔法塔分配目标，优先破盾",["commandBase","commandGain","claimedPenalty"]],
    core:["缩短凡人施法准备时间",["coreGain"]]
  };
  const powers = {
    descent:["敌军放缓","止息时长加倍","加深减速","再次施展，贯穿前方"],
    shelter:["吸收墙伤","加厚屏障","挡一次重击","危城施放可免死一次"],
    judgment:["标记增伤","印记生效时，中箭驱散魔封","击杀传递","再次施展，区域齐射"],
    return:["离线城破时降低在途损失","进一步降低在途损失","城仓保全额度加倍","在派遣战报中收回在途金币，守军继续出征"]
  };
  const tracks = {oath:"自动机", miracles:"神迹与归途"};
  const growth=typeof module!=="undefined"?require("./tower-growth.js"):TowerGrowth;
  const safe = text => String(text).replaceAll("&","&amp;").replaceAll("<","&lt;").replaceAll(">","&gt;").replaceAll('"',"&quot;");
  function entries(track,data,layout) {
    const result=[];
    for(const config of data.tree ?? layout.defaults) {
      const group=growth.group(config);
      if((track==="oath") !== (group==="machine")) continue;
      const branch=group==="machine"?undefined:group;
      const node={...config,config,branch,sources:config.prerequisites.map(r=>r.id)};
      node.frame=config.icon ? "progression/"+config.icon : layout.frames[node.id] ?? layout.frames.extra;
      if (config.track) {
        node.summary=(branch?branches[branch]:"自动机")+" · "+(node.levelMode==="infinite"?"无限升级":node.costs.length+" 级");
      } else if (config.id==="machine") {
        node.name ||= "整机";
        node.summary="装配与六阶进阶";
      } else if (!branch) {
        const key=config.id.slice(5);
        const [description,tuningKeys]=partInfo[key];
        const unlockIndex=growth.unlockIndex(node.id);
        const tier=growth.installTier(node.id,data.tuning);
        const source=layout.supplies[key];
        Object.assign(node,{tier,part:key,tuningKeys,unlockIndex,source:source && "part."+source,summary:tiers[tier-1]+"解锁"});
        node.name ||= parts[key];
        node.description ||= description;
      } else {
        const n=Number(config.id.split(".")[2]);
        const description=powers[branch][n];
        node.branchIndex=Object.keys(branches).indexOf(branch);
        node.node=n;
        node.name ||= nodes[branch][n];
        node.description ||= description;
        const category=branch==="return"?"归途 · 派遣":branches[branch];
        node.summary=category+" · "+(!n?"上供后开启":config.any?"前置任选一项":"前置全部满足");
      }
      result.push(node);
    }
    return result;
  }

  function board(items,selected,layout) {
    const cards=items.filter(n=>growth.visible(n,selected));
    const count=Math.max(3,...cards.map(n=>n.treeRow+1));
    const dense=count>3, machine=!selected.branch;
    const margin=machine?layout.machineMargin:0;
    const step=machine ? Math.min(layout.machineMaxStep,layout.machineHeight/count) :
      dense ? layout.denseBranchStep : layout.branchStep;
    const scale=machine?Math.min(layout.machineMaxPercent/100,(step-layout.machineGap)/108):1;
    const first=machine?layout.machineCenter+(count-1)*step/2:dense?layout.denseRootY:layout.rootY;
    const rows=Array.from({length:count},(_,i)=>first-i*step);
    const labels=rows.map(()=>0);
    for(const n of cards) {
      n.y=rows[n.treeRow];
      n.x=margin/2+(n.treeX-.5)*(layout.width-margin);
      if(n.part) {
        const tier=labels[n.treeRow];
        labels[n.treeRow]=tier && tier!==n.tier ? -1 : n.tier;
      }
    }
    const height=machine?layout.machineHeight:first-rows.at(-1)+152;
    const top=machine?layout.machineCenter+height/2:first+76;
    return {cards,dense,top,height,rows,margin,scale,labels};
  }

  function sidebarOrder(items) {
    const roots=new Map(items.filter(growth.isRoot).map(n=>[n.branch,n.treeX]));
    return [...items].sort((a,b)=>a.branch!==b.branch ? roots.get(a.branch)-roots.get(b.branch) :
      a.treeRow-b.treeRow || a.treeX-b.treeX);
  }

  function graph(items,selected,layout,progressionIcon=() => "",route) {
    const {cards,top,height,rows,margin,scale,labels}=board(items,selected,layout),width=layout.width;
    const edges=cards.flatMap((node,to)=>[...(node.source?[node.source]:[]),...node.sources.filter(s=>s!==node.source)]
      .map(id=>({from:cards.findIndex(n=>n.id===id),to,supply:id===node.source}))).filter(e=>e.from>=0);
    const routes=route && route(cards.map(n=>[n.x-61*scale,-n.y-54*scale,n.x+61*scale,-n.y+54*scale]),
      edges.map(e=>[e.from,e.to]),[],[-317+margin,-357,317,selected.branch?161:height-top],6,layout.sideClearance);
    const lines=edges.map(({from,to,supply},i)=>{
      const a=cards[from],b=cards[to];
      const path=routes ? routes[i].strokes.map(points=>points.map(([x,y],k)=>`${k?"L":"M"}${x},${y}`).join(" ")).join(" "):
        `M${a.x},${-a.y}L${b.x},${-b.y}`;
      return `<path class="${supply?"supply":"requirement"}" data-from="${safe(a.id)}" data-to="${safe(b.id)}" d="${path}"/>`;
    });
    const captions=labels.map((tier,i)=>tier>0 && tier!==labels[i-1] ?
      `<span class="tier-caption" style="left:${50*margin/width}%;top:${100*(top-rows[i])/height}%">${tiers[tier-1]}</span>`:"").join("");
    const buttons=cards.map(n=>{
      const root=growth.isRoot(n);
      const title=root && !n.config.name?branches[n.branch]:n.name;
      const icon=progressionIcon(n);
      const status=n.id===selected.id?" selected":root && n.branch===selected.branch?" active-branch":"";
      return `<button class="tree-node${status}" data-action="select-node" data-id="${safe(n.id)}" draggable="true"
        style="left:${100*(n.x/width+.5)}%;top:${100*(top-n.y)/height}%" title="${safe(n.name)} · ${safe(n.summary)}">
        ${icon}<span style="--letters:${Math.max(6,[...title].length)}">${safe(title)}</span></button>`;
    });
    return `<div class="oath-graph"><div class="tree-graph" style="aspect-ratio:${width}/${height};--node-scale:${scale}">
      <svg aria-hidden="true" viewBox="${-width/2} ${-top} ${width} ${height}">${lines.join("")}</svg>${captions}${buttons.join("")}</div></div>`;
  }

  function inspector(item, data, schema, field, options) {
    if(item.track) return "";
    const price = (key,title,value) => field("oath-cost",key,title,value,"number");
    const currency = (path,t,label) => field("oath-cost",path+".currency",label,
      options(Object.keys(currencies),t.currency,currencies),"select");
    const tuning = (key,i) => field("oath-tuning",key+(i===undefined ? "" : "."+i),
      schema.fields[key].label,i===undefined ? data.tuning[key] : data.tuning[key][i],"number");
    const c = data.costs;
    let fields = "", page;
    if (item.id === "machine") {
      page = "machine";
      fields = currency("promote",c.promote,"整机共用币种")+tiers.map((name,i) =>
        `<details class="machine-tier" ${i===0 ? "open" : ""}><summary>${i+1} · ${name}自动机</summary>
         <div class="field-grid">${tuning("floorLevels",i)}${tuning("levelCaps",i)}</div>
         ${price("promote.costs."+i,i ? "本阶进阶费用" : "首次装配费用",c.promote.costs[i])}
         ${field("oath-lore","tier."+(i+1),"守城题记",data.lore?.["tier."+(i+1)] ?? "")}</details>`).join("");
    } else if (item.part) {
      page = "parts";
      const path = "improve."+item.part, t = c.improve[item.part];
      const tier = item.unlockIndex;
      fields = (item.source ? `<p class="info-note">联动机件 · ${parts[item.source.slice(5)]}受损会降低本件效率。</p>` : "")+
        (tier < 0 ? '<p class="info-note">基础机件随木制自动机装配。</p>' :
        field("oath-tuning","unlockTiers."+tier,"解锁机阶",options(tiers.map((_,i)=>i+1),data.tuning.unlockTiers[tier],
          Object.fromEntries(tiers.map((name,i)=>[i+1,name]))),"select"))+
        currency(path,t,"改良币种")+
        `<div class="line"><strong class="grow">逐级费用</strong>
          <button class="small-button" data-action="add-part-price" ${t.costs.length>=59?"disabled":""}>＋</button>
          <button class="small-button" data-action="remove-part-price" ${t.costs.length<=1?"disabled":""}>×</button></div>
         <div class="field-grid">${t.costs.map((v,i)=>price(path+".costs."+i,(i+1)+" 升 "+(i+2),v)).join("")}</div>`+
        field("oath-cost",path+".costs","批量填写 · 逗号分隔",t.costs.join(", ")) +
        price(path+".costIncrement","表后每级费用增量",t.costIncrement)+
        '<h3>机件性能</h3>'+item.tuningKeys.map(k=>tuning(k)).join("");
    } else {
      page = item.branch === "return" ? "rules" : "miracles";
      const path = "learn."+item.branch, t = c.learn[item.branch];
      if (item.node === 0) fields += currency("offer",c.offer,"各枝共用上供币种")+
        price("offer.costs."+item.branchIndex,"本枝上供费用",c.offer.costs[item.branchIndex]);
      fields += currency(path,t,"本枝共用研习币种")+price(path+".costs."+item.node,"研习费用",t.costs[item.node]);
      const keys = {descent:[["slowSeconds","slowScale"],["slowSeconds"],["echoScale"],["pierceMargin","finisherScale"]],
        shelter:[["shieldDivisor"],["enhancedDivisor"],[],["crisisPercent"]],
        judgment:[["markSeconds","markBonus"],[],[],["volleyRadius","finisherScale"]],
        return:[["lampDivisor"],["escortDivisor"],[],[]]};
      fields+=keys[item.branch][item.node].map(k=>tuning(k)).join("");
      if (item.branch === "return") {
        if (item.node === 2) fields += field("oath","protectedCoins","城仓基础保全金币",data.protectedCoins,"number");
        fields += field("oath","returnNodeMinutes","每个归途节点延长离线（分钟）",data.returnNodeMinutes,"number");
      }
    }
    return `<h3 class="section-title">成长数值</h3>
      <div class="stack">${fields}${item.id === "machine" ? "" : field("oath-lore",item.id,"守城题记",data.lore?.[item.id] ?? "")}
      <button class="secondary-button" data-action="oath-tab" data-tab="${page}">查看${{machine:"整机与维修",parts:"机件升级",miracles:"神迹效果",rules:"出征与离线"}[page]} →</button>
      <small class="muted">与自动机共用 oath.json，保存时一并写入。</small></div>`;
  }
  return {tracks,entries,inspector,graph,board,sidebarOrder};
})();
if (typeof module !== "undefined") module.exports = OathTree;
