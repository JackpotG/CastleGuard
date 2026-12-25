// 王城街道与沿街住户。设计坐标从城墙上沿向下量，独立于旧版整张城镇插画。
"use strict";

const avenue = {
  junctionY: 514,
  curbWidth: 13,
  // 城门、广场和桥面仍在同一中轴。只有横街退到建筑的台基以外。
  outline: 'M313 194H407L417 496H671Q686 496 686 511V518Q686 532 671 532H418L424 617'+
    'Q461 630 483 697H530Q573 710 609 710H732V741H480Q459 795 426 802V862H666'+
    'Q682 862 682 875Q682 887 666 887H427L432 1260H288L293 887H54Q38 887 38 875'+
    'Q38 862 54 862H294V802Q258 794 240 741H-12V696H239Q259 632 296 617L302 532'+
    'H49Q34 532 34 518V511Q34 496 49 496H303Z'
};

// x、y、大小、是否为商铺、露出的侧墙、从门口开始的巷道。左右两岸都保留两种朝向。
// 长巷从门前先向下延伸再转弯，短门道直接接到横街。朝向也用于窗灯和祈愿起点。
const homes = [
  [54,348,.45,0,-1,'V361Q58 371 71 371H83Q102 371 102 392V497'],
  [661,353,.43,1,1,'V365Q657 376 644 376H633Q617 376 617 397V497'],
  [53,467,.47,1,1,'V497'], [665,459,.475,0,-1,'V497'],
  [212,610,.45,0,-1,'V624C216 646 198 652 203 677L207 697'],
  [509,602,.44,0,1,'V617C505 644 524 655 515 680L511 698'],
  [51,835,.49,1,-1,'V863'], [149,846,.51,0,1,'V863'], [232,829,.43,0,-1,'V863'],
  [484,837,.43,1,1,'V863'], [569,848,.495,0,-1,'V863'], [666,831,.49,0,1,'V863'],
  [68,1091,.48,0,-1,'V1116'], [652,1080,.46,1,1,'V1117']
];

function plan(city,architecture) {
  const {smithX,towerX,groundY,civic}=city;
  const {frontOf,doors}=architecture;
  const civicLot=(kind,x,y,z,drawScale,streetY)=>({
    key:kind+'-court',x,y,z,entry:x+doors[kind]*drawScale,streetY
  });
  const landmarks=[
    civicLot('workshop',smithX,groundY,1,civic,496),
    civicLot('clocktower',towerX,groundY,1,civic,496),
    civicLot('archive',111,674,142/176,142/176,696)
  ];
  const dwellings=homes.map(([x,y,z,shop,side,lane])=>{
    const key=(shop?'stall':'cottage')+(side===1?'-west':'-east');
    const entry=x+frontOf(side)*z;
    return {key,x,y,z,side,entry,path:'M'+entry+' '+(y+4)+lane};
  });
  const lanes=[
    // 两条穿过河边人家的街巷，门前横街不再从房屋中间穿过。
    'M95 740C95 790 99 789 99 829V863',
    'M623 740C623 772 616 779 616 814V863',
    // 桥南两条小路绕过花圃，在石桥入口和南端接回主街。
    'M293 1059Q266 1033 229 1038L171 1043Q146 1045 133 1071L116 1100Q108 1116 88 1116H72',
    'M427 1059Q454 1033 491 1038L549 1043Q574 1045 587 1071L604 1100Q612 1117 631 1117H648',
    'M83 1116Q103 1178 177 1178H290',
    'M637 1117Q617 1178 543 1178H430',
    ...dwellings.map(h=>h.path)
  ];
  const entries=[...landmarks,...dwellings].map(doorstep);
  return {avenue,dwellings,landmarks,lanes,laneWidth:16,entries};
}

function pave(p,streets) {
  const {path,dashed,masked}=p;
  // 反向外框扣除石板街。小径压进路缘石，在内沿齐平收口，路口没有圆头或截断的深边。
  masked('M-34 1300H760V151H-34Z'+streets.avenue.outline,()=>{
    for(const [colour,width] of [['#3a482d62',19],['#96774e',streets.laneWidth],['#f2d398',14.5],['#d9b982',11.5]])
      for(const lane of streets.lanes)path(lane,null,colour,width);
    for(const lane of streets.lanes) {
      dashed(lane,'#fff3be53',10.2,[7.4,18,10,9.6]);
      dashed(lane,'#97664486',11.6,[.89,7.5,.89,8.75,.89,6.9]);
    }
  });
}

// 门外石阶形成上窄下宽的短道。工坊以右手的门为中心，避开熔炉。
function doorstep(lot) {
  const home=!!lot.side;
  const a=home ? 18*lot.z : lot.key==='archive-court' ? 19 : 16;
  const x=lot.entry,top=lot.y+(home?1:6),end=home?top+7:lot.streetY+1;
  const b=a+(home?1.5:4);
  return {x,top,end,a,b,rows:home?2:3,shape:[x-a,top,x+a,top,x+b,end,x-b,end]};
}

function landings(p,streets) {
  const {line,poly,down}=p;
  for(const {x,top,end,a,b,rows,shape} of streets.entries) {
    poly(shape,down(top,end-top,'#9a714f','#edd199','#d8b580'));
    line(x-a,top,x-b,end,'#9b7e55',1.2);
    line(x+a,top,x+b,end,'#9b7e55',1.2);
    for(let i=1;i<rows;i++){
      const u=i/rows,half=a+(b-a)*u,v=top+(end-top)*u;
      line(x-half,v,x+half,v,'#a9855a',.95);
      line(x-half,v+1,x+half,v+1,'#ffe6ad',1);
    }
  }
}

module.exports={plan,pave,landings};
