const test = require("node:test");
const assert = require("node:assert/strict");
const {execFileSync} = require("node:child_process");
const fs = require("node:fs");
const path = require("node:path");
const tower = require("./oath-workbench.js");
const tree = require("./oath-tree.js");
const release = require("./release-editor.js");
const rollout = require("../../code/axmol/CastleGuard/Content/config/release.json");
const home = require("./planner-home.js");
const saved = require("../../code/axmol/CastleGuard/Content/config/oath.json");
const python = process.env.CG_PYTHON || (process.platform === "win32" ? "python" : "python3");
const schema = JSON.parse(execFileSync(python, ["-c",
  "import json; from oath_schema import describe_oath; print(json.dumps(describe_oath()))"], {cwd:__dirname, encoding:"utf8"}));

// Topology tests need a stable starting layout even after a designer saves a different valid board.
const production={...saved,tree:structuredClone(schema.layout.defaults),
  tuning:{...saved.tuning,unlockTiers:structuredClone(schema.fields.unlockTiers.default)}};
test("the current saved boards expose every card, including added nodes and renamed branches",()=>{
  assert.equal(tower.validate(saved,schema),"");
  const ids=[];
  for (const track of ["oath","miracles"]) {
    const items=tree.entries(track,saved,schema.layout);
    for(const item of items) {
      ids.push(item.id);
      const html=tree.graph(items,item,schema.layout,()=>"");
      assert.ok(html.includes('data-id="'+item.id+'"'));
      assert.ok(!html.includes("NaN"));
    }
  }
  assert.deepEqual(ids.sort(),saved.tree.map(n=>n.id).sort());
});

test("planner routes expose the tower and track only the tower draft on its card", () => {
  const html = home.render({levels:{data:{levels:[]}}, tree:{data:{upgrades:[],skills:[]}},
    monsters:{data:{monsters:{}}}, oath:{data:production}, release:{data:rollout}}, {oath:true});
  assert.match(html,/data-mode="oath"[^]*自动机[^]*有未保存修改/);
  const index = fs.readFileSync(path.join(__dirname,"index.html"),"utf8");
  assert.match(index,/id="mode-oath"/);
  assert.match(index,/src="\/oath-workbench.js"/);
  const sidebar = tower.sidebar("machine");
  for (const page of Object.keys(tower.pages)) assert.ok(sidebar.includes('data-tab="'+page+'"'));
  assert.match(tower.inspector(production,"orders",[{}, {presence:"boss"}]), /data-index="1">第 2 关 · 首领演出/);
});

test("offline recovery distinguishes first clears from every other result", () => {
  const labels = {};
  const data = {...production, advancePercent:99, repeatPercent:60};
  tower.render(data,schema,"rules",(scope,key,label,value)=>{
    if (scope === "oath") labels[key] = [label,value];
    return "";
  },()=>"");
  assert.deepEqual(labels.advancePercent,["首通回收率 %",99]);
  assert.deepEqual(labels.repeatPercent,["非首通回收率 %",60]);
  assert.equal(tower.validate(data,schema),"");
  assert.equal(tower.validate({...data,advancePercent:59},schema),"非首通回收率不能高于首通回收率");
});

test("the actual forms cover every editable production leaf exactly once", () => {
  assert.equal(tower.validate(production,schema),"");
  const seen = [];
  const field = (scope,key) => {
    seen.push(({ "oath-cost":"costs.", "oath-lore":"lore.", "oath-tuning":"tuning.", oath:"" })[scope]+key);
    return "";
  };
  for (const page of Object.keys(tower.pages)) {
    const html = tower.render(production,schema,page,field,()=>"");
    for (const match of html.matchAll(/data-scope="oath-tuning" data-field="([^"]+)"/g)) field("oath-tuning",match[1]);
  }
  const expected = [];
  function visit(value,key) {
    if (key === "version" || key === "tree") return; // Tree fields have their own editor and round-trip tests.
    // Variable length improvement prices use one comma-separated input.
    if (typeof value !== "object" || /^costs\.improve\.\w+\.costs$/.test(key)) expected.push(key);
    else for (const [part,item] of Object.entries(value)) visit(item,key ? key+"."+part : part);
  }
  visit(production,"");
  assert.deepEqual(seen.sort(),expected.sort());
});

