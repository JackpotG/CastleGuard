// 出图前检查实际道路轮廓。只检查落地的部分，允许屋檐、树冠与投影越过街沿。
"use strict";
const {createCanvas,Path2D}=require("@napi-rs/canvas");

module.exports=function checkStreets(streets,pieces) {
  const {avenue,landmarks,dwellings,lanes,entries}=streets;
  const width=720,height=1280;
  const ctx=createCanvas(width,height).getContext("2d");
  ctx.lineCap=ctx.lineJoin='round';
  const main=new Path2D(avenue.outline);
  ctx.fill(main);
  ctx.lineWidth=avenue.curbWidth;
  ctx.stroke(main);
  ctx.lineWidth=streets.laneWidth;
  for(const lane of lanes)ctx.stroke(new Path2D(lane));

  const index=(x,y)=>Math.round(y)*width+Math.round(x);
  const pixels=()=>ctx.getImageData(0,0,width,height).data;
  const roads=pixels();
  for(const side of [-1,1]) {
    const facing=dwellings.filter(lot=>Math.sign(lot.x-width/2)===side).map(lot=>lot.side);
    if(!facing.includes(-1)||!facing.includes(1))throw Error('[OathTower][Art] 王城两侧均应有左右朝向的民居');
  }
  function clear(x,y,half,name){
    for(let i=-Math.floor(half);i<=half;i++){
      if(roads[4*index(x+i,y)+3]>127)
        throw Error(`[OathTower][Art] ${name} 压住道路，位置 (${x+i}, ${y})`);
    }
  }
  for(const lot of [...landmarks,...dwellings]){
    // 民居门槛处允许窄巷收口，门后横贯墙基的石道会挡住房屋。
    const half=lot.side?59:lot.key==='archive-court'?78:71;
    clear(lot.x,lot.y-7,half*lot.z,lot.key);
  }
  for(const [key,x,y,z] of pieces){
    if(key.startsWith('oak'))clear(x,y,6*z,key);
    if(key.startsWith('hedge'))clear(x,y,20*z,key);
    if(key==='palisade')clear(x,y-4,41*z,key);
    if(key==='street-lamp')clear(x,y,11*z,key);
  }

  // 只沿相邻的铺装像素从城门向外搜索，找出与主街之间仍有草缝的门前短阶。
  for(const {shape} of entries) {
    ctx.beginPath();
    ctx.moveTo(shape[0],shape[1]);
    for(let i=2;i<shape.length;i+=2)ctx.lineTo(shape[i],shape[i+1]);
    ctx.fill();
  }
  // 院地是可步行的公共空间。每院至少两户，不能用逐户支路代替院地。
  for(const {floor,homes} of streets.courts){
    const area=new Path2D(floor);
    if(homes.length<2)throw Error('[OathTower][Art] 独户院落 '+floor);
    for(const [x,y] of homes){
      const lot=dwellings.find(h=>h.x===x && h.y===y);
      if(!lot || !ctx.isPointInPath(area,lot.entry,y+7))
        throw Error(`[OathTower][Art] 门阶未落在共用院内 (${x}, ${y})`);
    }
    ctx.fill(area);
  }
  const paving=pixels(),queue=new Int32Array(width*height);
  const connected=new Uint8Array(queue.length);
  let head=0,tail=0;
  const visit=i=>{
    if(!connected[i] && paving[4*i+3]>127) {
      connected[i]=1;
      queue[tail++]=i;
    }
  };
  visit(index(width/2,240));
  while(head<tail){
    const i=queue[head++];
    if(i%width>0)visit(i-1);
    if(i%width<width-1)visit(i+1);
    if(i>=width)visit(i-width);
    if(i<queue.length-width)visit(i+width);
  }
  for(const {x,top} of entries){
    if(!connected[index(x,top+1)])
      throw Error(`[OathTower][Art] 门前未通主街，位置 (${x}, ${top})`);
  }
};
