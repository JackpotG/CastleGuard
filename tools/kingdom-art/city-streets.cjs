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

// 住宅按院落摆放。门只通向本院的共用地面，巷道由街区决定，与住户数无关。
// 住户行依次为脚底 x、y、比例、铺面、侧墙方向。
const courts = [
  // 城墙下的窄院绕过两间铺子，在工坊街各开一个巷口。
  {floor:'M27 350Q57 342 114 350L109 414L84 422L80 469L85 487Q53 498 25 481L20 462L25 414Z',
   homes:[[56,351,.48,0,-1],[48,463,.48,1,1]]},
  {floor:'M611 359L692 348L700 416L695 474Q658 491 636 483L643 432L611 418Z',
   homes:[[661,354,.44,1,1],[672,464,.48,0,-1]]},
  // 书阁旁和小祠后的邻里共用一片晒场。
  {floor:'M179 610L278 602L274 636Q268 659 244 659H207Q183 658 182 640Z',
   homes:[[198,611,.39,0,1],[253,604,.37,0,-1]]},
  {floor:'M439 613L521 595Q550 601 538 628Q531 654 485 654Q444 653 440 636Z',
   homes:[[460,616,.38,1,-1],[514,603,.41,0,1]]},
  // 河埠街沿街开门。街屋前沿直接接入横街，不再从屋前伸出成排的短路。
  {floor:'M22 834L90 829L170 839L243 824L269 843L252 864H47Q21 860 22 834Z',
   homes:[[52,836,.51,1,-1],[124,844,.46,0,1],[188,839,.405,0,1],[244,827,.38,0,-1]]},
  {floor:'M454 824L501 831L583 838L680 818L697 849L671 864H467Z',
   homes:[[483,831,.41,0,1],[547,842,.465,1,-1],[619,835,.49,0,-1],[677,820,.37,0,1]]},
  // 桥南相邻的两家共用菜园边的土院。
  {floor:'M24 1085L99 1074Q134 1109 103 1126Q63 1144 36 1117Z',
   homes:[[45,1091,.43,0,-1],[102,1078,.385,0,1]]},
  {floor:'M609 1085L662 1073L693 1091Q690 1129 631 1132Q587 1127 609 1085Z',
   homes:[[618,1088,.435,1,-1],[677,1082,.40,0,1]]}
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
  const dwellings=courts.flatMap(court=>court.homes).map(([x,y,z,shop,side])=>{
    const key=(shop?'stall':'cottage')+(side===1?'-west':'-east');
    const entry=x+frontOf(side)*z;
    return {key,x,y,z,side,entry};
  });
  const lanes=[
    'M96 391Q103 441 99 497', 'M623 398Q615 450 613 497',
    'M213 650Q210 675 192 697', 'M493 643Q492 671 511 698',
    'M293 1059Q266 1033 229 1038L171 1043Q147 1045 132 1076L106 1105',
    'M427 1059Q454 1033 491 1038L549 1043Q574 1045 579 1081Q583 1103 615 1110',
    'M83 1116Q103 1178 177 1178H290',
    'M637 1117Q617 1178 543 1178H430'
  ];
  const entries=[...landmarks,...dwellings].map(doorstep);
  return {avenue,courts,dwellings,landmarks,lanes,laneWidth:16,entries};
}

