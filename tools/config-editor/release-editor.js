"use strict";
const ReleaseEditor = (() => {
  const groups = {
    worldWeights: ["成长版本", ["共生","独立","分支"]],
    ritualWeights: ["凡人施法方式", ["仅引导","仅献祭","两种均可"]]
  };
  const switches = {autonomyPercent:"自主作战与离线", castingPercent:"凡人施法"};
  const percent = n => Number.isInteger(n) && n >= 0 && n <= 100;
  function validate(data) {
    if (data.version !== 1 || !data.oath) return "发布配置版本无效";
    for (const [key, [name]] of Object.entries(groups)) {
      const weights = data.oath[key];
      if (!Array.isArray(weights) || weights.length !== 3 || !weights.every(percent) || weights.reduce((a,b) => a+b,0) !== 100)
        return name + "的三项权重须为非负整数且合计 100";
    }
    for (const [key,name] of Object.entries(switches))
      if (!percent(data.oath[key])) return name + "须为 0 至 100 的整数";
    return "";
  }
  function render(data,field) {
    const input = (path,label,value) => field("release",path,label+" %",value,"number");
    return '<div class="page-head"><div><p class="eyebrow">发布配置 · 本地资源包</p><h1>守誓钟楼灰度</h1></div></div>'+
      '<h2 class="section-title">功能开放比例</h2><div class="field-grid">'+
      Object.entries(switches).map(([k,name])=>input(k,name,data.oath[k])).join("")+'</div>'+
      Object.entries(groups).map(([key,[name,labels]]) =>
        `<h2 class="section-title">${name}<small id="sum-${key}"></small></h2><div class="field-grid three">`+
        labels.map((label,i)=>input(key+"."+i,label,data.oath[key][i])).join("")+'</div>').join("");
  }
  function totals(data) {
    return Object.fromEntries(Object.keys(groups).map(k => [k, data.oath[k].reduce((a,b)=>a+b,0)]));
  }
  return {render,validate,totals};
})();
if (typeof module !== "undefined") module.exports = ReleaseEditor;
