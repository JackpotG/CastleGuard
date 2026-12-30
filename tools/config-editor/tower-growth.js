"use strict";
// Mutation and validation of the two tower boards. The workshop owns shared presets and ID rules.
const TowerGrowth = (() => {
  const upgrade = typeof module !== "undefined" ? require("./upgrade-editor.js") : UpgradeEditor;
  const position = typeof module !== "undefined" ? require("./tree-position.js") : TreePosition;
  const isRoot = n => n.id.startsWith("miracle.") && n.id.endsWith(".0");
  const group = n => n.track || (n.id.startsWith("miracle.") ? n.id.split(".")[1] : "machine");
  const visible = (n, selected) => group(n) === group(selected) || (group(selected)!=="machine" && isRoot(n));
  const cap = n => n.track ? n.levelMode==="infinite" ? 1000000 : n.costs.length :
    n.id==="machine" ? 6 : n.id.startsWith("part.") ? 60 : 1;
  const int = (value,low,high) => Number.isInteger(value) && value>=low && value<=high;
  const at = (rows,id) => rows.find(n=>n.id===id);
  const maxRow = (node,layout) => group(node)==="machine" ? layout.machineRows-1 : 3;
  const parts=typeof module!=="undefined"?require("./oath-editor.js").parts:OathEditor.parts;
  const advanced=Object.keys(parts).slice(5).map(key=>"part."+key);
  const unlockIndex = id => advanced.indexOf(id);
  const installTier = (id,tuning) => tuning.unlockTiers[unlockIndex(id)] ?? 1;

  // Built-in parts use their installation tier. Paid extensions can also require a parent level.
  function machineTiers(cards,tuning) {
    const tiers=new Map();
    for(const n of cards) {
      let tier=installTier(n.id,tuning);
      if(n.track && n.prerequisites.length) {
        const gates=n.prerequisites.map(r=>{
          if(r.id==="machine") return r.level;
          const parent=tiers.get(r.id);
          if(!r.id.startsWith("part.")) return parent;
          const cap=tuning.levelCaps.findIndex(limit=>limit>=r.level);
          return Math.max(parent,cap<0?6:cap+1);
        });
        tier=n.any?Math.min(...gates):Math.max(...gates);
      }
      tiers.set(n.id,tier);
    }
    return tiers;
  }

  function column(row,index,layout) {
    const spacing=layout.columnStep/layout.width*(row.length===2?2:1);
    return .5+(index-(row.length-1)/2)*spacing;
  }

  // Store the result in the editable coordinates. Supply links do not gate installation.
  function orderMachine(rows,tuning,layout) {
    const cards=rows.filter(n=>group(n)==="machine").sort((a,b)=>a.treeRow-b.treeRow || a.treeX-b.treeX);
    const tiers=machineTiers(cards,tuning);
    const pending=new Set(cards);
    const ordered=[...cards].sort((a,b)=>Number(b.id==="machine")-Number(a.id==="machine") || tiers.get(a.id)-tiers.get(b.id) ||
      (a.unlockStage||0)-(b.unlockStage||0));
    const placed=new Set();
    const groups=[];
    while(pending.size) {
      const ready=ordered.filter(n=>pending.has(n) && n.prerequisites.every(r=>placed.has(r.id)));
      if(!ready.length) return false;
      const tier=tiers.get(ready[0].id);
      const layer=ready.filter(n=>tiers.get(n.id)===tier).slice(0,4);
      for(const n of layer) { placed.add(n.id);pending.delete(n); }
      groups.push(layer);
    }
    if(groups.length>layout.machineRows) return false;
    // Keep the designer's X adjustments when a row moves intact.
    const previous=groups.map(row=>cards.filter(n=>n.treeRow===row[0].treeRow));
    groups.forEach((row,i)=>{
      const intact=row.length===previous[i].length && row.every((n,j)=>n===previous[i][j]);
      row.forEach((n,j)=>{
        n.treeRow=i;
        if(!intact) n.treeX=Number(column(row,j,layout).toFixed(8));
      });
    });
    return true;
  }

  // Work from the top down so a lone child follows its parents' new positions.
  function alignBoard(rows,selected,layout) {
    const cards=rows.filter(n=>visible(n,selected));
    let changed=false;
    for(let layer=0;layer<=maxRow(selected,layout);layer++) {
      const row=cards.filter(n=>n.treeRow===layer).sort((a,b)=>a.treeX-b.treeX);
      row.forEach((n,i)=>{
        let x=column(row,i,layout);
        if(row.length===1 && n.prerequisites.length)
          x=position.plan(cards,n,"parent-align").updates[0]?.[1] ?? n.treeX;
        const next=Number(x.toFixed(8));
        if(n.treeX!==next) { n.treeX=next; changed=true; }
      });
    }
    return changed;
  }

  function validate(rows,schema) {
    if (!Array.isArray(rows) || !schema.layout.defaults.every(n=>at(rows,n.id)) ||
        new Set(rows.map(n=>n.id)).size!==rows.length) return "钟楼原有节点缺失或节点 ID 重复";
    const setters=new Set();
    for (const node of rows) {
      const title=node.name || node.id;
      const last=maxRow(node,schema.layout);
      if (!int(node.treeRow,0,last) || !(node.treeX>=.12 && node.treeX<=.88)) return title+" 的层级应在 0 至 "+last+"，横向位置应在 0.12 至 0.88";
      if (group(node)!=="machine" && (isRoot(node)!==(node.treeRow===0) || (!isRoot(node) && !node.prerequisites.length)))
        return "神迹与归途的入口须在首层，分支节点至少需要一个前置";
      const collision=rows.find(n=>n!==node && visible(n,node) && n.treeRow===node.treeRow && Math.abs(n.treeX-node.treeX)<.21-1e-6);
      if (collision) return title+" 与 "+(collision.name || collision.id)+" 位置重叠，可直接互换位置";
      if (!int(node.unlockStage??0,0,99999) || !int(node.initialLevel??0,0,cap(node))) return title+" 的解锁关卡或初始等级无效";
      const seen=new Set();
      for (const req of node.prerequisites) {
        const parent=at(rows,req.id);
        if (!parent || seen.has(req.id) || group(node)!==group(parent) || parent.treeRow>=node.treeRow || !int(req.level,1,cap(parent)))
          return title+" 的前置须在同一枝的上层，且等级有效、节点不重复";
        seen.add(req.id);
      }
      for (const [key,size] of Object.entries({name:12,description:120,lockedDescription:120,lore:100})) {
        const value=node[key]??"";
        if ([...value].length>size || /[\r\n\0]/.test(value)) return title+" 的文字须为 "+size+" 字内单行";
      }
      if (!node.track) continue;
      if (!node.name?.trim() || upgrade.normalizeId(node.id)!==node.id) return "请填写扩展节点名称与有效 ID";
      if (!int(node.costs.length,1,4096) || !node.costs.every(v=>int(v,0,1000000)) || !int(node.costIncrement,0,1000000))
        return title+" 需要有效的逐级价格和增量";
      if (!node.effects.length || new Set(node.effects.map(e=>e.attribute)).size!==node.effects.length) return "至少保留一种效果，属性不能重复";
      for(const effect of node.effects) {
        const {attribute,operation="add",growth="linear",values,increment}=effect;
        const spec=schema.fields[attribute];
        if(!schema.layout.bonuses.includes(attribute) || !["set","add","multiply"].includes(operation) ||
           !["linear","exponential"].includes(growth) || values.length!==node.costs.length ||
           ![...values,increment].every(v=>Number.isFinite(v) && Math.abs(v)<=1e6)) return "效果曲线的长度或数值类型有误";
        if(operation==="set") {
          if(setters.has(attribute)) return spec.label+" 只能有一个设置基础值的效果";
          setters.add(attribute);
          if(values.some(v=>v<spec.low || v>spec.high)) return spec.label+" 超出属性范围";
        }
        if(operation==="multiply" && (values.some(v=>v<=0) || increment<0)) return "倍率须大于 0，表后增量不能为负";
        if(growth==="exponential" && increment<=0) return "表后成长倍率须大于 0";
        if(operation!=="multiply" && spec.kind==="INT" &&
           (values.some(v=>!Number.isInteger(v)) || (growth==="linear" && !Number.isInteger(increment)))) return spec.label+" 需要整数";
      }
    }
    return "";
  }

  function free(rows,target,layout,first,ideally=.5) {
    const others=rows.filter(n=>n!==target && visible(n,target));
    for (let row=first;row<=maxRow(target,layout);row++) {
      const xs=[ideally,.5,.25,.75,.12,.88,.37,.63,...others.flatMap(n=>[n.treeX-.22,n.treeX+.22])];
      const x=xs.filter(v=>v>=.12 && v<=.88 && !others.some(n=>n.treeRow===row && Math.abs(n.treeX-v)<.21-1e-6))
        .sort((a,b)=>Math.abs(a-ideally)-Math.abs(b-ideally))[0];
      if (x!==undefined) return {treeRow:row,treeX:Number(x.toFixed(6))};
    }
  }

  function create(rows,selected,child,layout) {
    const track=group(selected);
    const parent=child ? selected : track==="machine" ? null : at(rows,"miracle."+track+".0");
    let i=1;
    while(at(rows,"growth_"+i)) i++;
    const node={id:"growth_"+i,track,name:"新研习",icon:"strength",any:false,
      prerequisites:parent?[{id:parent.id,level:1}]:[],levelMode:"finite",costs:[10],costIncrement:0,
      currency:track==="machine" ? "coins" : "faith",initialLevel:0,unlockStage:0,
      effects:[{attribute:track==="machine"?"turnBase":"firstFaith",values:[1],increment:0}]};
    const spot=free(rows,node,layout,parent?parent.treeRow+1:0,parent?.treeX);
    if(!spot) return {error:"下方没有空位，请先调整位置。每层最多四张卡片。"};
    Object.assign(node,spot);
    rows.push(node);
    return {id:node.id,created:true};
  }

  // All multi-node changes are staged, so invalid moves never disturb the current draft.
  function change(data,schema,id,action,value,index=0) {
    const rows=structuredClone(data.tree), node=at(rows,id);
    if(!node) return {error:"未选中节点"};
    let result={id};
    const parentChoices=()=>rows.filter(n=>group(n)===group(node) && n.id!==id &&
      !node.prerequisites.some(req=>req.id===n.id) && n.treeRow<node.treeRow);
    if (action==="add-node" || action==="add-child-node") result=create(rows,node,action==="add-child-node",schema.layout);
    else if (action==="order-machine") {
      if(!orderMachine(rows,data.tuning,schema.layout)) return {error:"按机阶分层后超过可用行数，已保留原位置"};
      if(rows.every((n,i)=>n.treeRow===data.tree[i].treeRow && n.treeX===data.tree[i].treeX)) return {id,unchanged:true};
    }
    else if (action==="align-board") {
      if (!alignBoard(rows,node,schema.layout)) return {id,unchanged:true};
    } else if (action==="delete-node") {
      if (!node.track) return {error:"游戏基础节点需保留"};
      if (rows.some(n=>n.prerequisites.some(r=>r.id===id))) return {error:"请先移除子节点的前置引用"};
      rows.splice(rows.indexOf(node),1);
      result.id=group(node)==="machine"?"machine":"miracle."+group(node)+".0";
    } else if (action==="swap") {
      const other=at(rows,value);
      if (!other || !visible(other,node)) return {error:"只能互换当前页面的节点"};
      for (const k of ["treeRow","treeX"]) [node[k],other[k]]=[other[k],node[k]];
    } else if (action==="move") {
      Object.assign(node,value);
    } else if (action==="reset-position") {
      const initial=at(schema.layout.defaults,id);
      if(!initial) return {error:"扩展节点没有内置位置"};
      node.treeX=initial.treeX;
      node.treeRow=initial.treeRow;
    } else if (action==="position-preset") {
      const projected=rows.filter(n=>visible(n,node)).map(n=>{
        const supply=schema.layout.supplies[n.id.slice(5)];
        return supply && !n.prerequisites.length ? {...n,prerequisites:[{id:"part."+supply,level:1}]} : n;
      });
      const plan=position.plan(projected,at(projected,id),value);
      if(plan.error) return plan;
      for(const [key,x] of plan.updates) at(rows,key).treeX=x;
    } else if (action==="add-prerequisite") {
      const parent=parentChoices().sort((a,b)=>b.treeRow-a.treeRow)[0];
      if(!parent || id==="machine") return {error:"请先将本节点放到前置节点的下一层"};
      node.prerequisites.push({id:parent.id,level:1});
    } else if (action==="delete-prerequisite") node.prerequisites.splice(index,1);
    else if (action==="add-upgrade-level") {
      node.costs.push(node.costs.at(-1));
      for (const e of node.effects) e.values.push(e.values.at(-1));
    } else if (action==="remove-upgrade-level") {
      if(node.costs.length<=1) return {error:"至少保留一级"};
      node.costs.pop();
      for(const e of node.effects) e.values.pop();
      node.initialLevel=Math.min(node.initialLevel??0,cap(node));
    } else if (action==="add-effect") {
      const attribute=schema.layout.bonuses.find(k=>!node.effects.some(e=>e.attribute===k));
      if(!attribute) return {error:"已经添加全部可用属性"};
      node.effects.push({attribute,values:node.costs.map(()=>1),increment:0});
    } else if (action==="delete-effect") node.effects.splice(index,1);
    else if (action==="rename") {
      const key=upgrade.normalizeId(value);
      if (!node.track || !key || !upgrade.renameId({upgrades:rows},node,key)) return {error:"ID 无效或重复"};
      result.id=key;
    } else if (action==="field") {
      const {key,raw,numeric,autoId}=value;
      if(numeric && !raw.trim()) return {error:"请填写有效数值"};
      const keys=key.split("."),last=keys.pop();
      const target=keys.reduce((v,k)=>v[k],node);
      target[last]=numeric?Number(raw):last==="any"?raw==="any":raw;
      if(last==="treeRow" && Number.isInteger(node.treeRow)) {
        const spot=free(rows,node,schema.layout,node.treeRow,node.treeX);
        if(spot?.treeRow===node.treeRow) node.treeX=spot.treeX;
      }
      if (last==="id") target.level=1;
      if (last==="growth" && raw==="exponential" && target.increment<=0) target.increment=1;
      if (last==="name" && autoId && node.track) {
        const proposed=upgrade.suggestId({upgrades:rows},node,raw).id;
        if (proposed && upgrade.renameId({upgrades:rows},node,proposed)) result.id=proposed;
      }
    } else return {error:"未知节点操作"};
    if(result.error) return result;
    const error=validate(rows,schema);
    if (error) return {error};
    data.tree=rows;
    return result;
  }
  return {validate,group,isRoot,visible,cap,change,maxRow,unlockIndex,installTier,orderMachine};
})();
if(typeof module!=="undefined") module.exports=TowerGrowth;