test("an older tuning table fills only absent fields, new declarations need no handwritten form", () => {
  const old = structuredClone(production);
  delete old.tuning;
  delete old.returnNodeMinutes;
  delete old.regroupSeconds;
  const info = structuredClone(schema);
  info.fields.newGain = {...info.fields.reloadGain, section:"扩展试验",default:0.004};
  tower.normalize(old,info);
  assert.equal(old.returnNodeMinutes,0);
  assert.equal(old.regroupSeconds,30);
  old.regroupSeconds = 0;
  tower.normalize(old,info);
  assert.equal(old.regroupSeconds,0);
  assert.equal(tower.validate(old,info),"");
  for (const regroupSeconds of [-1,1.5,3601])
    assert.match(tower.validate({...old,regroupSeconds},info),/regroupSeconds/);
  assert.equal(old.tuning.newGain,0.004);
  assert.match(tower.render(old,info,"machine",() => "",() => ""),/data-field="newGain"/);
  old.tuning.newGain = 0;
  tower.normalize(old,info);
  assert.equal(old.tuning.newGain,0);
  assert.equal(tower.validate(old,info),"");
});

test("tuning bounds, array indices and coupled edits follow the game schema", () => {
  const draft = structuredClone(production);
  const set = (key,value) => tower.setTuning(draft.tuning,schema,key,String(value));
  for (const [key,f] of Object.entries(schema.fields)) {
    const names = f.kind === "ROW" ? f.default.map((_,i) => key+"."+i) : [key];
    for (const name of names) {
      for (const edge of [f.low,f.high]) assert.equal(set(name,edge),"",name);
      const saved = structuredClone(draft.tuning);
      for (const bad of ["", "NaN",f.low-1,f.high+1,...(f.kind === "FLOAT" ? [] : [f.low+0.5])]) {
        assert.ok(set(name,bad),name);
        assert.deepEqual(draft.tuning,saved);
      }
    }
  }
  for (const bad of ["unknown","floorLevels","floorLevels.6","reloadBase.0","floorLevels.0.b"]) assert.ok(set(bad,1));
  draft.tuning = structuredClone(production.tuning);
  for (const [a,b,msg] of schema.pairs) {
    const copy = structuredClone(production);
    const field = schema.fields[a];
    if (field.kind === "ROW") {
      copy.tuning[a].fill(field.high);
      copy.tuning[b].fill(schema.fields[b].low);
    } else {
      copy.tuning[a] = field.high;
      copy.tuning[b] = schema.fields[b].low;
    }
    assert.equal(tower.validate(copy,schema),msg);
  }
  assert.equal(set("energyCost",6),"");
  assert.equal(set("energyCap",7),"");
  assert.equal(tower.validate(draft,schema),"");
});

test("tower skill trees expose each tier, part, branch price and caption without rollout fields", () => {
  const data = structuredClone(production);
  const ids = new Set(), fields = [];
  for (const track of ["oath","miracles"]) {
    const nodes = tree.entries(track,data,schema.layout);
    assert.equal(nodes.length,track === "oath" ? 12 : 16);
    for (const node of nodes) {
      assert.ok(!ids.has(node.id));
      ids.add(node.id);
      for (const parent of node.sources ?? []) assert.ok(ids.has(parent));
      tree.inspector(node,data,schema,(scope,key) => {
        assert.ok(scope.startsWith("oath"));
        fields.push(key);
        return "";
      },()=>"");
    }
  }
  for (const key of Object.keys(data.lore).filter(k=>k!=="prayer")) assert.ok(fields.includes(key));
  for (const key of Object.keys(data.costs.improve)) assert.ok(fields.includes("improve."+key+".costs"));
  assert.ok(fields.includes("learn.return.costs.3"));
  assert.ok(fields.includes("promote.costs.5"));
  assert.equal(tower.setTuning(data.tuning,schema,"unlockTiers.0","4"),"");
  assert.equal(tree.entries("oath",data,schema.layout).find(n=>n.id==="part.tracker").summary,"精密解锁");
  assert.equal(tower.validate(data,schema),"");
});

