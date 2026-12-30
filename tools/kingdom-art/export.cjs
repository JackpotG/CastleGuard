// 固定种子的画稿在开发机上烘焙。客户端只加载裁好的透明图层与原点索引。
"use strict";
const {createCanvas, GlobalFonts} = require("@napi-rs/canvas");
const sharp = require("sharp");
const fs = require("node:fs");
const path = require("node:path");
const bowBuild = require("./prepare-bow.cjs");
const publish = require("./publish.cjs");
const bowOnly = process.argv.includes("--bow");

const content = path.resolve(__dirname, "../../code/axmol/CastleGuard/Content");
const verify = process.argv.includes("--check");
GlobalFonts.registerFromPath(path.join(content, "fonts/NotoSansSC-Regular.ttf"), "CG");
const manifest = {};
const pages = [];
const padding = 4;
const limit = 2048;

// 核对时与游戏目录比较。出图时先攒在内存里，全部画完再发布，中途报错不会留下半套资源。
const drafts = new Map();
function emit(filename, bytes, family = "kingdom") {
  if (!verify) {
    drafts.set(path.join(family, filename), bytes);
    return;
  }
  const target = path.join(content, family, filename);
  if (!fs.existsSync(target) || !fs.readFileSync(target).equals(bytes))
    throw new Error("画稿与资源不一致 " + filename);
}

function trim(plate) {
  const {width: w, height: h} = plate.canvas;
  const data = plate.canvas.getContext("2d").getImageData(0,0,w,h).data;
  let x0=w, y0=h, x1=-1, y1=-1;
  for (let y=0; y<h; y++) for (let x=0; x<w; x++) {
    if (data[4*(y*w+x)+3] <= 1) continue;
    x0=Math.min(x0,x); y0=Math.min(y0,y);
    x1=Math.max(x1,x); y1=Math.max(y1,y);
  }
  if (x0>x1) throw new Error("空图层 " + plate.key);
  return {...plate, x0, y0, w:x1-x0+1, h:y1-y0+1};
}

function record(page, plate, x, y) {
  if (Object.hasOwn(manifest, plate.key)) throw new Error("重名图层 " + plate.key);
  const {w,h,x0,y0,ax,ay,density} = plate;
  // 原点单位是从左上角起的像素，可在图层外。游戏按该坐标在世界中对齐。
  manifest[plate.key] = [page,x,y,w,h,+(ax-x0).toFixed(3),+(ay-y0).toFixed(3),density];
}

function renderPage(name, plates, width, height) {
  const canvas=createCanvas(width,height),ctx=canvas.getContext("2d");
  for(const p of plates){
    const rect=manifest[p.key];
    if(!rect||rect[0]!==name)continue;
    const [,x,y,w,h,ax,ay]=rect;
    ctx.drawImage(p.canvas,Math.round(p.ax-ax),Math.round(p.ay-ay),w,h,x,y,w,h);
  }
  pages.push([name,canvas]);
}

// 弹窗外框与细长按钮混排，固定行高会在外框旁留下很大空白。
// 逐一尝试已有矩形的右边界，在不相交的位置中选最高的一层，保留面积最小的单页方案。
function compactPage(name, plates) {
  let best;
  for(let bound=1024;bound<=limit;bound+=32) {
    const placed=[],columns=new Set([padding]);
    let width=0,height=0;
    for(const p of plates){
      let slot;
      for(const x of columns){
        if(x+p.w+padding>bound)continue;
        let y=padding;
        for(const r of placed)
          if(r.x<x+p.w+padding*2 && x<r.x+r.p.w+padding*2)y=Math.max(y,r.y+r.p.h+padding*2);
        if(y+p.h+padding<=limit && (!slot||y<slot.y||(y===slot.y&&x<slot.x)))slot={x,y,p};
      }
      if(!slot)break;
      placed.push(slot);
      columns.add(slot.x+p.w+padding*2);
      width=Math.max(width,slot.x+p.w+padding);
      height=Math.max(height,slot.y+p.h+padding);
    }
    if(placed.length===plates.length && (!best||width*height<best.width*best.height))
      best={placed,width,height};
  }
  if(!best)return false;
  for(const {x,y,p} of best.placed)record(name,p,x,y);
  renderPage(name,plates,best.width,best.height);
  return true;
}

