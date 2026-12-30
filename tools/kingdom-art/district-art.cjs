// 保留旧版王城的镜头、中轴、广场、石桥与水渠。街巷、住户、窗灯与遮挡共用一份布局。
"use strict";
module.exports = function district(p) {
  const {plate, exportDistrict, place, composite, poly, line, rect, oval, halo, shine,
    across, down, grad, gem, rosette, trim, flag, floret, tuft, grain, between, pick, cityFloor,
    canal, plaza, pool, lampPost, fence, plots, civic, paintLayer} = p;
  const houses=require('./city-architecture.cjs')(p);
  const grove=require('./city-grove.cjs')(p);
  const streets=require('./city-streets.cjs');
  const layout=streets.plan(p,houses);
  const frames=new Map(), pieces=[];
  // 原画的 (0,0) 永远落在地面。导出裁掉透明边后仍能按脚底排序，树冠高度不参与深度计算。
  function part(key,w,h,scale,paint,light,shade) {
    const picture=plate('district',key,-w/2,16-h,w,h,scale,paint);
    frames.set(key,{picture,light,shade});
  }
  function add(key,x,y,scale=1) {
    if(!frames.has(key))throw Error('缺少王城部件 '+key);
    pieces.push([key,x,y,scale]);
  }
  const landmark=(key,w,h,s,paint,light)=>{
    part(key,w,h,2,()=>place(0,0,s,s,paint),()=>place(0,0,s,s,light),'landmark');
  };
  landmark('workshop-court',188,202,civic,houses.workshop,houses.workshopLights);
  landmark('clocktower-court',196,230,civic,houses.tower,houses.towerLights);
  landmark('archive-court',206,210,1,houses.archive,houses.archiveLights);
  for(const {key,x,y,z} of layout.landmarks)add(key,x,y,z);

  for(const side of [1,-1]) {
    for(const shop of [0,1]){
      const key=(shop?'stall':'cottage')+(side===1?'-west':'-east');
      part(key,204,180,1.35,
        ()=>houses.faceStreet(side,()=>houses.home(side,shop)),
        ()=>houses.faceStreet(side,()=>houses.homeLights(side,shop)),'home');
    }
    part('banner'+side,110,160,1.5,()=>flag(0,0,.7,side));
  }
  for(const {key,x,y,z} of layout.dwellings)add(key,x,y,z);
  for(let k=0;k<4;k++){
    for(let shape=0;shape<2;shape++)part('oak'+k+shape,118,142,1.5,()=>grove.tree(k,shape),null,'tree');
    part('hedge'+k,68,48,1.6,()=>grove.hedge(k,k<3),null,'hedge');
  }
  part('street-lamp',62,96,1.8,()=>lampPost(0,0,.8),()=>lampPost(0,0,.8,true));
  part('palisade',96,43,1.6,()=>fence(0,0,82));
  // 静态底图、祈愿和常态水光都以喷泉脚底为锚，避免游戏侧重复计算广场缩放。
  const fountain=paint=>place(-360,-776,1,1,()=>plaza(paint));
  part('fountain',244,188,1.7,()=>fountain(pool),
    ()=>fountain(()=>{
      halo(360,703,128,122,'#3ec9ee',.38);halo(360,754,100,46,'#31d6ff',.35);
      gem(360,690,18,31,.83);shine(354,681,6.6);
    }));
  add('fountain',360,776);
  require('./fountain-art.cjs')(p,fountain);
  for(const [x,y] of [[287,326],[433,326],[279,573],[441,573],[222,771],[498,771],[272,1023],[448,1023]])
    add('street-lamp',x,y);

  // 城门保留进出车道，河岸两侧只在各自的陆地生根。近处的树可以挡住远处的围栏和墙角。
  for(const s of [-1,1]){
    const local=x=>360+s*x;
    for(const [d,y,z,c,shape] of [
      [346,326,.78,3,0],[268,302,.53,0,1],[126,289,.46,0,0],[219,324,.54,s<0?1:0,0],
      [345,397,.60,0,0],[253,312,.50,1,1],[349,481,.65,3,1],[335,555,.63,s<0?1:0,0],
      [346,609,.85,1,0],[207,581,.50,0,1],[331,759,.81,3,0],
      [212,762,.57,0,0],[174,786,.52,s>0?2:1,1],[112,325,.48,0,0],
      [351,891,.62,s<0?2:0,1],[337,1042,.89,3,0],[231,1030,.58,1,0],
      [101,1122,.59,0,1],[346,1162,.82,s>0?0:1,0],[330,1248,1.16,s>0?1:0,0],
      [275,1269,1.03,3,0],[233,1262,.76,0,0]
    ]) add('oak'+c+shape,local(d),y,z);
    for(const [d,Y,n,step] of [[118,278,6,31],[215,357,2,25],[300,400,2,21],[191,547,4,24],
      [209,659,2,24],[198,340,1,0],[153,757,2,25],[183,772,2,20],[297,766,2,23],[332,898,1,25],[164,1010,5,29],[104,1228,9,28]]){
      for(let i=0;i<n;i++){
        const y=Y+Math.round(Math.cos(1.14*i)*4);
        add('hedge'+[0,3,1,3,0][i%5],local(d+i*step),y,i%2?.65:.81);
      }
    }
    add('banner'+s,local(86),431,.75);
    for(const [d,y,w] of [[253,553,51],[161,768,39],[237,1009,85],[330,1121,42]])
      add('palisade',local(d),y,w/82);
  }
  for(const [x,y,i] of plots){
    if(!i)continue;  // 书阁已占用第一处花园，撤下原来的石碑及围栏。
    if(i===1) {
      part('wayside-shrine',65,78,1.6,()=>{
        oval(0,0,23,8,'#172a434b');rect(-13,-19,26,19,across(-13,26,'#d6aa67','#fce2ad','#987154'),'#5e493a',1.4);
        trim(-17,-6,34,5);rosette(0,-22,.94);
      });
      add('wayside-shrine',x,y-19);
    }else add(i===2?'oak20':'oak01',x,y-18,.62);
    for(const s of [-1,1]){
      add('hedge'+(i===1?1:0),x+39*s,y-30,.75);
      add('palisade',x+51*s,y-9,.33);
    }
  }

  pieces.sort((a,b)=>a[2]-b[2]);
  const windows=layout.dwellings.map(({x,y,z,side})=>{
    const [u,v]=houses.windowPoint(side);
    return [Math.round(x+u*z),Math.round(y+v*z)];
  });
  // 入户门沿用石阶的上缘。真实出入口与行礼起点由同一张街区图导出。
  const doors=layout.entries.map(({x,top},i)=>[x,top,
    i<layout.landmarks.length ? layout.landmarks[i].key :
    layout.dwellings[i-layout.landmarks.length].key.split('-')[0]]);
  const floating=[];
  require('./scenery-art.cjs')(p);
  require('./city-light.cjs')(p,pieces,frames,layout.dwellings.flatMap(houses.porchLights));

  function foundation(width,h) {
    const a=width*.5;
    halo(12,-5,a*1.46,h*1.32,'#172634',.43);
    poly([-a,-h,a*.72,-h-7,a+30,-h*.41,a+37,9,a,19,-a*.72,8],'#21293751');
    poly([-a-2,1,-a+10,-h,a-5,-h-3,a+5,0,a+1,8,-a,9],
      grad(-a,-h,a,9,'#bc9865','#e0bf86','#947963'),'#604d40',1.25);
    for(let i=-3;i<4;i++)line(i*a*.27,2,i*a*.26,8,'#83694e',1.2);
    line(-a,1,a,1,'#fbe5ae',1.65);
    halo(0,-5,a*1.26,18,'#302133',.63);
    for(const s of [-1,1]){
      tuft((a-1)*s,3,15,7,1);
      for(let j=0;j<5;j++)floret((a+between(-9,10))*s,between(-4,2),1.85,pick(['#ffdb9e','#e96b43','#ffc450']));
    }
  }
  plate('backdrop','town-ground',0,230,720,1050,1,()=>{
    cityFloor(layout.avenue);
    streets.pave(p,layout);
    canal(floating);
    for(const [x,y,i] of plots){
      if(!i)continue;
      oval(x,y-30,68,34,'#426747','#475337',3.5);
      oval(x-2,y-33,66,34,down(y-68,67,'#76994a','#b2bc57','#7c9849'),'#efcf8f',4.1);
      for(let j=0;j<20;j++){
        const a=j*Math.PI/10;
        line(x-2+Math.cos(a)*65,y-33+Math.sin(a)*33,x-2+Math.cos(a)*68,y-33+Math.sin(a)*36,'#886d45',1);
      }
      for(let j=0;j<11;j++)floret(x+between(-19,19),y+between(-24,-15),between(1.4,2.3),i===2?'#ffc650':'#ffffb5');
    }
    for(const [key,x,y,z] of pieces) {
      if(key==='street-lamp'){
        oval(x+6,y+1,14,4.6,'#1b2a3d60');
        line(x+3,y,x+15,y+4,'#1d293e60',2.4);
      }
      const {shade}=frames.get(key);
      if(!shade)continue;
      place(x,y,z,z,()=>{
        if(shade==='landmark')foundation(key==='archive-court'?157:142,36);
        else grove.shadow(shade);
      });
    }
    streets.landings(p,layout);
    rect(0,228,720,103,down(228,103,'#14253ab4','#4a3a3400'));
    poly([0,228,230,225,311,274,170,280,0,282],'#18253426');
    halo(97,302,448,549,'#fff6a9',.16);
    rect(0,230,720,1050,across(0,720,'#142b3a45',[.16,'#15243500'],[.8,'#142b3900'],'#10183858'));
    rect(0,1062,720,176,down(1062,176,'#15253700','#1523344f'));
    grain(720,1250,.075);
  },0,230);

  // 桥下的睡莲不出图。波动到最远处仍不能盖到石栏。
  const lilies=floating.filter(([,x])=>x<264 || x>456)
    .map(([key,x,y])=>[key,+x.toFixed(2),+y.toFixed(2)]);
  exportDistrict({pieces,windows,doors,floating:lilies},layout);

  // 沿同一深度顺序逐个扣除近景剪影，再画当前物件的灯。窗格不会在夜间浮到前方树叶上。
  plate('backdrop','town-vigil',0,230,720,1050,1,()=>{
    for(const [key,x,y,z] of pieces){
      const {picture,light}=frames.get(key);
      place(x,y,z,z,()=>{
        composite('destination-out',()=>paintLayer(picture));
        if(light)light();
      });
    }
    composite('destination-over',()=>{
      halo(136,68,586,710,'#5688d9',.15);
      rect(0,220,720,1060,grad(60,0,620,1280,'#0b26518d','#10204fb3','#111338b7'));
    });
  },0,230);
};