test("release settings and weight validation are separate from the real skill and gameplay tables", () => {
  assert.equal(release.validate(rollout),"");
  assert.deepEqual(release.totals(rollout),{worldWeights:100,ritualWeights:100});
  const keys = [];
  release.render(rollout,(scope,key) => {
    assert.equal(scope,"release");
    keys.push(key.split(".")[0]);
    return "";
  });
  assert.equal(keys.length,8);
  assert.deepEqual(new Set(keys),new Set(Object.keys(rollout.oath)));
  for (const key of keys) assert.ok(!Object.hasOwn(production,key));
  for (const change of [{worldWeights:[0,0,0]}, {ritualWeights:[33,33,35]}, {autonomyPercent:-1}, {castingPercent:3.5}])
    assert.ok(release.validate({...rollout,oath:{...rollout.oath,...change}}));
});

test("tower uses the in-game slots and four supply links independently of unlock tiers", () => {
  const data=structuredClone(production);
  const slots=()=>tree.entries("oath",data,schema.layout);
  const cards=slots();
  assert.deepEqual(cards.map(c=>c.name),["整机","旋转齿盘","动力机构","制动器",
    "拉弦绞盘","观测镜","追踪机构","稳定机构","测距仪","机械计算器","指挥中枢","魔导核心"]);
  assert.deepEqual(cards.filter(c=>c.source).map(c=>[c.source,c.id]),[
    ["part.ring","part.winch"],["part.brake","part.stabilizer"],
    ["part.lens","part.computer"],["part.lens","part.command"]]);
  data.tuning.unlockTiers.fill(1);
  const geometry=items=>items.map(c=>[c.id,c.source,c.treeX,c.treeRow]);
  assert.deepEqual(geometry(slots()),geometry(cards));
  const html=tree.graph(cards,cards[0],schema.layout);
  assert.equal(html.match(/data-action="select-node"/g).length,12);
  assert.equal(html.match(/data-from=/g).length,4);
});

test("miracle overview shows four roots and expands just the selected branch like the game", () => {
  const cards=tree.entries("miracles",production,schema.layout);
  for (const selected of cards) {
    const html=tree.graph(cards,selected,schema.layout,()=>"");
    assert.equal(html.match(/data-action="select-node"/g).length,7);
    assert.equal(html.match(/data-from=/g).length,4);
    for (const c of cards) assert.equal(html.includes('data-id="'+c.id+'"'),!c.node || c.branch===selected.branch);
    assert.ok(html.includes('data-id="'+selected.id+'"'));
  }
});

const growth = require("./tower-growth.js");
test("all built-in cards expose a saved position and retain stable IDs when moved",()=>{
  const data=structuredClone(production);
  const run=(id,action,value)=>growth.change(data,schema,id,action,value);
  const node=id=>data.tree.find(n=>n.id===id);
  const initial=structuredClone(data.tree);
  assert.equal(growth.validate(initial,schema),"");
  for (const track of ["oath","miracles"]) {
    for(const n of tree.entries(track,data,schema.layout)) {
      assert.equal(n.config,node(n.id));
      assert.equal(n.treeX,n.config.treeX);
      assert.equal(n.treeRow,n.config.treeRow);
    }
  }
  const x=node("part.motor").treeX;
  assert.ok(run("part.ring","move",{treeX:x}).error);
  assert.deepEqual(data.tree,initial);
  assert.ok(!run("part.ring","swap","part.motor").error);
  assert.equal(node("part.ring").treeX,x);
  assert.ok(!run("part.motor","swap","part.ring").error);
  assert.deepEqual(data.tree,initial);
  assert.ok(!run("part.motor","position-preset","row-distribute").error);
  assert.equal(node("part.brake").treeX,.88);
  assert.ok(!run("part.motor","move",{treeRow:3,treeX:.5}).error);
  assert.ok(!run("part.motor","reset-position").error);
  assert.ok(run("machine","delete-node").error);
  assert.ok(run("miracle.return.0","move",{treeRow:1}).error);
  assert.ok(run("miracle.return.3","move",{treeRow:1}).error);
  assert.ok(!run("miracle.return.3","position-preset","parent-align").error);
  assert.ok(!run("miracle.return.3","position-preset","canvas-center").error);
  assert.ok(!run("miracle.return.0","swap","miracle.shelter.0").error);
  assert.deepEqual(data.costs,production.costs);
});