// 先铺院墙外的压草与石沿，再铺院心。过巷处共用同一层砂浆，石沿不会横穿入口。
function courtyards(p,streets) {
  const {path,dashed,masked,line,box,down,poly}=p;
  const mortar='#b79968';
  const outside='M-34 1300H760V151H-34Z';
  const {courts,lanes,avenue,laneWidth}=streets;
  const stone=['#d4b481','#d9bd8b','#d6b57d','#dfbe8d','#cfaf7f'];
  masked(outside+avenue.outline,()=>{
    for(const {floor} of courts) {
      path(floor,'#807844','#3c542d65',14);
      path(floor,null,'#5d6739',8);
      dashed(floor,'#97a249',7,[5,3,10,1,9,2]);
      path(floor,mortar,'#816c47',5);
      dashed(floor,'#e5c489',3.5,[10,1.3,13,1.4,8,1.2]);
    }
    for(const lane of lanes){
      path(lane,null,'#394f3270',laneWidth+7);
      path(lane,null,'#866f4d',laneWidth+3);
      path(lane,null,'#e9ca92',laneWidth+1);
      path(lane,null,mortar,laneWidth-3);
      dashed(lane,'#dcbf8c',laneWidth-4,[7,.8,8,.9,6,.85]);
      dashed(lane,'#ffebb48a',laneWidth-5,[1,6.8,1,7.9,1,5.85]);
    }
    for(const {floor,homes} of courts) {
      const xs=homes.map(h=>h[0]),ys=homes.map(h=>h[1]);
      const left=Math.min(...xs)-58,right=Math.max(...xs)+58;
      const top=Math.min(...ys)-14,bottom=Math.max(...ys)+76;
      masked(floor,()=>{
        path(floor,mortar);
        // 比主路小一号的错缝石，临门处在屋檐的投影里。
        for(let j=0;top+9*j<bottom;j++){
          const y=top+9*j;
          for(let x=left+j%2*8;x<right;x+=17){
            const k=(x*7+y*9)%23;
            box(x,y,16.1,8.3,1.7,stone[k%5]);
            line(x+2,y+1.1,x+14,y+1.1,'#fff0bf85',.93);
            if(k===9||k===2)line(x+6,y+5,x+10,y+5,'#92674445',1);
          }
        }
        path(floor,down(top,bottom-top,'#56372999','#8f663416','#fff2b018'));
      });
    }
  });
  // 巷口的扇形过门石跨过主街路缘，方向朝向各自接入的街面。
  const mouths=[[99,496,0],[613,496,0],[192,696,0],[511,697,0],
    [291,1059,-1],[429,1059,1],[289,1178,-1],[431,1178,1]];
  for(const [x,y,side] of mouths)p.around(x,y,side*Math.PI/2,()=>{
    for(let i=-1;i<=1;i++){
      const a=5.4*i,b=9*i;
      poly([a-2.7,-9,a+2.7,-9,b+4.5,1,b-4.5,1],stone[2+i],'#a9895f',.85);
      line(a-2,-8,a+2,-8,'#ffe6ad',1);
    }
  });
  // 河埠铺面共用一道浅台阶，与主街等高收口。
  for(const [l,r] of [[45,251],[468,670]]){
    for(let i=0;i<12;i++){
      const x=l+(r-l)*i/12;
      box(x,857,(r-l)/12-.55,5.7,.85,'#e6c38e','#9c8055',.65);
      line(x+1,858,x+(r-l)/12-2,858,'#ffedb7',1.3);
    }
  }
}

function pave(p,streets) {
  courtyards(p,streets);
  const {line,path,oval}=p;
  // 两两相邻的门之间留柴垛、木桶与晾晒的布，石阶与出入口保持畅通。
  const {place,rect,across,poly}=p;
  function stores(x,y,z) {
    place(x,y,z,z,()=>{
      oval(3,0,16,4,'#2b242769');
      rect(-11,-15,14,14,across(-11,14,'#b87842','#ebbe76','#a56135'),'#67402a',1.2);
      for(const k of [-12,-5])line(-11,k,3,k,'#453739',2);
      oval(-4,-15,7,2.6,'#d19a52','#654531',1.3);
      for(let i=0;i<3;i++){
        const a=i===2?7:4+i*6,b=i===2?-8:-3;
        line(a,b,a+8,b-3,'#674330',6);
        oval(a,b,3,3,'#e1ae66','#704027',1);
      }
    });
  }
  for(const [x,y,z] of [[82,379,.83],[646,388,.78],[238,641,.75],[461,634,.64],
                        [94,854,.65],[210,850,.58],[514,852,.75],[658,846,.79],[80,1109,.71],[648,1114,.8]])
    stores(x,y,z);
  function clothesline(x,y) {
    place(x,y,1,1,()=>{
      for(const dx of [0,45]){
        line(dx,0,dx,-20,'#70513a',2.4);
        line(dx,0,dx+6,1,'#64493977',2);
      }
      path('M0 -18Q22 -10 45 -18',null,'#735335',1.3);
      for(const [d,h,c] of [[4,10,'#f9e5ae'],[17,13,'#aa4c40'],[30,8,'#557a83']]){
        const v=d===17?-14:-15.5;
        poly([d,v,d+10,v,d+9,v+h,d-2,v+h-1],c,'#866444',.8);
        line(d,v+1,d+8,v+1,'#fff2b7',1);
      }
    });
  }
  clothesline(213,635);
  clothesline(467,638);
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
