// 神迹的物件与光痕，和圣弓共用金属、宝石与发光画笔。旋转中心、箭头和灯芯都是独立挂点。
"use strict";
const {createCanvas} = require("@napi-rs/canvas");
const paint = require("./oath-paint.js");

module.exports = function miracleArt() {
  const plates = [];
  const ink="#452435",gold="#ffcb52", ivory="#fff8bd", white="#fffff4", blue="#54faff";
  const sun=["#fffac4","#ffce67","#d77a2c","#ffea83","#8f4822"];
  const glass=["#ecfffe","#74fffd","#12bfe1","#1460a5","#16284e"];
  const ruby=["#fff5c5","#ff9950","#ff3840","#a1173d","#401736"];
  function plate(name,w,h,ax,ay,density,draw) {
    const canvas=createCanvas(w*density,h*density);
    const c=canvas.getContext("2d");
    c.scale(density,density);
    c.translate(ax,ay);
    c.lineCap=c.lineJoin="round";
    const p=paint(c);
    function arc(r,color,width,from=0,to=p.tau){
      c.beginPath(); c.arc(0,0,r,from,to);
      c.lineWidth=width; c.strokeStyle=color; c.stroke();
    }
    const metal=(top,bottom)=>p.gradient(0,top,0,bottom,...sun);
    function gem(x,y,w,h,colors) {
      p.group(x,y,w,h,0,1,()=>{
        p.path([0,-1.16,1.15,0,0,1.18,-1.15,0],metal(-1,1),ink,.1);
        p.path([0,-.91,.91,0,0,.93,-.91,0],p.gradient(0,-1,0,1,...colors),ink,.09);
        p.path([-.91,0,0,-.9,-.25,0,0,.93],white+'b8');
        p.path([0,-.92,.88,0,0,.93,.34,0],colors[2]);
        p.path([0,-.91,-.88,0,-.2,-.2,.44,-.47],white);
      });
    }
    draw({...p,arc,metal,gem});
    plates.push({key:"miracle-"+name,canvas,ax:ax*density,ay:ay*density,density});
  }

  // 止息的三层独立旋转。外围整点刻度，内侧黄铜擒纵轮，蓝晶指针固定在轮轴上。
  plate("clock",288,288,144,144,2,({arc,group,path,line,tau,light,metal,gem,star})=>{
    light(0,0,142,142,"#12516f",.8);
    arc(103,"#214764cc",38);
    arc(120,"#154455",8);
    arc(120,metal(-120,120),5);
    arc(116,ivory,1.3);
    arc(87,blue,1);
    arc(82,metal(-90,90),3);
    for(let i=0;i<60;i++)group(0,0,1,1,i*tau/60,1,()=>{
      if(i%5){
        line([0,-110,0,-102],ivory,2);
        return;
      }
      const tall=i%15===0;
      path([-9,-119,0,-132,9,-119,0,-90],metal(-132,-94),ink,1.5);
      gem(0,-119,5,tall?10:6,glass);
      path([-3,-103,0,-110,3,-103,0,-93],ivory);
      if(tall)star(0,-126,8,.94);
    });
  });
  plate("gear",176,176,88,88,2,({arc,group,metal,path,tau})=>{
    const brass=metal(-70,70);
    arc(63,ink,13); arc(63,brass,9);
    arc(55,ivory,1.4); arc(36,brass,3);
    for(let i=0;i<24;i++) group(0,0,1,1,i*tau/24,1,()=>{
      path([-7,-66,-5,-74,5,-74,7,-66],metal(-75,-63),ink,1.3);
      if(i%3===0)path([-12,-62,0,-33,12,-62,0,-53],metal(-62,-34),ink,1);
    });
  });
  plate("hand",48,150,24,110,2,({path,metal,gem,line,light})=>{
    path([0,-104,8,-67,3,-52,4,25,0,36,-4,25,-3,-52,-8,-67],metal(-105,32),ink,1.7);
    path([0,-99,-4,-68,0,25,4,-68],white);
    line([0,-89,0,-9],blue,2);
    light(0,0,23,23,"#5afffd",.9);
    gem(0,0,10,13,glass);
  });

  // 黎明一箭。射路和余光分别烘焙，横轴按判定宽度铺开，竖轴按到屏幕边缘的距离延伸。
  plate("dawn",64,400,32,400,2,({light,path,gradient,group,sides,line})=>{
    light(0,-180,31,285,blue,.75);
    for(const s of sides)group(0,0,s,1,0,1,()=>{
      path([0,0,24,0,24,-400,0,-400],gradient(0,0,24,0,white,"#66ffffca","#10b5e537","#78eaff80"));
      line([24,0,24,-400],ivory,1.6);
      path([0,0,5,-120,1,-400,0,-400],white);
      path([13,-20,20,-100,11,-360,16,-108],ivory);
    });
  });
  plate("spear",118,212,59,3,2,({light,path,gradient,metal,sides,group,gem,star})=>{
    light(0,75,56,74,blue,.8);
    path([0,0,19,60,6,50,0,200,-6,50,-19,60],metal(0,96),ink,1.8);
    for(const s of sides)group(0,0,s,1,0,1,()=>{
      path([0,3,15,54,0,32],gradient(0,3,10,55,white,ivory,"#ffb040"));
      path([3,41,51,100,22,87,39,124,11,99,4,146],
        gradient(8,36,27,125,white,ivory,blue,"#00dbff00"),gold,1.1);
      path([3,63,36,92,15,83,32,130,11,95],white);
    });
    gem(0,49,7,18,glass);
    star(-4,49,9,1);
  });

  // 庇护每片护板锚定墙沿，中央盾徽和两翼从各自的铰点展开。
  plate("panel",112,86,56,76,2,({path,gradient,line,light,metal})=>{
    light(0,-32,55,41,blue,.8);
    path([-50,0,-50,-48,0,-63,50,-48,50,0],gradient(0,-61,0,0,"#185889e0","#258ac59c","#54faff36"));
    path([-50,-48,0,-63,50,-48,0,-36],gradient(-50,-52,50,-52,"#08bfd8a5","#bcffffb2","#1198e8c9"));
    path([-50,-48,0,-63,50,-48,0,-59],metal(-62,-48),ivory,1);
    path([-50,-48,0,-36,-50,0],"#116bb18c");
    path([50,-48,0,-36,50,0],"#71e7f860");
    line([-50,0,-50,-48,0,-36,50,-48,50,0],"#8fffff",1.3);
    path([0,-51,5,-36,0,-19,-5,-36],blue,white,1);
  });
  plate("ward",102,110,51,55,2,({path,metal,gem,gradient,light,star,line})=>{
    light(0,0,50,52,blue,.92);
    path([0,-43,18,-32,38,-28,34,6,26,25,0,46,-26,25,-34,6,-38,-28,-18,-32],
      metal(-44,44),ink,2.5);
    path([0,-35,30,-22,25,9,0,36,-25,9,-30,-22],gradient(0,-39,0,40,...glass),ink,1.5);
    path([0,-35,-30,-22,-25,9,0,36],"#163b8f9e");
    line([-31,-22,0,-35,30,-22],ivory,2);
    path([-34,-22,0,-7,34,-22,0,6],metal(-22,6),ink,1);
    gem(0,-2,13,23,glass);
    star(-6,-13,7,1);
  });
  plate("wing",108,76,3,54,2,({path,gradient,metal,group})=>{
    for(let i=2;i>=0;i--)group(0,i*7,1-.16*i,1-.19*i,.14*i,1,()=>{
      path([0,-10,43,-20,100,-49,84,-21,50,-5,18,6,0,3],metal(-45,8),"#744422",1.45);
      path([4,-7,47,-18,95,-44,81,-24,20,2],gradient(0,-16,90,-32,"#64f9ff",white,ivory));
      path([8,0,37,-8,84,-27,47,-9],white);
    });
  });

  // 裁决保留目标中心净空。冠刃的尖端指向被标记者，齐射箭尖落在真实命中点。
  plate("brand",176,176,88,88,2,({arc,group,path,star,tau})=>{
    arc(55,"#6b18386a",9);
    arc(55,"#ff5738",4); arc(53,ivory,1.25);
    for(let i=0;i<4;i++)group(0,0,1,1,i*tau/4,1,()=>{
      path([0,-41,-14,-64,0,-59,14,-64],gold,ink,2);
      path([0,-45,-5,-62,0,-75,5,-62],"#ff4353",ivory,1.5);
      star(0,-61,4,.97);
    });
  });
  plate("writ",100,90,50,42,2,({path,light,gem,star,metal})=>{
    light(0,0,49,41,"#ff4130",.94);
    path([0,36,-29,6,-42,-23,-16,-10,0,-37,16,-10,42,-23,29,6],metal(-36,37),ink,2.6);
    path([0,28,-23,1,-32,-14,0,2,32,-14,23,1],"#7d183f",ivory,1.1);
    gem(0,-6,14,22,ruby);
    star(-6,-15,7,1);
  });
  plate("verdict",350,350,175,175,1,({arc,group,path,tau,line,gem})=>{
    arc(146,"#96224f4d",28);
    arc(158,"#991936",4); arc(155,"#ffe691",2);
    arc(135,"#ffad4b",3); arc(133,ivory,1.2);
    for(let i=0;i<48;i++)group(0,0,1,1,i*tau/48,1,()=>{
      if(i%6)line([0,-152,0,-140],ivory,1.8);
      else {
        path([-22,-145,0,-107,22,-145,0,-126],gold,"#ae1f3d",1.5);
        gem(0,-146,7,13,ruby);
      }
    });
  });
  plate("judgment",78,285,39,281,2,({path,gradient,metal,light,gem,star,sides,group})=>{
    light(0,-83,38,104,"#ff522b",.8);
    const tail=gradient(0,-279,0,-3,"#ff5c3200","#ff8b36",white);
    path([0,0,-9,-160,0,-279,9,-160],tail);
    for(const s of sides)group(0,0,s,1,0,1,()=>{
      path([0,0,24,-54,7,-41,9,-91,0,-75],metal(-75,0),ink,1.5);
      path([0,-4,0,-44,18,-49],white);
      path([11,-63,33,-245,17,-80],tail);
    });
    gem(0,-53,6,15,ruby);
    star(-3,-55,7,1);
  });

  // 归途灯笼锚在灯芯，铜檐、灯罩和灯穗随提柄转动。脚下不出现奖励图案。
  plate("lamp",112,128,56,64,2,({arc,path,light,gradient,metal,line,star,sides,group})=>{
    light(0,0,54,61,"#ff9942",.93);
    group(0,-32,1,1,0,1,()=>arc(7,metal(-8,8),3));
    path([-17,-16,17,-16,12,19,0,25,-12,19],gradient(0,-18,0,25,"#e76d2e",ivory,"#ffa533"),ink,2);
    path([-7,-13,7,-13,4,19,0,23,-4,19],white);
    for(const s of sides)group(0,0,s,1,0,1,()=>{
      path([0,-30,22,-15,5,-18,0,-15],metal(-30,-15),ink,1.5);
      line([8,-16,6,21,14,18],ink,2);
      line([8,-15,6,20],gold,1);
    });
    path([-14,17,0,21,14,17,0,30],metal(17,28),ink,1.8);
    path([0,28,-5,46,0,42,5,46],gradient(0,28,0,48,"#ffda51","#c64632","#861738"));
    light(0,0,32,36,"#ffc535",.63);
    star(0,1,12,1);
  });
  return plates;
};