test("new nodes, multi-effects, prerequisite levels, deletion and stable references survive serialization",()=>{
  for(const parent of ["part.ring","miracle.descent.0"]){
    const data=structuredClone(production);
    const run=(id,action,value,index)=>growth.change(data,schema,id,action,value,index);
    const added=run(parent,"add-child-node");
    assert.ok(added.created);
    const id=added.id;
    const current=()=>data.tree.find(n=>n.id===id);
    assert.equal(current().prerequisites[0].id,parent);
    assert.ok(!run(id,"add-effect").error);
    assert.ok(!run(id,"add-upgrade-level").error);
    assert.equal(current().effects.length,2);
    assert.ok(current().effects.every(e=>e.values.length===2));
    assert.ok(!run(id,"field",{key:"levelMode",raw:"infinite"}).error);
    assert.ok(!run(id,"field",{key:"costIncrement",numeric:true,raw:"22"}).error);
    assert.ok(!run(id,"field",{key:"effects.0.values.1",numeric:true,raw:"6"}).error);
    assert.ok(!run(id,"field",{key:"icon",raw:"agility"}).error);
    assert.ok(!run(id,"field",{key:"unlockStage",numeric:true,raw:"7"}).error);
    assert.equal(tower.validate(JSON.parse(JSON.stringify(data)),schema),"");
    if(parent.startsWith("miracle")) {
      const child=run(id,"add-child-node");
      assert.ok(child.created);
      assert.ok(run(id,"delete-node").error);
      assert.equal(run(id,"rename","new_bonus").id,"new_bonus");
      assert.equal(data.tree.find(n=>n.id===child.id).prerequisites[0].id,"new_bonus");
      assert.ok(!run(child.id,"delete-node").error);
      assert.ok(!run("new_bonus","delete-node").error);
    } else {
      assert.ok(!run(id,"remove-upgrade-level").error);
      assert.ok(!run(id,"delete-effect",null,1).error);
      assert.ok(!run(id,"delete-node").error);
    }
    assert.deepEqual(data,production);
  }
});

test("older tower documents without a layout inherit the game defaults without changing prices", ()=>{
  const old=structuredClone(production);
  delete old.tree;
  tower.normalize(old,schema);
  assert.deepEqual(old.tree,schema.layout.defaults);
  assert.notEqual(old.tree,schema.layout.defaults);
  assert.deepEqual(old.costs,production.costs);
  assert.equal(tower.validate(old,schema),"");
});

test("tower extension curves support the workshop operations and reject conflicting setters",()=>{
  const data=structuredClone(production);
  const {id}=growth.change(data,schema,"part.ring","add-child-node");
  const edit=(key,raw,numeric=false)=>growth.change(data,schema,id,"field",{key,raw,numeric});
  assert.ok(!edit("effects.0.operation","multiply").error);
  assert.ok(!edit("effects.0.values.0","1.12",true).error);
  assert.ok(edit("effects.0.values.0","0",true).error);
  assert.ok(!edit("levelMode","infinite").error);
  assert.ok(!edit("effects.0.growth","exponential").error);
  assert.equal(data.tree.at(-1).effects[0].increment,1);
  assert.ok(edit("effects.0.increment","-1",true).error);
  assert.ok(!edit("effects.0.operation","set").error);
  const other=growth.change(data,schema,"machine","add-node");
  assert.match(growth.change(data,schema,other.id,"field",{key:"effects.0.operation",raw:"set"}).error,/基础值/);
});