function pack(group, plates) {
  const queue=plates.map(trim).sort((a,b)=>b.h-a.h || b.w-a.w);
  if(["court","light","district","spells","miracles"].includes(group) && compactPage(group,queue))return;
  for(let page=0;queue.length;page++){
    const name=group+(page || "");
    const rows=[];
    let usedW=0,usedH=0;
    for(let i=0;i<queue.length;){
      const p=queue[i];
      if(p.w+2*padding>limit||p.h+2*padding>limit) throw new Error(p.key);
      let row=rows.find(r=>r.x+p.w+padding<=limit && p.h<=r.h);
      if(!row){
        if(usedH+p.h+2*padding>limit){i++;continue}
        row={x:padding,y:usedH+padding,h:p.h};
        rows.push(row);
        usedH+=p.h+2*padding;
      }
      record(name,p,row.x,row.y);
      row.x+=p.w+2*padding;
      usedW=Math.max(usedW,row.x-padding);
      queue.splice(i,1);
    }
    renderPage(name,plates,usedW,usedH);
  }
}

async function main(){
  const groups=new Map();
  let district;
  const index=path.join(content,"kingdom/layers.json");
  if (bowOnly) {
    const previous = JSON.parse(fs.readFileSync(index, "utf8"));
    for (const [key, layer] of Object.entries(previous))
      if (!bowBuild.isBow(layer[0])) manifest[key] = layer;
  } else require("./artwork.cjs")((name,p)=> {
    if(name==="backdrop"){
      record(p.key,{...p,w:p.canvas.width,h:p.canvas.height,x0:0,y0:0},0,0);
      pages.push([p.key,p.canvas]);
    }else{
      if(!groups.has(name)) groups.set(name,[]);
      groups.get(name).push(p);
    }
  },(layout,streets)=>{
    require("./check-streets.cjs")(streets,layout.pieces);
    district=layout;
  });
  if (!bowOnly) {
    groups.set("spells", require("./spell-art.cjs")());
    groups.set("miracles", require("./miracle-art.cjs")());
  }
  groups.set("oath-bow", require("./bow-art.cjs")());
  for(const [group,plates] of groups)pack(group,plates);
  // 撤下场景入口只改变界面。保护资源库中的已有帧，尤其是仍可供其他界面复用的图标。
  if(fs.existsSync(index)){
    const previous=JSON.parse(fs.readFileSync(index,"utf8"));
    const omitted=Object.keys(previous).filter(key=>!Object.hasOwn(manifest,key));
    if(omitted.length)throw new Error("画稿缺少资源库中的图层 " + omitted.join(", "));
  }
  for(const [name,canvas] of pages){
    const image=sharp(canvas.toBuffer("image/png"));
    const bytes=await image.png({palette:true, colours:256, dither:.25, effort:7, compressionLevel:9}).toBuffer();
    emit(name+".png",bytes);
    console.log(name,canvas.width+"×"+canvas.height,Math.ceil(bytes.length/1024)+" KiB");
  }
  emit("layers.json",Buffer.from(JSON.stringify(manifest,null,0).replaceAll('],"','],\n"')+"\n"));
  if (bowOnly) {
    publish(drafts, "kingdom-art", "node tools/kingdom-art/export.cjs --bow");
    bowBuild.record(verify);
    return;
  }
  for(const [key] of district.pieces){
    if(!Object.hasOwn(manifest,key))throw new Error("王城物件没有对应图层 " + key);
  }
  const rowList = rows=>"  [\n"+rows.map(row=>"    "+JSON.stringify(row)).join(",\n")+"\n  ]";
  emit("district.json",Buffer.from('{\n  "pieces":\n'+rowList(district.pieces)+',\n  "windows":\n'+rowList(district.windows)+',\n  "doors":\n'+rowList(district.doors)+',\n  "floating":\n'+rowList(district.floating)+'\n}\n'));
  require("./game-sounds.cjs")((name,bytes)=>emit(name,bytes,"audio"));
  publish(drafts, "kingdom-art", "node tools/kingdom-art/export.cjs");
  bowBuild.record(verify);
  console.log(Object.keys(manifest).length, "layers", verify?"verified":"exported");
}
main().catch(e=>{console.error(e);process.exitCode=1});
