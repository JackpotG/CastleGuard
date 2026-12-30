// 守誓钟楼与王城。坐标以原稿 720 宽、城墙上沿为零，向下为正。
// 这里绘制可独立复用的图层。运行时的碰撞、转向、动画时序和交互均由游戏负责。
"use strict";
const {createCanvas, Path2D} = require("@napi-rs/canvas");

module.exports = function artwork(exportLayer, exportDistrict = () => {}) {
    const D = 1;
    let c, seed=1, scale=1;
    function plate(group,key,x,y,width,height,density,draw,originX=0,originY=0){
      const canvas=createCanvas(Math.ceil(width*density),Math.ceil(height*density));
      c=canvas.getContext('2d');
      c.scale(density,density);c.translate(-x,-y);
      c.lineJoin=c.lineCap='round';
      scale=density;seed=45671;
      draw();
      const layer={key,canvas,density,ax:(originX-x)*density,ay:(originY-y)*density};
      exportLayer(group,layer);
      return layer;
    }

    // 画笔、石料、琉璃与金属
    const TAU=Math.PI*2, PI=Math.PI, W=720, centerX=360, pivot=85;
    const sx=1.49, sy=1.075;
    const mount={size:.64,x:360,y:74};
    function mounted(f){
      place(mount.x,mount.y,mount.size,mount.size,()=>{c.translate(-centerX,-pivot);f()})
    }
    const missile={rest:66,tail:29,pull:25};
    const reach=draw=>missile.rest-draw*missile.pull;
    const clamp=(x,lo=0,hi=1)=>Math.min(hi,Math.max(lo,x));
    const mix=(x,y,t)=>x+(y-x)*t;
    const smooth=t=>clamp(t)**2*(3-2*clamp(t));
    const step=(x,y,t)=>smooth((t-x)/(y-x));
    const sin=Math.sin, cos=Math.cos, abs=Math.abs, round=Math.round;
    function rand(){seed=(Math.imul(1664525,seed)+1013904223)>>>0;return seed/4294967296}
    function between(a,b){return mix(a,b,rand())}
    function pick(a){return a[Math.floor(rand()*a.length)]}
    function colors(g,a){a.forEach((v,i)=>Array.isArray(v)?g.addColorStop(...v):g.addColorStop(i/(a.length-1),v));return g}
    function grad(x,y,X,Y,...a){return colors(c.createLinearGradient(x,y,X,Y),a)}
    function down(y,h,...a){return grad(0,y,0,y+h,...a)}
    function across(x,w,...a){return grad(x,0,x+w,0,...a)}
    function radial(x,y,r,...a){return colors(c.createRadialGradient(x,y,0,x,y,r),a)}
    function group(f){c.save();f();c.restore()}
    function place(x,y,a,b,f){group(()=>{c.translate(x,y);c.scale(a,b);f()})}
    function around(x,y,a,f){group(()=>{c.translate(x,y);c.rotate(a);f()})}
    function alpha(v,f){if(v>.001)group(()=>{c.globalAlpha*=clamp(v);f()})}
    function composite(op,f){group(()=>{c.globalCompositeOperation=op;f()})}
    function pen(path,fill,line,width=1){
      if(fill){c.fillStyle=fill;c.fill(path)}
      if(line){c.lineWidth=width;c.strokeStyle=line;c.stroke(path)}
    }
    const vectorCache=new Map();
    function path(desc,fill,line,width=1){
      let p=vectorCache.get(desc);
      if(!p){p=new Path2D(desc);if(vectorCache.size<600)vectorCache.set(desc,p)}
      pen(p,fill,line,width)
    }
    function poly(pts,fill,line,width=1,closed=true){
      const p=new Path2D();p.moveTo(pts[0],pts[1]);
      for(let i=2;i<pts.length;i+=2)p.lineTo(pts[i],pts[i+1]);
      if(closed)p.closePath();pen(p,fill,line,width)
    }
    function stroke(pts,line,width=1){poly(pts,null,line,width,false)}
    function line(x,y,X,Y,v,w=1){c.strokeStyle=v;c.lineWidth=w;c.beginPath();c.moveTo(x,y);c.lineTo(X,Y);c.stroke()}
    function rect(x,y,w,h,v,l,t=1){
      if(v){c.fillStyle=v;c.fillRect(x,y,w,h)}
      if(l){c.lineWidth=t;c.strokeStyle=l;c.strokeRect(x,y,w,h)}
    }
    function box(x,y,w,h,r,fill,edge,t=1){
      const p=new Path2D();p.roundRect(x,y,w,h,r);pen(p,fill,edge,t)
    }
    function oval(x,y,rx,ry,v,l,t=1,a=0){
      const p=new Path2D();p.ellipse(x,y,rx,ry,a,0,TAU);pen(p,v,l,t)
    }
    function dot(x,y,r,v,l,t=1){oval(x,y,r,r,v,l,t)}
    function arc(x,y,r,a,b,col,w=1){
      c.beginPath();c.arc(x,y,r,a,b);c.strokeStyle=col;c.lineWidth=w;c.stroke()
    }
    function masked(shape,f){group(()=>{c.clip(typeof shape==='string'?new Path2D(shape):shape);f()})}
    function clipRect(x,y,w,h,f){const p=new Path2D();p.rect(x,y,w,h);masked(p,f)}
    function halo(x,y,rx,ry,v,op=1){
      if(rx<=0||ry<=0||op<=0)return;
      group(()=>{c.translate(x,y);c.scale(rx,ry);c.globalAlpha*=clamp(op);
        const r=c.createRadialGradient(0,0,0,0,0,1);
        r.addColorStop(0,v);r.addColorStop(1,v.slice(0,7)+'00');rect(-1,-1,2,2,r)})
    }
    function shine(x,y,r,a=1,col='#fffadc'){
      alpha(a,()=>{
        halo(x,y,r*1.5,r*1.5,'#ffbc39',.53);
        poly([x-r,y,x-r*.15,y-r*.15,x,y-1.52*r,x+r*.15,y-r*.15,x+r,y,x+r*.15,y+r*.15,x,y+1.52*r,x-r*.15,y+r*.15],col)
      })
    }
    function star(x,y,r,inner,n,col,l,w=1){
      const pts=[];
      for(let i=0;i<n*2;i++){let a=i*PI/n,d=i%2?inner:r;pts.push(x+sin(a)*d,y-cos(a)*d)}
      poly(pts,col,l,w)
    }
    function title(text,x,y,size,color,st,w=3,weight=600,font='CG'){
      c.font=weight+' '+size+'px "'+font+'","Microsoft Yahei",sans-serif';
      c.textAlign='center';c.textBaseline='middle';
      if(st){c.lineWidth=w;c.strokeStyle=st;c.strokeText(text,x,y)}
      c.fillStyle=color;c.fillText(text,x,y)
    }
    const deep='#182637',wood='#603728',gold='#ffc566',edge='#814622',cream='#fff4c8';
    const bronze=(x,w)=>across(x,w,'#704027','#c17934','#ffe49b','#c8873b','#8b4c25','#f2ba5c','#7a4523');
    const brass=(y,h)=>down(y,h,'#fff0aa','#e2a44a','#925226','#b77538','#ffda76');
    const iron=(x,w)=>across(x,w,'#1c2e40','#476276','#91a3a0','#354854','#192a3b');
    const stone=(y,h)=>down(y,h,'#ffe7b2','#dec69e','#c3ac88');
    const chalk=(x,w)=>across(x,w,'#c4a884','#fbe6b6','#e1c6a0','#a08e7d');
    const jade=(y,h)=>down(y,h,'#3c8b92','#25616f','#1c455a','#162d45');
    function gem(x,y,w,h,glow=0){
      if(glow)halo(x,y,w*3,h*2,'#4cfff8',glow);
      poly([x,y-h,x+w,y,x,y+h,x-w,y],bronze(x-w,2*w),edge,1.3);
      poly([x,y-h*.78,x+w*.73,y,x,y+h*.78,x-w*.73,y],down(y-h*.8,1.6*h,'#deffff','#70f9f5','#1191c6','#163c86'),'#06344a',.9);
      poly([x-w*.6,y,x,y-h*.73,x-w*.1,y+h*.25],'#dfefec');
      poly([x,y+h*.72,x+w*.65,y,x,y+h*.1],'#52eaff');
      poly([x-w*.53,y-h*.08,x,y-h*.75,x+w*.33,y-h*.38],'#ffffff')
    }
    function sigil(x,y,z,color){
      place(x,y,z,z,()=>{
        for(const s of [-1,1])place(0,0,s,1,()=>{
          path('M3 1L7 -5 21 -9 17 -3 9 0 5 5Z M6 6L11 2 17 0 12 6 5 9Z',color)
        });
        poly([0,-11,4,0,0,11,-4,0],color);
        poly([0,-5,1.5,0,0,5,-1.5,0],'#513423')
      })
    }
    const layers=new Map();
    function cached(id,w,h,draw,sample=D){
      if(!layers.has(id)){
        const out=createCanvas(round(w*sample),round(h*sample));
        let prior=c,prevScale=scale,prevSeed=seed;
        scale=sample;c=out.getContext('2d');
        c.setTransform(out.width/w,0,0,out.height/h,0,0);
        c.lineJoin=c.lineCap='round';
        seed=45671;
        draw();
        layers.set(id,out);
        c=prior;scale=prevScale;seed=prevSeed
      }
      return layers.get(id)
    }
    function tooth(x,y,width,height,skew=0){
      poly([x,y,x+width,y+skew,x+width*.75,y+height,x+width*.5,y+height-3,x+width*.32,y+height+3],'#3f4b5531')
    }
    function grain(w,h,intensity=.055){
      const tile=cached('grain',144,144,()=>{
        const a=c.createImageData(144,144);
        for(let i=0;i<a.data.length;i+=4){
          const r=rand()<.49?244:23;a.data[i]=r;a.data[i+1]=r;a.data[i+2]=r;a.data[i+3]=rand()*195
        }
        c.putImageData(a,0,0)
      },1);
      alpha(intensity,()=>rect(0,0,w,h,c.createPattern(tile,'repeat')))
    }
    const design={wing:100,bloom:100,bronze:'#db9541',banners:'#ad4141'};
    function castShade(x,y,w,h,k=.35){
      halo(x+w*.18,y+h*.34,w*1.35,h*1.6,'#151f3c',k);
      oval(x+w*.12,y,w,h,'#15283837')
    }
    function grass(x,y,z,light=false){
      let shade=light?'#fff0a3a8':'#36513692';
      for(let i=0;i<5;i++){
        let off=(i-2)*z*.67;
        poly([x+off,y,x+off+z*.65,y,x+off*1.5+between(-z,z),y-z*between(1,3.8)],i%3?shade:'#bed9546b')
      }
    }
    function floret(x,y,z,tint){
      oval(x+z*.42,y+z*.66,z*1.37,z*.77,'#17333255');
      for(let i=0;i<4;i++)dot(x+cos(i*PI/2)*z*.6,y+sin(i*PI/2)*z*.6,z*.63,tint);
      dot(x,y,z*.5,'#ffcb56')
    }
    function boulder(x,y,w,h,kind=0){
      const pal=kind===1?['#bbab89','#928773','#66646a','#444e59','#e5cd91']:['#a48f72','#857967','#5d5a56','#4f5052','#c3b184'];
      place(x,y,w/100,h/80,()=>{
        oval(11,7,54,17,'#34323249');
        poly([-55,-8,-43,-42,-19,-67,12,-71,35,-50,51,-23,46,0,26,10,-10,12,-38,5],pal[2],'#313d4145',1.5);
        poly([-55,-8,-43,-42,-19,-67,12,-71,22,-57,7,-22,-8,1,-38,5],pal[1]);
        poly([-43,-42,-19,-67,12,-71,26,-55,-1,-40,-33,-32],pal[0]);
        poly([22,-57,35,-50,51,-23,46,0,26,10,34,-9,13,-31],pal[3]);
        stroke([-53,-11,-39,-42,-19,-64,12,-69],pal[4],3);
        poly([-42,-22,-26,-40,-7,-43,-30,-19],pal[0]);
        line(-43,-13,-34,-24,pal[4],1.4);
        line(6,-52,3,-43,'#372e3438',1.8)
      })
    }
    function tuft(x,y,w,h,tint=0){
      const schemes=[
        ['#203f3b','#427047','#749543','#abbd53','#dece67'],
        ['#183a3a','#24594e','#38815c','#80a958','#c3c869'],
        ['#433631','#85492f','#c37733','#eaa43d','#ffd770'],
        ['#253c39','#3f6242','#638443','#99ad50','#c6cc6a']
      ];
      let p=schemes[tint],v=[];
      for(let j=0;j<15;j++){
        const a=j*TAU/15,r=between(.87,1.05);
        v.push(x+cos(a)*w*r,y+sin(a)*h*r)
      }
      poly(v,p[0]);
      for(let i=0;i<17;i++){
        const a=TAU*i/17,r=between(.55,.91);
        oval(x+cos(a)*w*r,y+sin(a)*h*r,w*.235,h*.265,p[0])
      }
      for(let j=0;j<4;j++){
        const k=1-j*.155;
        let X=x-w*.13*j,Y=y-h*.16*j;
        for(let i=0;i<13;i++){
          let a=TAU*i/13,r=between(.50,.76)*k;
          oval(X+cos(a)*w*r,Y+sin(a)*h*r,w*between(.25,.37)*k,h*between(.26,.45)*k,p[j+1],null,1,between(-.58,.5))
        }
        oval(X,Y,w*.61*k,h*.61*k,p[j+1])
      }
      for(let i=0;i<24;i++){
        let a=between(0,TAU),r=between(.45,1),X=x+cos(a)*w*r,Y=y+sin(a)*h*r;
        oval(X,Y,w*between(.04,.15),h*between(.03,.1),p[clamp(round(2-cos(a)-sin(a)),1,4)],null,1,between(-1,.3))
      }
    }
    function treetop(tint){
      tuft(21,-74,29,24,tint);
      tuft(-5,-83,34,28,tint);
      for(let i=0;i<5;i++){
        let t=between(-2.8,-1.25);oval(11+37*cos(t),-65+35*sin(t),4,2.7,'#d8ca6c8f')
      }
    }
    function tree(x,y,z,tint=1,branches){
      place(x,y,z,z,()=>{
        oval(26,3,54,22,'#26323e42',null,0,.3);castShade(0,0,30,10,.3);
        path('M-13 2Q-3 -4 -7 -34L-24 -62 -7 -49 -2 -69 9 -66 8 -40 28 -55 12 -30Q5 -11 15 1L6 1 3 5 -3 2Z','#593831');
        path('M-10 1L-3 -14 -7 -39 0 -30 1 -12 -3 -1Z','#ab693b');
        tuft(6,-51,37,30,tint);tuft(-22,-59,27,23,tint);
        // 烘焙林下背景时记录前两丛枝叶的画笔状态。隐藏部分仍消耗同一段随机序列。
        if(branches){
          branches.push({x,y,z,tint,seed});
          c.globalAlpha=0;
        }
        treetop(tint);
      })
    }
    function pine(x,y,z){
      place(x,y,z,z,()=>{
        oval(24,8,41,12,'#1726323d',null,1,.38);
        rect(-5,-35,10,38,'#413931');rect(-5,-30,3,32,'#8a5739');
        for(let j=0;j<4;j++){
          let h=-18-19*j,w=40-j*6;
          let pts=[-w,h,0,h-54,w,h, w*.66,h-3,w*.75,h+6,w*.2,h+.4,0,h+10,-w*.32,h+5,-w*.7,h+7,-w*.56,h-2];
          poly(pts,j%2?'#264d43':'#163d39');
          poly([-w,h,0,h-54,-4,h-17,-2,h-4,-w*.57,h-5,-w*.75,h+1],j>1?'#63904e':'#407254');
          poly([0,h-54,w*.45,h-19,w*.12,h-23,w*.15,h-11,-4,h-14],j<3?'#386455':'#649051');
          stroke([-w+4,h-3,-w*.36,h-34,-w*.48,h-29,0,h-53],'#abc5799c',2)
        }
      })
    }
    function flag(x,y,z,side=1,cloth=true){
      place(x,y,z,z,()=>{
        castShade(2,1,13,4);
        line(2,0,2,-111,'#372d2b',6);line(0,0,0,-111,'#b0844b',2);
        poly([1,-129,7,-115,1,-103,-5,-115],brass(-129,26),'#594431',1.6);
        if(cloth)place(1,-107,side,1,flagCloth);
      })
    }
    function flagCloth(){
      path('M2 1Q20 -4 35 4T70 3L57 19 61 33Q46 40 35 32T3 36Z',design.banners,'#692d2a',1.7);
      path('M29 3Q47 12 67 4L58 20 60 32Q38 40 32 29Z','#5e1f3380');
      path('M4 6Q20 1 35 9T63 9 M4 30Q20 24 35 29T56 30',null,'#fad275',1.6);
      sigil(21,17,.62,'#ffd881')
    }
    function roadPebbles(w,h,n,base){
      for(let i=0;i<n;i++){
        const x=between(-20,w+20),y=between(0,h),size=between(.6,1.95);
        const r=rand();
        oval(x,y,size*between(1,4),size*.84,r<.44?base:r<.74?'#67533f20':'#fdf7cc40',null,0,between(-.8,.9))
      }
    }

    // 林道与墙顶
    function fieldFloor(cloth=true,branches){
      rect(0,0,W,1050,down(0,1050,'#707f6a','#88924f','#708343','#77864b','#5c774c'));
      for(let i=0;i<270;i++){
        let x=between(0,W),y=between(0,1060),r=between(20,112);
        halo(x,y,r,r*.76,pick(['#303453','#988339','#ffe367','#172f3e','#c7dc77']),between(.04,.27))
      }
      const track='M174 -4 Q254 128 183 260 C104 432 246 465 182 630 Q145 718 97 811 Q68 888 60 1055 H675 Q662 911 607 774 Q563 646 588 507 C614 362 465 251 541 104 L591 -6Z';
      path(track,down(0,1040,'#ac966a','#c5a077','#d0a97a','#deb780','#ca9863'));
      masked(track,()=>{
        for(let i=0;i<900;i++){
          let x=rand()*W,y=rand()*1080,r=between(3,44);
          oval(x,y,r,r*between(.1,.47),pick(['#87523e0c','#fff2bc19','#ebbc751c','#80643c12']),null,0,between(-.6,.47))
        }
        for(let i=0;i<2;i++)for(let k=0;k<2;k++){
          const a=i*68+k*2;
          path('M'+(332+a)+' -10 Q'+(273+a)+' 223 '+(349+a)+' 448 T'+(312+a)+' 791 Q'+(285+a)+' 890 '+(298+a)+' 1050',null,k?'#ffe89f36':'#79523118',k?2:9)
        }
        roadPebbles(W,1050,1450,'#85573341');
        for(let i=0;i<100;i++){
          const x=between(116,593),y=between(0,1050);
          if(i%3===0)line(x,y,x+between(3,10),y+1,'#f9dca561',1.2);
          if(i%4===0)grass(x,y,1.2)
        }
      });
      for(let j=0;j<4;j++)path(track,null,['#89824844','#9490463c','#c5a25e69','#d5af7199'][j],87-j*22);
      for(let s of [-1,1])place(s===1?0:720,0,s,1,()=>{
        for(let i=0;i<570;i++){
          let y=rand()*1050,x=rand()*(y>735?120:181);
          if(x+y*.06>198)continue;
          if(i%4===0)grass(x,y,between(.9,2.65));
          else oval(x,y,between(1,9),between(.7,3),pick(['#fce08043','#b5c97163','#3e403a3f','#6b864a70']),null,0,between(-.8,.6))
        }
      });
      for(let side of [0,1]){
        const X=x=>side?720-x:x;
        for(let i=0;i<8;i++)pine(X(between(0,85)),i*46+42,between(.68,1.4));
        for(let j=0;j<7;j++){
          let y=between(50,640);
          boulder(X(between(-10,96)),y,between(38,114),between(35,76),1)
        }
        for(let i=0;i<28;i++)tuft(X(between(0,80)),between(280,770),between(9,26),between(6,17),i%5?1:0);
        for(let i=0;i<5;i++)tree(X(between(-40,48)),450+94*i,between(.65,1.5),i%3===0?0:1,branches);
        for(let i=0;i<5;i++)boulder(X(between(0,82)),between(746,987),between(24,74),between(20,45),1);
        for(let i=0;i<13;i++)tuft(X(between(0,64)),between(816,1030),between(14,35),between(10,20),i%4===1?2:1);
        for(let i=0;i<14;i++){
          const x=X(between(30,125)),y=between(230,980);
          for(let j=0;j<6;j++)floret(x+between(-12,12),y+between(-5,5),between(1.6,3.2),pick(['#fcd469','#ffe897','#fff5b4']))
        }
        for(let y of [265,751]){
          const x=X(y<300?144:96);
          oval(x+26,y+12,38,6,'#292a363d',null,0,.5);
          flag(x,y,.75,side?-1:1,cloth);
          boulder(x,y+3,26,11);
          grass(x-14,y+4,4)
        }
      }
      for(let i=0;i<26;i++) {
        let x=between(140,596),y=between(776,1023),r=between(1.5,4.5);
        poly([x-r,y+1,x-r*.7,y-r*.4,x+r*.65,y-r*.62,x+r,y],pick(['#8f6b46','#ad875c','#dfb675','#88705b']));
        line(x-r*.7,y-r*.38,x+r*.45,y-r*.6,'#ffe8b18a',1)
      }
      for(let y of [147,573,899]){
        const x=y===147?183:y===573?531:93;
        const u=y===147?1:.81;
        place(x,y,u,u,()=>{
          rect(-14,-9,44,17,'#67533c5b');
          poly([-17,-10,18,-14,25,-6,18,0,14,-3,1,2,-12,-4],'#6e6256');
          poly([-17,-10,-7,-18,4,-12,18,-14,7,-7,-9,-8],'#b7a48a');
          stroke([-16,-9,-8,-17,3,-11],'#e4c782',1.5);
          grass(11,4,2)
        })
      }
      rect(0,0,W,1050,down(0,1050,'#94a09b94',[.25,'#b6a98612'],[.65,'#dbaf7010'],[.9,'#69423812'],'#33223d54'));
      halo(79,-38,520,824,'#fff3b5',.29);
      for(let i=0;i<18;i++){
        let x=between(0,1050),w=between(2,97);
        poly([x,0,x+w,0,x-277,1050,x-486,1050],down(0,1050,'#fff8bb0c','#feefac13','#fff6be00'))
      }
      rect(0,0,W,1050,across(0,W,'#152b3c4b',[.18,'#6e5c4300'],[.76,'#312b2d00'],'#1b2e3666'));
      for(let i=0;i<22;i++){
        const x=i*36-20;
        poly([x,1050,x+37,1050,x+30,1038,x+12,1035], '#3922352d')
      }
      grain(W,1050,.075)
    }
    function masonry(x,y,w,h,unit,rows,light=1){
      const rh=h/rows;
      let palette=light?['#b79e80','#bda989','#a99782','#c0ab8e','#c9b599','#ac9b86']:['#73665f','#938476','#817775','#807879','#6c6972','#978677'];
      rect(x,y,w,h,'#655552');
      clipRect(x,y,w,h,()=>{
        for(let j=0;j<rows;j++){
          let X=x-(j%2)*unit*.45;
          while(X<x+w){
            let Y=y+j*rh,b=unit*between(.75,1.21);
            box(X+.55,Y+.45,b-1.1,rh-.95,1.8,pick(palette));
            poly([X+1,Y+1,X+b-3,Y+1,X+b-6,Y+2.45,X+3,Y+2.8,X+1.5,Y+rh-3],'#fff3c255');
            stroke([X+4,Y+rh-1.6,X+b-1.4,Y+rh-1.6,X+b-1.4,Y+4],'#3c34442a',1.15);
            if(rand()<.41){
              let a=X+between(.17,.75)*b;tooth(a,Y,between(2,8),between(1,3))
            }
            if(rand()<.14)line(X+b*.2,Y+rh*.62,X+b*.51,Y+rh*.59,'#36284124',.8);
            X+=b
          }
        }
      })
    }
    function trim(x,y,w,h=8){
      rect(x,y,w,h,'#644326');
      rect(x,y,w,h*.46,down(y,h*.46,'#fff0ad','#cd8838'));
      rect(x,y+h*.58,w,h*.42,'#956039');
      line(x,y+h-1,x+w,y+h-1,'#da9b51',1)
    }
    function capBlock(x,y,w,d,h){
      poly([x-w/2,y+d,x+w/2,y+d,x+w/2,y+d+h,x-w/2,y+d+h],down(y+d,h,'#bb9e77','#7b655c'),'#615345',1);
      poly([x+w/2,y+d,x+w/2+3,y,x+w/2+3,y+h,x+w/2,y+d+h],'#6d615f');
      poly([x-w/2-3,y,x+w/2+3,y,x+w/2,y+d,x-w/2,y+d],grad(x-w*.32,y,x+w*.4,y+d,'#ffe9b2','#d0b78b'),'#755f49',1);
      stroke([x-w/2+1,y+d-1,x-w/2-1,y+1,x+w/2,y+1],'#fff5c8',1.5);
      line(x-w/2+1,y+d+1,x+w/2-1,y+d+1,'#fce0a1',1)
    }
    function bolt(x,y,r){
      dot(x+1,y+1,r+.9,'#191f2866');
      dot(x,y,r,down(y-r,2*r,'#ffe8a3','#c28443','#794127'),'#704427',.8);
      line(x-r*.5,y-r*.3,x+r*.2,y-r*.6,'#fff0bf',.7)
    }
    function herald(x,y,z,red=design.banners){
      place(x,y,z,z,()=>{
        path('M-21 3L21 3 21 64 0 82 -21 64Z','#2117284d');
        path('M-20 0L20 0 20 61 0 77 -20 61Z',across(-20,40,'#762b3b',red,'#7e293c',red,'#872a3b'),'#462832',1.4);
        path('M-16 1L-16 59 0 71 16 59 16 1 M-19 5H19',null,'#f4ba5b',1.5);
        poly([-9,12,0,17,9,12,5,23,-5,23],'#e8a957');
        sigil(0,35,.71,'#ffdb84');
        star(0,56,5,1.9,4,'#f6c56e');
        line(-24,0,24,0,'#462f31',5);line(-24,-1,24,-1,'#f9bd56',2.5);
        for(let s of [-1,1])bolt(s*24,0,3)
      })
    }
    function rosette(x,y,z,rot=0){
      around(x,y,rot,()=>place(0,0,z,z,()=>{
        star(0,0,19,11,8,brass(-18,36),'#88502e',1.2);
        dot(0,0,10,'#244952','#ffe3a0',2);
        star(0,0,8,2.5,4,cream)
      }))
    }
    function gate(x,y,z){
      place(x,y,z,z,()=>{
        path('M-68 4V-35 Q-68 -90 0 -98 Q68 -90 68 -35V4Z',chalk(-68,136),'#625250',2);
        path('M-53 2V-31Q-53 -77 0 -85Q53 -77 53 -31V2Z','#513e38','#996a36',3);
        path('M-48 2V-26Q-48 -69 0 -80Q48 -69 48 -26V2Z','#152232');
        masked('M-48 2V-26Q-48 -69 0 -80Q48 -69 48 -26V2Z',()=>{
          for(let i=-4;i<=4;i++){
            rect(i*11-4,-77,9,79,across(i*11-5,10,'#77432a','#97582b','#58352b'));
            line(i*11-4,-77,i*11-4,-3,'#e89b475c',1)
          }
          rect(-50,-81,100,84,down(-81,84,'#162232ee','#35232c46','#9a602605'));
          for(let h of [-38,-12]){rect(-50,h,100,7,'#273543');line(-50,h,-1,h,'#b1a78b',1);
            for(let i=-4;i<=4;i++)bolt(11*i,h+3,1.6)}
          line(0,-80,0,2,'#1c2531',3);
          for(let i=-4;i<=4;i++){
            let a=i*13;poly([a-2,-80,a+2,-80,a+2,-51,a,-43,a-2,-51],iron(a-2,4),'#141c27',.8)
          }
          for(let s of [-1,1])dot(s*7,-22,4,null,'#e2a445',2)
        });
        for(let i=-5;i<=5;i++){
          const a=i*PI/10;
          const px=58*sin(a),py=-28-61*cos(a);
          if(i)line(54*sin(a),-28-54*cos(a),68*sin(a),-28-68*cos(a),'#846957',1.6);
          if(abs(i)>2)line(px-4,py-1,px,py-1,'#fff1bf9b',1.2)
        }
        for(let s of [-1,1]){
          rect(s*62-14,-34,28,6,stone(-34,6),'#765e42',1);trim(s*62-14,-31,28,2);
          capBlock(s*62,-9,27,3,7)
        }
        poly([-18,-97,18,-97,11,-73,0,-68,-11,-73],jade(-97,30),'#e8b45e',2);
        gem(0,-83,6,9)
      })
    }
    function sconce(x,y,z=1){
      place(x,y,z,z,()=>{
        oval(6,2,17,5,'#18263452');
        poly([-14,0,-11,-7,-5,-9,-4,-28,4,-28,6,-9,11,-7,14,0],iron(-13,26),'#283644',1.5);
        trim(-11,-9,22,4);
        poly([-18,-33,-11,-22,11,-22,18,-33],bronze(-18,36),'#472f2c',1.4);
        rect(-18,-34,36,3.2,'#ffda82','#79452b',1);
        gem(0,-25,3.2,5)
      })
    }
    function fire(x,y,z,t,wind=0){
      place(x,y,z,z,()=>{
        composite('screen',()=>{
          halo(0,-39,49,46,'#ff8215',.52);
          halo(0,-41,22,23,'#ff9a11',.87)
        });
        const wave=sin(7*t+x),drift=cos(5*t+x);
        group(()=>{
          c.translate(0,-33);c.transform(1,0,wind-.09*wave,1+.12*drift,0,0);
          path('M-11 -2Q-17 -11 -8 -21Q-9 -15 -4 -13Q-4 -24 2 -37Q2 -24 9 -20L12 -25Q20 -13 10 -2Z',down(-34,34,'#ef5717','#ffa833','#fff0ae'));
          path('M-7 -2Q-11 -11 -5 -14L-5 -9Q0 -16 0 -24Q10 -11 6 -2Z',down(-22,20,'#fff388','#fffed6'));
          for(let j=0;j<5;j++){
            const u=(t*.69+j*.257)%1;
            alpha(1-u,()=>dot(8*sin(j*9+x)+5*u,-20-32*u,j%2?.95:1.5,'#fff5c1'))
          }
        })
      })
    }
    function lantern(x,y,z,on){
      place(x,y,z,z,()=>{
        if(on)composite('screen',()=>halo(0,-1,40,42,'#ff9322',.5));
        rect(-6,-8,12,15,on?'#ffb144':'#ce8e48','#4a3026',1.8);
        rect(-3,-6,5,10,on?'#fffbbb':'#f8d579');
        poly([-9,-9,-4,-14,4,-14,9,-9],jade(-14,6),'#3a302e',1.4);trim(-8,7,16,4);
        dot(0,-16,2.8,'#d38c37','#5d3c2e',1);
        if(on)halo(0,-2,14,18,'#ffdb61',.67)
      })
    }
    const vault='M-120 2 L-106 -20 -72 -29 72 -29 106 -20 120 2 106 20 74 30 -74 30 -106 20Z';
    function altar(){
      place(360,98,1,1,()=>{
        oval(3,9,163,79,'#24243169');
        oval(0,6,161,78,down(-80,156,'#533e36','#b4946a','#5b4541'),'#72513b',2);
        oval(0,0,161,78,down(-80,160,'#fff0b8','#ceb386','#f8da99'),'#624e44',1.8);
        oval(0,0,152,74,jade(-78,150),'#865636',2);
        oval(0,0,143,69,null,'#dca55f',1.5);
        for(let i=0;i<40;i++){
          let a=i*TAU/40;
          line(142*sin(a),69*cos(a),151*sin(a),73*cos(a),i%5?'#e3b3559c':'#ffe69c',i%5?1.8:4.3);
          if(i%5===0)bolt(147*sin(a),71*cos(a),3.5)
        }
        oval(0,0,138,65,down(-71,127,'#194159','#3f7379','#143c53'),'#edbc71',2);
        for(let i=0;i<24;i++){
          const a=i*TAU/24;
          poly([131*sin(a),62*cos(a),88*sin(a-.095),41*cos(a-.095),60*sin(a),29*cos(a),88*sin(a+.095),41*cos(a+.095)],
            i%2?'#123949a0':'#599a936e','#daac5e69',.82)
        }
        for(let r of [38,52,98,110,123])oval(0,0,r,r*.46,null,r===98?'#eeb969a1':'#e5c88575',1);
        for(let x of [-132,132])gem(x,0,5,8);
        for(let i=0;i<9;i++){
          let x=(i-4)*16;
          stroke([x-1,-55,x-2,-50,x+2,-47,x+1,-54], '#e9c3739e',1)
        }
      })
    }
    function flank(x,s){
      place(x,0,s,1,()=>{
        const side='M-53 41L-31 19H29L53 41V194L40 214H-40L-53 194Z';
        path('M-52 43L-30 17H31L55 46 78 76 78 199 51 230H-35L-52 203Z','#312e434f');
        path(side,down(20,196,'#cbb090','#746961'),'#5d4d47',2);
        masked(side,()=>masonry(-54,101,108,120,32,8,0));
        for(let f of [-1,1]){
          const a=f*44;rect(a-8,91,16,118,chalk(a-8,16),'#695342',1.4);
          for(let h of [122,155,189])line(a-8,h,a+8,h,'#786256',1.4);
          trim(a-9,194,18,7)
        }
        capBlock(0,198,82,8,13);
        poly([-57,42,-35,21,35,21,57,42,57,109,34,132,-34,132,-57,109],down(18,116,'#806044','#4d4a50'),'#5d4938',2);
        poly([-57,33,-33,13,33,13,57,33,57,97,33,117,-33,117,-57,97],stone(15,86),'#674e38',2);
        poly([-47,41,-27,23,29,23,47,41,47,90,29,107,-27,107,-47,90],down(25,85,'#786e64','#b4a998'),'#ebcc94',2);
        for(let i=-1;i<=1;i++)capBlock(i*28,12,19,8,12);
        for(let f of [-1,1])for(let j=0;j<3;j++)capBlock(f*49,35+j*23,13,10,10);
        for(let j=-1;j<=1;j++)capBlock(28*j,98,20,9,14);
        herald(0,126,.94);
        oval(0,76,34,17,'#61534262');
        oval(0,72,33,16,brass(56,35),'#6b4a31',1.4);
        oval(0,68,31,15,jade(58,26),'#f4d88d',1.7);
        oval(0,68,26,11,null,'#bb9957',1.4);
        for(let i=0;i<8;i++)bolt(cos(i*PI/4)*28,68+sin(i*PI/4)*13,1.7);

      })
    }
    function bastion(){
      masonry(0,120,720,110,56,6,0);
      rect(0,120,720,110,down(120,110,'#352e405e','#2723388c','#1c263349'));
      for(let i=0;i<12;i++){
        const a=i*63;
        rect(a+6,171,24,60,chalk(a+6,24),'#71563e',1);
        rect(a+9,181,18,46,'#807064');
        rect(a+14,185,8,34,'#29333b');
        trim(a+4,172,28,7)
      }
      rect(0,0,720,162,down(0,168,'#685950','#bca98d','#b39f87'));
      masonry(0,20,720,137,64,5);
      rect(0,24,720,136,grad(33,0,474,200,'#ffdfa32b','#ffefd628','#5164712f'));
      for(let i of [31,142]){
        trim(0,i,720,6);
        rect(0,i+6,720,2,'#755a465c')
      }
      for(let x of [38,175,545,682]){
        rect(x-10,30,20,124,'#365569b3');
        for(let d of [-9,9])rect(x+d,30,1.75,126,'#fac97a');
        for(let y of [49,133])rosette(x,y,.51)
      }
      // Lowered central parapet. The battlefield ends exactly at the far edge of the paving.
      rect(0,0,720,23,down(0,24,'#e9d3a0','#ac8b6e','#726054'));
      trim(0,16,720,4.5);
      for(let i=0;i<16;i++){
        const x=22.5+45*i;
        poly([x-14,9,x+16,9,x+31,32,x,32],'#362c4134');
        capBlock(x,1,29,8,13)
      }
      line(0,.8,720,.8,'#ffe8ad',1.6);
      rect(0,151,720,27,down(151,27,'#edcf96','#ad8465','#5c4944'));
      for(let i=0;i<15;i++)capBlock(i*50+10,147,46,10,14);
      trim(0,169,720,5.5);
      for(let x of [184,536]){
        rect(x-18,172,36,57,chalk(x-18,36),'#56473f',1);
        capBlock(x,166,42,6,10);
        poly([x-12,179,x+12,179,x+12,209,x,220,x-12,209],jade(179,43),'#dca054',1.5);
        gem(x,197,6,11)
      }
      gate(360,230,.76);
      for(let s of [-1,1]){
        place(360+s*232,2,.85,.96,()=>flank(0,-s));
        for(let a of [95,123]){
          const x=360+s*a;
          rect(x-9,171,18,62,chalk(x-9,18),'#5c4d44',1);
          trim(x-11,173,22,6);
          line(x-8,204,x+8,204,'#775446',1);
          capBlock(x,220,21,4,6)
        }
        lantern(360+s*78,199,.78,true);
      }
      mounted(()=>{
        altar();
        for(let s of [-1,1]){
          const x=360+s*146;
          poly([x-12,85,x,66,x+12,85,x,103],brass(64,39),'#77502f',2);
          gem(x,84,6.5,12)
        }
      });
      for(let s of [-1,1]){
        const x=360+s*145;
        poly([x-29,57,x,44,x+29,57,x+27,130,x,139,x-27,130],down(42,98,'#b4976b','#82634f','#735241'),'#77513a',1.5);
        poly([x-26,56,x,45,x+26,56,x+24,124,x,133,x-24,124],stone(48,80),'#f9d797',1);
        for(let i=0;i<3;i++)line(x-24,65+i*22,x+24,65+i*22,'#8b7359',1.24);
        for(let j of [-20,20])for(let i of [58,120])bolt(x+j,i,2.55)
      }
      rect(0,0,720,230,across(0,720,'#132a393a',[.29,'#744e3200'],[.7,'#956d4400'],'#15253149'));
      grain(720,230,.06)
    }

    // 升降机架与圣弓
    function wheel(x,y,r,angle){
      around(x,y,angle,()=>{
        const tooth=[];
        for(let i=0;i<12;i++)for(let p of [[0,.81],[.14,1],[.52,1],[.62,.81]]){
          const a=(i+p[0])*TAU/12;tooth.push(cos(a)*r*p[1],sin(a)*r*p[1])
        }
        poly(tooth,brass(-r,2*r),'#15232c',1.8);
        dot(0,0,r*.65,'#442e28','#ffe197',1);
        for(let i=0;i<6;i++){
          const a=i*TAU/6;
          line(0,0,cos(a)*r*.63,sin(a)*r*.63,'#ce8542',2.2)
        }
        dot(0,0,r*.34,iron(-r*.3,r*.6),'#553120',1);
        dot(0,0,r*.13,'#fbc575')
      })
    }
    function piston(a,b,width){
      line(...a,...b,'#101c25',width+3.2);
      line(...a,...b,design.bronze,width);
      line(a[0]-1.3,a[1],b[0]-1.3,b[1],'#ffe8a4',1.5);
      const x=mix(a[0],b[0],.54),y=mix(a[1],b[1],.54);
      line(...a,x,y,'#1c2a37',width+4);line(...a,x,y,'#365061',width+1.2);
      line(a[0]-1.6,a[1],x-1.6,y,'#b3c8c7',1.7)
    }
    function pin(x,y,r=6){
      dot(x,y,r+1.6,'#12222d');dot(x,y,r,brass(y-r,2*r),'#603d2e',1);
      dot(x,y,r*.6,'#294352');dot(x-.8,y-1,r*.3,'#9dc2c1')
    }
    function carriage(p,hand,turn,spin,slide){
      const y=135+slide;
      place(360,y,1,1,()=>{
        const edgeLine='#132631';
        path('M-101 8L-88 -11 -61 -13 -48 -5 48 -5 61 -13 88 -11 101 8 92 19 -92 19Z',down(-13,33,'#a7bdbb','#324850','#162332','#1c4154'),edgeLine,2.5);
        stroke([-98,11,-87,0,-53,0,-44,6,44,6,53,0,87,0,98,11],'#cd8748',2.6);
        rect(-81,12,162,6,brass(12,6),'#1f2730',1);
        for(let s of [-1,1]){
          place(0,0,s,1,()=>{
            const x=52-5*hand;
            for(let j=0;j<3;j++){
              rect(17+8*j,-6,5,14,bronze(17+8*j,5),'#162635',1.2);
              line(17+8*j,-5,22+8*j,-5,'#fff3c1',1)
            }
            poly([40,8,42,-11,53,-18,70,-12,85,-11,99,6,87,13,68,13,62,15,45,13],iron(38,63),'#172533',1.8);
            stroke([44,-10,53,-15,72,-10,84,-10,95,4],'#f4c377',2.1);
            dot(53,0,15,'#101f2c','#bd8751',1.6);
            wheel(54,0,13.4,spin*s);
            wheel(76,2,9,-spin*s*1.45);
            bolt(91,7,2);
            gem(87,-7,3.1,5.8,p*.6);
            const hinge=[mix(42,57,hand),mix(-15,-32,hand)];
            piston([x,1],hinge,6.5);
            pin(x,-1,5.7);pin(hinge[0],hinge[1],5.7);
            if(hand<.001)piston(hinge,[29,-10],5.5);
          })
        }
        wheel(0,3,14.5,-spin);
        gem(0,3,5,7,.4+p*.5)
      })
    }
    function hatch(k,angle,t){
      const doors=step(.03,.224,k)*(1-step(.71,.945,k));
      const rise=step(.234,.699,k),hand=step(.73,.97,k);
      const descend=1-rise;
      const travel=descend*74+sin(clamp((k-.699)/.15)*TAU)*Math.max(0,1-abs(k-.699)*6)*1.4;
      place(360,135,1,1,()=>{
        path(vault,'#101e2c','#503823',6);
        path(vault,null,brass(-30,60),3.6);
        masked(vault,()=>{
          rect(-122,-32,244,63,down(-32,63,'#182332','#0c1524','#101925','#45322b'));
          for(let s of [-1,1]){
            for(let j of [40,83]){
              const x=s*j;
              rect(x-6,-30,12,60,iron(x-6,12));
              for(let i=0;i<8;i++){
                let y=-32+i*10+(travel%10);
                rect(x-8,y,16,3,'#9c6437');line(x-7,y,x+7,y,'#d9ab6f',1.2)
              }
            }
            halo(s*52,28,65,31,'#fd7f20',.42);
            for(let y of [-15,0,15])stroke([s*96,y-4,s*104,y,s*96,y+4],'#ffd080',2.25);
            const slide=118*doors;
            place(s*slide,0,s,1,()=>{
              rect(0,-34,130,68,down(-34,68,'#0f3246','#165269','#204e58','#102d3d'));
              for(let j=0;j<4;j++){
                const x=23+22*j;
                stroke([x+7,-30,x,-19,x-5,0,x,18,x+7,32],'#a5e2d047',1.5)
              }
              for(let j=0;j<3;j++){
                let x=39+j*24;
                poly([x,-7,x+22,-11,x+15,-2,x,0],brass(-12,13),'#735633',.9);
                poly([x,-1,x+15,1,x+10,6,x,4],'#cc9950')
              }
              stroke([4,-34,4,-15,16,0,4,15,4,35], '#f5bc60',2.8);
              stroke([8,-35,8,-16,21,0,8,16,8,34], '#766247',1.3);
              rect(0,-32,2,64,'#222530');
              stroke([0,-23,20,0,0,23], '#ffd992',1.2);
              poly([.7,-15,12,0,.7,15],'#67c7cd','#d6aa5b',1.2);
              poly([.7,-13,6,0,.7,12],'#d9ffed')
            })
          }
          rect(-124,-31,248,62,down(-31,62,'#0c213755','#00000000','#0416281f'))
        })
      });
      if(k>.227){
        // Above the rear rim the rising carriage is exposed. The front half of the deck hides it in the shaft.
        const rim=new Path2D('M214 4H506V137H480L466 155 434 165H286L254 155 240 137H214Z');
        masked(rim,()=>{
          const spin=angle*1.88+rise*2.7+hand*.75+t*.42;
          carriage(rise,hand,angle,spin,travel);
          rect(223,143,275,24,down(143,24,'#07142100','#051221a6'))
        });
        const clamps=step(.724,.95,k);
        if(clamps>0)for(const s of [-1,1]){
          place(360+s*(141-clamps*39),135,s,1,()=>{
            alpha(clamps,()=>{
              path('M-8 -12L6 -21 13 -14 19 0 12 14 4 20 -8 13 1 5 1 -5Z',brass(-21,41),'#482e2c',1.7);
              poly([3,-10,11,-5,15,2,10,8,3,12,7,2],jade(-8,15),'#cf8943',1.2);
              gem(8,0,4,6,clamps)
            })
          })
        }

        for(let s of [-1,1]){
          stroke([360+s*118,137,360+s*105,154,360+s*74,165,360,165],'#7b5833',4);
          stroke([360+s*118,136,360+s*105,153,360+s*74,164,360,164],'#f9ca79',1.8)
        }
      }
      if(k>.14 && k<.94){
        for(let i=0;i<14;i++){
          let u=(i*.724+t*.9)%1;
          let x=360+sin(i*12.4)*104;
          alpha((1-u)*doors,()=>{dot(x,147-u*40,1.2,'#ffdd85');halo(x,147-u*40,5,6,'#ff9336',.7)})
        }
      }
    }
    function haloCrown(divine,t,flash,crisis){
      const x=360,y=pivot-5;
      const aura=.18+.82*divine;
      const bloom=design.bloom/100;
      place(x,y,1,1,()=>{
        composite('screen',()=>{
          halo(0,-8,198,152,'#ffc049',(.21+divine*.29+flash*.3)*bloom);
          halo(0,-11,92,104,'#fff6b7',(.16+.35*divine)*bloom);
          halo(0,-12,64,78,'#7af6fb',.3*divine*bloom);
          alpha(.65*divine+flash*.23,()=>{
            for(let i=-5;i<=5;i++){
              const dx=i*12,dy=abs(i)*6;
              poly([dx*.49,12,dx*1.74-6,-137+dy,dx*1.74+5,-137+dy],down(-139+dy,146,'#ffe3a300','#ffc85868','#fffee0cc'))
            }
          })
        });
        const r=48+35*divine;
        around(0,0,divine*.42+t*.023,()=>{
          alpha(.48+divine*.49,()=>{
            for(let i=0;i<16;i++){
              const a=i*PI/8;
              arc(0,0,r,a-.154,a+.154,'#925423',3.85);
              arc(0,0,r-1,a-.154,a+.154,'#ffefa2',1.86);
              arc(0,0,r+3,a-.14,a+.14,'#ffda76',1.1);
              if(i%2===0)dot(cos(a+.196)*r,sin(a+.196)*r,2.05,'#fff7d9','#c28132',1)
            }
          })
        });
        alpha(divine,()=>{
          for(let i=0;i<32;i++){
            const a=TAU*i/32;
            const f=i%4===0;
            const d=f?23:i%2===0?10:4;
            around(0,0,a,()=>{
              if(f){
                poly([-4,-r-3,0,-r-d,4,-r-3,0,-r+4],'#fffcdd','#c68330',1.55);
                shine(0,-r-d,5.4,.97)
              }else line(0,-r-2,0,-r-d,'#ffeb9d',1.3)
            })
          }
        });
        if(flash>.001){
          composite('screen',()=>{
            const h=crisis?495:351;
            const intensity=flash*(crisis?1:.77);
            alpha(Math.min(1,intensity*1.78),()=>{for(let i=-5;i<=5;i++){
              const w=(i%2===0?20:7)*intensity;
              const dx=i*11+sin(t*7+i)*3;
              const end=dx*2.8;
              poly([dx-3,7,end-w,-h,end+w,-h,dx+3,7],
                down(-h,h,'#ffffe900','#ffe28d44','#fff5ae8a','#fff8d4e9'));
            }});
            halo(0,0,214,148,'#ffac34',intensity*.72);
            halo(0,-87,67,207,'#feffcf',intensity*.79);
            for(let i=0;i<42;i++){
              let u=(i*.678+t*.52)%1;
              let dx=sin(i*9+t*.4)*141*(1+u*.61),dy=42-240*u;
              alpha(flash*sin(PI*u),()=>{line(dx,dy,dx+1,dy+6+i%7,cream,1.6);shine(dx,dy,2.3+i%3)})
            }
            alpha(flash,()=>{
              dot(0,0,69+123*divine,null,'#ffebb9',2.5);
              dot(0,0,58+124*divine,null,'#a4f7ff',1.4)
            })
          })
        }
        for(let i=0;i<15;i++){
          const X=sin(i*3.8+1.6)*(46+i*6.7),Y=cos(i*4.7)*(55+i*3)-16;
          shine(X,Y,i%4===0?3.35:1.86,aura*(.64+.32*sin(t*3+i)),i%3?'#fff6b3':'#deffff')
        }
      })
    }
    function wing(side,lift,turn,t,first=0,last=5){
      const wingScale=design.wing/100;
      const tilt=turn;
      around(360,pivot,tilt,()=>place(0,0,side,1,()=>{
        // Feathers unfold from a brass hinge, with the longest quill leading the fan.
        const spread=(.19+.81*lift)*wingScale;
        for(let i=last;i>=first;i--){
          const u=i/5, base=18+u*12;
          const ex=59+u*9+spread*(115-12*u+7*sin(PI*u)),ey=-45+30*u-spread*(80-63*u);
          const bx=base+spread*(22+24*u), by=-8+15*u;
          const elbow=ex*.52,elbowY=ey*.27+by*.66;
          const thick=(12-3*u)*(1+.31*lift);
          const p=new Path2D();
          p.moveTo(bx-13,by+8);
          p.quadraticCurveTo(elbow-8,elbowY-4,elbow+3,elbowY-9);
          p.quadraticCurveTo(ex-27,ey+30,ex,ey);
          p.quadraticCurveTo(ex-7,ey+thick*1.58,ex-29,ey+thick*2.28);
          p.lineTo(ex-25,ey+thick*2.38);
          p.quadraticCurveTo(elbow+12,by+8,bx-13,by+8);
          alpha(i<3?1:.35+lift*.65,()=>{
            if(i<3)group(()=>{
              c.shadowColor='#ffc34e';c.shadowBlur=scale*(5+lift*7);
              pen(p,'#ffe0a1','#e29527',2)
            });
            pen(p,grad(bx,by,ex,ey,'#c47b36','#fff2bf','#fffff8','#d0fbff','#fffff8'),'#ae6727',1.65);
            const quill=new Path2D();
            quill.moveTo(bx+2,by+1);
            quill.quadraticCurveTo(elbow+10,elbowY+4,ex-7,ey+8);
            pen(quill,null,i%2?'#efb64c':'#f7ca6e',1.4);
            const lip=new Path2D();
            lip.moveTo(elbow+8,elbowY-9);lip.quadraticCurveTo(ex-28,ey+30,ex-2,ey+2);
            pen(lip,null,'#fff8da',1.6)
          })
        }
        if(first===0 && lift>.14){
          const w=lift*wingScale;
          for(let i=0;i<3;i++){
            const x=68+(110+i*14)*w, y=-44+12*i-(74-i*15)*w;
            const a=.78+.2*sin(t*2+i);
            alpha(a*lift,()=>{
              const curve=new Path2D();
              curve.moveTo(37,-3);curve.quadraticCurveTo(x*.81,y*.49,x,y);
              pen(curve,null,'#ffcc61',2.3);
              pen(curve,null,'#fffcd1',1.12);
              if(i<2)shine(x,y,i?3:6.5)
            })
          }
        }
      }))
    }
    function seal(light,t,flash){
      alpha(light,()=>place(360,140,1,.235,()=>{
        composite('screen',()=>{
          halo(0,0,143,105,'#46e9fc',.68);
          halo(0,0,85,74,'#fff787',.45)
        });
        oval(0,0,92,92,'#246f7761','#ffd475',3);
        dot(0,0,86,null,'#f8ffe7',2.2);
        dot(0,0,68,null,'#95f3f4',2.2);
        around(0,0,t*.18,()=>{
          for(let i=0;i<20;i++){
            const a=i*TAU/20;arc(0,0,78,a-.12,a+.12,'#ffce6c',3.8);
            line(cos(a)*68,sin(a)*68,cos(a)*84,sin(a)*84,cream,1.75)
          }
          star(0,0,66,26,8,'#58d9d042','#fff5bc',2.6)
        })
      }));
      for(let i=-6;i<=6;i++){
        const x=360+i*10+sin(i*6+t)*3, y=94+abs(i)*2+sin(i*2+t*4)*7;
        alpha(light*.86,()=>{line(x,y,x,141,down(y,142-y,'#fefff700','#fffbbb','#72f5fa66'),1+(i%3===0?1.25:0));
          if(i%2===0)shine(x,y+15,2.6,light)})
      }
    }
    function limb(s,tip){
      place(0,0,s,1,()=>{
        const mid=tip*.43;
        const border=[0,-3,17,-5,33,-6,50,mid-7,65,tip-6,74,tip-2,84,tip-13,81,tip+2,74,tip+6,62,tip+1,49,mid+3,36,7,21,8,0,4];
        poly(border,down(-7,tip+14,'#fffbd7','#ffba44','#86381e','#e29429','#ffcf69'),'#582f25',2.3);
        poly([6,-1,33,-3,49,mid-4,65,tip-4,76,tip+2,65,tip-1,47,mid+.45,33,3,13,4],
             down(-4,tip+6,'#fff8be','#fffff5','#fdedbe','#fff8df'));
        stroke([8,-3,31,-5,50,mid-6,67,tip-5,74,tip-2],'#fff4b6',1.2);
        stroke([20,5,36,4,48,mid+1,64,tip],'#f8ba4f',1.3);
        poly([31,-8,41,-4,38,6,31,8,27,4],bronze(27,14),'#6b3319',1.2);
        gem(34,.1,4.5,6.7);
        poly([66,tip-6,74,tip-3,84,tip-14,81,tip,75,tip+5,71,tip+2],grad(65,tip+1,83,tip-7,'#b7641c','#ffe88b','#fff6c6'),'#672f1a',1.3);
        stroke([74,tip,82,tip-10],'#fffff0',1.3);
        poly([13,-4,26,-10,23,-5,30,-4,20,-.4,13,-1],brass(-11,9),'#98511e',.75);
        shine(36,-4,2.1)
      })
    }
    function featheredArrow(x,y,heading,dist,tail,lit=true){
      around(x,y,heading,()=>{
        let top=-dist;
        if(lit)halo(0,top+5,17,21,'#ffe15e',.82);
        line(0,top+10,0,tail,'#73351c',4.4);
        line(0,top+10,0,tail,'#ffd86a',2.7);
        line(-.3,top+10,-.3,tail,'#fffdf1',1.35);
        for(let s of [-1,1]){
          poly([0,tail-18,5*s,tail-11,6*s,tail-1,0,tail-5],'#fff5c2','#965a29',1.1);
          line(s*.65,tail-13,4*s,tail-6,'#78d2da',1.4)
        }
        poly([0,top,-7,top+19,0,top+14,7,top+19],brass(top,19),'#592c20',1.2);
        poly([0,top+3,-3,top+14,0,top+12,3,top+14],'#e3fffd','#318fa4',.9);
        if(lit)shine(0,top,3.6)
      })
    }
    function onBow(angle,f){
      place(centerX,pivot,sx,sy,()=>{c.rotate(angle);f()})
    }
    function physicalBow(angle,draw,loaded,flash){
      const tip=17+draw*10;
      const nock=missile.tail+draw*missile.pull;
      const head=reach(draw);
      onBow(angle,()=>{
        const bowstring=[-76,tip,0,nock,76,tip];
        stroke(bowstring,'#4b2d28',2.45);
        stroke(bowstring,'#fffad0',1.23);
        limb(-1,tip);limb(1,tip);
        alpha(loaded,()=>featheredArrow(0,0,0,head,nock));
        path('M-16 -2L-8 -9 0 -18 8 -9 16 -2 9 6 0 16 -9 6Z',bronze(-15,30),'#612c1b',1.65);
        gem(0,-1,11.6,15.7,.24);
        shine(-3,-6,2.4+flash*6);
        if(flash>0){
          composite('screen',()=>{
            halo(0,0,31,39,'#ffce4e',flash);
            shine(0,0,18+flash*10,.65*flash)
          })
        }
      })
    }

    // 守城手记
    function pageOrnament(x,y,dir){
      place(x,y,dir,1,()=>{
        stroke([0,0,90,0,109,-8,192,-8],rimGold,1.6);
        stroke([108,2,126,-2,172,-2],rimGold,1.3);
        poly([181,-8,191,-15,209,-8,191,-1],brass(-15,14),edge,1.2);
        dot(190,-8,3.2,cream)
      })
    }
    const rimGold='#f8d486';
    function bookLeaf(){
      rect(0,0,W,1280,down(0,1280,'#142638','#28525c','#172d40'));
      rect(12,11,696,1258,down(6,1260,'#ffd782','#9b633d','#edc77a','#9a6435'));
      rect(17,16,686,1248,'#2c3843');
      rect(21,20,678,1240,across(21,678,'#d1a571','#edd1a1','#ffedc3','#f6ddb1','#d3ae79'));
      rect(30,31,660,1214,null,'#997341',2);
      group(()=>{
        clipRect(21,20,678,392,()=>{
          c.drawImage(cached('field',720,1050,fieldFloor),0,-368,720,1050);
          rect(21,20,678,392,down(20,392,'#0b2038f5','#103240b8','#16354468','#0e2035e8'));
          halo(360,232,261,193,'#ffc860',.37);
          for(let s of [-1,1])place(360,0,s,1,()=>{
            path('M-305 7H-241V185L-272 159 -305 185Z',down(15,166,'#5d1c2b',design.banners,'#723537'),'#592633',3.5);
            path('M-298 30V166L-272 146 -247 166V30',null,'#eeb969',2.6);
            sigil(-272,105,1.2,'#ffd885');
            line(-306,54,-241,54,'#dfad63',3);
            gem(-272,56,9,13,.15);
            for(let i=0;i<38;i++){
              const x=-between(84,303),y=between(131,350);
              if(i%11===0)shine(x,y,between(2,5),.8);else dot(x,y,between(.65,2.5),'#ffe5889f')
            }
          });
          dot(360,232,137,radial(360,226,140,'#ffefb099','#ffcd6245','#ffe4a320'),'#f0c87d96',2);
          dot(360,232,127,null,'#edd78b99',1.2);
          for(let i=0;i<52;i++)around(360,232,i*TAU/52,()=>line(0,137,0,i%4?142:149,'#ffe7adad',1.7));
          for(const s of [-1,1])shine(360+s*137,232,9);
          castShade(360,340,115,14,.65)
        })
      });
      pageOrnament(34,61,1);pageOrnament(686,61,-1);

      rect(21,397,678,8,brass(397,8),edge,1);
      for(let s of [-1,1])place(360,0,s,1,()=>{
        path('M102 378L214 369L196 401L214 430L98 418Z',jade(373,59),edge,3);
        path('M105 385L198 379L186 401L198 420L114 410',null,'#d4a150',2)
      });
      for(let x of [22,698])for(let y of [21,403,1259])rosette(x,y,1.04,.39);
      line(51,561,669,561,'#b38855',2);
      line(51,565,669,565,'#fff1cc',2);
      gem(360,563,11,14);
      for(let y of [763,898,1033,1168]){
        for(const s of [-1,1])place(360,y,s,1,()=>{
          line(0,0,300,0,across(0,300,'#9f7039','#a1804e96','#a7834e0a'),1.5);
          for(let x of [0,158])poly([x,5,x+5,0,x,-5,x-5,0],'#a67d47')
        })
      }
      grain(720,1280,.048)
    }

    // 运送战利品
    function treasury(x,y,z,crystals){
      place(x,y,z,z,()=>{
        castShade(0,3,43,8,.54);
        const f=crystals?'#74e5f5':'#ffcc55';
        path('M-36 -17L-35 -35Q-33 -44 -22 -44H23Q36 -44 36 -32V-16Z',
           down(-45,32,'#c38436','#542f28','#231f2c'),'#3f302d',2);
        for(let i=-1;i<=1;i++){
          rect(i*25-3,-43,6,19,brass(-44,23),'#4b3025',1);
          bolt(i*25,-40,1.7)
        }
        oval(0,-21,36,9,'#2a2130','#ca9551',2);
        for(let i=0;i<15;i++){
          let X=(i%6-2.5)*10+4*sin(i*8),Y=-22-(i%5)*2;
          if(crystals)around(X,Y,sin(i*12)*.54,()=>gem(0,0,5.4,8+i%3*1.4,.28));
          else oval(X,Y,7,4.3,brass(Y-5,9),'#8b4c23',.92,sin(i)*.74)
        }
        rect(-36,-21,72,22,down(-22,24,'#8f5230','#5a3029'),'#3b2826',2);
        trim(-37,-22,74,5);trim(-37,-3,74,5);
        for(let i=-1;i<=1;i++){
          let X=i*27;
          rect(X-3.5,-19,7,17,bronze(X-4,8),'#50352c',1);
          bolt(X,-7,1.8)
        }
        if(crystals)gem(0,-12,7,10);
        else dot(0,-12,7.5,brass(-19,15),'#553324',1.6);
        warmLight(0,-26,35,17,.49);
        shine(crystals?-11:9,-36,5,.94,crystals?'#b4fffe':'#fff6ba')
      })
    }
    function carriageLoad(x,y,z,progress){
      place(x,y,z,z,()=>{
        oval(3,4,45,15,'#1420326e');
        for(let s of [-1,1]){
          line(s*21,-15,s*20,21,'#4b3527',4);
          line(s*21-1,-15,s*20-1,21,'#a06e45',2)
        }
        box(-35,-25,70,28,4,'#71412c','#3e2828',2.5);
        treasury(0,-14,.84,false);
        for(let j=0;j<3;j++){
          const h=-15+j*6;
          rect(-34,h,68,5,down(h,6,'#d59550','#965329'),'#563123',.97)
        }
        for(let s of [-1,1]){
          rect(s*23-3,-18,6,19,iron(s*23-3,6),'#273040',1);
          bolt(s*23,-12,1.9);
          place(s*38,-4,.56,1,()=>around(0,0,progress*27*s,()=>{
            dot(0,0,15,'#5b321d','#252532',3);
            dot(0,0,11,'#31222b','#e9a548',2.9);
            for(let i=0;i<8;i++){
              line(0,0,11*sin(i*PI/4),11*cos(i*PI/4),'#c08944',2)
            }
            dot(0,0,4,brass(-3,7),'#49392b',1.2)
          }))
        }
      })
    }
    function townGate(gap){
      place(360,230,.76,.76,()=>{
        const arch='M-48 2V-26Q-48 -69 0 -80Q48 -69 48 -26V2Z';
        path(arch,'#0e1925');
        masked(arch,()=>{
          rect(-47,-17,94,20,down(-17,20,'#181d2580','#7c6758'));
          for(let s of [-1,1])place(s*48*gap,0,s,1,()=>{
            for(let i=0;i<5;i++){
              rect(i*11,-81,10,84,across(i*11,11,'#5b3428','#9b602e','#603328'),'#39272a',1.2)
            }
            for(let i of [-39,-13]){
              rect(0,i,49,6,'#213143');
              for(let j=0;j<5;j++)bolt(j*11+4,i+3,1.7)
            }
            dot(8,-23,4.1,null,'#d7ac5b',1.9)
          });
          rect(-50,-81,100,84,down(-81,84,'#162232e3','#331e2a22','#26355026'));
          for(let j=-4;j<=4;j++){
            let x=j*12,y=-44-gap*21;
            poly([x-2,-83,x+2,-83,x+2,y-10,x,y,x-2,y-10],iron(x-2,4),'#152330',.8)
          }
        })
      })
    }

    // 王城、居民区与灯火
    const smithX=192,towerX=528,groundY=472,civic=.65;
    const plots=[[112,699,0],[608,699,1],[187,1162,2],[533,1162,3]];
    const townLamps=[[287,326],[433,326],[279,568],[441,568],[245,787],[475,787],[272,1023],[448,1023]];
    const quarters=[
      [60,354,.46,0],[657,352,.43,1],[56,466,.46,1],[662,458,.5,0],
      [222,611,.45,0],[491,600,.427,0],[56,851,.52,1],[151,889,.51,0],
      [236,858,.43,0],[478,850,.417,1],[564,891,.5,0],[657,851,.52,0],
      [55,1099,.485,0],[665,1088,.46,1]
    ];
    const poolScale=.717,poolY=712,coreY=poolY-69*poolScale;
    const plaza=f=>place(360,poolY,poolScale,poolScale,()=>{c.translate(-360,-759);f()});
    const atCivic=(x,f)=>place(x,groundY,civic,civic,f);
    const bellY=groundY-civic*125;
    function eave(x,y,w,h,crest,rows=6){
      place(x,y,1,1,()=>{
        const a=w/2,b=crest/2;
        const pf=[-a,0,-b-6,-h*.83,-b,-h,b,-h,b+8,-h*.82,a,0,a-4,7,-a+4,7];
        poly(pf,down(-h,h,'#488c91','#255568','#183343'),'#1d3342',3);
        for(let j=0;j<rows;j++){
          let u=j/rows,v=(j+1)/rows;
          const top=-h+h*u, bot=-h+h*v;
          let A=mix(b,a,u**1.25),B=mix(b,a,v**1.25),N=1+Math.ceil((B*2-2)/18);
          for(let i=0;i<N;i++){
            const L=-A+(2*A)*i/N,T=-A+2*A*(i+1)/N;
            const l=-B+2*B*i/N,r=-B+2*B*(i+1)/N;
            const shade=pick(['#37828a','#347a83','#317584','#26697c','#29717a']);
            poly([L,top,T,top,r,bot-1,(l+r)/2,bot+1.1,l,bot-1],
              down(top,h/rows+2,shade,'#245b69','#163f50'),'#1c4254',.84);
            stroke([l+1,bot-2,(l+r)/2,bot-.5,r-2,bot-2],'#60a5a29c',1.1);
            if(rand()<.47)line(L+.7,top+1,l+1,bot-3,'#80ceba4a',1)
          }
        }
        poly([-a,0,-b,-h,-b*.38,-h,-a*.67,0],grad(-b,-h,-a,3,'#a5fff454','#6fe0aa18'),'#102d3d85',1.15);
        poly([a,0,b,-h,b*.6,-h,a*.61,0],'#121f38a3','#13213455',1);
        for(let s of [-1,1]){
          stroke([s*a,0,s*(b+9),-h*.84,s*b,-h],'#123345',5.5);
          stroke([s*a,0,s*(b+9),-h*.84,s*b,-h],s<0?'#95cead':'#33818a',2);
          line(s*a*.65,-1,s*b*.6,-h,'#173947',3.8);
          line(s*a*.65-1,-2,s*b*.6-1,-h,s<0?'#84c5bc':'#569492',1.6)
        }
        if(b>5){
          trim(-b-4,-h-1,crest+8,5);
          for(let i=-1;i<=1;i+=2){
            poly([i*b-6,-h+1,i*b,-h-11,i*b+6,-h+1,i*b,-h+5],brass(-h-8,12),'#60412e',1)
          }
        }

        poly([-a-4,-3,0,-.1,a+4,-3,a,.5,a-2,6,0,8,-a+2,6],down(-3,10,'#a36333','#ffd57a','#904620','#512f25'),'#453b32',1.5);
        stroke([-a-3,-2,0,1,a+3,-2],'#ffecad',1.5);
        for(let i of [-1,1])bolt(i*(a-7),1,2.9)
      })
    }
    function mullion(x,y,w,h,lit=false){
      place(x,y,w/18,h/36,()=>{
        path('M-11 0V-23Q-11 -33 0 -39Q11 -33 11 -23V0Z','#664d3c','#f8d4a1',1.5);
        path('M-8 -1V-23Q-8 -31 0 -35Q8 -31 8 -23V-1Z',lit?down(-35,34,'#fab428','#fff486','#ff9c32'):down(-33,32,'#153b4c','#46a9ae','#91d9d2'),'#34333a',1.8);
        path('M-6 -21L5 -29V-21L-6 -13Z','#fcf4bf44');
        line(0,-35,0,-1,'#604633',2.1);
        line(-8,-18,8,-18,'#70472f',2.4);
        trim(-13,-1,26,4.8)
      })
    }
    function portico(x,y,w,h,lit=false){
      place(x,y,w/60,h/74,()=>{
        path('M-33 1V-40Q-35 -64 0 -79Q35 -64 33 -40V1Z',
          chalk(-33,66),'#6c554d',2);
        path('M-25 0V-39Q-25 -60 0 -70Q25 -60 25 -39V0Z','#54352e','#ac753e',2.1);
        path('M-22 0V-36Q-22 -58 0 -66Q22 -58 22 -36V0Z',across(-22,44,'#482728','#9c552a','#c37b37','#79412a','#60332a'),'#462d2a',1.8);
        for(let i=-2;i<=2;i++){
          line(i*8,-61+6*abs(i),i*8,-2,'#572e27',1.8);
          line(i*8+1,-60+6*abs(i),i*8+1,-2,'#e7994b9c',.8)
        }
        for(let s of [-1,1]){
          trim(s*29-6,-39,12,5);
          for(let Y of [-32,-9]){
            line(s*22,Y,s*9,Y,'#38383b',4);
            bolt(s*11,Y,1.68)
          }
          dot(s*5,-22,3.8,null,'#eeba64',1.6)
        }
        dot(0,-46,8.5,'#383137','#924e29',2);
        dot(0,-46,6.5,lit?'#ffe770':'#5fc7c5','#ffc76d',1);
        line(0,-51,0,-40,'#694334',2);line(-5,-46,5,-46,'#694334',2);
        poly([-7,-80,7,-80,5,-68,0,-64,-5,-69],brass(-80,17),'#5c3e36',1.3)
      })
    }
    function pier(x,y,h,z=1){
      place(x,y,z,1,()=>{
        rect(-8,-h,16,h,chalk(-8,16),'#805f46',1.65);
        rect(-5,-h+8,5,h-18,'#ffefbb6b');
        for(let i=1;i<h/28;i++)line(-8,-24*i,8,-24*i,'#74443d69',1.2);
        for(let H of [-h,-12]){
          rect(-12,H,24,12,stone(H,12),'#785543',1.25);
          trim(-12,H+3,24,4)
        }
      })
    }
    function plinth(width){
      const w=width/2;
      castShade(8,3,w+8,24,.53);
      poly([-w-2,-28,w-4,-29,w+15,0,w+11,9,-w-12,9,-w-15,2],
        grad(-w,-26,w,3,'#e9ce9b','#c79d6a','#75645c'),'#584d43',2);
      poly([-w-15,1,w+15,1,w+12,12,-w-12,12],down(0,12,'#a18467','#70625b'),'#574337',1.4);
      for(let i=-3;i<=3;i++)line(i*w/3.6,1,i*w/3.6,12,'#5d4e43',1.3);
      line(-w-13,1,w+12,1,'#fbe5af',2);
      for(let j=0;j<3;j++){
        let v=38+j*5;
        rect(-v,-4+j*6,2*v,7,stone(-4+j*6,7),'#775741',1.1);
        line(-v,-4+j*6,v,-4+j*6,'#ffe393',1)
      }
    }
    function wallFront(x,y,w,h){
      place(x,y,1,1,()=>{
        poly([-w/2,-h,w/2,-h,w/2+10,-h+10,w/2+10,-18,w/2,0,-w/2,0],down(-h,h,'#987957','#81604e','#624e45'),'#54423e',2.45);
        rect(-w/2,-h,w,h,down(-h,h,'#a18069','#f6d8a3','#edc58d','#ca996b'),'#573f34',2.3);
        for(let i=0;i<Math.floor(w*h/680);i++){
          const Y=round(between(-h+8,-10)/9)*9;
          const X=between(-w/2+3,w/2-16);
          box(X,Y,between(6,13),7,1,pick(['#ad774529','#f8e9af77','#a76b484d']))
        }
        rect(-w/2,-h,w,17,down(-h,17,'#341e2f72','#693a2800'));
        poly([-w/2,-h,w/2,-h,w/2,-h+23,-w/2+12,-h+11],'#4329383f');
        trim(-w/2,-8,w,8)
      })
    }
    function tileDormer(x,y,z,window=true){
      place(x,y,z,z,()=>{
        poly([-30,-2,-30,-30,0,-58,29,-29,29,0],stone(-55,55),'#5d4233',2);
        poly([27,-2,27,-32,0,-59,15,-59,43,-26,45,-12],jade(-59,53),'#213544',1.5);
        poly([-39,-25,0,-67,42,-26,33,-26,0,-53,-31,-24],jade(-63,38),'#102e40',2.5);
        stroke([-39,-26,0,-69,42,-27],'#e5a04a',4.3);
        stroke([-39,-27,0,-70,42,-28],'#ffe698',2);
        if(window)mullion(0,-5,15,31);
        else{rosette(0,-25,.82);gem(0,-25,6,10)}
        trim(-31,-3,62,5)
      })
    }
    function chimney(x,y,z){
      place(x,y,z,z,()=>{
        poly([-17,4,-16,-91,14,-91,20,-84,20,-2],down(-91,96,'#975335','#9f5834','#673c32'),'#44312d',2);
        masonry(-16,-87,26,83,17,10);
        rect(10,-85,8,82,'#382a2d6b');
        for(let i=0;i<3;i++){
          let H=-90+i*16;
          rect(-21,H,42,9,stone(H,9),'#754e3c',1.6);
          line(-20,H+.5,20,H+.5,'#fff3cb',1.3)
        }
        poly([-22,-91,-16,-99,16,-99,22,-91],'#e8cb9f','#735744',1.1);
        poly([-15,-92,-12,-97,12,-97,16,-92],'#2f2631')
      })
    }
    function furnace(){
      place(-37,-6,.94,.92,()=>{
        path('M-48 0V-37 Q-48 -78 0 -83Q48 -78 48 -37V0Z',grad(-28,-74,20,-2,'#59423b','#9c5635','#623e38'),'#492e2c',2.65);
        for(let i=-5;i<5;i++){
          const a=i*PI/10,b=(i+1)*PI/10;
          poly([49*sin(a),-36-46*cos(a),49*sin(b),-36-46*cos(b),34*sin(b),-36-31*cos(b),34*sin(a),-36-31*cos(a)],
            i%3?stone(-84,59):'#c27e52','#755037',1.5)
        }
        path('M-34 0V-32 Q-35 -66 0 -68Q35 -66 34 -32V0Z',down(-72,71,'#211d2c','#482030','#aa321a','#ffae23'),'#603226',2.4);
        for(let s of [-1,1]){
          pier(s*42,0,37,.86);
          for(let j=0;j<3;j++)line(s*33,-40+j*10,s*24,-40+j*10,'#ff743f8f',1.25)
        }
        path('M-30 -4Q-34 -23 -17 -34 Q-20 -20 -11 -17 Q-7 -34 -9 -49 Q8 -40 13 -24 L20 -35 Q33 -19 26 -5Z',
          down(-50,49,'#fb4622','#ff8b12','#ffec77'));
        path('M-17 -2Q-20 -11 -9 -20 Q-5 -14 -4 -11 L3 -29Q23 -12 13 -1Z','#fff5b2');
        for(let i=-3;i<=3;i++)oval(i*9,-3+cos(i*7),6,3,i%2?'#642028':'#9f361b','#f47622',1);
        line(-31,-10,31,-10,'#481f20',4.2);
        line(-31,-12,31,-12,'#ed7336',1.4)
      })
    }
    function anvil(x,y,z){
      place(x,y,z,z,()=>{
        oval(0,2,33,9,'#321f2e5d');
        poly([-18,0,-14,-23,11,-23,16,0],across(-18,35,'#765031','#d98f43','#96552f','#57372d'),'#512f26',1.6);
        trim(-17,-15,33,4);trim(-17,-4,34,4);
        path('M-41 -46H24L27 -36 11 -33Q3 -25 17 -23V-19H-19V-22Q-10 -28 -17 -34Q-31 -35 -41 -46Z',
          down(-45,25,'#a7b3af','#405468','#1c3143','#3d5b6d'),'#263241',2);
        line(-38,-46,23,-46,'#f5db9a',2);
        around(3,-54,-.53,()=>{
          line(2,0,34,0,'#462d30',6);
          line(4,-1,33,-1,'#b37538',2.8);
          box(-7,-13,14,23,2,iron(-7,14),'#222b39',2);
          trim(-8,-8,16,3)
        })
      })
    }
    function smithy(){
      plinth(210);
      wallFront(-3,-5,193,103);
      for(let x of [-91,13,86])pier(x,-2,104,.87);
      portico(48,-4,48,73);
      furnace();
      eave(0,-104,232,84,133,6);
      chimney(-66,-136,1.07);
      tileDormer(10,-108,1.1,false);
      for(let s of [-1,1])bolt(s*51,-100,3.1);
      // A hanging tool sign and a forged sun are visible at phone size.
      line(64,-90,118,-90,'#262832',5);line(66,-92,118,-92,'#c78b42',2.4);
      for(let s of [-1,1])line(98+10*s,-90,98+10*s,-76,'#50332c',2.4);
      place(98,-77,1,1,()=>{
        path('M-20 0H20V37L0 48 -20 37Z',jade(1,47),'#512e29',4);
        path('M-19 0H19V36L0 47 -19 36Z',null,'#fcd480',2);
        around(-2,23,-.66,()=>{
          line(0,-5,0,15,'#f1b954',4.8);
          path('M-11 -9H11L14 -4H-11Z',brass(-9,6),'#ffeac1',1.3)
        });
        around(1,22,.68,()=>{
          line(0,2,0,14,'#f9b84c',4);
          poly([0,-16,-3,2,0,6,3,2],'#fff5c4','#c99755',1);
          line(-6,3,6,3,'#edab4c',2.6)
        })
      });
      anvil(-92,7,.86);
      lantern(13,-45,.79,true);
      for(let i=0;i<3;i++){
        const X=85+9*i;
        line(X,-8,X+5,-39+i*7,'#543626',4.3);
        line(X,-8,X+5,-39+i*7,'#b37c36',2.3)
      }
      trim(75,-13,35,7);
      halo(-37,-26,52,44,'#ff901e',.49)
    }
    function bell(angle){
      place(towerX,groundY-157*civic,civic,civic,()=>{
        halo(0,38,43,43,'#ff9d15',.32+.41*abs(angle));
        around(0,0,angle,()=>{
          rect(-3,-8,6,24,bronze(-3,6),'#7d4928',1.3);
          dot(0,12,6,brass(5,14),'#754323',1.2);
          around(0,10,-angle*.59,()=>{
            line(0,28,0,51,'#d29744',5);
            dot(0,51,6.5,brass(45,13),'#673727',1.1)
          });
          path('M-29 50Q-21 41 -21 31Q-20 11 0 9Q20 11 21 31Q21 41 29 50Z',
            across(-27,54,'#8f4e27','#f2a62d','#ffeb94','#f1aa32','#bc6924','#76431f','#efae40'),'#572f24',2);
          path('M-26 46Q-19 41 -19 29Q-16 15 -8 15L-10 34 -14 44Z','#fff5b871');
          path('M-20 28Q0 31 20 28 M-22 40Q0 44 22 40',null,'#9d5925',2);
          path('M-20 26Q0 29 20 26 M-22 38Q0 42 22 38',null,'#ffe793',1.4);
          sigil(0,34,.51,'#9e4d1e');
          path('M-29 47Q0 51 29 47L33 52Q0 59 -33 52Z',brass(47,10),'#753e1f',1.7);
          path('M-28 48Q0 52 28 48',null,'#fff2a4',1.7);
          shine(-12,22,3.5,.79)
        })
      })
    }
    function tower(){
      plinth(198);
      wallFront(-3,-5,182,68);
      for(let s of [-1,1]){
        pier(88*s,-3,70,.8);
        mullion(s*66,-16,17,35);
        eave(65*s,-70,86,49,43,4)
      }
      rect(-46,-174,98,166,across(-46,98,'#a48065','#cdab7b','#9c7759'),'#413631',2);
      wallFront(0,-5,87,177);
      portico(0,-5,55,67);
      for(let i of [-1,1]){
        pier(i*40,-7,74,.83);
        lantern(i*38,-43,.69,true)
      }
      path('M-38 -87V-130Q-37 -165 0 -173Q37 -165 38 -130V-87Z',
        grad(-43,-165,18,-82,'#142433','#2a3540','#623527'),'#65432d',3);
      path('M-35 -106V-137Q-33 -161 0 -171Q34 -161 35 -134V-109',
        null,'#dfab52',3);
      line(-23,-158,23,-158,'#603525',6);
      line(-22,-161,22,-161,'#e4a84e',2.5);
      for(let i of [-1,1])pier(i*43,-85,101,.84);
      trim(-54,-90,108,9);
      rect(-52,-79,104,5,stone(-79,5),'#53392f',1.4);
      for(let s of [-1,1]){
        poly([s*52,-82,s*40,-81,s*42,-66],bronze(36*s,14),'#76452e',1.3)
      }
      eave(0,-187,128,71,13,5);
      flag(0,-249,.48,1);
      place(0,-194,.76,.76,()=>{
        poly([-27,-2,0,-39,27,-2,0,18],jade(-37,55),'#ffc763',2.7);
        gem(0,-9,10,19,.39)
      });
      for(let s of [-1,1]){
        const X=s*55;
        line(X,-187,X,-198,'#be853d',2);
        dot(X,-198,3,brass(-201,6),'#6b482d',1);
        herald(X*1.57,-66,.56)
      }
      rosette(0,-78,.52)
    }
    function signboard(x,y,label){
      place(x,y,1,1,()=>{
        path('M-103 4L-90 -12H90L103 4 90 25 -90 25Z','#1a262b5e');
        path('M-99 0L-86 -20H86L99 0 86 20 -86 20Z',down(-20,40,'#713b23','#ffc163','#e4ac60','#804729'),'#433138',2.2);
        path('M-94 0L-83 -16H83L94 0 83 16 -83 16Z',down(-17,34,'#204952','#102d40','#193d46'),'#422e2b',1.5);
        for(const s of [-1,1]){
          gem(s*75,0,5.2,9,.36);
          line(s*68,0,s*62,0,'#c48535',1.7)
        }
        if(label)title(label,0,2,26,'#fff0bd','#102433',3.3,700)
      })
    }
    function lampPost(x,y,z=1,lit=false){
      place(x,y,z,z,()=>{
        if(!lit){
          oval(5,0,16,5,'#28203a5a');
          capBlock(0,-12,22,4,9);
          line(0,-10,0,-49,'#243240',6.7);
          line(-1,-13,-1,-43,'#c48947',1.5);
          trim(-7,-21,14,4)
        }
        lantern(0,-52,1.14,lit);
        if(lit)composite('screen',()=>{halo(0,-42,61,68,'#ff9825',.55);halo(3,-3,41,20,'#eb9339',.48)})
      })
    }
    function courtyardHome(x,y,z,type){
      place(x,y,z,z,()=>{
        castShade(20,2,101,29);
        plinth(140);
        wallFront(0,-6,131,68);
        for(let i=0;i<4;i++){
          const at=-60+i*40;
          rect(at-3,-72,6,64,across(at-4,7,'#633a23','#a0733c','#603830'),'#553128',1)
        }
        eave(0,-74,165,59,85,5);
        if(!type)chimney(35,-104,.58);
        tileDormer(-15,-77,.67,true);
        portico(0,-5,36,48);
        for(const s of [-1,1])mullion(s*40,-24,16,27);
        if(type){
          for(let s of [-1,1]){
            line(s*64,-5,s*64,-47,'#522e27',4.4);
            line(s*64-1,-5,s*64-1,-48,'#e2a05b',1.6)
          }
          for(let j=0;j<9;j++){
            const left=-68+j*15.1,inner=-64+j*14.22;
            let fill=j%2?'#ffe098':design.banners;
            poly([inner,-56,inner+14.22,-56,left+15.1,-36,left,-36],fill,'#743b31',.8);
            poly([left,-36,left+15.1,-36,left+15.1,-30,left+7.55,-27,left,-30],fill,'#70352e',.8);
            line(inner,-55,inner+14.22,-55,'#fff6c67d',1.5)
          }
          for(let s of [-1,1]){
            const X=s*46;
            rect(X-18,-14,36,15,bronze(X-16,33),'#75462c',1.8);
            for(let j=0;j<4;j++)dot(X-12+j*8,-15,4,s<0?'#ce4722':'#e9ad25','#713121',1);
            trim(X-20,-15,40,4)
          }
        }else{
          lantern(20,-37,.74,false);
          for(let s of [-1,1]){
            trim(s*40-14,-20,28,6);
            tuft(s*40,-21,12,5,0);
            for(let j=-1;j<=1;j++)floret(s*40+j*7,-25,2.6,j===0?'#f97956':'#fff4b9')
          }
        }
      })
    }
    function pool(){
      place(360,759,1,1,()=>{
        castShade(9,6,111,46,.37);
        oval(0,6,111,48,'#544c49','#594132',2);
        oval(0,3,113,47,stone(-10,62),'#715947',2);
        for(let i=0;i<13;i++){
          let a=i*PI/12;
          line(112*cos(a),47*sin(a)+3,110*cos(a),40*sin(a)+12,'#715841',1.8)
        }
        oval(0,-4,113,46,stone(-42,83),'#ffe8a2',2.8);
        oval(0,-5,103,40,'#734b39','#c8903c',1.6);
        oval(0,-2,100,36,down(-41,78,'#113951','#1388a1','#6fd7ce','#32b4c9'),'#166879',1.7);
        for(let i=0;i<50;i++){
          let a=rand()*TAU,r=between(.24,.95);
          let X=90*r*cos(a),Y=35*r*sin(a);
          alpha(between(.18,.78),()=>line(X-3,Y,X+between(1,10),Y,'#ace7d2',between(.7,2)))
        }
        for(let s of [-1,1]){
          oval(s*68,-3,19,5,null,'#d1feffad',1.7);
          oval(s*68,-3,10,3,null,'#d1feff',1.4);
          place(0,0,s,1,()=>{
            path('M15 -44Q58 -71 68 -5',null,'#23657b',5.5);
            path('M15 -44Q58 -71 68 -5',null,'#b1fcf7',3.5);
            path('M20 -44Q58 -67 66 -7',null,'#62c8ca',1.6);
            for(let i=0;i<11;i++)dot(between(58,77),between(-19,-2),between(.5,1.8),'#e7ffff')
          })
        }
        oval(0,3,40,13,null,'#7affff',1.5);
        oval(0,0,34,11,bronze(-34,68),'#734531',1.6);
        poly([-28,-3,-18,-36,18,-36,28,-3,0,1],chalk(-27,52),'#5c5148',2);
        path('M-33 -32Q0 -9 33 -32L39 -43 -39 -43Z',bronze(-38,76),'#7c522b',2);
        oval(0,-43,39,8,stone(-49,12),'#774827',1.4);
        oval(0,-43,35,5.6,'#61e4e0','#204755',1.4);
        for(let i=-2;i<=2;i++){

          line(i*7,-37,i*7,-5,'#97ffff83',2.8);
          line(i*7+1,-35,i*7+1,-13,'#d2f9ffa3',1.3)
        }
        for(let s of [-1,1]){
          place(0,-42,s,1,()=>{
            path('M6 -9Q37 -18 55 -45L55 -27 40 -16 49 -20Q43 -8 24 -4L30 -1 11 0Z',brass(-43,45),'#6c3e2d',1.8);
            path('M9 -8Q29 -10 52 -38L46 -26 30 -14 41 -17 29 -10 11 -4Z','#fff9d8')
          })
        }
        oval(0,-70,33,33,null,'#70432d',5);
        oval(0,-70,33,33,null,'#ffda75',3);
        for(let i=-3;i<=3;i++){
          let a=i*PI/6;
          const x=sin(a)*34,y=-70-cos(a)*34;
          poly([x-3,y,x,-4+y,x+3,y,x,y+4],'#fff1af','#995327',1.2)
        }
        gem(0,-69,18,31,.64);shine(-4,-84,5)
      })
    }
    function pavedWay(street){
      const road=street?.outline ?? 'M313 194H407L416 463H669V500H416L424 617Q461 630 481 682H732V741H480Q459 795 426 802V847H615V883H427L429 1120H696V1158H432V1260H288V1158H24V1120H291L293 883H107V847H294V802Q258 794 240 741H-12V682H239Q259 632 296 617L304 500H51V463H304Z';
      path(road,null,'#293f3e50',24);
      path(road,null,'#84704e',street?.curbWidth ?? 13);
      path(road,null,'#e5c689',9);
      path(road,'#c3a579','#977958',1.6);
      masked(road,()=>{
        for(let j=0;j<47;j++){
          let y=205+23*j;
          for(let i=-1;i<20;i++){
            const x=i*39+(j%2)*19.5;
            const fill=pick(['#d4b687','#dfc194','#e1c495','#dbbb8b','#e7c795','#e6c58f','#dbb988']);
            box(x+.7,y,37.8,22,2.45,fill);
            line(x+4,y+1.3,x+34,y+1.3,'#fff5bd89',1.5);
            if(rand()<.22)tooth(x+7,y,4,3);
            if(rand()<.13)line(x+9,y+12,x+16,y+12,'#7260422f',1.2)
          }
        }
        rect(0,203,720,1027,down(203,1020,'#6f6b6733','#ffee9a11','#b5884144'))
      });
      for(let s of [-1,1]){
        const x=360+s*34;
        const track=[x,229,x+s*11,549,x+s*19,640];
        stroke(track,'#ae8858',6);stroke(track,'#f3d596',3);
        const y=street?.junctionY ?? 480;
        const branch=[x+s*9,y+32,x+s*9,y,360+s*99,y];
        stroke(branch,'#ae8858',5);stroke(branch,'#f5d28c',2);
        for(let Y of [271,338,405,472,539]){
          const X=x+s*(Y-230)*.031;
          poly([X-6,Y,X,Y-9,X+6,Y,X,Y+9],'#366372','#a37443',1.25);
          poly([X-2,Y,X,Y-4,X+2,Y,X,Y+4],'#ffd880')
        }
      }
      place(360,poolY-8,poolScale,.79*poolScale,()=>{
        dot(0,0,161,'#be9263','#805835',2.9);
        dot(0,0,155,'#978365','#f3d298',3);
        for(let i=0;i<36;i++){
          let a=i*TAU/36,b=a+TAU/36;
          poly([154*cos(a),154*sin(a),154*cos(b),154*sin(b),131*cos(b),131*sin(b),131*cos(a),131*sin(a)],
            i%2?'#cfad78':'#eaba88','#947649',1.4);
          if(i%3===0)bolt(144*cos(b),144*sin(b),3.4)
        }
        dot(0,0,130,'#476d69','#f3d698',3);
        dot(0,0,121,'#215865','#9c875c',4);
        star(0,0,119,82,12,'#f3d184','#af7b48',1.7);
        dot(0,0,92,'#c8a373','#eec478',1.5);
        for(let j=0;j<12;j++){
          let a=j*PI/6+PI/12;
          dot(110*cos(a),110*sin(a),3.1,'#ffdf87','#ab8054',1.2)
        }
      })
    }
    function lily(x,y,flower){
      oval(x,y,9,5,'#235d56');
      oval(x-2,y-2,8,4,'#99ae40');
      if(flower)floret(x,y-3,3.8,'#fff5d3');
    }
    function canal(floating){
      place(0,946,1,1,()=>{
        rect(0,-36,720,75,down(-36,75,'#493d34','#7c6f5a','#509893','#afd0af','#324e56'));
        rect(0,-26,720,57,down(-25,57,'#15515c','#298390','#4ab3b1','#277880'));
        for(let j=0;j<28;j++){
          let X=28*j-12;
          capBlock(X,-41,25,6,10);
          capBlock(X,26,25,5,10)
        }
        for(let i=0;i<166;i++){
          let X=between(0,720),Y=between(-22,25);
          const w=between(3,24),tint=pick(['#8ae5cd99','#a7ffef64','#06587657','#e6f5b998']),h=between(.65,1.85);
          // 保持画笔的随机序列。街区水面只留下少量细纹，其余由水流带动。
          if(!floating || i%4===0)line(X,Y,X+w,Y,tint,h)
        }
        for(let i=0;i<9;i++){
          let X=between(0,720),Y=between(-7,18);
          if(floating)floating.push([i%3===0?'lily-flower':'lily',X,946+Y]);
          else lily(X,Y,i%3===0);
        }
        place(360,1,.717,1,()=>{c.translate(-360,0);
        rect(253,-47,214,99,'#61543c');
        masonry(257,-47,206,99,42,5);
        for(let s of [-1,1]){
          place(360,0,s,1,()=>{
            rect(92,-47,15,99,chalk(91,15),'#604639',1.6);
            for(let i=0;i<4;i++)capBlock(99,-52+26*i,14,14,12);
            for(let y of [-48,50]){
              capBlock(99,y-12,24,8,21);
              trim(88,y+6,22,4);gem(99,y,5.6,8)
            }
            line(86,-43,86,50,'#ffdd8d',3)
          })
        }
        rosette(360,0,1.32)})
      })
    }
    function fence(x,y,w){
      place(x,y,1,1,()=>{
        rect(-w*.5,-4,w,9,'#38443148');
        for(const Y of [-10,-4]){
          line(-w*.5,Y,w*.5,Y,'#623e29',4.5);
          line(-w*.5,Y-1,w*.5,Y-1,'#d8944c',1.8)
        }
        for(let i=0;i<=4;i++){
          let X=w*(i*.25-.5);
          poly([X-2.4,1,X-2.4,-13,X,-17,X+2.4,-13,X+2.4,1],across(X-3,6,'#b27942','#fab969','#80492b'),'#543726',.85)
        }
      })
    }
    function plotGarden(x,y,n){
      place(x,y,1,1,()=>{
        const goldFlower= n===1||n===2;
        const spring=goldFlower?'#fff0a5':'#ff9171';
        castShade(0,-36,61,29,.12);
        oval(0,-30,66,34,'#5c8243','#59703b',2.6);
        oval(-3,-34,64,33,'#a3b852','#e3c782',4.2);
        for(let i=0;i<19;i++){
          let a=i*TAU/19;
          line(cos(a)*65-3,sin(a)*33-34,cos(a)*69-3,sin(a)*37-34,'#887146',1)
        }
        for(const s of [-1,1]){
          tuft(39*s,-39,17,14,n%2);
          tuft(35*s,-30,15,10,1);
          for(let j=0;j<10;j++)floret(39*s+between(-12,11),between(-50,-28),between(1.9,3.9),j%3?spring:'#fff7ca')
        }
        if(n<2){
          oval(0,-21,22,7,'#3c4f3d44');
          capBlock(0,-34,34,5,13);
          trim(-16,-25,32,4);
          rosette(0,-44,.95);
          for(let j=0;j<6;j++)floret(between(-18,18),between(-22,-17),2,spring)
        }else{
          tree(0,-18,.64,n===2?2:0);
          for(let j=0;j<11;j++)dot(between(-20,17),between(-68,-48),2.4,n===2?'#da4831':'#f5bf32','#873428',.7)
        }
        for(const s of [-1,1])fence(57*s,-5,31)
      })
    }
    function sideStreets(coord){
        const routes=[
          [28,395,106,363,151,339,162,265,196,225],
          [44,530,113,557,154,588,233,598,297,626],
          [112,713,123,758,172,775,225,820,318,852],
          [303,855,303,900,237,928],
          [58,1099,113,1022,190,1032,256,1081,318,1076]
        ];
        for(let r=0;r<routes.length;r++){
          const p=routes[r].map((v,i)=>i%2?v:coord(v));
          stroke(p,'#63674181',24);stroke(p,'#d7ba7d',19.5);
          stroke(p,'#e7c985',12);
          group(()=>{c.setLineDash([2,13]);stroke(p,'#94774f6b',2.9)})
        }
    }
    function neighborhoods(){
      for(const s of [-1,1]){
        let coord=v=>360+s*v;
        sideStreets(coord);
        for(let [d,y,z,col] of [[327,316,.89,1],[257,304,.73,0],[148,287,.87,1],[252,409,.67,0],[284,541,.66,1],[194,579,.62,0],[340,617,.8,0],[322,758,.79,1],[217,781,.63,1],[180,778,.79,0],[88,813,.43,0],[325,1036,.88,1],[234,1024,.61,0],[103,1130,.59,1]]){
          tree(coord(d),y,z,d===284&&s<0||d===180&&s>0||d===234&&s<0?2:col)
        }
        for(let [start,Y,count,step] of [[112,275,7,26],[94,432,2,15],[300,389,4,15],[191,542,6,14],[100,668,4,16],[121,746,5,15],[187,913,7,20],[169,995,7,21],[108,1202,10,18]]){
          for(let j=0;j<count;j++){
            const xx=coord(start+step*j),yy=Y+cos(j*1.1)*5;
            tuft(xx,yy,15,10,j%3?0:1);
            if(j%2===0)for(let k=0;k<3;k++)floret(xx+between(-11,12),yy-4+between(-5,4),between(1.5,2.6),k%2?'#ef6f4e':'#fff6c4')
          }
        }
        flag(coord(89),435,.63,s);
        fence(coord(301),504,76);
        fence(coord(126),753,60);
        fence(coord(235),1003,90);
        fence(coord(300),1120,61);
        for(let j=0;j<3;j++){
          const a=672+21*j;
          capBlock(coord(154),a,17,5,6)
        }
      }
      // Expansion areas replace only their gardens. Streets, lanterns and residences retain their positions.
      const saved=seed;
      for(const slot of plots)plotGarden(...slot);
      seed=saved
    }
    function cityFloor(street){
      rect(0,165,720,1120,grad(118,257,496,1219,'#9baf54','#749849','#94ae52','#758c46'));
      for(let j=0;j<165;j++){
        const x=between(-8,722),y=between(206,1240);
        oval(x,y,between(16,88),between(11,42),pick(['#c6c66427','#4673491f','#d3c87227','#6e7d381d']),null,0,between(-.3,.28))
      }
      for(let j=0;j<600;j++)grass(rand()*720,between(213,1235),between(.7,2.8),rand()<.23);
      for(let j=0;j<140;j++)floret(rand()*720,between(230,1230),between(1.3,2.5),pick(['#faf1c5','#fbd45d','#f76b3e']));
      for(let i=0;i<58;i++){
        let X=between(0,720);
        tuft(X,between(222,258),between(27,62),between(12,29),i%2?1:0)
      }
      pavedWay(street);
    }
    function cityGarden(){
      cityFloor();
      neighborhoods();
      canal();
      for(const x of [smithX,towerX])atCivic(x,()=>{
        poly([-91,-57,80,-88,147,12,144,28,-21,18],'#302a4840');
        oval(32,10,132,36,'#23313944');
        for(let s of [-1,1]){
          tuft(93*s,7,39,14,1);
          for(let j=0;j<5;j++)floret(between(72,125)*s,between(-3,10),2.2,pick(['#ffe4af','#f6633d','#ffc242']))
        }
      });
      // 两处功能建筑与钟体单独烘焙，场景可自由安置。
      for(let q of quarters)courtyardHome(...q);
      for(let s of [-1,1]){
        tree(360+s*356,483,.79,1);
        tree(360+s*345,937,.83,s<0?2:0);
        tree(360+s*336,1236,1.28,0);
        tree(360+s*281,1270,1.01,1);
        for(let j=0;j<5;j++)tuft(360+s*(110+46*j),1237+cos(j)*9,46,28,j%2?0:1)
      }
      plaza(pool);
      for(let p of townLamps)lampPost(...p,.8,false);
      rect(0,228,W,108,down(228,108,'#1f28388e','#3c364300'));
      poly([0,228,230,225,311,274,170,280,0,282],'#18253426');
      halo(97,302,448,549,'#fff6a9',.16);
      rect(0,230,720,1050,across(0,720,'#142b3a45',[.16,'#15243500'],[.8,'#142b3900'],'#10183858'));
      rect(0,1062,720,176,down(1062,176,'#15253700','#1523344f'));
      grain(W,1250,.075)
    }
    function warmLight(x,y,w,h,force){
      composite('screen',()=>{
        halo(x,y,w*2,h*1.75,'#ff8925',.47*force);
        halo(x,y,w,h,'#ffd04d',.64*force)
      })
    }
    function windows(i){
      const [x,y,z,type]=quarters[i];
      place(x,y,z,z,()=>{
        for(let s of [-1,1])if(!type){
          mullion(s*40,-24,16,27,true);
          warmLight(s*40,-35,28,32,.78)
        }
        mullion(-15,-80.4,10,20,true);
        warmLight(-15,-90,22,25,1);
        if(type){
          for(let s of [-1,1])lantern(s*60,-27,.6,true);
          warmLight(0,-18,80,22,.75)
        }else lantern(20,-37,.74,true)
      })
    }
    function eveningCity(){
      for(let p of townLamps)lampPost(...p,.8,true);
      atCivic(towerX,()=>{
        for(let s of [-1,1]){
          mullion(s*66,-16,17,35,true);
          warmLight(s*66,-30,22,30,.93);
          lantern(s*38,-43,.69,true)
        }
        warmLight(0,-121,64,64,.53)
      });
      atCivic(smithX,()=>{lantern(13,-45,.79,true);warmLight(-37,-25,75,75,.85)});
      for(let i=0;i<quarters.length;i++)windows(i);
      plaza(()=>{
        halo(360,703,128,122,'#3ec9ee',.38);
        halo(360,754,100,46,'#31d6ff',.35);
        gem(360,690,18,31,.83);
        shine(354,681,6.6)
      })
    }

    // 城头设施
    function runeTower(x,t,armored){
      place(x,80,1,1,()=>{
        const top=-61+sin(t*3+x)*1.6;
        castShade(0,-1,30,8);
        oval(0,0,30,10,jade(-9,18),'#b17837',1.7);
        oval(0,-4,27,9,stone(-14,19),'#583e38',1.8);
        poly([-21,-6,-13,-32,13,-32,21,-6,0,-1],chalk(-20,40),'#473c40',1.9);
        poly([-14,-27,0,-23,14,-27,10,-4,0,-1,-10,-4],jade(-27,26),'#524836',1.2);
        for(const i of [-1,1]){
          const a=i*16;
          stroke([a*1.2,-6,a*.77,-27,a*1.11,-32],brass(-32,26),3.2);
          poly([i*8,-32,i*24,-51,i*23,-32,i*12,-22],brass(-50,28),'#784023',1.5)
        }
        if(armored)for(const Y of [-21,-14,-7]){
          stroke([-18,Y,0,Y+3,18,Y],'#704429',5.6);
          stroke([-18,Y-.75,0,Y+2.25,18,Y-.75],brass(Y-1,4),3.4)
        }
        gem(0,-13,5,9,.35);
        oval(0,-29,22,7,bronze(-22,44),'#573e31',1.5);
        oval(0,-33,20,5,'#125767','#ffc35e',1.6);
        oval(0,-33,15,3,'#73f2f6','#f7f9c6',1.2);
        const col=armored?'#8eeeff':'#5affee';
        composite('screen',()=>{halo(0,top,39,44,col,.55);halo(0,-36,32,17,'#c2fff2',.71)});
        line(0,-32,0,top,col,2);
        around(0,top,.025,()=>{
          const h=armored?23:19;
          const r=armored?14:12;
          oval(0,0,r+8,5,null,'#fff5b6',1.5,.22);
          poly([0,-h,r,-5,r-3,9,0,h,-r+3,8,-r,-6],down(-h,h*2,'#e6ffff','#39e8ed','#1c75b3','#1b327e'),'#19425c',2);
          poly([0,-h+2,0,2,-r+2,-5],'#e5ffff');
          poly([0,1,r-1,-5,0,-h+2],armored?'#6beeff':'#4ae9da');
          poly([0,1,0,h-2,r-4,9,r-2,-4],armored?'#3467ce':'#128dba');
          poly([-r+2,-5,-r+4,9,0,h-2,-4,1],'#7ffff9');
          line(0,-h+3,0,h-3,'#fffdeb',1.3);
          if(armored)for(const s of [-1,1]){
            poly([s*13,5,s*21,-5,s*17,9,s*5,15],brass(-5,22),edge,1.1);
            dot(s*20,-8,1.8,'#f2fdce')
          }
          shine(-4,-9,4.4,.95)
        })
      })
    }
    function ballista(x){
      place(x,102,.84,.91,()=>{
        castShade(0,0,30,10);
        for(const i of [-1,1])place(0,0,i,1,()=>{
          path('M5 -4L13 -26 20 -25 24 -4Z',down(-26,23,'#75382a','#c38643','#3e2e28'),'#352c2d',1.8);
          box(8,-6,18,7,2,iron(8,18),'#412f30',1.5);
          dot(17,-15,10,'#3e2f25','#221f26',2);
          wheel(17,-15,8,0)
        });
        around(0,-26,.13,()=>{
          box(-8,-26,16,47,3,across(-8,16,'#523327','#bf7d3d','#83502a','#462925'),'#40262b',2.2);
          for(const s of [-1,1])place(0,0,s,1,()=>{
            line(0,14,29,0,'#29232c',2.3);line(0,13,29,-1,'#ffdc81',1);
            path('M2 -15Q17 -18 34 -3L31 5Q20 -8 3 -5Z',brass(-17,24),'#392927',2.4);
            path('M4 -12Q18 -13 31 -3',null,'#7e4227',2.4);
            pin(6,-9,4)
          });
          line(0,-37,0,13,'#312434',5);line(0,-37,0,13,'#ffcf82',2.2);
          poly([0,-46,-6,-30,0,-32,6,-30],iron(-5,11),'#283241',1.6);
          poly([0,-45,0,-33,-5,-31],'#dbe9d9');
          trim(-9,16,18,4)
        })
      })
    }
    function oilPot(x,t){
      place(x,106,.86,.92,()=>{
        castShade(0,0,29,8);
        box(-24,-17,48,19,3,stone(-16,20),'#634030',1.5);
        path('M-14 2V-7Q-4 -24 14 -8V2Z','#4b211f','#7e4b2f',1.8);
        for(let i=-1;i<=1;i++)place(i*7,-2,.24,.34,()=>fire(0,26,1,t+i));
        path('M-26 -41H26Q23 -13 0 -10Q-23 -12 -26 -41Z',iron(-26,52),'#15212e',2);
        for(let s of [-1,1])dot(s*25,-34,6,null,'#343339',3.6);
        for(let i of [-1,1])line(i*15,-36,i*10,-15,'#de9b4e',2.9);
        oval(0,-40,27,11,'#1a2832','#49312d',2.2);
        oval(0,-40,23,7.7,down(-47,14,'#a93216','#fd9821','#ffc432'),'#ffa636',1.9);
        for(let j=0;j<9;j++)dot(sin(j*9)*17,-40+cos(j+t*4)*4,1.5+sin(j+t)*.6,'#ffec85');
        halo(-1,-41,34,23,'#f68214',.51);
        for(let j=0;j<6;j++){
          let u=(j*.46+t*.71)%1;
          alpha(1-u,()=>dot(14*sin(j*8+u),-42-u*30,1.7,'#ffe38e'))
        }
        trim(-25,-18,50,4.8)
      })
    }
    function runes(x,y,id){
      place(x,y,1,1,()=>{
        dot(2,4,31,'#12152755');
        dot(0,0,29,brass(-28,58),'#372c30',2);
        dot(0,0,25,down(-24,50,'#101f2f',[.72,id===0?'#784134':'#233a50'],'#13283c'),'#695036',1);
        if(id===0){
          path('M-15 12Q-22 -1 -9 -8L-11 1Q-1 -6 1 -21Q13 -14 10 -4L15 -9Q25 8 10 16Q-4 21 -15 12Z',
            down(-20,40,'#ffeb75','#f87c19','#ea4530'),'#ab3c28',1.4);
          path('M-10 14Q-6 3 2 -6L3 4 8 0Q13 10 4 15Z','#fff69c')
        }else if(id===1){
          for(let j=0;j<6;j++)around(0,0,j*PI/3,()=>{
            line(0,-17,0,1,'#bbfcff',2.6);stroke([-5,-14,0,-10,5,-14],'#bbfcff',2.3)
          });
          dot(0,0,5,'#49cdee','#bae7fa',1.4)
        }else{
          poly([-1,-17,-12,3,-2,1,-7,17,12,-6,3,-5,11,-17],'#ffe07c','#fff4ae',1.8)
        }
      })
    }

    // 青光由掌心向上逸散。左右咒痕和中央悬印都没有闭合的盾沿。
    function veil(){
      for(const s of [-1,1])place(0,0,s,1,()=>{
        halo(33,-16,15,19,'#00f4ff',.75);
        halo(32,9,19,26,'#0ddfff',.45);
        path('M36 -33Q38 -27 31 -21Q38 -21 34 -10Q46 -22 36 -33Z',
             down(-32,24,'#9dffff00','#eeffffcb','#0af3ff00'));
        path('M24 21Q48 12 34 -16Q51 -2 41 18Q25 23 22 34Q17 27 24 21Z',
             down(-16,49,'#1bf7ff00','#37fcffad','#25d0ff77','#42caff00'));
        path('M36 -18Q48 6 26 16Q39 14 46 1',null,down(-18,37,'#eeffff08','#ccffff','#10cfff00'),1.4);
        path('M43 -9Q52 7 40 13 M32 18Q19 22 20 29',null,
             down(-8,39,'#40fff900','#a9faff','#acffef05'),1.3);
        for(let j=0;j<14;j++){
          const x=19+rand()*27, y=25+.45*(33-x)-rand()*39;
          dot(x,y,rand()*.66+.21,'#bdfff9');
        }
        shine(33,-18,4.4,1,'#f1ffff');
      })
    }
    function veilRune(){
      halo(0,22,19,14,'#00eaff',.72);
      for(const s of [-1,1])place(0,0,s,1,()=>{
        path('M2 13L8 21 4 26 M12 17L15 22 12 24 M26 9L30 4 31 11 27 13',null,'#0089bfcd',2.5);
        path('M2 13L8 21 4 26 M12 17L15 22 12 24 M26 9L30 4 31 11 27 13',null,'#d8ffff',1.24);
        path('M2 35L4 32 M21 25L23 22 24 25 22 28Z',null,'#87fefa',1.12);
        dot(9,29,1.1,'#aefffe');
      });
      shine(0,21,6,1,'#f9ffff'); shine(-40,0,3,.9,'#cdffff'); shine(37,14,3,.97,'#cdffff')
    }
    function medallion(r){
      dot(0,0,r,down(-r,2*r,'#ffe398','#986238','#511f1c','#ffc45a'),'#37262b',2);
      dot(0,0,r-3,down(-r,2*r,'#32616c','#173144','#142739'),'#f7cc82',1.6);
    }
    function panel(w,h){
      const r=Math.min(11,h/4);
      box(-w/2,-h/2,w,h,r,down(-h/2,h,'#ffe5a7','#996533','#ffce75'),edge,2);
      box(-w/2+3,-h/2+3,w-6,h-6,r-1,down(-h/2,h,'#345364','#1a3444','#11212f'),'#473429',1.5)
    }
    function money(kind){
      if(kind)gem(0,0,11,15,.98);
      else{dot(0,0,12,brass(-12,24),'#a0602d',1);star(0,0,8,3.7,5,'#a9632e');shine(-6,-6,3)}
    }
    function diary(){
      for(const s of [-1,1]) place(0,0,s,1,()=>{
        path('M0 -13Q10 -20 22 -14V17Q12 12 0 19Z','#993f31','#482927',2);
        path('M0 -13Q9 -21 20 -17V13Q12 10 0 16Z',brass(-20,40),'#fff2ad',1.3);
        path('M0 -11Q8 -19 18 -15V11Q11 9 0 15Z',down(-16,29,'#fff2b6','#e9b275'),'#ab662e',1);
        for(let j=0;j<3;j++)path('M5 '+(-7+j*6)+'q6 -4 10 -2',null,'#b36d39',1.2)
      });
      line(0,-11,0,15,'#80522b',2);gem(0,1,4,7,.4)
    }

    // 单幅底图按实际视口裁切。建筑、钟、城门、弓和每个挂点均独立放置。
    plate("backdrop","field",0,0,720,1050,1,fieldFloor);
    // 实战沿用菜单林道的光照。只重画旗布和树梢下面露出的背景，取原画中的雾色和阳光。
    const branches=[];
    const foliage=cached('field-foliage',720,1050,()=>fieldFloor(false)).getContext('2d');
    const bare=cached('field-boughs',720,1050,()=>fieldFloor(false,branches));
    for(const [x,y] of [[144,265],[576,265],[96,751],[624,751]]){
      const left=x<360?x-2:x-56;
      plate('district','field-pole-'+x,left,y-87,60,41,1,()=>c.drawImage(bare,0,0),x,y);
    }
    for(const x of [0,600]){
      plate('district','forest-floor-'+x,x,286,120,522,1,()=>c.drawImage(bare,0,0));
    }
    branches.forEach(({x,y,z,tint,seed:start},i)=>{
      const left=Math.max(0,Math.floor(x-46*z)),right=Math.min(720,Math.ceil(x+55*z));
      const top=Math.floor(y-118*z),w=right-left,h=Math.ceil(72*z);
      plate('district','forest-spray-'+i,left,top,w,h,1,()=>{
        seed=start;
        place(x,y,z,z,()=>treetop(tint));
        // 叶片轮廓作蒙版，内部逐像素取林道成图，保留斜照、雾色和颗粒。
        const paint=foliage.getImageData(left,top,w,h);
        const mask=c.getImageData(0,0,w,h).data;
        for(let j=3;j<mask.length;j+=4)paint.data[j]=mask[j];
        // putImageData 在本画笔上也会应用裁切位移，写回局部像素之前还原坐标。
        c.resetTransform();
        c.putImageData(paint,0,0);
      });
    });
    plate("backdrop","town",0,230,720,1050,1,cityGarden,0,230);
    plate("backdrop","paper",0,0,720,1280,1,bookLeaf);
    plate("backdrop","wall",0,0,720,230,1.5,bastion);
    plate("backdrop","night",0,230,720,1050,1,()=>{
      rect(0,220,720,1060,grad(60,0,620,1280,'#0b265183','#10204fae','#111338b0'));
      composite('screen',()=>halo(136,68,586,710,'#5688d9',.19));
      eveningCity();
    },0,230);
    const town=(key,x,y,w,h,d,fn,ax=0,ay=0)=>plate("peoples",key,x,y,w,h,d,fn,ax,ay);
    town('workshop',65,205,255,300,2,()=>atCivic(smithX,smithy),smithX,groundY);
    town('clocktower',405,205,245,300,2,()=>atCivic(towerX,tower),towerX,groundY);
    town('bell',489,344,78,96,3,()=>bell(0),towerX,groundY-157*civic);
    town('sign',-109,-28,218,59,2,()=>signboard(0,0));
    town('cart',-55,-68,110,100,2,()=>carriageLoad(0,0,1,.34));
    for(let i=0;i<=8;i++)town('gate-'+i,315,161,90,76,1.5,()=>townGate(i/8),360,230);
    town('lights',-23,-23,46,46,2,()=>{halo(0,0,23,23,'#ffc852',.75);shine(0,0,12);dot(0,0,3.4,cream)});
    town('smoke',-25,-25,50,50,1,()=>halo(0,0,24,24,'#fff7da',.6));
    town('ripple',-57,-57,114,114,2,()=>{dot(0,0,52,null,'#fff1b3',1.7);dot(0,0,48,null,'#67fff1',1)});
    const deck=(key,x,y,w,h,d,fn,ax=0,ay=0)=>plate("parapet",key,x,y,w,h,d,fn,ax,ay);
    deck('tower',-65,-22,130,132,2,()=>runeTower(0,.25,false),0,80);
    deck('tower-gold',-65,-22,130,132,2,()=>runeTower(0,.25,true),0,80);
    deck('ballista',-50,20,100,105,2,()=>ballista(0),0,102);
    deck('cauldron',-47,20,94,100,2,()=>oilPot(0,.7),0,106);
    deck('brazier',-52,-90,104,116,2,()=>sconce(0,0,.9));
    deck('flame',-52,-90,104,116,2,()=>fire(0,0,.9,.37));
    deck('flag',-18,-86,80,100,2,()=>flag(-8,0,.6,1));
    deck('block',-36,-25,72,50,2,()=>capBlock(0,0,48,11,14));
    deck('enemy-shadow',-38,-13,76,26,1,()=>{halo(0,0,35,10,'#272031',.46);oval(0,0,22,5,'#2819363a')});
    deck('veil',-54,-36,108,79,4,veil);
    deck('veil-rune',-45,-35,90,80,4,veilRune);
    for(let i=0;i<3;i++)deck('rune-'+i,-34,-34,68,70,2,()=>runes(0,0,i));
    const bow=(key,x,y,w,h,d,fn)=>plate("relic",key,x,y,w,h,d,()=>mounted(fn),360,74);
    // 升降时间和扣合关节由 OathBow 驱动，固定轴心在墙顶下方 74。
    for(let i=0;i<=28;i++)bow('hatch-'+i,255,16,210,125,1.5,()=>hatch(i/28,0,i*.04));
    bow('aura',192,-55,336,261,1.5,()=>haloCrown(1,.85,0,false));
    bow('rescue',177,-284,366,530,1,()=>haloCrown(.85,.7,.95,true));
    bow('seal',251,57,218,91,2,()=>seal(1,1,0));
    bow('wings',210,-35,300,156,2,()=>{wing(-1,1,0,1);wing(1,1,0,1)});
    for(let i=0;i<9;i++)bow('bow-'+i,256,46,208,97,2,()=>physicalBow(0,i/8,0,0));
    bow('bolt',335,8,50,113,3,()=>onBow(0,()=>featheredArrow(0,0,0,66,29)));
    // 箭矢被青光折断，前后两段绕断口各自翻飞。
    deck('arrow-point',-11,-35,22,37,3,()=>clipRect(-10,-34,20,34,()=>featheredArrow(0,0,0,32,29,false)));
    deck('arrow-fletching',-11,-2,22,34,3,()=>clipRect(-10,0,20,31,()=>featheredArrow(0,0,0,32,29,false)));
    deck('cog',-17,-17,34,34,2,()=>wheel(0,0,14.5,0));
    deck('arm',-9,-7,58,14,3,()=>piston([0,0],[40,0],5.5));
    deck('joint',-12,-12,24,24,3,()=>{pin(0,0,6.1);gem(0,0,2,3,.8)});
    // HUD 不包含玩家数值；文本、进度和变灰状态在游戏内更新。
    const ui=(key,w,h,fn,d=1.5)=>plate("insignia",key,-w/2,-h/2,w,h,d,fn);
    ui('story-leaf',642,528,()=>{
      rect(-321,-264,642,528,across(-321,642,'#dcb781','#edd1a1','#ffedc3','#f6ddb1','#deb782'));
      for(const y of [-88,88]){
        line(-305,y,305,y,'#b88c55',1.5);
        for(const x of [-305,0,305])gem(x,y,4,6)
      }
    },1);
    ui('coin',42,42,()=>money(0),3);
    ui('crystal',56,56,()=>money(1),3);
    ui('wallet',159,48,()=>{box(-76,-21,152,42,18,'#122636ee','#ffcf7b',2);box(-73,-18,146,36,15,null,'#6a4730',1.25)});
    ui('legend',582,62,()=>panel(570,52));
    ui('dispatch',258,76,()=>panel(246,64));
    ui('stage',215,58,()=>{path('M-83 -19H83L96 0 79 19H-79L-96 0Z','#172e3ce6','#f2cc83',1.8);for(let s of [-1,1])gem(82*s,0,5.5,8)});
    ui('pause',68,68,()=>{medallion(27);for(const s of [-1,1])box(6*s-2.6,-10,5.2,20,2.2,'#ffe3aa')});
    ui('crest',74,76,()=>{
      const p='M-26 -17L0 -27 26 -17 22 11 0 31 -21 12Z';
      path(p,jade(-27,58),'#352f30',5);path(p,null,brass(-26,58),2.6);sigil(0,-1,.98,'#ffe095')
    });
    ui('hero-name',306,92,()=>{panel(286,72);for(let s of [-1,1])gem(115*s,0,8,13,.3)});
    ui('selected',146,146,()=>{
      halo(0,0,72,72,'#fff5a3',.6);
      dot(0,0,57,radial(0,0,57,'#ffefb3','#fbd07663','#fff1bc83'),'#ad6e29',2.5);
      dot(0,0,53,null,'#fff8ca',2.3);for(const s of [-1,1])shine(s*56,0,9,.98)
    });
    ui('tag',146,54,()=>{panel(137,43)});
    ui('tab',207,64,()=>{panel(197,54);for(let s of [-1,1])gem(82*s,0,5,8,.3)});
    ui('tab-off',207,64,()=>{box(-98,-27,196,54,10,down(-27,54,'#f5dca8','#e3bb83'),'#b1834b',2)});
    ui('empty',112,112,()=>{
      dot(0,0,48,'#a1794521','#c59d67',2);dot(0,0,42,null,'#ffedbb',1.4);
      sigil(0,0,.89,'#b08b58')
    });
    for(const key of ['close','next','prev','diary','moon','sun','vow','orders','toll']){
      ui(key,86,86,()=>{
        medallion(34);
        if(key==='diary')diary();
        if(key==='sun'){dot(0,0,9,cream);for(let j=0;j<8;j++)around(0,0,j*PI/4,()=>line(0,-21,0,-14,gold,3))}
        if(key==='moon'){path('M7 -20A21 21 0 1 0 20 12Q-7 10 7 -20Z',brass(-20,40),'#ffe792',1.4);shine(14,-7,6)}
        if(key==='vow'){for(let j=-1;j<=1;j++)gem(j*13,abs(j)*10,j?6:10,j?11:21,1);shine(0,-20,5)}
        if(key==='orders')treasury(0,15,.51,false);
        if(key==='toll'){place(0,-19,.8,.8,()=>{c.translate(-towerX,-groundY+157*civic);bell(0)})}
        if(key==='close')for(let s of [-1,1])line(-12,-12*s,12,12*s,cream,4);
        if(key==='next'||key==='prev')place(0,0,key==='next'?1:-1,1,()=>stroke([-5,-13,8,0,-5,13],cream,4))
      })
    }
    require('./gate-foot.cjs')({
      plate, place, alpha, path, poly, stroke, line, rect, box, oval, dot, masked,
      across, down, halo, chalk, tuft, between, pick
    });
    require('./shot-art.cjs')({
      plate, mounted, wing, physicalBow, place, around, alpha, path, poly, line,
      dot, across, down, halo, shine, between
    });
    require('./guide-hand.cjs')({plate,path,oval,line,down,gem});
    // 新画稿单独装箱。既有图鉴、昼夜和旧入口继续占用原图页中的原有位置。
    require('./court-art.cjs')({
      plate, place, around, alpha, path, poly, stroke, line, rect, box, oval, dot, arc, masked,
      across, down, radial, grad, halo, shine, brass, bronze, jade, gem, sigil, herald, bolt,
      plinth, wallFront, pier, portico, mullion, eave, trim, diary, rand, between, pick
    });
    // 静态地面、落地物件和夜间灯火共用同一份坐标。保留已入库的第一版王城画稿。
    require('./district-art.cjs')({
      plate, exportDistrict, place, group, around, alpha, composite, path, poly, stroke, line,
      rect, box, oval, dot, arc, masked, across, down, radial, grad, halo, shine, brass, bronze,
      stone, chalk, jade, gem, sigil, herald, rosette, bolt, wallFront, pier, portico, mullion,
      chimney, furnace, anvil, tileDormer, trim, diary, flag, floret, grass, lantern, tuft, castShade,
      grain, rand, between, pick, cityFloor, canal, lily, flagCloth, plaza, pool, lampPost, fence, warmLight,
      dashed:(route,color,w,dash)=>group(()=>{c.lineCap='butt';c.setLineDash(dash);path(route,null,color,w)}),
      plots, smithX, towerX, groundY, civic,
      project:(a,b,d,e,x,y,draw)=>group(()=>{c.transform(a,b,d,e,x,y);draw()}),
      paintLayer:({canvas,density,ax,ay},x=0,y=0,z=1)=>c.drawImage(canvas,x-ax*z/density,y-ay*z/density,
        canvas.width*z/density,canvas.height*z/density)
    });
    require('./welcome-art.cjs')({plate, rect, arc, path, line, poly, oval, dot, place, around, halo, down, across, grad, shine});
};
