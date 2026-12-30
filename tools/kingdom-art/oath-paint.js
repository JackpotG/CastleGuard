"use strict";

// 交互分镜与游戏图集共用这些画稿。坐标从弓心起算，向右、向下为正。
function oathBowPaint(ctx, sprite = () => {}) {
  const tau = Math.PI * 2, sides = [-1, 1];
  const clamp = x => Math.max(0, Math.min(1, x));
  function ease(a,b,x){
    const u = clamp((x-a)/(b-a));
    return u*u*(3-2*u);
  }
  const arrowSpeed=925, sealAt=.033, sealLife=.171;

  function group(x,y,sx,sy,angle,opacity,fn){
    if (opacity <= 0) return;
    ctx.save();
    ctx.translate(x,y);
    if (angle) ctx.rotate(angle);
    ctx.scale(sx,sy);
    ctx.globalAlpha *= clamp(opacity);
    fn();
    ctx.restore();
  }

  function path(points,fill,edge,width=1){
    ctx.beginPath();
    ctx.moveTo(points[0],points[1]);
    for(let i=2;i<points.length;i+=2) ctx.lineTo(points[i],points[i+1]);
    if(fill){ctx.closePath();ctx.fillStyle=fill;ctx.fill()}
    if(edge){ctx.strokeStyle=edge;ctx.lineWidth=width;ctx.stroke()}
  }
  const line = (pts,ink,width=1) => path(pts,null,ink,width);

  function gradient(x,y,X,Y,...stops){
    const paint=ctx.createLinearGradient(x,y,X,Y);
    stops.forEach((color,i)=>paint.addColorStop(i/(stops.length-1),color));
    return paint;
  }
  const brass = (y,h) => gradient(0,y,0,y+h,'#fff0aa','#e2a44a','#925226','#b77538','#ffda76');
  const bronze = (x,w) => gradient(x,0,x+w,0,'#704027','#c17934','#ffe49b','#c8873b','#8b4c25','#f2ba5c','#7a4523');

  function paintGlow(pen,x,y,w,h,ink,alpha){
    if(alpha<=0) return;
    pen.save();pen.translate(x,y);pen.scale(w,h);pen.globalAlpha*=clamp(alpha);
    const g=pen.createRadialGradient(0,0,0,0,0,1);
    g.addColorStop(0,ink);g.addColorStop(1,ink+'00');
    pen.fillStyle=g;pen.fillRect(-1,-1,2,2);pen.restore();
  }

  function light(x,y,rx,ry,ink,alpha){
    paintGlow(ctx,x,y,rx,ry,ink,alpha);
  }

  function star(x,y,r,alpha){
    group(x,y,r,r,0,alpha,()=>{
      light(0,0,1.4,1.4,'#ffd052',.85);
      path([0,-1.6,.15,-.15,1,0,.15,.15,0,1.6,-.15,.15,-1,0,-.15,-.15],'#ffffef');
    });
  }

  // 参照 tools/kingdom-art/artwork.cjs 的 limb、gem 和 physicalBow。
  // 让内弓身、外弓臂与弦分别受力。分离时只移动外侧金臂，蓝晶和弓心留在同一件弓身上。
  function crystal(x,y,w,h){
    group(x,y,w,h,0,1,()=>{
      path([0,-1,1,0,0,1,-1,0],bronze(-1,2),'#7a421d',.12);
      path([0,-.82,.78,0,0,.82,-.78,0],gradient(0,-.77,0,.8,'#deffff','#70f9f5','#1191c6','#163c86'),'#06344a',.11);
      path([-.64,0,0,-.76,-.1,.25],'#dfefec');
      path([0,.75,.67,0,0,.1],'#52eaff');
      path([-.57,-.08,0,-.76,.33,-.38],'#ffffff');
    });
  }

  function innerLimb(open){
    path([0,-3,17,-5,33,-6,36,7,21,8,0,4],brass(-6,15),'#582f25',2.3);
    path([6,-1,33,-3,33,3,13,4],gradient(0,-4,0,6,'#fff8be','#fffff5','#fdedbe'));
    line([8,-3,31,-5],'#fff4b6',1.2);
    line([20,5,36,4],'#f8ba4f',1.3);
    path([13,-4,26,-10,23,-5,30,-4,20,-.4,13,-1],brass(-11,9),'#98511e',.75);
    path([31,-8,41,-4,38,6,31,8,27,4],bronze(27,14),'#6b3319',1.2);
    light(34,0,12,12,'#40f5ff',open*.42);
    crystal(34,.1,4.5,6.7);
    star(35,-4,1.6+.7*open,.86);
  }

  function outerLimb(tip,open){
    // 与 BowLimbs 的机架臂和鎏金臂交叠时序一致，展开途中也不跳轮廓。
    group(0,0,1,1,0,1-ease(.82,1,open),()=>mountedLimb(tip));
    group(0,0,1,1,0,open,()=>gildedLimb(tip));
  }

  function mountedLimb(tip){
    const mid=tip*.43-4.3*ease(16,23.8,tip);
    path([36,-5,50,mid-7,65,tip-6,74,tip-2,84,tip-13,81,tip+2,74,tip+6,62,tip+1,
      49,mid+3,36,7,39,1],gradient(0,-7,0,tip+7,'#fffbd7','#ffba44','#86381e','#e29429','#ffcf69'),'#582f25',2.3);
    path([38,-1,49,mid-4,65,tip-4,76,tip+2,65,tip-1,47,mid+.45,39,4],
      gradient(0,-4,0,tip+2,'#fff8be','#fffff5','#fdedbe','#fff8df'));
    line([38,-3,50,mid-6,67,tip-5,74,tip-2],'#fff4b6',1.2);
    line([39,5,48,mid+1,64,tip],'#f8ba4f',1.3);
    path([66,tip-6,74,tip-3,84,tip-14,81,tip,75,tip+5,71,tip+2],
      gradient(65,tip+1,83,tip-7,'#b7641c','#ffe88b','#fff6c6'),'#672f1a',1.3);
    line([74,tip,82,tip-10],'#fffff0',1.3);
  }

  // 与 Pose::gildedDepth 共用轮廓。满展时榫口处的切线与内臂平行。
  const gildedProfile=u=>ease(0,1,u);

  // 包金外臂。弓根和弦钉处平缓收尾，金边、白金亮面和晶蓝凹槽共用同一条弧线。
  function gildedLimb(tip){
    const spine=u=>tip*gildedProfile(u);
    const trace=(from,to,inner,outer)=>{
      const points=[];
      for(let i=0;i<=12;i++){
        const f=i/12, u=from+(to-from)*f;
        points.push(37+39*u,spine(u)+inner+(outer-inner)*f);
      }
      return points;
    };
    path([...trace(0,1,-5.6,-3.7),83,tip-10,82,tip-.4,79,tip+3.2,
      ...trace(1,0,4.9,7.3),39,1],gradient(0,-5,0,tip+5,'#fff8c9','#eba73d','#833820','#d48728','#ffe08c'),'#582f25',2.25);
    path([...trace(.02,.99,-2.7,-1.7),...trace(.99,.02,.5,3.1)],
      gradient(38,0,76,tip,'#fce8a0','#fffef1','#fff9e6','#ffdb79','#ffffec'));
    line(trace(.06,.94,-4.7,-2.9),'#fffbd3',1.2);
    path([44,spine(.18)-4.8,51,spine(.36)-7.6,55,spine(.46)-6.5,63,spine(.67)-4.5,
      54,spine(.44)-3.4,49,spine(.31)-3.2],brass(-4,11),'#934b1c',1);
    line([46,spine(.23)-4.7,51,spine(.36)-6.5,60,spine(.59)-4.8],'#fffbca',1.2);
    path([...trace(.1,.95,3,1),...trace(.91,.06,5,7)],
      gradient(42,4,72,tip+2,'#115381','#40e5ee','#35d7ef','#2079a8'),'#6d411e',1.05);
    line(trace(.11,.87,4.7,2.3),'#e9ffff',.93);
    path([70,spine(.84)-2,76,tip-2.7,85,tip-12,82,tip-.6,77,tip+4.1,73,tip+3],
      gradient(73,tip,83,tip-7,'#bf621c','#ffe797','#fffcef'),'#6f321a',1.18);
    line([75,tip,82,tip-7],'#fffcef',1.2);

    // 切面露出鎏金的榫口和一条晶蓝色凹槽。
    path([35,-6,42,-2,46,1,42,7,35,8,38.4,1],bronze(35,11),'#6c391b',1.2);
    path([36,-4.5,42,1,36,6.5,38.8,1],
      gradient(36,-4,36,7,'#b3ffff','#35ebfc','#197ca3','#8bfffa'),'#0b5d74',.62);
    line([36,-4.3,39.4,1,36.2,6.2],'#deffff',.95);
    line([37,-5,43,-.8,41,5.3,37.5,6.6],'#fff2ae',.75);
    light(40,0,9,10,'#61faff',.37);
    star(81,tip-9,2.9,.86);
  }

  // 光印沿两处榫口的连线居中。背面的羽纹、正面的星芒分开绘制，保留实物切边。
  function jointLight(t,gap,drift,open,age,draw){
    const pulse=.5+.5*Math.cos(t*tau/2);
    const shot=ease(0,.05,age)*(1-ease(.05,.31,age));
    const ignition=Math.sin(Math.PI*ease(.38,1.035,open))**2;
    const glow=.58+.27*pulse+.32*ignition+.39*shot;
    const flight=clamp((age-.045)/.223);
    const pendant=.73+.27*clamp(draw); // 弓弦回弹时给下沿让出空间
    return {x:39+gap*.5,y:drift*.5,gap,drift,t,glow,shot,ignition,pendant,flight,
      thread:ease(.01,.55,open),show:ease(.17,.8,open),spread:.56+.44*open+.17*shot};
  }

  function haloBehind(j){
    const {x,y,gap,t,glow,thread,show,spread}=j;
    // 抵消原画横纵缩放差，让光印保持自身比例。
    group(x,y,spread,spread*(1.49/1.075),0,thread,()=>{
      light(0,0,18,16,'#173644',.94);
      light(0,0,13,11,'#04345c',.99);
      light(0,0,10,10,'#0082bc',.51*glow);
      group(0,0,1,1,0,show,()=>{
        // 星芒向两侧舒展，弓臂闭合时先收拢小翼。
        const fan=.52+.48*show+.09*j.ignition;
        for(const s of sides) group(0,-7,s*fan,1,-s*.09*j.shot,1,()=>{
          ctx.translate(0,7);
          const feather=gradient(3,-7,6,-14,'#ff991c','#fff9a9','#fffefa');
          path([.5,-7,3.2,-10.2,8.6,-13.5,6.9,-10.5,10,-11.2,7.6,-8.8,3.6,-8.9],
            feather,'#a95c15',.63);
          path([1.9,-7.4,6.9,-9.2,9.1,-8.3,5.5,-7.3], '#ffeda4','#b87121',.44);
          star(8.5,-12.3,1.6+.6*j.shot,.64);
        });
        path([0,-6.5,-2.1,-10.6,0,-16.7,2.1,-10.6],'#fffcdc','#d08617',.78);
        group(0,0,1,j.pendant,0,1,()=>{
          for(const s of sides) group(0,0,s,1,0,1,()=>{
            line([1.5,7,5,7.6,8.7,6.7],'#ffda6c',.93);
            line([1.3,9.9,5.6,9.1,10.2,6.1],'#fff1ac',.63);
          });
          path([0,7.6,1.6,10.2,0,14.3,-1.6,10.2],'#fffbd8','#c67818',.63);
        });
        star(0,-13.5,2.3+.45*Math.cos(t*tau),.87);
      });
    });
    group(x,y,1,1,0,thread,()=>{
      const axis=[-gap/2,-y,gap/2,y];
      line(axis,'#168699',3.45);
      line(axis,'#55f6ff',2.15);
      line(axis,'#f7fff9',1.1);
    });
  }

  function haloHeart(j){
    const {x,y,glow,shot,show,spread,thread,t}=j;
    group(34,0,1,1,0,thread,()=>{
      ctx.globalCompositeOperation='screen';
      light(0,0,10,9,'#28eaff',.61*glow);
      light(j.gap+5,j.drift,6,7,'#4dfaff',.64*glow);
    });
    group(x,y,1,1.49/1.075,0,show,()=>{
      ctx.globalCompositeOperation='screen';
      light(0,0,19,2.6,'#6afcff',.71*glow);
      light(0,-11,13,8,'#ffba1a',.65*glow);
      light(0,9*j.pendant,10,6,'#ffbc2c',.5*glow);
      light(0,-4,3.2,21,'#ffdd48',.92*glow);
      light(0,0,8,10,'#ffa522',.58*glow);
      light(0,0,5,7,'#fff9be',.89*glow);
      ctx.globalCompositeOperation='source-over';
      const h=spread*(5.35+glow*1.95);
      path([0,-h,1.05,-1.5,3.6,0,1.05,1.5,0,h,-1.05,1.5,-3.6,0,-1.05,-1.5],
        '#fff7a6','#e59926',.65);
      star(0,0,2.6+glow*1.25,1);
      star(0,0,7.6,shot);
      star(0,0,7,j.ignition*.82);
      for(let i=0;i<3;i++){
        const u=(t*.5+i/3)%1;
        star(Math.sin(i*2.4+u*2)*8,-8-13*u,1.05+.47*shot,Math.sin(Math.PI*u));
      }
    });
  }

  // 离弦闪光沿同一条金臂弧线掠过。
  function tipGleam(tip,j){
    const u=j.flight;
    if(u<=0 || u>=1) return;
    const x=39+37*u;
    const y=tip*gildedProfile((x-37)/39);
    const brightness=Math.sin(u*Math.PI)**.6;
    group(x,y,1,1,0,j.show*brightness,()=>{
      ctx.globalCompositeOperation='screen';
      light(0,0,11,9,'#ffc543',.97);
      star(0,0,4.2,1);
    });
  }

  // 弓心先离座，弓梢和光翼稍后跟上。所有位移都服从当前交接进度，中途反向时不换动画。
  // 同一发箭共用一只时钟。弦先弹回，弓心短促下沉，最外侧飞羽迟一点舒开。
  function impulse(age,from,peak,end){
    return ease(from,peak,age)*(1-ease(peak,end,age));
  }

  // 交互分镜和 BowMotion::StringProfile 共用从弦心到弦钉的横向比例。
  function stringDepth(u,ty,ny,bend){
    return ny+u*(ty-ny+bend*(1-u)**3);
  }

  function luminousString(t,tx,ty,ny,open,draw,load,age,bend=0){
    const segments=bend?16:1;
    const string=[];
    for(let i=-segments;i<=segments;i++){
      const u=i/segments;
      string.push(tx*u,stringDepth(Math.abs(u),ty,ny,bend));
    }
    line(string,'#4b2d28',2.5);
    line(string,'#fffad0',1.28);
    if(open<=0) return;
    const taut=ease(.16,1,draw);
    const fire=1-ease(0,.24,age);
    for(const sign of sides) group(0,0,sign,1,0,open,()=>{
      const dy=ty-ny, span=Math.hypot(tx,dy);
      group(0,ny,1,1,Math.atan2(dy,tx),1,()=>{
        // 在原有直弦坐标中偏移每个采样点，金线和光点跟随相同的余振。
        const point=u=>{
          const shift=bend*u*(1-u)**3;
          return [span*u+shift*dy/span,shift*tx/span];
        };
        const core=[];
        for(let i=0;i<=segments;i++) core.push(...point(i/segments));
        line(core,'#55e8ff28',10+4*fire);
        line(core,'#62f4ff50',6);
        line(core,gradient(0,0,span,0,'#e29631','#29beee','#16cfee','#00b5df','#e9a942'),3.35);
        line(core,gradient(0,0,span,0,'#fff596','#ffffff','#ddffff','#ffffff','#fff5a7'),1.9);
        // 弓弦两端缠金，亮点在满弦时向箭尾汇聚，松弦时反向掠过。
        for(const f of [.10,.88]) for(let i=-1;i<=1;i++){
          const [x,y]=point(f);
          const cx=x+i*2.65;
          line([cx-1.1,y+1.8,cx+1.1,y-1.8],'#9f551b',1.15);
          line([cx-.95,y+1.65,cx+.9,y-1.7],'#ffe78c',.83);
        }
        group(0,0,1,1,0,taut*load,()=>{
          const u=(t*.5+.13)%1;
          const x=span*(.91-.82*u);
          const strength=Math.sin(Math.PI*u);
          light(x,0,20,5,'#72ffff',.7*strength);
          group(x,0,1,1,0,strength,()=>path([-10,0,0,-1.9,10,0,0,1.9],'#ffffe6'));
          star(x,0,3.6,strength);
          for(const f of [.23,.72]){
            const px=f*span;
            path([px-4.5,0,px,-2.65,px+4.5,0,px,2.65],'#fff9c9','#cf8a2b',.88);
            path([px-2.3,0,px,-1.3,px+2.3,0,px,1.3],'#2ccbe5');
          }
        });
        const u=clamp(age/.19);
        const wave=Math.sin(Math.PI*u);
        const [x,y]=point(u);
        light(x,y,17,6,'#e5ffff',wave);
        star(x,y,4.4,wave);
      });
    });
    light(0,ny,15,9,'#ffdb58',open*(.3+.4*taut));
    star(0,ny,3.8,open*taut);
  }

  // 弦钉和弓梢共用原画里 (76, tip) 的挂点。末端沿弓背长出细长的白金花翎。
  function sacredTip(t,tip,open,age,motion,lever){
    const show=ease(.08,.92,open);
    if(!show) return;
    const beat=.5+.5*Math.cos((t-1.88)*tau/2);
    const pulse=Math.sin(Math.PI*clamp((age-.12)/.26));
    const spread=show*(.91+.1*beat+.13*pulse);
    group(76,tip,1/lever,1,0,show,()=>{
      light(1,0,16,18,'#082d42',.81);
      light(5,-9,17,22,'#0ef9ff',.33+.2*beat);
      group(0,0,.575+.15*spread,.36+.58*spread,.048-.038*motion.follow,1,()=>{
        // 反曲的羽刃从原有金色尖角延伸，镂空处透出蓝光。
        path([-6,1,1,-4,8,-14,13,-29,15,-18,12,-8,17,-12,13,-4,6,4,0,6],
          gradient(0,-24,10,4,'#fffad6','#f4ad3d','#a04520','#ffd059','#fff6bd'),'#653619',1.75);
        path([1,0,8,-12,13,-26,11,-11,8,-5,12,-7,7,0],
          gradient(9,-26,9,0,'#ffffff','#e5ffff','#6affff','#2189c2'),'#965121',.92);
        line([2,-1,9,-12,12,-22],'#fffde6',1.32);
        path([-5,-2,3,-12,5,-22,7,-14,4,-5,0,-1],brass(-19,19),'#843f1d',1.02);
        path([-2,-3,4,-15,4,-9,1,-4],'#fff9ce');
        line([1,4,7,2,13,-5],'#ffffdf',1.32);
        const distance=(9.7+2.85*beat+1.7*motion.recoil)*ease(.14,.82,show);
        light(13,-30,7,12,'#ffee95',.58);
        line([13,-27,13,-30-distance],'#ffefa278',.7);
        group(13,-29-distance,1.26,1.02,.18,1,()=>{
          light(0,0,10,16,'#ffc243',.7);
          path([0,-7.8,2.8,0,0,5,-2.8,0],'#fff8b6','#bf741d',1.04);
          path([0,-5.6,1.2,0,0,2.8,-1.2,0],'#f9ffff');
          star(.2,-1,2.5+beat,.91);
        });
      });
      crystal(0,0,4.35,6.45);
      light(0,0,9,10,'#66faff',.28+.21*beat);
      star(-1.2,-2.4,2.5+.8*beat,.95);
      star(0,0,8,pulse);
    });
  }

  // 箭杆、刃面和尾羽共用两个锚点。只有中段随拉距显露，镞与翎的轮廓始终保持。
  function paintBolt(pen,arrow,power){
    const {tip,nock,scale}=arrow;
    const length=nock-tip;
    const color=(x,y,x2,y2,...colors)=>{
      const g=pen.createLinearGradient(x,y,x2,y2);
      colors.forEach((c,i)=>g.addColorStop(i/(colors.length-1),c));
      return g;
    };
    const shape=(points,fill,edge,width=.85)=>{
      pen.beginPath();pen.moveTo(points[0],points[1]);
      for(let i=2;i<points.length;i+=2) pen.lineTo(points[i],points[i+1]);
      pen.closePath();
      if(edge){pen.lineWidth=width;pen.strokeStyle=edge;pen.stroke()}
      pen.fillStyle=fill;pen.fill();
    };
    const pair=draw=>{
      for(const side of sides){
        pen.save();pen.scale(side,1);draw();pen.restore();
      }
    };
    const ward=(x,y,w,h)=>{
      shape([x,y-h,x+w,y,x,y+h,x-w,y],'#ffd878','#724120',1.32);
      shape([x,y-.73*h,x+.72*w,y,x,y+.73*h,x-.72*w,y],color(x,y-h,x,y+h,'#eaffff','#37e8f2','#005179'),'#0e5570',.53);
      shape([x-.43*w,y,x,y-.53*h,x+.2*w,y],'#ffffff');
    };
    const edge='#462a28';
    pen.save();
    pen.translate(0,tip);
    pen.scale(scale,1);
    pen.lineJoin='round';
    const gilt=color(-3.7,0,3.7,0,'#844326','#ffb23f','#ffed93','#fffcea','#f6b83c','#8a431e','#ffe6a2');
    // 蓝钢箭杆，两边包金，中间留一道透光的冰晶槽。
    shape([-2.45,13,2.45,13,2.08,length-.9,-2.08,length-.9],gilt,edge,1.65);
    shape([-1.42,17,1.43,17,1.09,length-5,-1.06,length-5],color(-1.3,0,1.3,0,'#053348','#0e8ea8','#80fcff','#056485'),'#5a391a',.58);
    shape([-.52,21,.32,21,.35,length-8,-.38,length-8],power>.45?'#edffff':'#85b4b8');
    // 科技形态与神明形态共享镞芯，接管时白金护刃从镞芯两侧张开。
    const quill=color(2,6,8,28,'#fffbea','#f6c554','#fff3a7','#b26427','#ffda74');
    const ice=color(0,2,1,23,'#ffffff','#bbffff','#29dbea','#1470a5','#0c445d');
    pair(()=>{
      const w=.5+.5*power;
      pen.save();pen.scale(w,1);
      shape([2,7,7.2,15,11.8,27,7.3,23,5.5,25.8,3.3,20],quill,edge,1.6);
      shape([4.3,11.7,6.1,16,10.1,24.1,7,21.2,5,22.3],ice,'#7b4a19',.6);
      shape([5,14,7.6,18.2,10.4,24.3,7.9,21.9],'#fffbe6');
      shape([2,15,4.7,20.1,6.1,27,2.5,24.1,1.1,21],gilt,edge,.93);
      pen.restore();
    });
    shape([0,0,6.1,15.5,3.1,21.4,0,24.8,-3.1,21.4,-6.1,15.5],gilt,edge,1.74);
    shape([0,.15,-.85,16,-5.4,15.5],'#fffce1');
    shape([0,1,5.17,15.35,.5,17.8],'#e9a743');
    shape([0,3.25,4.45,15.7,0,21.6,-4.45,15.7],ice,'#163745',1.08);
    shape([0,3.4,0,16,-3.65,15.55],'#f6ffff');
    shape([.1,5.7,3.9,15.6,.2,17.8],'#28cddb');
    shape([0,15.9,3.8,15.7,0,21],'#0a71aa');
    shape([-.27,6.2,.39,6.2,.4,19,-.25,20],'#fcffff');
    shape([-3.2,23,0,25,3.2,23,2.6,27.4,0,29,-2.6,27.4],gilt,edge,1);
    ward(0,24.2,2.53,3.45);
    // 头箍、尾箍与双翼状尾羽。尾端的金色缺口精确落在弦心。
    for(const root of [28,length-28]){
      for(const d of [0,2.05]){
        const y=root+d;
        shape([-2.83,y-1.3,2.83,y-.1,2.83,y+1.25,-2.83,y+.09],gilt,'#71371e',.68);
      }
    }
    pen.translate(0,length);
    pair(()=>{
      shape([1.6,-25.4,6.1,-18,7.55,-7.2,4.85,-8.2,6.9,-2,1.65,-6.6],
        color(1,-25,6,-4,'#ffe394','#fffce6','#ffd96b','#ac5e29'),edge,1.56);
      shape([2.24,-21.7,4.96,-17,6.45,-9.2,2.4,-12.92],ice,'#95642d',.58);
      shape([2.6,-18.9,5.35,-11.08,3.5,-12.3],'#d9ffff');
      shape([2,-10.8,4.23,-9.09,5.73,-4.33,1.63,-7.18],'#fff9cd');
    });
    shape([0,-20.1,2.48,-12.8,1.89,-.3,0,-1.5,-1.89,-.3,-2.48,-12.8],gilt,edge,1.14);
    ward(0,-10.1,2.16,5.97);
    pen.restore();
  }

  // 满弦时两股光从尾羽沿金杆汇到箭镞。轻触发射后，星芒留在镞尖，风痕向两侧散开。
  function nockedBolt(arrow,t,age,load,lift){
    if(!load) return;
    const {tip,nock}=arrow;
    const gather=ease(.53,.96,load);
    const beat=.5+.5*Math.sin(t*tau);
    const power=lift*gather;
    const lock=impulse(age,.56,.717,.79);
    group(0,0,1,1,0,load,()=>{
      group(0,tip,1,1,0,power,()=>{
        light(0,10,22,22,'#12385a',.95);
        light(0,10,15,21,'#29eaff',.71+.18*beat);
        light(0,4,8,15,'#fff3a4',.74);
        for(const s of sides) light(s*8,21,7,5,'#42f9ff',.53);
      });
      paintBolt(ctx,arrow,power);
      group(0,0,1,1,0,power,()=>{
        const pulse=(t*1.5+.19)%1;
        const length=nock-tip;
        const y=nock-6-(length-14)*pulse;
        const brightness=Math.sin(Math.PI*pulse);
        for(const s of sides) group(0,0,s,1,0,1,()=>{
          light(3.25,y,6,14,'#36eafa',.87*brightness);
          group(0,y,1,1,0,brightness,()=>path([1.8,5,4.1,0,2,-12,2.35,0],'#dcffff'));
          star(3.1,y,1.84,brightness);
          star(8.2,tip+20,1.62+.68*beat,.82);
        });
        light(0,nock-7,9,10,'#58faff',.32+.16*beat);
        light(0,tip+3,12,12,'#ffe583',.43+.19*beat+.38*lock);
        glint(0,tip,8.8+2.5*beat+7*lock,6.2+1.4*beat+4*lock,.95);
        glint(0,nock,6+6*lock,4+4*lock,.68+.21*beat);
      });
    });
  }

  // 钟盘上的光冠和弓座保持不同的高度。最亮的竖线落在箭的中轴上。
  function crown(lift,flare,motion){
    const show=ease(.42,.99,lift);
    group(0,-6*lift-motion.wings*.29,.62,.61,0,show,()=>{
      light(0,-77,53,47,'#f2b535',.35);
      const gold=gradient(0,-82,0,-47,'#ffffe7','#ffd168','#f9db7400');
      for(const s of sides) group(0,0,s,1,0,1,()=>{
        for(const r of [75,78]){
          ctx.beginPath();ctx.arc(0,0,r,-Math.PI/2+.073,-.78);
          ctx.strokeStyle=gold;ctx.lineWidth=r===75?1.2:.68;ctx.stroke();
        }
        for(let i=1;i<6;i++){
          group(0,0,1,1,i*.124,1,()=>{
            if(i===3) path([0,-81,2,-76,0,-72,-2,-76],'#fff6ab','#b96a2d',.77);
            else line([0,-77,0,-80],'#fff6ac',.94);
          });
        }
        path([1,-78,5,-85,12,-89,8,-82,15,-84,10,-79,3,-76],
          gradient(0,-89,0,-75,'#fffef0','#ffca59','#fff9c1'),'#b6731a',.85);
      });
      light(0,-80,4,38,'#ffda7e',.82);
      star(0,-82,2.8+motion.rise+2*flare,.67);
    });
  }

  function radiance(t,lift,flare,motion){
    // 展开的钟盘对应「降临」。亮起刻度只表示接手，未施放神迹。
    const glow=lift*.19+flare*.49;
    group(0,-10*lift,.82,.77,0,glow,()=>{
      for(const s of sides){
        group(0,0,s,1,0,1,()=>{
          for(let i=0;i<4;i++){
            const x=9+i*16+Math.sin(.8*i+t*tau/6)*6;
            path([x*.4,1,x-5,-160,x+9,-160,x*.4+2,0],
              gradient(0,-158,0,0,'#ffea9800','#ffe58040','#fffed597'));
          }
        });
      }
      for(const r of [58,64]){
        ctx.beginPath();
        ctx.arc(0,0,r,0,tau);
        ctx.lineWidth=r===58?.8:1.15;
        ctx.strokeStyle='#ffe898';
        ctx.stroke();
      }
      for(let i=-14;i<=14;i++){
        group(0,0,1,1,i*tau/60,1,()=>{
          line([0,-64,0,i%5?-60:-56],'#fff6ca',i%5?.9:1.8);
        });
      }
      star(0,-64,5.1,1);
    });
    crown(lift,flare,motion);
    sprite('aura',0,-9*lift,.86-.06*lift,.86-.08*lift,0,.76-.32*lift);
    light(0,3,87,25,'#0c2338',.52*lift);
    group(0,-9*lift,.84,.65,0,flare*.62,()=>{
      ctx.beginPath();
      ctx.arc(0,0,26+71*lift,0,tau);
      ctx.strokeStyle='#ffeda2';ctx.lineWidth=1.6;ctx.stroke();
      light(0,0,95,118,'#fff6b2',.67);
    });
  }

  function altar(t,p,motion,age){
    const shown=ease(.36,.79,p);
    if(!shown) return;
    const {height,rise}=motion;
    const ripple=ease(0,.14,age)*(1-ease(.14,.53,age));
    group(0,0,1,1,0,shown,()=>{
      // 城墙上的影子不随圣弓同向移动。离座越高，影子越散、越淡。
      light(0,22,110+height*1.2,25,'#051524',.89);
      for(const s of sides) group(0,0,s,1,0,1,()=>{
        light(47,23,55,12+height*.25,'#021429',.7-.08*rise);
        light(78,23,24,8+height*.3,'#071523',.65-.11*rise);
      });
      light(0,64,83,11,'#0bf9f6',.43+.1*ripple);
      sprite('seal',0,50,.91,.41,0,.93);
      // 法阵中心固定，只有应弦而生的一圈涟漪向外散开。
      if(age<.54){
        const u=clamp(age/.54);
        ctx.beginPath();
        ctx.ellipse(0,64,20+58*u,3.2+6*u,0,0,tau);
        ctx.lineWidth=1.25-u*.9;ctx.strokeStyle='rgba(255,237,148,'+(.85*Math.sin(Math.PI*u))+')';ctx.stroke();
      }
      for(let i=0;i<12;i++){
        const u=(t/2+i*.38196)%1;
        const x=Math.sin(10.3*i+.4)*53;
        const top=62-u*(25+Math.cos(18*i)*7);
        if(Math.abs(x)<9) continue;
        line([x,top,x,64],gradient(0,top,0,64,'#8bffff00','#5affff33','#bcfffba6'),.6);
        star(x,top,1.24,.94*Math.sin(Math.PI*u));
      }
    });
  }

  // 两条贝塞尔曲线共用尖端和根部，形成沿运动方向收尖的光刃。
  function paintBlade(pen,root,edge,end,back,ink){
    pen.beginPath();pen.moveTo(...root);
    pen.bezierCurveTo(...edge,...end);pen.bezierCurveTo(...back,...root);
    pen.fillStyle=ink;pen.fill();
  }

  function plume(root,edge,tip,back,ink){
    paintBlade(ctx,root,edge,tip,back,ink);
  }

  function glint(x,y,w,h,opacity){
    group(x,y,w,h,0,opacity,()=>{
      path([0,-1,.052,-.13,.14,-.052,1,0,.14,.052,.052,.13,0,1,-.052,.13,-.14,.052,-1,0,-.14,-.052,-.052,-.13],'#fffce0');
    });
  }

  function arrowWake(age,sacred){
    if(age<=0 || age>=.19) return;
    // 弓弦卸力的气浪沿墙向两侧消散，弓心与离去的尾羽之间留空。
    const u=1-(1-age/.19)**3;
    const pulse=impulse(age,0,.033,.19);
    for(const side of sides) group(0,-18-12*u,side*(.25+.75*u),.8+.2*u,0,pulse*(sacred?1:.44),()=>{
      const edge=gradient(4,0,80,0,'#ffffeb00','#fffde1','#e0ffff','#adffff00');
      plume([5,2],[27,0,59,-9],[81,-26],[62,-5,28,4],edge);
      plume([18,8],[37,6,59,2],[72,-6],[53,6,41,8],'#fff1ad');
      if(!sacred) return;
      for(let i=0;i<4;i++){
        const x=18+12*i+(i%2)*6*u;
        const y=-x*x*.0035+(i%2?6:-7)*u;
        star(x,y,1.4+i%2,.95);
      }
    });
  }

  // 飞箭可直接绘制或先经过状态字遮罩。各层共用画笔，分别从箭尖和弦槽定位。
  function facet(pen,x,y,w,h,fill,edge){
    pen.beginPath();pen.moveTo(x,y-h);pen.lineTo(x+w,y);pen.lineTo(x,y+h);
    pen.lineTo(x-w,y);pen.closePath();
    if(edge){pen.strokeStyle=edge;pen.lineWidth=1.15;pen.stroke()}
    pen.fillStyle=fill;pen.fill();
  }

  function pointLight(pen,x,y,w,h){
    facet(pen,x,y,w,.67,'#fff5c4');
    facet(pen,x,y,.79,h,'#ffffec');
    facet(pen,x,y,1.8,2,'#ffffff');
  }

  // 箭尖两边只留贴刃的折光。尾羽缩小复用同一笔短斜切，左右错开。
  function windStrokes(pen,age,sacred,power=ease(0,.032,age)){
    if(!power) return;
    // 与 ArrowTrail 每秒 50 帧、30 / 8 帧循环一致。机弓只留淡暖色折光。
    const phase=age*50%(sacred?30:8);
    pen.save();
    pen.globalAlpha*=power*(sacred?1:.68);
    // 两片紧贴刃面的白金折光只占箭头的长度。
    for(const s of sides){
      pen.save();
      pen.scale(s*(sacred?1:.69),1);
      const tint=pen.createLinearGradient(0,1,0,28);
      tint.addColorStop(0,'#ffffff00');
      tint.addColorStop(.47,sacred?'#eaffff':'#fffbdd');
      tint.addColorStop(1,'#ddffff00');
      if(sacred) paintBlade(pen,[0,-3],[6,4,14,16],[16,29],[10,17,4,9],'#60efff6b');
      paintBlade(pen,[0,-3],[5,4,12,15],[14.5,28],[9,15,3.8,7],tint);
      pen.restore();
    }
    // 单侧短促的气压纹先离开刃口，再向外消散。尾端始终留在箭杆上半部。
    const pulse=sacred ? phase/7.5 : phase/4;
    const u=pulse%1;
    const alpha=impulse(u,.025,.29,.9)*(sacred ? 1 : .54);
    if(alpha>.001){
      const x=(sacred?10:7)+9*u, y=6+31*u;
      pen.save();
      pen.scale(Math.floor(pulse)%2===0?1:-1,1);
      pen.translate(x,y);
      pen.globalAlpha*=alpha;
      const shade=pen.createLinearGradient(-4,-6,7,7);
      shade.addColorStop(0,'#fffdeb00');
      shade.addColorStop(.36,'#fffff4');
      shade.addColorStop(.68,sacred?'#b0ffff':'#fff4dc');
      shade.addColorStop(1,'#dbffff00');
      if(sacred) paintBlade(pen,[-5,-8],[1,-5,5,2],[8,9],[2,4,-2,-1],'#4cecff82');
      paintBlade(pen,[-5,-8],[2,-3,6,3],[8,9],[4,5,-1,-2],shade);
      if(sacred) paintBlade(pen,[0,-8],[3,-7,5,-5],[7,-1],[4,-4,2,-6],'#ffffeac9');
      pen.restore();
    }
    pen.restore();
  }

  // 只在离弦时点亮一次日晷金印。印留在墙沿，箭穿过后不再重复。
  // 此处使用箭尖坐标。把飞过的距离加回来，镜头跟随时也不会把印带走。
  function sunSeal(pen,dt,front){
    const turn=-1;
    if(dt<=0 || dt>=sealLife) return;
    const u=dt/sealLife;
    const open=1-(1-u)**3;
    const radius=7+36*open;
    const phase=turn*(.57-.56*open);
    pen.save();pen.translate(0,dt*arrowSpeed);pen.rotate(.149*turn);
    pen.globalAlpha*=impulse(u,0,.166,1)**.74;
    const arc=(r,a,b,color,width)=>{
      pen.beginPath();pen.ellipse(0,0,r,r*.298,0,a,b);
      pen.lineWidth=width;pen.strokeStyle=color;pen.stroke();
    };
    if(front){
      // 近侧金线只掠过箭杆，让箭镞和尾羽始终清楚。
      pen.globalAlpha*=ease(.022,.038,dt)*(1-ease(.077,.098,dt));
      const mid=tau*.25;
      arc(radius,mid-.42,mid+.42,'#ffcd69',1.9);
      arc(radius,mid-.42,mid+.42,'#fffde0',1);
      paintGlow(pen,0,radius*.298,7,4,'#fff6a4',.84);
      pen.restore();
      return;
    }
    paintGlow(pen,0,0,radius*1.34,19,'#046386',.43);
    paintGlow(pen,0,0,radius*1.31,16,'#ffdb62',.48);
    arc(radius,0,tau,'#b06624a8',3.1);
    arc(radius,0,tau,'#fff8bc',1.42);
    // 侧面的辉光在金印张开时向外一掠，留下短暂的弯月形风切。
    pen.save();pen.globalAlpha*=impulse(u,0,.19,.62);
    for(const s of sides){
      pen.save();pen.scale(s,1);
      const r=radius+8;
      const glint=pen.createLinearGradient(r-14,0,r+11,0);
      glint.addColorStop(0,'#fff6c500');glint.addColorStop(.62,'#fffbd4');
      glint.addColorStop(1,'#abffff00');
      paintBlade(pen,[r-15,-12],[r+5,-7,r+12,6],[r-11,11],[r+9,4,r+1,-7],glint);
      pen.restore();
    }
    pen.restore();
    arc(radius*.72,0,tau,'#b8ffff',.85);
    const breakUp=ease(.37,.96,u);
    for(const s of sides){
      const a=s*tau*.25;
      arc(radius*.89,a-.51,a+.51,'#ffed92',.69);
    }
    for(let i=0;i<8;i++){
      const a=phase+i*tau/8;
      const span=(tau/16-.07)*(1-breakUp);
      const mid=a+tau/16;
      arc(radius+3.5+breakUp*6,mid-span,mid+span,i%2?'#fffce3':'#ffe27e',.79);
      const x=Math.cos(a)*radius,y=Math.sin(a)*radius*.298;
      const major=i%4===0;
      facet(pen,x,y,major?3.4:1.65,major?6.8:2.55,'#fff7ba','#ab6622');
      if(major){
        facet(pen,x,y,2,4.95,'#52faff','#ffffd7');
        paintGlow(pen,x,y,12,13,'#ffce43',.66);
        pointLight(pen,x,y,11,9);
      }
    }
    for(let i=0;i<12;i++){
      const a=i*tau/12-phase;
      const r=radius+(.5+open)*(4+i%4*1.6);
      const x=Math.cos(a)*r, y=Math.sin(a)*r*.42;
      if(i%3===2){
        pen.beginPath();pen.moveTo(x,y);pen.lineTo(x*.86,y*.7);
        pen.strokeStyle='#fff7cd';pen.lineWidth=.56;pen.stroke();
      }
      facet(pen,x,y,.65+i%2*.46,1.7+i%3*.75,i%3?'#fff7bd':'#bcffff');
    }
    pen.restore();
  }

  // 把光刻进镞芯和两片白金护刃，不在箭头两侧另挂发光体。
  function relicLight(pen,age){
    for(const s of sides){
      pen.save();pen.scale(s,1);
      paintGlow(pen,7,17,7.5,10,'#35ebff',.61);
      paintBlade(pen,[1.5,6],[4,10,8,15],[11.5,25],[7,16,4,13],'#f6ffff');
      pen.restore();
    }
    paintGlow(pen,0,4,8.5,15,'#fff0a2',.76);
    facet(pen,0,3,1,14.5,'#ffffeb');
    facet(pen,0,14,1.15,6.4,'#edffff');
    pen.save();pen.rotate(-.28);
    pointLight(pen,0,0,6.6,3.4);
    // 图集中只烘焙静态刃光，游戏用共享的星芒精灵单独控制明暗。
    if(age!==undefined){
      const beat=.5+.5*Math.cos(32*age);
      pen.globalAlpha*=beat*beat;
      pointLight(pen,0,1,5.6,9.45);
    }
    pen.restore();
  }

  function arc(r,a,b,ink,w){
    ctx.beginPath();
    ctx.arc(0,0,r,a,b);
    ctx.strokeStyle=ink;ctx.lineWidth=w;ctx.stroke();
  }

  function dialSector(i,pulse){
    const warm=(i%2)===0;
    const accent=warm?'#ffe99a':'#acfffa';
    arc(79,-1.91,-1.23,'#ffdf84',.92);
    arc(83,-1.88,-1.26,'#fff8bb',.57);
    for(let k=-3;k<=3;k++){
      if(k===0) continue;
      group(0,0,1,1,k*Math.PI/32,.91,()=>{
        line([0,-80,0,k%2===0?-85:-83],accent,.8);
      });
    }
    // 与弓心同形的菱晶，每隔一个刻度嵌一对回折的羽纹。
    for(const s of sides) group(0,0,s,1,0,1,()=>{
      line([1.6,-82,7,-87,15,-87,21,-84,13,-84,8,-81],accent,.95);
      line([0,-74,6,-69,12,-64,18,-65,24,-68],accent,.72);
    });
    path([0,-93,4.5,-81,0,-73,-4.5,-81],'#254b5d','#ffe088',1);
    path([0,-89,2.3,-81,0,-76,-2.3,-81],accent);
    light(0,-81,10,13,warm?'#ffb739':'#59ffff',.41+.45*pulse);
    star(0,-81,2.7+3*pulse,.92);
  }

  function constellation(a,layer='all'){
    const {t,write,radius,cy,pulse}=a;
    if(write<=0) return;
    group(0,cy,radius,radius*a.aspect,0,write,()=>{
      if(layer==='all'||layer==='back'){
        light(0,0,126,112,'#0d3552',.87);
        light(0,-55,90,76,'#083354',.58);
        light(0,0,106,111,'#0f697e',.57);
        light(0,0,85,85,'#eab655',.20+.2*pulse);
        const half=Math.PI/2;
        for(const s of sides){
          group(0,0,s,1,0,1,()=>{
            const end=half-Math.PI*write;
            arc(87,end,half,'#704123',2.35);
            arc(87,end,half,'#ffebac',1.24);
            arc(72,end,half,'#ffe6a3',.8);
            arc(69.4,end,half,'#75ffff',.78);
            star(87*Math.cos(end),87*Math.sin(end),5,1-write);
          });
        }
      }
      // 外圈用城防钟刻，内圈两组相交的四边形反向转动。
      if(layer==='all'||layer==='outer') group(0,0,1,1,t*tau/24,write,()=>{
        for(let i=0;i<8;i++) group(0,0,1,1,i*tau/8,ease(i/32,.92,write),()=>dialSector(i,pulse));
      });
      if(layer==='all'||layer==='inner') group(0,0,1,1,-t*tau/48,.72*ease(.2,.9,write),()=>{
        for(let i=0;i<8;i++) group(0,0,1,1,i*tau/8,1,()=>{
          line([0,-67,67,0],'#ffde85',.9);
          line([0,-63,63,0],'#c4fffa',.57);
          line([-17,-48,0,-66,17,-48],'#fff8cb',1.05);
          light(0,-66,7,8,'#2eeaf7',.55+.4*pulse);
          star(0,-66,2.3+pulse*3,1);
          // 让内圈的光点沿现有连线经过相邻阵眼。
          const u=(t*.5)%1;
          star(67*u,-67*(1-u),1.65+pulse*1.64,Math.sin(Math.PI*u));
        });
        arc(48,0,tau,'#f5d085',.65);
      });
      if(pulse>0){
        ctx.globalCompositeOperation='screen';
        arc(87,0,tau,'rgba(255,214,104,'+(.38*pulse)+')',4.1);
        arc(69,0,tau,'rgba(118,254,252,'+(.45*pulse)+')',2.9);
      }
    });
  }

  function splinter(x,y,scale,twist,facet,alpha,cool){
    const w=3.7+Math.sin(facet)*1.1;
    group(x,y,scale,scale,twist,alpha,()=>{
      light(0,0,14,18,cool?'#49ffff':'#ffca57',.65);
      const peak=[.6,-10,w,-.7,w*.57,4,-1.6,10,-w,2];
      path(peak,cool?'#195a8b':'#be6b23','#714221',1.4);
      path([.6,-10,w,-.7,0,-1,-w,2],cool?'#a9fcff':'#fff8be');
      path([.6,-10,-.6,-.8,-w,2],'#fffde5');
      path([-.6,-.8,w,-.7,w*.57,4,-1.6,10],cool?'#26dfe4':'#ffe280');
      path([-.6,-.8,w*.57,4,-1.6,10],cool?'#1789bb':'#f6b344');
      line(peak.concat(peak.slice(0,2)),'#fff2a4',.73);
      star(-.7,-3.4,1.8+Math.cos(facet),.86);
    });
  }

  // 放箭时扁平的弦波追到弓梢为止。两侧光羽向上散开，给正中的飞箭留下净空。
  function burst(a){
    const {age,shards}=a;
    if(!shards || age<=0 || age>=.395) return;
    const wave=clamp(age/.28);
    const strength=impulse(age,.01,.071,.28);
    const spread=1-(1-wave)**2;
    const rx=11+100*spread, ry=5+20*spread;
    const level=-5-14*spread;
    for(const s of sides) group(0,0,s,1,0,shards,()=>{
      group(0,level,rx*.01,ry*.01,0,strength,()=>{
        const flash=gradient(0,0,100,0,'#ffcd5200','#fff9ac','#fffdec','#fff9a6');
        plume([3,-98],[55,-107,106,-66],[100,5],[98,-46,60,-103],flash);
        plume([100,1],[98,72,49,103],[1,96],[58,87,89,62],'#c3ffff');
        plume([29,91],[88,82,110,33],[92,-31],[106,25,78,77],'#4edfff');
        plume([78,-63],[93,-32,99,16],[75,47],[104,10,94,-47],'#fff1be');
      });
      light(rx,level,15,6,'#65efff',strength);
      glint(rx,level,11,6,strength);
      // 从两端沿翼缘拔出的金色细羽，长短错开。
      for(let i=0;i<5;i++){
        const u=clamp((age-.045-i*.014)/(.184+.016*i));
        if(u<=0 || u>=1) continue;
        const travel=1-(1-u)**2;
        const x=81+5*i+(17+7*Math.sin(i))*travel;
        const y=2-(66-6*i)*travel;
        const trail=1.06-.66*travel;
        group(x,y,trail,trail,.39+.07*i,Math.sin(Math.PI*u)**.68,()=>{
          const color=i%2?'#4efaff':'#ffd65e';
          const ink=gradient(0,17,0,-13,color+'00',color,'#ffffee');
          light(0,0,7,15,color,.69);
          plume([0,19],[-4,3,-3,-5],[1,-15],[2,-2,3,6],ink);
          plume([0,8],[-1,2,-2,-2],[1,-13],[.5,0,.7,2],'#ffffef');
        });
      }
    });
  }

  // 交接时光尘向阵眼汇聚。射击时少量金、蓝细芒从弓梢卷向外缘，避开箭尖。
  function sparks(a){
    const {age,write,shards,ignite}=a;
    if(!write || (ignite<.001 && age>.48)) return;
    for(const s of sides) group(0,0,s,1,0,1,()=>{
      if(ignite>.001){
        for(let i=0;i<14;i++){
          const u=clamp((write-.21*(i%4))/.66);
          if(u<=0||u>=1) continue;
          const angle=.18+1.17*(i%7)/7;
          const r=66+(1-u)*(62+(i%3)*11);
          const x=Math.cos(angle)*r+9*Math.sin(5*u+i), y=a.cy-Math.sin(angle)*r*.62;
          star(x,y,1.9+i%3*.62,ignite*Math.sin(Math.PI*u));
        }
      }
      if(age>.48||!shards) return;
      for(let i=0;i<13;i++){
        const u=clamp((age-.065-(i*7%13)*.007)/(.19+(i%4)*.045));
        if(u<=0||u>=1) continue;
        const k=1-(1-u)**2;
        const v=(i*5%13)/13;
        const x=96+(12+18*v)*k+4*Math.sin(i+7*u);
        const y=3-(66-41*v)*k-12*u+4*Math.cos(i*2);
        const fade=shards*Math.sin(Math.PI*u)**.72;
        const ink=i%3?'#ffcf5c':'#67fcff';
        group(x,y,1,1,0,fade,()=>{
          light(0,0,6,6,ink,.91);
          if(i%3===0) glint(0,0,4,7,.98);
          else path([0,-3,1.55,0,0,3,-1.55,0],i%2?'#fff5aa':'#b9ffff');
        });
      }
    });
  }

  function bowHeart(lift,flare){
    path([-16,-2,-8,-9,0,-18,8,-9,16,-2,9,6,0,16,-9,6],bronze(-15,30),'#612c1b',1.65);
    light(0,0,35,31,'#4cfff8',.24+.12*lift);
    crystal(0,-1,11.6,15.7);
    star(-4,-6,2.5+flare*5,.9);
  }

  return {
    tau,sides,clamp,ease,group,path,line,gradient,light,star,paintGlow,glint,impulse,
    innerLimb,outerLimb,bowHeart,haloHeart,haloBehind,jointLight,tipGleam,sacredTip,luminousString,stringDepth,
    paintBolt,nockedBolt,radiance,crown,altar,arrowWake,arrowSpeed,sealAt,sealLife,windStrokes,sunSeal,relicLight,
    dialSector,constellation,splinter,burst,sparks
  };
}

if (typeof module !== "undefined") module.exports = oathBowPaint;
