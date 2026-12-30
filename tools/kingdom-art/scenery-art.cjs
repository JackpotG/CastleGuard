// 水纹、烟、飘叶与路旗。与庭院共用一张图页，沿用原画的尺寸和支点。
"use strict";
module.exports = function scenery(p) {
  const {plate, flagCloth, lily, line, halo, path, down, across, flag} = p;
  const part=(key,x,y,w,h,draw,density=2)=>plate('district',key,x,y,w,h,density,draw);
  part('pennant',-2,-8,78,52,flagCloth);
  part('flag-pole',-18,-86,80,100,()=>flag(-8,0,.6,1,false));
  part('street-pole',-22,-97,44,110,()=>flag(0,0,.7,1,false));
  for(const flower of [true,false]){
    part(flower?'lily-flower':'lily',-14,-11,28,20,()=>lily(0,0,flower));
  }
  part('canal-ripple',-17,-3,34,6,()=>{
    const tint=across(-16,32,'#ffffff00','#ffffffa1','#ffffff','#ffffff00');
    path('M-16 0 Q-5 -1.9 16 0 Q-6 1.6 -16 0',tint);
  });
  part('canal-wake',-18,-7,36,14,()=>{
    path('M-3 -5Q-26 -3 -8 3 M-6 5Q4 7 15 2',null,'#c1fff1bc',1.05);
  });
  part('hearth-smoke',-20,-20,40,40,()=>{
    for(const [x,y,r] of [[-5,3,12],[4,-3,15],[-4,-6,10],[8,3,9]])
      halo(x,y,r,r*.88,'#fff4dc',.75);
  });
  part('lantern-glow',-25,-30,50,60,()=>{
    halo(0,0,24,29,'#ffa02c',.75);
    halo(0,0,10,14,'#ffffbc');
  });
  part('wind-leaf',-7,-5,14,10,()=>{
    path('M-5 1 Q-4 -5 6 -1 Q2 5 -5 1',down(-3,6,'#fff3a1','#dfae41','#8c581e'),'#653d2888',.6);
    line(-6,2,3,-1,'#fff0a1aa',.8);
  });
};
