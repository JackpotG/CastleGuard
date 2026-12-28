"use strict";
const { createCanvas } = require("@napi-rs/canvas");
const paint = require("./oath-paint.js");

// 只烘焙部件。弓的姿态、瞄准、装填、箭杆长度和弦端均在游戏中实时计算。
// left / top 是以部件挂点为原点的画稿坐标，裁切后仍保留挂点。
module.exports = function bowArt() {
  const plates = [];
  function part(key, left, top, w, h, density, draw) {
    const width = Math.ceil(w*density), height = Math.ceil(h*density);
    // 先在更细的网格上画出金线和棱角，再做面积采样。移动端使用普通双线性采样即可。
    const scale = 2;
    const source = createCanvas(width*scale, height*scale);
    const ctx = source.getContext("2d");
    ctx.scale(scale,scale);
    const ax = -left*density, ay = -top*density;
    ctx.translate(ax, ay);
    ctx.scale(density,density);
    ctx.lineJoin = ctx.lineCap = "round";
    draw(paint(ctx),ctx);
    const canvas = createCanvas(width,height);
    const target = canvas.getContext("2d");
    target.imageSmoothingEnabled=true;
    target.imageSmoothingQuality="high";
    target.drawImage(source,0,0,width,height);
    plates.push({ key:"oath-"+key, canvas, ax, ay, density });
  }

  // 两端挂点与弦钉坐标不随贴图包围盒变化。开放的护刃和闭合的木臂共用铰链。
  part("shade",-248,-248,496,496,.25,(_,c)=>{
    const gradient=c.createRadialGradient(0,0,50,0,0,247);
    gradient.addColorStop(0,"#0a1c30");
    gradient.addColorStop(.42,"#0a1c30");
    gradient.addColorStop(1,"#0a1c3000");
    c.fillStyle=gradient;
    c.fillRect(-248,-248,496,496);
    // 状态字在怪物下方。阴影在城墙上沿淡出，留足文字与敌人经过的空间。
    const fade=c.createLinearGradient(0,-98,0,-62);
    fade.addColorStop(0,"#0000");
    fade.addColorStop(1,"#000");
    c.globalCompositeOperation="destination-in";
    c.fillStyle=fade;
    c.fillRect(-248,-248,496,496);
  });
  part("heart",-36,-33,72,66,1.8,p=>p.bowHeart(1,0));
  for (const mode of [0,1]) {
    part("inner-"+mode,-3,-16,53,32,1.8,p=>p.innerLimb(mode));
    for(let i=0;i<=15;i++){
      const tip=10+i;
      part("arm-"+mode+"-"+i,-6,-15,60,52,2,(p,c)=>{
        c.translate(-37,0);
        p.outerLimb(tip,mode,p.ease(16,23.8,tip));
      });
    }
    part("string-"+mode,0,-9,105,18,1.8,(p,c)=>{
      c.beginPath();c.rect(0,-9,105,18);c.clip();
      p.luminousString(1.74,100,0,0,mode,1,1,1);
    });
  }
  part("tip",-18,-60,46,80,1.8,(p,c)=>{
    c.translate(-76,0);
    p.sacredTip(1.88,0,1,1,{follow:0,recoil:0},1);
  });
  for(const depth of ["rear","front"]){
    part("hinge-"+depth,-24,-40,48,80,1.8,(p,c)=>{
      const j=p.jointLight(.16,15,-5,1,1,1);
      c.translate(-j.x,-j.y);
      if(depth==="rear") p.haloBehind(j);
      else p.haloHeart(j);
    });
  }
  part("star",-10,-15,20,30,2,p=>p.star(0,0,8,1));
  part("flash",-19,-29,38,58,2,p=>p.glint(0,0,17,27,1));
  for(const [name,color] of [["gold","#ffd35a"],["ice","#45faff"],["white","#ffffe0"],["shade","#39200d"]]){
    part("glow-"+name,-20,-20,40,40,1.25,p=>p.light(0,0,20,20,color,1));
  }

  // 单独切出可伸缩的直杆。伸缩只发生在两个包金箍之间。
  for(let i=0;i<=4;i++){
    part("head-"+i,-15,-2,30,35,2,(p,c)=>p.paintBolt(c,{tip:0,nock:104,scale:1},i/4));
  }
  part("shaft",-5,32,10,40,2,(p,c)=>p.paintBolt(c,{tip:0,nock:104,scale:1},1));
  part("tail",-11,-33,22,36,2,(p,c)=>p.paintBolt(c,{tip:-104,nock:0,scale:1},1));
  part("point-light",-25,-18,50,62,2.5,p=>{
    p.light(0,10,22,22,"#12385a",.95);
    p.light(0,10,15,21,"#29eaff",.86);
    p.light(0,4,8,15,"#fff3a4",.74);
    for (const s of p.sides) p.light(8*s,21,7,5,"#42f9ff",.53);
  });
  part("point-magic",-18,-15,36,46,2.5,(p,c)=>p.relicLight(c));
  // 法印只在齐射事件上播放一次，分开近侧金线和远侧刻度。
  for(let i=0;i<12;i++){
    const u=(i+.5)/12;
    part("seal-"+i,-63,-32,126,64,1.65,(p,c)=>{
      const age=u*p.sealLife;
      c.translate(0,-age*p.arrowSpeed);
      p.sunSeal(c,age,false);
    });
    if(i>=2&&i<=6)part("edge-"+i,-26,-4,52,28,2,(p,c)=>{
      const age=u*p.sealLife;
      c.translate(0,-age*p.arrowSpeed);
      p.sunSeal(c,age,true);
    });
  }
  for(let i=0;i<30;i++){
    // 帧中心采样，入场强度交给运行时处理。短风痕只占前半箭，留出双线性采样边缘。
    const age=(i+.5)/50;
    part("wind-"+i,-30,-8,60,58,2,(p,c)=>p.windStrokes(c,age,true,1));
    if(i<8)part("breeze-"+i,-26,-8,52,58,2,(p,c)=>p.windStrokes(c,age,false,1));
  }

  // 钟盘的三层在实际渲染时以不同时钟转动，外侧蓝晶与金屑沿空间轨道运动。
  for(const name of ["back","outer","inner"]){
    part("dial-"+name,-131,-138,262,264,name==="back"?1:1.5,p=>
      p.constellation({t:0,write:1,radius:1,cy:0,pulse:0,aspect:1},name));
  }
  part("crown",-120,-141,240,223,1.2,p=>p.radiance(0,1,0,{wings:0,rise:0}));
  part("rays",-120,-141,240,223,1.2,p=>p.radiance(0,.66,1,{wings:0,rise:0}));
  part("altar",-132,-5,264,86,1.5,p=>p.altar(0,1,{height:9,rise:.3},1));
  part("shard",-16,-21,32,42,3,p=>p.splinter(0,0,1,0,.3,1,true));
  part("flake",-16,-21,32,42,3,p=>p.splinter(0,0,1,0,1,1,false));
  part("shock",-113,-45,226,80,2,p=>p.burst({age:.072,shards:1}));
  part("wave",-84,-69,168,72,2,p=>p.arrowWake(.038,true));
  for (const [i,at] of [.092,.13,.17,.211,.248,.295,.348].entries()){
    part("flicker-"+i,0,-99,145,130,1.35,(p,c)=>{
      c.beginPath();c.rect(72,-99,73,130);c.clip();
      p.sparks({age:at,write:1,shards:1,ignite:0});
    });
  }
  // 使用随项目分发的字体烘焙描金状态字，桌面和无字体的小游戏包保持一致。
  for (const [key, text] of [["auto","自动机接防"],["divine","神明降临"]]){
    part(key,-102,-28,204,56,2,(p,c)=>{
      c.translate(0,-3.5);
      c.font='30px "CG"';
      c.textAlign="center";
      c.textBaseline="middle";
      c.lineWidth=1.65;
      c.fillStyle=c.strokeStyle="#fff3ce";
      c.shadowColor="#522a16";
      c.shadowBlur=12;
      const start=-(text.length-1)*17;
      for(let i=0;i<text.length;i++){
        c.strokeText(text[i],start+34*i,0);
        c.save();c.shadowBlur=0;c.fillText(text[i],start+34*i,0);c.restore();
      }
    });
  }
  return plates;
};