test("arranging a tower board preserves ranks and order, follows parents, and only touches visible columns",()=>{
  const data=structuredClone(production);
  const run=(id,action,value)=>growth.change(data,schema,id,action,value);
  const node=id=>data.tree.find(n=>n.id===id);
  const layout=schema.layout;
  for(const n of data.tree) assert.equal(run(n.id,"align-board").unchanged,true);
  assert.ok(!run("part.motor","swap","part.ring").error);
  const added=run("part.lens","add-child-node");
  assert.ok(added.created);
  assert.ok(!run(added.id,"move",{treeX:.84,treeRow:6}).error);
  assert.ok(!run("part.ring","field",{key:"treeX",numeric:true,raw:".64"}).error);
  const saved=structuredClone(data);
  assert.ok(!run("machine","align-board").error);
  assert.equal(node(added.id).treeX,node("part.lens").treeX);
  const ordered=tree.sidebarOrder(tree.entries("oath",data,layout));
  assert.deepEqual(ordered.slice(0,4).map(n=>n.id),["machine","part.motor","part.ring","part.brake"]);
  const stripX=d=>({...d,tree:d.tree.map(({treeX,...n})=>n)});
  assert.deepEqual(stripX(data),stripX(saved));
  assert.ok(run(added.id,"align-board").unchanged);
  const descent="miracle.descent.",shelter="miracle.shelter.";
  assert.ok(!run(descent+"1","move",{treeRow:1,treeX:.16}).error);
  assert.ok(!run(shelter+"1","move",{treeRow:1,treeX:.17}).error);
  assert.ok(!run(descent+"0","swap",shelter+"0").error);
  assert.ok(!run(descent+"1","align-board").error);
  assert.equal(node(shelter+"1").treeX,.17);
  assert.equal(node(descent+"1").treeX,Number((.5-layout.columnStep/layout.width).toFixed(8)));
  assert.equal(node(descent+"3").treeX,.5);
  const branches=tree.sidebarOrder(tree.entries("miracles",data,layout));
  assert.deepEqual(branches.slice(0,4).map(n=>n.id),[0,1,2,3].map(i=>shelter+i));
  assert.equal(growth.validate(data.tree,schema),"");
});

test("machine and miracle boards leave room for labels, selected cards, prayer and purchases",()=>{
  const {layout}=schema;
  const data=structuredClone(production);
  const board=track=>{
    const items=tree.entries(track,data,layout);
    return tree.board(items,items[0],layout);
  };
  const machine=board("oath");
  assert.deepEqual(machine.rows,[307,209,111,13,-85,-183]);
  assert.equal(machine.margin,64);
  assert.ok(growth.change(data,schema,"part.core","add-child-node").created);
  assert.ok(!growth.change(data,schema,"miracle.descent.3","field",{key:"treeRow",raw:"3",numeric:true}).error);
  const extra=board("oath"),dense=board("miracles");
  assert.equal(extra.rows.length,7);
  assert.equal(dense.rows.length,4);
  assert.ok(dense.rows[3]-65>layout.prayerY+29);
  for(const b of [machine,extra,dense]) {
    assert.equal(b.rows[0]-b.rows[1],b.rows[1]-b.rows[2]);
    for(const a of b.cards) {
      assert.ok(a.x-66*b.scale>b.margin-layout.width/2);
      assert.ok(a.y+64*b.scale<365 && a.y-64*b.scale>-239);
      for(const c of b.cards) if(a!==c)
        assert.ok(Math.abs(a.x-c.x)>132*b.scale || Math.abs(a.y-c.y)>118*b.scale);
    }
  }
});

