// 圣弓放箭。以弓心为零点，箭在空中以箭尖为零点，向局部 +X 飞行。
"use strict";
module.exports = function shotArt(p) {
  const {plate, mounted, wing, physicalBow, place, around, alpha, path, poly, line,
    dot, across, down, halo, shine, between}=p;
  const plateAt=(key,x,y,w,h,paint,ax=0,ay=0)=>plate("light",key,x,y,w,h,2,paint,ax,ay);
  const gold='#ffcb52', snow='#fffde3', mist='#92fafa';

  // 分开烘焙三对飞羽，铰点在距弓心 16 个设计单位处，左翼由同一组图镜像。
  for(let i=0;i<3;i++)
    plateAt('pinion-'+i,360,-36,151,143,()=>mounted(()=>wing(1,1,0,1,i*2,i*2+1)),376,74);
  // 箭离弦后弓梢短暂越过松弦位置，随后归位。保留原来的九张上弦图。
  for(let i=1;i<=3;i++)
    plateAt('spring-'+i,256,46,208,97,()=>mounted(()=>physicalBow(0,-.18*i,0,0)),360,74);

  plateAt('shot-core',-117,-119,234,177,()=>{
    halo(0,-1,115,48,'#ffa729',.61);
    halo(0,-8,53,49,'#ffe365',.92);
    halo(0,-26,17,86,'#85fffe',.8);
    halo(0,-1,48,16,'#ffffe5',1);
    for(const sign of [-1,1])place(0,0,sign,1,()=>{
      // 光柱沿真实离弦方向收尖。侧刃从弓晶向两端疾掠。
      poly([0,11,5,-11,2,-86,0,-114],down(-114,114,'#fffab800','#fffeda99','#fffdec'));
      path('M0 7Q18 0 112 -2Q29 -7 0 -5Z',across(0,112,'#ffffe8','#ffe47ee8','#ff974900'));
      path('M4 -4Q18 -27 38 -39Q15 -21 8 3Z',down(-39,42,'#ffe08722','#fffff5'));
      path('M4 0L45 25 9 2Z',across(4,41,snow,'#ffaf4000'));
      for(let i=0;i<9;i++){
        const x=between(5,48),y=between(-77,-14),r=between(.6,1.8);
        poly([x-r,y+r,x*1.39,y*1.32,x+r,y-r],i%3?'#ffe785ba':'#faffff94');
        if(i%3===0)shine(x,y,r*2.6,.87,i%2?mist:snow)
      }
      line(0,0,70,-1,snow,1.5);
    });
    shine(0,0,24,1,'#fffffb');
    dot(0,0,6,'#fffff6');
  });

  plateAt('shot-arc',-142,-107,284,151,()=>{
    // 弦压向箭头前方推开。只留两道不闭合的弧，避开箭身与落点。
    for(const s of [-1,1])place(0,0,s,1,()=>{
      path('M5 -69Q91 -70 132 25Q89 -64 5 -69Z',across(3,120,'#ffdc7200','#fff3bd','#ffe8913a'));
      path('M22 -65Q92 -53 123 12Q85 -52 22 -65Z',across(22,103,'#9cfffe50','#a6ffff','#affff600'));
      path('M3 -69Q76 -71 108 -13Q77 -59 10 -61Z',down(-72,42,'#fff8ad77','#fcb53f00'));
      path('M24 -73Q76 -65 106 -33',null,'#ffdc88c9',1.1);
      path('M40 -65Q94 -52 124 7',null,'#fffdf7e6',1.5);
      for(let j=0;j<10;j++){
        const a=.14+.12*j, x=Math.sin(a)*121,y=47-Math.cos(a)*121;
        around(x,y,a,()=>{
          if(j%4===1){
            poly([-3,0,0,-8,3,0,0,5],'#fff2ac','#ecae41',.8);
            shine(0,0,4,.92)
          }else line(0,-2.3,0,1,'#ffecaeed',1.3)
        })
      }
      for(let i=0;i<20;i++){
        const x=between(10,111),y=between(-94,-31)+.005*x*x;
        alpha(between(.35,.9),()=>line(x*.97,y+5,x,y,i%4===0?mist:snow,between(.65,1.6)));
      }
    });
  });
  plateAt('shot-star',-26,-26,52,52,()=>{
    halo(0,0,25,25,gold,.73);
    halo(0,0,12,12,'#fffdcf',.95);
    shine(0,0,12,.98,snow);
    around(0,0,Math.PI*.25,()=>shine(0,0,6,.95,mist));
    dot(0,0,2.6,'#ffffff')
  });
  plateAt('shot-feather',-12,-24,24,46,()=>{
    halo(0,0,10,20,'#ffdf66',.51);
    path('M0 15Q-6 7 -5 -1L-2 2 -5 -6Q-3 -16 2 -20Q1 -12 5 -6L3 -5 6 -4Q7 5 0 15Z',
      down(-20,35,'#e4fffd','#fff8c2','#ffc254'),'#f8bb57',.9);
    path('M-2 18Q2 6 1 -12',null,snow,1);
  });
  // 从实际碰撞点沿飞行方向碎开，中央留空让箭镞与受击目标可见。
  plateAt('shot-impact',-38,-39,76,65,()=>{
    halo(0,-3,22,19,'#ffbd37',.56);
    for(const s of [-1,1])place(0,0,s,1,()=>{
      path('M1 -6L0 -37 3 -16Z',down(-37,31,'#afffff8a','#ffffef','#ffe380'));
      path('M3 -7Q10 -17 25 -28L10 -11Z',down(-28,21,'#fffdd5','#fff9c7','#ffba29b3'));
      path('M5 -3L33 -11 17 -4Z',across(5,28,'#ffbc48bb','#fffece','#fffffe9e'));
      path('M8 2Q19 8 25 18L14 9Z',down(0,19,'#f2fff6','#ffd653c7'));
      path('M3 5L9 19 4 14Z','#fff8b7');
      path('M6 12Q25 7 18 -14Q27 6 6 12Z','#ffea97');
      for(const [x,y,r] of [[6,-24,2.1],[29,1,1.3],[11,17,1.75],[19,-9,1.2],[14,-23,1]])
        poly([x-r,y,x,y-r*1.8,x+r,y,x,y+r*1.8],x>17?snow:gold);
      shine(20,-17,4,.98,mist);
    });
  });
  plateAt('shot-trail',-162,-24,184,48,()=>{
    halo(-6,0,24,19,'#ffd351',.81);
    halo(-15,0,36,9,'#faffcd',.7);
    halo(-58,0,93,10,'#ffbb42',.72);
    poly([-158,0,-45,-4,-5,0,-45,4],across(-158,156,'#ffbf4600','#ffdf7b92','#ffffd4'));
    for(let s of [-1,1])place(0,0,1,s,()=>{
      path('M-8 2Q-48 14 -144 2Q-54 11 -8 2Z',across(-144,137,'#ffd85000','#ffd769','#ffffd9'));
      path('M-6 1Q-36 8 -113 1Q-40 5 -6 1Z',across(-115,109,'#affffc00','#acfffa','#ffffff'));
      for(let j=0;j<6;j++){
        const x=between(-118,-48),y=between(4,10);
        line(x-5,y+.5,x,y,j%2?'#fff4b5aa':'#d4ffffba',1.12);
      }
    });
    line(-112,0,-25,0,across(-112,87,'#fff8c000','#fffefd'),1.35);
    shine(-5,0,7,1,snow);
  });
};
