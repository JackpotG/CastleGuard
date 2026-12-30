// 透明水光叠在原有喷泉上。局部原点和 pool() 一样，落在底池水面中心。
"use strict";
module.exports = function fountainArt({plate,place,alpha,halo,down,across,poly,line,oval,dot,shine,stroke},fountain) {
  const tau=2*Math.PI;
  const phase=t=>t-Math.floor(t);
  const fade=t=>Math.sin(Math.PI*t)**2;
  // 两股水从上盘流出。沿原画的二次曲线截取亮段，过弧顶后加速落进水里。
  function jet(t) {
    const point=u=>[15+86*u-33*u*u,-44-54*u+93*u*u];
    for(const offset of [0,.5]){
      const u=phase(t+offset);
      const strip=[];
      for(let i=0;i<=5;i++)strip.push(...point(u*(.84+i*.032)));
      alpha(.9*Math.min(1,4*fade(u)),()=>stroke(strip,'#edffff',2.6));
    }
    for(let i=0;i<3;i++){
      const u=phase(t+i/3);
      const x=68+(i===1?-9:6+i*3)*u, y=-3-(10+i*1.7)*4*u*(1-u);
      alpha(.85*fade(u),()=>dot(x,y,1.4,'#ebffff'));
    }
    for(const offset of [0,.5]){
      const u=phase(t+offset);
      alpha(.84*fade(u),()=>oval(68,-3,4+18*u,1.3+5*u,null,'#b8ffff',1.6));
    }
    halo(68,-4,17,7,'#96ffff',.24+.26*fade(phase(t*2)));
  }

  // 以水纹分割晶石的倒影。两侧落水、石台溢流和倒影各自错相。
  function surface(t) {
    for(const s of [-1,1])place(0,0,s,1,()=>jet(t+(s>0 ? .31 : 0)));
    for(let i=-2;i<=2;i++){
      const u=phase(2*t+.37*i);
      alpha(.9*fade(u),()=>line(i*7,-35+24*u,i*7,-28+24*u,'#e4ffff',2.1));
    }
    for(let i=0;i<5;i++){
      const a=tau*(t-i*.15), x=4*Math.sin(a), y=14+i*3.8+Math.cos(a);
      const w=14-i*2+3*Math.cos(a);
      alpha(.36+.26*Math.cos(a),()=>line(x-w,y,x+w,y,i%2?'#fff1bc':'#afffff',1.7));
    }
    for(const [x,y,offset] of [[-48,10,0],[36,15,.35],[-23,21,.63],[53,-14,.81]]){
      const u=phase(t+offset);
      shine(x+8*u,y,3.5,.7*fade(u),'#f5ffff');
    }
  }

  // 以水面内沿为底圈，光纹和侧面共用同一个向外张开的椭圆锥面。
  function poolVeil(t) {
    const swell=fade(t);
    const height=51+5*swell;
    // 每侧上升 51～56 时只向外走 15，保持约 16 度的外倾角。
    const radius=u=>94+15*u;
    // 贴水处透出池沿和落水，半高以上保持原来的轮廓与亮度。
    const veilOpacity=u=>.65+.35*fade(Math.min(u,.5));
    for(const s of [-1,1]){
      const wave=fade(phase(t+s*.16));
      halo(s*57,-2,42,24,'#55fff4',.32+.16*wave);
      halo(s*36,15,42,12,'#7efff7',.27+.17*wave);
      // 两侧相切处更亮。光带从水边向斜上方散开，末端渐隐。
      place(0,0,s,1,()=>{
        const edge=down(-height-2,height,'#abfffc00',[1/3,'#92fffc66'],[.5,'#9cfff990'],
          [2/3,'#a7fffaaa'],[.83,'#a6ffff45'],'#a6ffff00');
        for(const [offset,w,a] of [[-9,10,.28],[-3,5,.38],[1,1.8,.63]]){
          const x=radius(0)+offset, top=radius(1)+offset*1.4;
          alpha(a*(.86+.14*wave),()=>poly([x-w,-2,top-w*1.4,-height-2,
            top+w*1.4,-height-2,x+w,-2],edge));
        }
        halo(93,-3,10,10,'#97ffff',.38*veilOpacity(0));
      });
    }
    // 中间透出石台。亮度随光纹向外传递，在抵达锥口前逐渐消散。
    const tint=across(-radius(1),2*radius(1),'#9affff','#63fffbd9','#70fff94d','#63fffbd9','#9affff');
    for(let i=0;i<32;i++){
      const u=i/32, r=radius(u);
      const rise=fade(phase(t-u*.72));
      alpha((.075+.046*rise)*(1-u)*veilOpacity(u),()=>
        oval(0,-2-height*u,r,r*.35,null,tint,4.2));
    }
    for(const angle of [.08,.42,.78,1.14,1.83,2.39,2.71,3.09,3.49,3.9,5.47,5.88]){
      const u=phase(t+angle*.79);
      const x=Math.cos(angle),y=Math.sin(angle);
      const r=radius(u);
      halo(x*r,-2+r*.35*y-height*u,5,9,'#bcffff',.51*fade(u)*veilOpacity(u));
    }
  }

  // 缓慢上行的光与急落的水分层。细光起于两侧水面，中间一束沿晶石上缘升起。
  function radiance(t) {
    const pulse=fade(t);
    poolVeil(t);
    halo(0,14,62,19,'#6bfff6',.19+.23*pulse);
    halo(0,-70,39,47,'#57faff',.14+.20*pulse);
    halo(0,-100,23,56,'#88fff6',.12+.16*pulse);
    for(const [x,y,h,w,offset] of [[-46,5,86,7,0],[40,9,94,9,.39],[-29,11,68,4,.27],
      [55,0,57,4,.77],[0,-84,73,7,.19],[-12,-91,40,3,.61],[12,-90,54,4,.84]]){
      const u=phase(t+offset);
      const top=y-h*(.80+.20*Math.sin(tau*(u-.25)));
      alpha(.12+.42*fade(u),()=>poly([x-w,y,x-w*.42,top,x+w*.42,top,x+w,y],
        down(top,y-top,'#b4ffff00','#94fffd5a','#b8ffffce','#fff6cd00')));
      const v=phase(u+.22);
      const px=x+2*Math.sin(tau*v),py=y-v*h;
      halo(px,py,5,9,'#97fff9',.55*fade(v));
      shine(px,py,3.6,.9*fade(v));
    }
    shine(-4,-84,7,.52+.47*pulse);
    shine(8,-63,4.5,.76*fade(phase(t+.32)));
  }
  function sequence(name,frames,halfWidth,top,density,paint) {
    for(let i=0;i<frames;i++)
      plate('fountain','pool-'+name+'-'+i,-halfWidth,top,2*halfWidth,-top-36,density,
        ()=>fountain(()=>place(360,759,1,1,()=>paint(i/frames))));
  }
  sequence('water',24,75,-110,1.75,surface);
  sequence('light',48,86,-185,1.4,radiance);
};