test("one machine node owns all six prices, and changing installation moves only the machine layout",()=>{
  const data=structuredClone(production);
  data.tuning.unlockTiers=[2,3,3,2,4,5];
  const items=()=>tree.entries("oath",data,schema.layout);
  const board=()=>tree.board(items(),items()[0],schema.layout);
  const other=structuredClone(data.tree.filter(n=>n.id.startsWith("miracle.")));
  const html=tree.graph(items(),items()[0],schema.layout);
  assert.equal(html.match(/data-id="machine"/g).length,1);
  assert.equal(html.match(/class="tier-caption"/g).length,5);
  const fields=[];
  tree.inspector(items()[0],data,schema,(_,key)=>fields.push(key),()=>"");
  for(let i=0;i<6;i++) for (const k of ["promote.costs."+i,"floorLevels."+i,"levelCaps."+i,"tier."+(i+1)])
    assert.equal(fields.filter(key=>key===k).length,1);
  function checkOrder() {
    const cards=board().cards;
    for(const a of cards) for(const b of cards) if(a.tier<b.tier) assert.ok(a.y>b.y);
    assert.equal(growth.validate(data.tree,schema),"");
    assert.deepEqual(data.tree.filter(n=>n.id.startsWith("miracle.")),other);
  }
  checkOrder();
  assert.ok(!growth.change(data,schema,"part.winch","move",{treeX:.20}).error);
  assert.equal(tower.editTuning(data,schema,"unlockTiers.0","4"),"");
  assert.equal(items().find(n=>n.part==="winch").treeX,.20);
  assert.equal(items().find(n=>n.part==="tracker").treeRow,items().find(n=>n.part==="command").treeRow);
  checkOrder();
  assert.equal(tower.editTuning(data,schema,"unlockTiers.0","6"),"");
  assert.equal(board().rows.length,7);
  checkOrder();
  for(let i=0;i<6;i++) assert.equal(tower.editTuning(data,schema,"unlockTiers."+i,"1"),"");
  assert.equal(board().rows.length,3);
  checkOrder();
  const snapshot=structuredClone(data);
  assert.ok(tower.editTuning(data,schema,"unlockTiers.3","7"));
  assert.deepEqual(data,snapshot);
  assert.ok(!growth.change(data,schema,"part.motor","swap","part.brake").error);
  assert.ok(!growth.change(data,schema,"machine","order-machine").error);
  const row=tree.sidebarOrder(items()).slice(0,4);
  assert.deepEqual(row.map(n=>n.id),["machine","part.ring","part.brake","part.motor"]);
});

test("machine extensions follow their required tier and respect manual coordinates until organized",()=>{
  const data=structuredClone(production);
  data.tuning.unlockTiers=[2,3,3,2,4,5];
  const run=(id,action,value)=>growth.change(data,schema,id,action,value);
  const {id}=run("machine","add-child-node");
  const node=id=>data.tree.find(n=>n.id===id);
  assert.ok(!run(id,"field",{key:"prerequisites.0.level",numeric:true,raw:"5"}).error);
  assert.ok(!run("machine","order-machine").error);
  assert.equal(node(id).treeRow,node("part.core").treeRow);
  assert.ok(!run(id,"move",{treeRow:6,treeX:.36}).error);
  const saved=JSON.parse(JSON.stringify(data));
  tower.normalize(saved,schema);
  assert.deepEqual(saved.tree,data.tree);
  assert.equal(growth.validate(data.tree,schema),"");
});

test("tower cards use exact game frames, custom icons, and native defaults after reset",()=>{
  const data=structuredClone(production);
  const items=()=>["oath","miracles"].flatMap(t=>tree.entries(t,data,schema.layout));
  assert.equal(items().length,28);
  for(const n of items()) assert.equal(n.frame,schema.layout.frames[n.id]);
  const {id}=growth.change(data,schema,"machine","add-node");
  for(const [key,expected] of [["machine","oath/bell"],["part.tracker","oath/part-5"],
    ["miracle.judgment.0","result/target"],["miracle.return.2","choice/supplies"],[id,"oath/faith"]]) {
    for(const [raw,frame] of [["agility","progression/agility"],["",expected]]) {
      assert.ok(!growth.change(data,schema,key,"field",{key:"icon",raw}).error);
      assert.equal(items().find(n=>n.id===key).frame,frame);
    }
  }
});
