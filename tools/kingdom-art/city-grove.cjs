// 丛叶以大明暗面为主，再用较小的叶簇打破轮廓。树干、分枝与低处的反光分开画。
"use strict";
module.exports = function grove(p) {
  const {place, path, poly, line, oval, dot, down, across, grad, radial, halo, floret, grass,
    alpha, castShade, rand, between, pick} = p;
  const colors=[
    ['#132f36','#214b46','#357053','#5e9957','#92b952','#c5d967','#f4e89b'],
    ['#1f393b','#2c5846','#527a45','#85a149','#aabd52','#d9cf68','#ffef9a'],
    ['#402f37','#704035','#975231','#c07833','#ea9b37','#ffc84d','#fff29c'],
    ['#132936','#204044','#2f6057','#448071','#6aa36a','#a7bd64','#d9de83']
  ];
  const turn=2*Math.PI;
  function crown(x,y,rx,ry,palette,level,density=1) {
    place(x,y,rx/30,ry/29,()=>{
      const f=colors[palette], base=level<1?0:1, mid=level<1?2:level+1;
      const outline=[];
      const n=20;
      for(let i=0;i<n;i++){
        const a=i*turn/n,r=between(26,31);
        outline.push(r*Math.cos(a),r*Math.sin(a)*.94);
      }
      poly(outline,down(-25,56,f[mid],f[base],f[0]),f[0],1.35);
      // 暗面留整块的树荫，受光处有更小的枝叶团。
      const blobs=[];
      for(let i=0;i<16;i++){
        const a=turn*(i+rand()*.32)/16;
        const X=Math.cos(a)*23,Y=Math.sin(a)*22;
        const v=between(6,10.5);
        blobs.push({X,Y,v});
        oval(X,Y,v,v*.86,f[base],null,1,a*.4);
      }
      const soft=radial(-12,-17,46,f[mid+1],f[mid],f[base+1],f[0]);
      for(const {X,Y,v} of blobs)oval(X-1,Y-1,v*.92,v*.87,soft);
      oval(-1,-1,29,28,soft);
      const clusters=[[-19,3,11],[-16,-11,13],[-4,-20,13],[14,-14,11],[-5,2,14],[10,9,9],[17,-4,10]];
      for(const [a,b,r] of clusters){
        const X=a+between(-4,4),Y=b+between(-3,3),light=(X*.65+Y);
        const k=light>8?mid-1:light<-15?mid+1:mid;
        const fill=grad(X-r*.65,Y-r,X+r*.3,Y+r*.98,f[Math.min(5,k+1)],f[k],f[Math.max(1,k-1)]+'66');
        const pts=[];
        for(let i=0;i<9;i++){
          const a=i*turn/9,dist=between(.67,1.14)*r;
          pts.push(X+Math.cos(a)*dist,Y+Math.sin(a)*dist*.81);
        }
        poly(pts,fill);
        for(let j=0;j<5;j++){
          const a=between(-3.3,-.24),d=between(.52,.97)*r;
          oval(X+d*Math.cos(a),Y+d*Math.sin(a)*.89,r*between(.21,.46),r*between(.18,.35),fill,null,1,between(-.9,.45));
        }
      }
      for(let j=0;j<19*density;j++){
        const a=between(-3.3,1.85),r=between(7,30),x=Math.cos(a)*r,y=Math.sin(a)*r*.9;
        const lit=x*.55+y< -7;
        const hue=lit?f[Math.min(6,mid+2)]:f[mid+1];
        const size=between(1.3,3.4);
        oval(x,y,size,size*.56,hue+(lit?'a2':'75'),null,0,between(-1.22,.82));
        if(lit&&j%3===0)oval(x+3,y-1,size*.66,size*.39,f[6]+'b3',null,0,-.6);
      }
    });
  }
  function tree(kind,shape=0){
    const lean=shape===1?-3:4;
    grass(-7,0,1.5);grass(8,2,2);
    path('M-17 2Q-5 -2 -7 -24L-25 -51 -22 -55 -5 -38 -7 -69 10 -68 6 -42 26 -58 28 -51 9 -28Q4 -6 17 2L7 1 2 5 -5 2Z',
      across(-11,25,'#704029','#b87738','#8d532d','#61362b','#422c2d'),'#43352e',1.2);
    path('M-14 2L-5 -11 -5 -22 -2 -11 -4 0Z M-8 -27L-20 -47 -8 -35Z','#efaf5c94');
    path('M6 -7L3 -21 4 -40 10 -38 7 -22Z M-1 2L1 -14 3 -4 9 2 2 1Z','#402d3299');
    line(6,-25,21,-40,'#58312d',3.6);
    line(-4,-20,-16,-32,'#8b5530',3);
    halo(0,-32,23,24,'#131f26',.58);
    if(shape===1){
      crown(2,-48,30,23,kind,0);crown(19,-61,23,23,kind,0);
      crown(-14,-65,26,21,kind,1);crown(lean,-89,25,29,kind,2);
      crown(-21,-49,18,14,kind,1);crown(7,-66,16,14,kind,1);
    }else{
      crown(6,-51,33,24,kind,0);crown(23,-65,25,21,kind,1);
      crown(-20,-59,28,20,kind,0);crown(15,-80,22,18,kind,1);
      crown(-17,-77,25,21,kind,2);crown(lean,-63,23,18,kind,1);
      crown(-4,-89,22,18,kind,2);
    }
    if(kind===2||kind===1)for(let j=0;j<7;j++){
      const x=between(-26,28),y=between(-86,-41);
      dot(x,y,2.2,kind===2?'#9c3a21':'#906328');
      dot(x-.65,y-1,1.6,kind===2?'#ff6b26':'#ffbf33');
      dot(x-1,y-1.6,.8,'#ffe695');
    }
    for(let j=0;j<4;j++)oval(between(-22,17),between(-3,4),2.6,1.3,pick(colors[kind].slice(3,6)),null,0,between(-.6,.7));
  }
  function hedge(kind,flowers) {
    crown(-11,-7,16,11,kind,0,.48);
    crown(10,-8,14,12,kind,1,.52);
    crown(-4,-14,14,10,kind,2,.41);
    if(flowers)for(let i=0;i<9;i++){
      const x=between(-22,17),y=-14+Math.abs(x)*.28+between(-4,2);
      floret(x,y,between(1.5,2.5),pick(['#f48654','#ffe293','#fff8ba']));
    }
  }
  function shadow(type) {
    if(type==='tree'){
      halo(27,5,61,25,'#1b2a37',.37);castShade(0,0,23,6,.42);
      line(1,0,31,5,'#362f3d45',7);
      oval(40,8,34,13,'#172d394d',null,0,.22);
      for(let i=0;i<10;i++){
        const a=turn*i/10;oval(42+30*Math.cos(a),10+10*Math.sin(a),8,5,'#1a344228');
      }
    } else if(type==='home'){
      halo(9,1,94,27,'#172238',.58);
      poly([-63,-24,29,-43,86,-24,103,3,72,14,-34,8],'#26273a4b');
      oval(0,0,66,9,'#14172e62');
    } else {
      castShade(3,0,24,7,.32);
    }
  }
  return {tree,hedge,shadow};
};
