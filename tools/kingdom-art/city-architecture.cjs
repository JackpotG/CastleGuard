// 屋基、侧墙、前檐和屋脊共用落地点。房屋朝向随地块变化，日光始终从左上方照来。
"use strict";
module.exports = function architecture(p) {
  const {place, project, around, alpha, path, poly, stroke, line, rect, box, oval, dot, arc, masked,
    across, down, grad, halo, shine, brass, bronze, jade, gem, sigil, herald, rosette, bolt, pier,
    portico, mullion, chimney, furnace, anvil, tileDormer, trim, diary, flag, floret, lantern, tuft,
    warmLight, between, pick} = p;
  const rim='#443639', shade='#22273a', cream='#fff1bb', brown='#6f4834';
  const mix=(a,b,t)=>a+(b-a)*t;
  const sides=[-1,1];

  // 层层退进的石阶和条石基础。侧墙用局部剪切绘制，拱窗、砌缝和檐影随进深一同收斜。
  function steps(x,width,n=3) {
    for(let i=0;i<n;i++) {
      const b=width/2 + 4*i, y=i*5-5;
      poly([x-b,y, x-b+5,y-6, x+b-5,y-6, x+b,y, x+b,y+4, x-b,y+4],
        down(y-6,10,'#ffe7b8','#d4ab7c','#716057'),brown,1.15);
      line(x-b+1,y,x+b-1,y,'#fff5c9',1.5);
      line(x-b+1,y+3.8,x+b-1,y+3.8,'#58403e',1.5);
    }
  }
  function sideWall(edge,base,d,deep,h,windows) {
    const left=d<0;
    project(d/52,-deep/52,0,1,edge,base,()=>{
      rect(0,-h,52,h,down(-h,h,...(left?['#765345','#d6a46a','#b58356']:['#393344','#8d6859','#695053'])),rim,2);
      for(let j=12;j<h-2;j+=13) {
        line(1,-j,51,-j,'#422d348f',1.4);
        line(j%2?16:35,-j,j%2?16:35,-j-12,'#422d345e',1.7);
        line(2,-j+1,49,-j+1,'#ffe7be3a',.96);
      }
      if(windows)for(const step of (h>102?[24,89]:[20])) {
        for(const x of [15,37]) {
          box(x-6,-step-28,12,29,5,'#282838','#513739',2);
          box(x-3,-step-24,7,22,3,down(-step-24,25,'#122736','#51afb1'),null);
          line(x-4,-step-14,x+4,-step-14,brown,2);
          line(x-9,-step+1,x+9,-step+1,'#e8ba79',2.7);
        }
      }
      rect(0,-h,52,29,down(-h,29,'#141b31c9','#20173405'));
      rect(0,-9,52,9,left?'#87715b':'#493c40',rim,1.4);
      line(0,-8,51,-8,left?'#edc18b':'#af865e',1.6);
    });
  }
  function hall(x,y,width,h,d,deep,windows=true,plaster=false) {
    const l=x-width/2, r=x+width/2, top=y-h;
    sideWall(d>0?r:l,y,d,deep,h,windows);
    // 凸起的平台，侧面向后退，不把影子画在邻近的树和人字墙上。
    const foot=d>0?r:l, s=Math.sign(d);
    poly([foot,y+6,foot+d+s*3,y+6-deep,foot+d+s*3,y-6-deep,foot,y-6],
      d>0?'#544649':'#967756',rim,1.55);
    rect(l-5,y-8,width+10,14,down(y-8,14,'#d8b484','#866854','#594947'),rim,1.4);
    for(let i=l+8;i<r;i+=22)line(i,y-6,i-1,y+4,'#4e403c',1.2);
    line(l-4,y-7,r+4,y-7,'#f0d5a8',2.3);
    rect(l,top,width,h-8,grad(l,top,r,y,'#b78052','#ffe4ad','#e3bb83','#ad7657'),rim,2.35);
    if(!plaster)for(let j=13;j<h-8;j+=13){
      const b=top+j;
      line(l+2,b,r-2,b,'#82472136',1.4);
      line(l+2,b+1,r-2,b+1,'#fff7da63',1.2);
      for(let at=l+(j%2?16:4);at<r-3;at+=27){
        line(at,b-11,at,b,'#925e443f',1.3);
        if(at<r-28)box(at+1,b-11,25,10,1,pick(['#f8eedc38','#bf6d302e','#8e543127']));
      }
    }
    rect(l+1,top+1,width-2,h-11,across(l,width,'#b460363b','#fffaec13','#9c603138','#66333848'));
    line(l+1,top+1,l+1,y-9,'#fff1b7',2);
    trim(l-4,y-12,width+8,5);
  }
  function recessed(x,y,w,h) {
    oval(x+1,y-15,w*.86,h*.59,'#73382d5c');
    mullion(x,y,w,h);
    line(x-w*.68,y+4,x+w*.85,y+4,'#80462f',2.5);
    line(x-w*.75,y+2,x+w*.72,y+2,'#ffdfa0',2);
  }
  function entry(x,y,w,h) {
    halo(x+3,y-18,w*1.07,h,'#432138',.39);
    portico(x,y,w,h);
    steps(x,w*.91);
  }

  // 四坡屋顶。主坡铺瓦，侧坡独立受光，檐口有厚度、包铜和挑梁。
  function roof(x,y,width,h,crest,d,rows,style=0) {
    place(x,y,1,1,()=>{
      const a=width/2,b=crest/2,s=Math.sign(d), shift=d*.54;
      const hip=a*s, rx=shift+s*b, over=hip+d, rise=Math.min(32,Math.abs(d)*.74+6);
      const r1=-b+shift, r2=b+shift;
      const surface=[-a,0,r1,-h,r2,-h,a,0];
      const flank=[hip,0,rx,-h,over,-rise];
      const dark=d>0;
      poly([hip,6,over,-rise+6,over,-rise-2,hip,-2],
        dark?'#372e32':'#b78342',rim,2);
      // 阴影落在屋檐下的正墙。梁尾单独绘制。
      poly([-a+8,0,a-5,0,a-14,23,a*.25,17,-a*.75,26,-a+8,16],
        down(0,27,'#170f21be','#4824358a','#59312400'));
      for(let i=-a+14;i<a-4;i+=20){
        poly([i,0,i+8,0,i+4,13,i,14],down(0,15,'#442923','#a46a39','#49332c'),rim,1);
      }
      poly(surface,down(-h,h,'#357c83','#163c53'),shade,2.8);
      const tileColors=style===1?['#447d78','#3c776e','#478d81','#357571']:
        style===2?['#235d78','#35718c','#366a80','#1f536a']:['#2e8188','#307481','#236b78','#326f79'];
      const sx=(u,side)=>mix(shift+side*b,side*a,Math.pow(u,1.08));
      const sy=u=>-h*(1-u);
      for(let j=0;j<rows;j++) {
        const u=j/rows,v=(j+1)/rows,l=sx(u,-1),r=sx(u,1),l2=sx(v,-1),r2=sx(v,1);
        const n=Math.max(2,Math.ceil((r2-l2)/18));
        const top=sy(u),bottom=sy(v),mid=(top+bottom)/2;
        for(let k=0;k<n;k++){
          const A=mix(l,r,k/n),B=mix(l,r,(k+1)/n),C=mix(l2,r2,(k+1)/n),D=mix(l2,r2,k/n);
          const m=(C+D)/2;
          poly([A,top,B,top,C,bottom-1,m,bottom+1,D,bottom-1],
            down(top,bottom-top+2,pick(tileColors),style===1?'#24615e':'#21516b','#13374a'),'#163549',.76);
          stroke([D+1,bottom-2,m,bottom-.5,C-1,bottom-2],'#84c7bea3',1.17);
          if((j+k)%4===1)line(A+1,top+1,mix(A,D,.7)+1,mid+1,'#a9ddcb77',1.42);
        }
      }
      poly(surface,grad(-a,-h,a,0,'#ceffda6d','#8ce8dc35','#10244922','#14253a9f'));
      poly(flank,grad(rx,-h,over,-rise,...(dark?['#1c4b5a','#183846','#122638']:['#91c7a7','#4c9995','#235162'])),shade,2.3);
      for(let j=1;j<=rows;j++){
        const u=j/rows;
        line(mix(rx,hip,u),mix(-h,0,u),mix(rx,over,u),mix(-h,-rise,u),dark?'#366474':'#a4cba8',1.35);
      }
      for(const t of [.27,.75])line(rx,-h,mix(hip,over,t),-rise*t,'#10283870',1.7);
      line(hip,1,over,-rise,'#e8ab55',3.5);
      line(hip,-1,over,-rise-2,cream,1.25);
      for(const side of sides){
        const a0=sx(0,side),a1=side*a;
        line(a0,-h,a1,0,'#102334',5.6);
        line(a0-1,-h,a1-1,0,side<0?'#f5d687':'#9eb598',2.4);
      }
      if(crest>5){
        trim(r1-3,-h-3,crest+6,5);
        for(const x of [r1,r2]){
          poly([x,-h-10,x+4,-h-2,x,-h+3,x-4,-h-2],brass(-h-8,9),brown,1.3);
        }
      }
      poly([-a-4,-4,0,-1,a+3,-4,a+1,3,a-2,6,0,8,-a+1,6],
        down(-4,12,'#f8d585','#cb8b3d','#6d402b','#633329'),rim,1.9);
      stroke([-a-2,-3,0,0,a+2,-3],cream,2.3);
      for(const side of sides)bolt(side*(a-6),1,2.75);
    });
  }

  // 门廊与接道共用门轴。转向时只翻转进深，不能镜像整幅画或把窗灯留在原处。
  const doors={workshop:41,clocktower:0,archive:-9};
  const frontOf=side=>-9*side;
  // 墙脚沿街偏转，竖直的门柱保持竖直，门槛正中不动。夜色和天窗使用同一个投影。
  const pitch=.107;
  function faceStreet(side,draw) {
    const lean=side*pitch;
    project(1,lean,0,1,0,-frontOf(side)*lean,draw);
  }
  function windowPoint(side) { return [frontOf(side)-4,-80-4*side*pitch]; }
  function porchLights({key,side,entry,y,z}) {
    const lamp=(u,v,size)=>[entry+u*z,y+(v+u*side*pitch)*z,size*z,y];
    if(!key.startsWith('stall-'))return [lamp(16,-35,.78)];
    return sides.map(s=>lamp(s*52,-27,.68));
  }
  function home(side,market) {
    const front=frontOf(side);
    hall(front,-2,108,64,side*30,25,true,true);
    place(front,0,1,1,()=>{
      for(const x of [-51,-18,18,51]){
        rect(x-3.3,-64,6.6,51,across(x-3,7,'#4f352f','#ad6a38','#56302b'),brown,1.2);
        stroke([x,-34,x-Math.sign(x)*11,-61],brown,4);
      }
      entry(0,-7,31,42);
      for(const k of sides)recessed(k*35,-22,15,24);
      roof(0,-66,126,52,69,31*side,4,market?1:0);
      if(!market)chimney(27*side,-91,.54);
      poly([-30,-68,-6,-105,32,-78,27,-65],'#141a2c85');
      tileDormer(-4,-68,.59,true);
      if(market) {
        for(const s of sides)line(s*54,-5,s*54,-44,'#532f29',4.2);
        for(let j=0;j<9;j++){
          const left=-59+j*13,inner=-53+j*11.8;
          const colors=j%2?['#ffeab5','#ffcf7a','#b5743f']:['#d85b43','#af3f3e','#75293b'];
          poly([inner,-52,inner+12,-52,left+13,-35,left,-35],down(-52,20,...colors),'#742f29',.9);
          poly([left,-35,left+13,-35,left+13,-30,left+6.5,-27,left,-30],colors[1],'#752e2a',1);
        }
        for(const k of sides){
          const x=k*38;
          box(x-15,-14,30,14,2,bronze(x-16,32),rim,1.7);
          for(let j=0;j<4;j++)dot(x-10+j*7,-16,4.2,k<0?'#da4c2a':'#ffbf37','#702e24',.95);
          trim(x-17,-15,34,4);
        }
      } else {
        lantern(16,-35,.7,false);
        for(const k of sides) {
          trim(k*35-12,-21,24,5);tuft(k*35,-21,12,4.6);
          for(let i=-1;i<=1;i++)floret(k*35+i*6,-23,2.6,i?'#fff7c6':'#f87b4b');
        }
      }
    });
  }
  function homeLights(side,market) {
    place(frontOf(side),0,1,1,()=>{
      if(!market){
        for(const k of sides){
          mullion(k*35,-22,15,24,true);
          warmLight(k*35,-32,28,29,.87);
        }
        lantern(16,-35,.7,true);
      } else {
        warmLight(0,-18,60,19,.91);
        for(const k of sides)lantern(k*52,-27,.53,true);
      }
      mullion(-4,-71,9,18,true);
      halo(1,-3,35,9,'#ff9a30',.48);
    });
    warmLight(frontOf(side)-4,-80,21,24,1.12);
  }

  function workshop(){
    hall(-13,-4,177,100,36,33);
    for(const x of [-94,10,71])pier(x,-5,95,.69);
    entry(doors.workshop,-8,44,66);
    furnace();
    roof(-13,-102,207,79,123,37,6);
    // 烟囱的深色右面、朝天开口和落在瓦上的斜影。
    poly([-73,-173,-21,-163,1,-134,-57,-122],'#1521348d');
    poly([-54,-140,-40,-153,-40,-233,-54,-224],'#664037',rim,2);
    chimney(-71,-131,1.05);
    poly([-93,-226,-79,-239,-40,-239,-50,-226],'#e0ba82',brown,2);
    poly([-86,-228,-77,-236,-48,-236,-55,-228],'#262732');
    line(-91,-225,-50,-225,cream,2.4);
    poly([-23,-110,7,-167,72,-123,66,-103],'#15223873');
    tileDormer(6,-104,1.01,false);
    // 横挑的工具招牌独立于屋顶侧坡。
    line(65,-92,118,-92,shade,6);
    line(66,-94,117,-94,'#e1a34d',2.1);
    for(const s of sides)line(95+10*s,-92,95+10*s,-79,rim,2.5);
    place(95,-79,1,1,()=>{
      path('M-19 0H19V37L0 48 -19 37Z',jade(1,46),rim,4.6);
      path('M-19 0H19V36L0 47 -19 36Z',null,'#ffd889',2.4);
      for(const s of sides)around(s,21,s*.71,()=>{
        line(0,-5,0,16,'#f6b542',5);
        if(s<0)path('M-11 -10H11L14 -3H-11Z',brass(-9,6),cream,1.7);
        else {poly([0,-16,-3,2,0,6,3,2],cream,'#c99755',1);line(-6,4,6,4,'#f7bd50',2.6)}
      });
    });
    anvil(-91,5,.79);
    lantern(12,-43,.78,true);
    for(let i=0;i<3;i++){
      const x=82+i*8;
      line(x,-8,x+7,-40+6*i,rim,4.5);line(x,-9,x+6,-40+6*i,'#d39b53',2);
    }
    trim(73,-14,36,6);
    halo(-37,-22,58,49,'#ff9416',.59);
    oval(-29,2,37,4,'#f3983c7c');
  }

  function tower(){
    hall(6,-4,162,65,-28,23);
    for(const s of sides){
      pier(6+s*77,-6,61,.65);recessed(s*64,-18,17,34);
      roof(s*62+4,-70,74,42,32,-18,4,2);
      herald(s*82,-66,.54);
    }
    // 钟腔底部有厚度，钟本身保留为能绕原轴摆动的独立部件。
    poly([-66,-90,-33,-97,39,-97,68,-66,50,-15,-53,-10],'#26193354');
    hall(1,-6,83,176,-22,20,true);
    entry(doors.clocktower,-7,50,64);
    for(const s of sides) {
      pier(s*40,-9,73,.78);lantern(s*36,-42,.7,true);
    }
    path('M-38 -86V-129Q-37 -163 0 -173Q37 -163 38 -129V-86Z',
      grad(-32,-164,13,-83,'#131827','#273345','#672e25'),brown,3);
    path('M-36 -89V-130Q-35 -163 0 -169Q-24 -153 -24 -131V-89Z',down(-159,74,'#332330','#725046','#a7794d'));
    path('M-36 -91L-23 -100H26L36 -91Z','#865744','#c78c45',1.4);
    path('M-35 -96V-135Q-33 -158 0 -172Q34 -161 35 -135V-100',null,'#dca956',3.2);
    line(-27,-158,27,-158,rim,6);line(-27,-161,27,-161,'#f5b945',2.6);
    for(const s of sides)pier(s*41,-86,101,.83);
    trim(-51,-90,103,9);
    rect(-51,-81,102,5,'#a4815e',brown,1.4);
    rosette(0,-79,.55);
    roof(0,-187,118,67,9,-24,6,2);
    flag(-7,-246,.42,1,false);
    place(0,-194,.76,.76,()=>{
      poly([-27,-2,0,-39,27,-2,0,18],jade(-38,55),'#ffd57b',3.1);
      gem(0,-9,10,19,.46);
    });
    for(const k of sides){line(k*51,-187,k*51,-199,brown,2);dot(k*51,-198,3,brass(-201,6),brown,1)}
  }
  function archive(){
    hall(-9,-6,124,80,28,24);
    for(const s of sides){
      pier(-9+s*58,-6,79,.63);
      recessed(-9+s*41,-24,18,37);
      herald(-9+s*43,-81,.44,'#a33c45');
    }
    entry(doors.archive,-8,48,62);
    roof(-8,-85,145,56,72,27,5);
    // 书阁正门向街面凸出一段，书徽的山墙在瓦顶上投下小块阴影。
    place(-8,0,1,1,()=>{
      poly([-21,-80,1,-164,72,-114,68,-80],'#0d24365c');
      path('M-38 -77L-36 -115 0 -158 36 -115 38 -77Z',down(-150,80,'#f5e5b0','#b88650','#975439'),rim,2.8);
      path('M-33 -76V-116L0 -150 33 -116V-76Z',jade(-154,89),'#fae5ae',2.35);
      path('M-46 -111L0 -165 46 -111 35 -113 0 -151 -35 -113Z',brass(-166,51),brown,2.8);
      stroke([-47,-113,0,-167,47,-113],cream,1.75);
      trim(-41,-80,82,7);
      halo(0,-111,47,44,'#ffdd6d',.53);
      place(0,-108,1.17,1.15,diary);
      gem(0,-159,6.8,12,.57);shine(-3,-160,5);
    });
  }
  function towerLights() {
    for(const s of sides) {
      mullion(s*64,-18,17,34,true);
      warmLight(s*64,-34,20,32,.92);
      lantern(s*36,-42,.7,true);
    }
    warmLight(0,-118,58,59,.66);
  }
  function workshopLights() { lantern(12,-43,.78,true);warmLight(-37,-24,68,62,1.24) }
  function archiveLights(){
    for(const s of sides){mullion(-9+s*41,-24,18,37,true);warmLight(-9+s*41,-41,19,32,.78)}
    warmLight(-8,-105,41,32,.74);
  }
  return {home, homeLights, faceStreet, windowPoint, porchLights, frontOf, doors, workshop, tower, archive, towerLights, workshopLights, archiveLights};
};
