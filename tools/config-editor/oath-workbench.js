"use strict";
// The section controls layout only. Fields and legacy values come from the game declarations.
const OathWorkbench = (() => {
  const editor = typeof module !== "undefined" ? require("./oath-editor.js") : OathEditor;
  const growth = typeof module !== "undefined" ? require("./tower-growth.js") : TowerGrowth;
  const {tiers, parts} = editor;
  const advancedParts = Object.values(parts).slice(5);
  const choices = {
    initialPriority: ["临墙", "高速", "远程", "治疗", "残血", "爆破", "避盾", "密集"],
    initialAuto: ["神明执弓", "自动机执弓"], initialCast: ["关闭", "开启"],
    initialSacrifice: ["引导", "献祭"], initialReserve: ["0%", "25%", "50%", "75%"],
    unlockTiers: tiers
  };
  const pages = {
    machine: ["整机与维修", "六阶成长 · 装配与维修费用", ["整机进阶", "战损与联动"]],
    parts: ["机件升级", "解锁机阶 · 逐级价格", ["机件解锁"]],
    drive: ["操弓与预瞄", "转向 · 装填 · 追踪 · 稳定", ["旋转齿盘","动力机构与制动器","拉弦绞盘","观测镜与追踪机构","测距仪与机械计算器","稳定机构"]],
    orders: ["守城指令", "默认指令 · 危城 · 选敌与协同", ["新档指令", "守城警戒", "选敌与协同"]],
    casting: ["凡人施法", "引导 · 献祭 · 过载", ["凡人施法"]],
    faith: ["上供与神迹", "信仰来源 · 祈福与研习费用", ["守城信仰"]],
    miracles: ["神迹效果", "降临 · 庇护 · 神罚 · 归途", ["降临", "庇护", "神罚"]],
    rules: ["出征与离线", "回收 · 运输 · 离线风险", ["离线城破"]],
    lore: ["节点题记", "整机 · 机件 · 祈福 · 神迹", []]
  };
  const pageFor = section => Object.keys(pages).find(id => pages[id][2].includes(section)) || "machine";
  const sidebar = page => Object.entries(pages).map(([id,[title,subtitle]]) =>
    `<button class="sidebar-item ${page === id ? "selected" : ""}" data-action="oath-tab" data-tab="${id}"><strong>${title}</strong><small>${subtitle}</small></button>`).join("");

  function normalize(data, schema) {
    if (data.version !== 3) throw new Error("自动机工作台需要守誓钟楼 v3 配表");
    if (data.tuning === undefined) data.tuning = {};
    if (data.regroupSeconds === undefined) data.regroupSeconds = 30;
    if (data.returnNodeMinutes === undefined) data.returnNodeMinutes = 0;
    for (const [key, field] of Object.entries(schema.fields))
      if (!Object.hasOwn(data.tuning, key)) data.tuning[key] = structuredClone(field.default);
    if (data.tree === undefined) {
      data.tree=structuredClone(schema.layout.defaults);
      growth.orderMachine(data.tree,data.tuning,schema.layout);
    }
  }

  const valid = (field, value) => (field.kind === "FLOAT" ? Number.isFinite(value) : Number.isInteger(value))
    && value >= field.low && value <= field.high;
  const rangeError = f => `${f.label}须为 ${f.low} 至 ${f.high} 的${f.kind === "FLOAT" ? "数值" : "整数"}`;
  function setTuning(values, schema, path, raw) {
    const [key, index, extra] = path.split(".");
    const field = schema.fields[key];
    if (!Object.hasOwn(schema.fields,key) || extra !== undefined ||
        (field.kind === "ROW" ? !Array.isArray(values[key]) || !/^\d+$/.test(index) || Number(index) >= field.default.length : index !== undefined))
      return "未知自动机参数";
    const number = Number(raw);
    if (!raw.trim() || !valid(field, number)) return rangeError(field);
    if (index === undefined) values[key] = number;
    else values[key][Number(index)] = number;
    return "";
  }

  function editTuning(data,schema,path,raw,notify=()=>{}) {
    const error=setTuning(data.tuning,schema,path,raw);
    if(error || !path.startsWith("unlockTiers.")) return error;
    // Deep custom chains can exceed the available rows. Preserve manual placement in that case.
    if(!growth.orderMachine(data.tree,data.tuning,schema.layout))
      notify("已修改解锁机阶。分层后行数过多，已保留原位置。");
    return "";
  }

  function validate(data, schema) {
    const values = data.tuning;
    if (!values || Object.keys(values).some(key => !Object.hasOwn(schema.fields, key))) return "存在未识别的自动机参数，请核对游戏和工作台版本";
    for (const [key, field] of Object.entries(schema.fields)) {
      const value = values[key];
      if (field.kind === "ROW") {
        if (!Array.isArray(value) || value.length !== field.default.length || !value.every(n => valid(field,n))) return rangeError(field);
        if (schema.ascending.includes(key) && value.some((n,i) => i && n < value[i-1])) return field.label + "不能随进阶降低";
      } else if (!valid(field,value)) return rangeError(field);
    }
    for (const [a,b,message] of schema.pairs)
      if ([].concat(values[a]).some((n,i) => n > [].concat(values[b])[i])) return message;
    for (const [key,[low,high]] of Object.entries(schema.limits))
      if (!Number.isInteger(data[key]) || data[key] < low || data[key] > high) return `${key} 须为 ${low} 至 ${high} 的整数`;
    if (data.repeatPercent > data.advancePercent) return "非首通回收率不能高于首通回收率";
    return editor.validate(data.costs) || editor.validateLore(data) || growth.validate(data.tree,schema);
  }

  const section = (title, content) => `<h2 class="section-title">${title}</h2><div class="field-grid oath-grid">${content}</div>`;
  function renderTuning(values, schema, page, field, options) {
    const sections = new Map();
    for (const [key, spec] of Object.entries(schema.fields)) {
      if (pageFor(spec.section) !== page) continue;
      const input = (value, path, label) => {
        if (Object.hasOwn(choices,key)) {
          const labels = Object.fromEntries(choices[key].map((text,i) => [spec.low+i,text]));
          return field("oath-tuning",path,label,options(Object.keys(labels),value,labels),"select");
        }
        return `<label class="field oath-number"><span>${label}</span>
          <input data-scope="oath-tuning" data-field="${path}" type="number" min="${spec.low}" max="${spec.high}"
            step="${spec.kind === "FLOAT" ? "any" : 1}" title="范围 ${spec.low} – ${spec.high}" value="${Number(value)}"></label>`;
      };
      const items = spec.kind === "ROW" ? values[key].map((n,i) =>
        input(n,key+"."+i,key === "unlockTiers" ? advancedParts[i] : (tiers[i] || (i+1)) + " · " + spec.label)).join("")
        : input(values[key],key,spec.label);
      sections.set(spec.section, (sections.get(spec.section) || "") + items);
    }
    return Array.from(sections, ([name, items]) => section(name,items)).join("");
  }

  function renderRules(data, field) {
    const number = (key,label) => field("oath",key,label,data[key],"number");
    return section("在线与离线派遣",number("regroupSeconds","每胜整队搜集（秒）")) +
      section("离线出征与运输",number("advancePercent","首通回收率 %")+number("repeatPercent","非首通回收率 %")+
        number("deliveryInterval","每几胜运回")+number("offlineMinutes","基础时长（分钟）")+
        number("returnNodeMinutes","归途每节点延长（分钟）")+number("protectedCoins","城仓保全金币")+number("raidCap","单次洗劫上限"));
  }
  function render(data, schema, page, field, options) {
    const tuning = renderTuning(data.tuning,schema,page,field,options);
    if (page === "rules") return renderRules(data,field) + tuning;
    if (page === "lore") return editor.renderLore(data,field);
    if (["machine","parts","faith"].includes(page)) return tuning + editor.render(data.costs,page,field,options);
    if (page === "miracles") return tuning + '<h2 class="section-title">归途</h2><button class="secondary-button" data-action="oath-tab" data-tab="rules">调整离线时长与护送损失 →</button>';
    return tuning;
  }

  function attendance(levels) {
    const labels = {tutorial:"教学", story:"剧情", boss:"首领演出"};
    const gates = levels.map((level,index) => level.presence ?
      `<button class="small-button" data-action="edit-chapter-level" data-index="${index}">第 ${index+1} 关 · ${labels[level.presence]}</button>` : "").filter(Boolean);
    return `<h3>亲征关 · ${gates.length} / ${levels.length}</h3>
      <p class="info-note">这些关卡不接受派遣。点击可进入关卡配置，亲征标记随关卡单独保存。</p>
      <div class="line wrap">${gates.join("")}</div><button class="secondary-button" data-action="open-tool" data-mode="levels">管理全部关卡 →</button>`;
  }
  function inspector(data, page, levels) {
    const t = data.tuning;
    const link = (id,label) => `<button class="secondary-button" data-action="oath-tab" data-tab="${id}">${label} →</button>`;
    const note = (title, text) => `<h3>${title}</h3><p class="info-note">${text}</p>`;
    switch (page) {
      case "machine":
      case "parts": {
        const rows = tiers.map((name,i) => {
          const added = advancedParts.filter((_,j) => t.unlockTiers[j] === i+1);
          if (!i) added.unshift(...Object.values(parts).slice(0,5));
          return `<li><strong>${name}</strong><b>${t.floorLevels[i]} – ${t.levelCaps[i]} 级</b><small>${added.join(" · ") || "沿用已装配机件"}</small></li>`;
        });
        return '<h2>机阶与新增机件</h2><ul class="oath-tiers">'+rows.join("")+'</ul>'+
          link(page === "parts" ? "machine" : "parts",page === "parts" ? "调整等级和维修费" : "调整解锁和升级费")+
          note("进阶与改良","木制自带五件基础机构。保底与上限随进阶持平或提高，补足保底不另计费。分支版机械路线按支付比例向下取整。")+
          note("城破与维修","每档损伤 10%，最多 8 档。爆破威胁齿盘与绞盘，远程威胁观测镜，过载威胁核心。其余机件权重为 1。修复只收直接受损机件的费用。")+
          note("连带损伤","齿盘影响绞盘，制动器影响稳定机构，观测镜影响机械计算器与指挥中枢。直接损伤和上游传递取更重的一项。");
      }
      case "drive": return "<h2>机件如何配合</h2>"+
        note("转向与放箭","有效等级按机件效率折算。转向对准、转速稳定且装填完成才放箭。神明接手沿用剩余装填时间。")+
        note("拉弦绞盘","基础倍率逐级减少，达到下限后保持。受损时还要除以传动效率。")+
        note("追踪与预瞄","追踪机构延长锁定。测距仪、机械计算器都能正常工作时，才会按目标速度预判。")+link("parts","查看机件解锁");
      case "orders": return "<h2>指令与派遣</h2>"+
        note("新档默认值","已有指令沿用玩家存档。连续推进或重守先由自动机执弓，重试和下一关延续执弓者。")+
        note("危城接管","危城优先临墙。守军执弓时跌过警戒线、神明危城接管并守住，才能获得救援信仰。")+
        note("选敌","优先高速仍追击已贴墙的快速怪。远程含飞行怪。残血看生命，密集看附近目标数。指挥中枢生效后，尽量避开已有塔弹飞往的目标。")+
        attendance(levels);
      case "casting": return "<h2>施法条件</h2>"+
        note("指挥中枢与魔导核心","两件均可工作、开放凡人施法且玩家开启自动施法，才会选择可用的法术。施放后须保留指令要求的法力。")+
        note("准备与中断","引导占用一座塔。自动机执弓期间每击杀一名敌人蓄能一点。献祭开始即消耗蓄能并过载，接管会打断准备，法力在施放时扣除。")+
        link("orders","设置新档指令");
      case "faith": return "<h2>祈福与上供</h2>"+
        note("信仰来源","守住城墙后结算。独立版派遣重守未触发救援时不增加祈福次数。神恩减免只在分支版本生效。")+
        note("研习路径","先上供，再研习首节点。分支的前置和关卡条件见技能树。研习原有神迹会携带该枝，扩展节点为常驻加成。")+link("miracles","调整神迹效果");
      case "miracles": return "<h2>四枝神迹</h2>"+
        note("降临","凝光使止息时长加倍，回响加深减速。再次发动黎明一箭会结束减速。")+
        note("庇护","屏障值按最大墙血除以配置值计算。固守挡一次重击，最后的救赎在危城施放时可免死一次。")+
        note("神罚","印记提高物理伤害，破阵使箭能驱散魔封，肃清允许击杀后传递。齐射与黎明一箭共用伤害倍率。")+
        note("归途","已研习节点常驻延长离线时间。携带时引路灯和护送降低途损，封库加倍保全，万灯归城可再次施展召回车队。")+link("faith","调整上供与研习");
      case "rules": return "<h2>出征与坚守</h2>"+
        note("整队搜集","首场立即开战。每次胜利后，如果还有下一场，守军会整队搜集。在线和离线共用间隔，0 秒表示连续作战。修改从下一次胜利起生效。")+
        note("在线与离线","在线全额入库。离线按胜场运回，到达时限后收队坚守。离线城破先扣在途损失，再判定洗劫，剩余物资运回。途损按在途金币除以对应除数向下取整。")+
        note("归途","延长时长无需携带。护送与保全效果需要携带。")+
        note("战报","钟楼分别保留最近十场战斗和十次离线归来。战报记录实际结果，修改配表不会重算已经入库的收益。");
      case "lore": return '<h2>节点题记</h2><p class="info-note">选中机件或神迹时显示，留空隐藏。整机显示当前阶段的题记，装配前先读木制篇。</p><h3>游戏预览</h3><p id="lore-sample" class="lore-sample"></p>';
    }
  }
  return {pages,sidebar,normalize,setTuning,editTuning,validate,render,inspector};
})();
if (typeof module !== "undefined") module.exports = OathWorkbench;
