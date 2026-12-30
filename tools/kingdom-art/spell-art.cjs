// 法术部件。原点为触点或冰柱根部，长轴向上。战场按真实落点、投射方向和脉冲摆放。
"use strict";
const {createCanvas, Path2D} = require("@napi-rs/canvas");
const tau = 2*Math.PI;

module.exports = function spellArt() {
  const art = [];
  let c;
  const layer = (name,w,h,draw,ax=w/2,ay=h/2,density=2)=>{
    const canvas=createCanvas(w*density,h*density);
    c=canvas.getContext("2d");
    c.scale(density,density);
    c.translate(ax,ay);
    c.lineCap=c.lineJoin="round";
    draw();
    art.push({canvas,key:"spell-"+name,ax:ax*density,ay:ay*density,density});
  };
  const turn=(angle,draw)=>{
    c.save(); c.rotate(angle); draw(); c.restore();
  };
  function gradient(g,colors){
    colors.forEach((color,i)=>g.addColorStop(i/(colors.length-1),color));
    return g;
  }
  const vertical=(a,b,...colors)=>gradient(c.createLinearGradient(0,a,0,b),colors);
  function path(d,fill,line,width=1){
    const p=new Path2D(d);
    if(fill){c.fillStyle=fill;c.fill(p);}
    if(line){c.lineWidth=width;c.strokeStyle=line;c.stroke(p);}
  }
  function halo(x,y,r,...colors){
    const g=gradient(c.createRadialGradient(x,y,0,x,y,r),colors);
    c.fillStyle=g;c.fillRect(x-r,y-r,2*r,2*r);
  }
  function arc(r,line,width,a=0,b=tau){
    c.strokeStyle=line; c.lineWidth=width;
    c.beginPath(); c.arc(0,0,r,a,b); c.stroke();
  }
  layer("glint",88,88,()=>{
    halo(0,0,42,"#fff","#ffffff59","#ffffff00");
    for(let i=0;i<4;i++) turn(i*tau/4,()=>{
      path("M-5 0 Q-2 -6 0 -39 Q2 -6 5 0Z","#fff");
    });
  });
  layer("aura",136,136,()=>halo(0,0,66,"#fff","#ffffff96","#ffffff2e","#ffffff00"));
  layer("rim",216,216,()=>{
    halo(0,0,104,"#ffffff00","#ffffff03","#ffffff0a","#ffffff18","#ffffff00");
    arc(99,"#ffffff6b",3.5); arc(99,"#fff",1.6);
    for(let i=0;i<4;i++)turn(i*tau/4,()=>{
      arc(95,"#ffffffbf",1,-.48,.48);
      path("M-11 -95 L0 -102 L11 -95 L0 -98Z","#fff");
      path("M-4 -92L0 -96L4 -92L0 -83Z","#fff");
    });
  });
  // 圆阵的刻线与三个元素的剪影分开，可独立旋转。
  layer("dial",204,204,()=>{
    arc(88,"#ffffffb8",1.3);
    for(let i=0;i<12;i++)turn(i*tau/12,()=>{
      arc(96,"#fff",2,-.215,.215);
      path("M-3 -90L0 -99L3 -90L0 -85Z","#fff");
      path("M0 -80L41 -71L70 -40",null,"#ffffffa8",1);
      for(let j=1;j<4;j++)turn(j*tau/48,()=>path("M0 -93V-90",null,"#ffffffc8",1.4));
    });
  });
  layer("flame",84,112,()=>{
    halo(0,-32,41,"#ffef87","#ff6726c5","#ff352100");
    path("M0 1 Q-32 -5 -27 -36 L-18 -24 Q-28 -49 -9 -67 L-9 -49 Q4 -70 -1 -97 Q28 -72 16 -40 L28 -55 Q24 -43 28 -28 Q30 -8 0 1Z",
      vertical(-95,0,"#ff452900","#e33223c9","#ff6d12","#ffbe36"),"#ba301c88",1.4);
    path("M-3 -2 Q-23 -10 -18 -35 L-10 -25 Q-15 -47 1 -60 L2 -46 Q11 -52 8 -74 Q24 -54 13 -29 L22 -37 Q23 -9 -3 -2Z",
      vertical(-72,-4,"#ff863000","#ffb822","#fff89a"));
    path("M1 -3 Q-14 -8 -10 -26 L-4 -19 Q-6 -28 6 -40 Q1 -28 9 -20 L14 -26 Q13 -7 1 -3Z","#fffdda");
  },42,102);
  layer("comet",94,176,()=>{
    // 尾部指向上游，外焰留出几束独立的弯弧。
    path("M0 16 Q-28 12 -31 -28 Q-28 -82 -41 -112 L-21 -72 Q-16 -137 1 -153 Q-4 -113 14 -66 L35 -115 Q23 -71 30 -31 Q32 8 0 16",
      vertical(-154,14,"#f5220900","#ed3720a6","#f45118","#ffb52b"));
    path("M0 17 Q-26 -2 -22 -39 L-15 -24 Q-14 -105 -6 -117 Q-10 -86 8 -47 L19 -87 Q22 -15 26 -27 Q26 10 0 17",
       vertical(-121,15,"#ff9d1900","#ffab27","#fffb9e"));
    path("M-13 -9 Q-13 -36 -6 -74 L4 -26 L12 -49 L10 -3 L0 12Z","#fff9c7");
    path("M-33 -21 L-40 -67 L-30 -40 M28 -46 L37 -85 L38 -66Z","#ffca44");
  },47,156);
  layer("orb",106,106,()=>{
    halo(0,0,51,"#fffeb4","#ff881ec2","#ff3d0000");
    arc(19,"#a6231b",5);
    halo(0,0,21,"#fffef2","#fff98e","#ffb21c","#fe4a13");
    path("M-25 9 Q-11 21 7 3 Q18 -8 29 -4 Q14 -2 9 13 Q-8 35 -25 9Z","#ffdc48");
    path("M-23 0 Q-20 -25 5 -21 Q17 -20 23 -33 Q20 -16 -1 -12 Q-15 -11 -23 0Z","#fff9bd");
    path("M-7 8 Q-11 1 1 -14 Q1 -8 10 -8 L5 1 Q4 8 -7 8Z","#fff");
  });
  layer("meteor",88,88,()=>{
    halo(0,0,43,"#fff784","#ff6424","#ff270000");
    path("M-29 -7L-20 -24L-4 -30L18 -23L30 -5L24 17L7 29L-15 24L-28 9Z",
      vertical(-25,30,"#ffcf44","#d53416","#ffde38"),"#fff57b",2);
    path("M-28 -6L-19 -23L-6 -28L-11 -8L-22 1Z M-1 -27L14 -22L25 -9L11 -10L4 4L-9 -7Z M-7 -1L2 7L-2 16L-13 21L-24 8Z M9 6L14 -5L27 -3L22 13L8 24L2 18Z",
      vertical(-28,27,"#93422a","#481c2d","#921f1a"),"#b43221",1.5);
    path("M-20 -21L-7 -25L-13 -17L-24 -11Z M0 -25L13 -20L18 -14L5 -16Z M-7 0L0 8L-16 13Z M12 6L18 -3L26 -2L18 3Z","#ff9450");
    path("M-27 5L-9 -6L5 5L15 -9L11 0L6 6L1 18L-3 20L2 7L-9 -3Z","#fff392");
  });
  layer("fissure",208,208,()=>{
    halo(0,0,101,"#86201cd9","#9d1a0db2","#b22b1100");
    for(let i=0;i<9;i++)turn(i*tau/9,()=>{
      c.scale(.8,.6+.35*Math.abs(Math.cos(7*i)));
      const d="M-4 -9L10 -42L-1 -57L13 -76L12 -98L17 -75L7 -56L22 -39L4 -8Z M9 -67L-12 -76L-22 -89L-10 -79L9 -76Z";
      path(d,"#ff751f","#74212aab",3);
      path("M0 -12L16 -40L3 -57L15 -75L6 -56L20 -39Z","#ffdf66");
    });
  });
  layer("cinder",22,36,()=>{
    path("M-2 -14L7 -3L3 12L-8 4L-6 -8Z","#95322a","#64232b",1.6);
    path("M-2 -14L7 -3L-1 4L-6 -8Z","#ff7726");path("M-2 -14L3 -7L-6 -6Z","#ffe687");
  });
  // 六面的冰棱有不透明的背光面、透青的中脊和细白切边。
  layer("ice",58,120,()=>{
    path("M0 -110L21 -64L14 -18L4 1L-15 -7L-22 -56Z",
      vertical(-110,0,"#d5ffff","#6cf4ff","#358eff","#213c93"),"#225297",3);
    path("M0 -110L-6 -46L-22 -56Z","#83faff");
    path("M0 -110L21 -64L-6 -46Z","#eeffff");
    path("M21 -64L14 -18L4 1L-6 -46Z",vertical(-64,0,"#51d2fe","#3664d5","#272773"));
    path("M-22 -56L-6 -46L4 1L-15 -7Z",vertical(-56,0,"#c3ffff","#51defb","#5375ff"));
    path("M-5 -42L15 -53L8 -43L-2 -37Z M-2 -29L8 -34L1 -25Z","#abffffbf");
    path("M-21 -55L0 -110L21 -64L-6 -46L-21 -55 M0 -109L-6 -46L4 1",null,"#f5ffff",1.8);
    path("M-18 -43L-9 -28L-9 -10Z","#fff");
  },29,114);
  layer("flake",210,210,()=>{
    halo(0,0,104,"#f7ffffc6","#82eaff77","#32a0ff00");
    for(let i=0;i<6;i++)turn(i*tau/6,()=>{
      const d="M0 -99 L6 -87 L2 -82 L2 -65 L16 -77 L20 -76 L3 -57 L3 -45 L29 -60 L27 -52 L4 -35 L18 -21 L0 -12 L-18 -21 L-4 -35 L-27 -52 L-29 -60 L-3 -45 L-3 -57 L-20 -76 L-16 -77 L-2 -65 L-2 -82 L-6 -87Z";
      path(d,"#cbffff","#4283ce",2.3);
      path("M0 -99L0 -21L-10 -23L-2 -35Z","#fff");
      path("M0 -75L2 -36L14 -23L0 -20Z","#68e5ff");
      path("M18 -21L34 -59L10 -28Z","#f3ffff");
    });
    arc(16,"#fff",3);
  });
  layer("shard",26,42,()=>{
    path("M0 -18L10 -1L-3 18L-10 2Z","#4daeff","#254991",1.7);
    path("M0 -18L10 -1L-4 5L-10 2Z","#e5ffff");
    path("M0 -18L-4 5L-3 18L-10 2Z","#77fff3");
  });
  layer("frost",218,218,()=>{
    halo(0,0,107,"#72e8ff13","#1682bb77","#6ee9ff87","#22a2eb00");
    for(let i=0;i<14;i++)turn(i*tau/14,()=>{
      c.scale(.9,.8+.2*Math.sin(8*i));
      path("M0 -8L-9 -48L-4 -62L-19 -90L-2 -67L0 -97L4 -60L-4 -47L5 -36L17 -53L7 -25Z",
        "#caffffcc","#398dca99",2);
      path("M0 -8L-6 -48L-2 -62L-4 -47L5 -36L17 -53L7 -25Z","#fff");
    });
  });
  // 分叉沿主干生长。落点固定在 (0,0)，上游渐隐，细枝没有第二个着地点。
  for(let n=0;n<3;n++)layer("bolt"+n,216,466,()=>{
    const trunk=[[0,0],[-12,-34],[10,-83],[-15,-78],[14,-149],[-26,-135],[9,-220],[-7,-228],[8,-297],[-22,-282],[6,-369],[0,-448]];
    for(let j=1;j<trunk.length-1;j++)trunk[j][0]+=n*10*Math.sin(j*2.36+n);
    function line(points,span){
      const d="M"+points.map(pt=>pt.join(" ")).join("L");
      for(const [width,color] of [[26,"#6950f71d"],[15,"#8149ffaa"],[9,"#622ece"],[6,"#83e9ff"],[3,"#ffffff"]])
        path(d,null,vertical(-448,-334,color.slice(0,7)+"00",color),width*span);
    }
    [2,4,5,7,9].forEach((j,i)=>{
      const [x,y]=trunk[j], sign=i%2?1:-1;
      const branch=[[x,y],[x+sign*33,y+21],[x+sign*27,y+33],[sign*(67+n*8),y+40],[sign*96,y+65]];
      line(branch,.35);line([branch[2],[sign*40,y+55],[sign*63,y+80]],.18);
    });
    line(trunk,1);
  },108,456,1);
  layer("arc",210,210,()=>{
    for(let i=0;i<5;i++)turn(i*tau/5,()=>{
      const d="M-60 -56L-42 -79L-21 -74L-25 -91L18 -72L15 -86L45 -67L61 -59";
      path(d,null,"#602ff16d",11);path(d,null,"#5233cd",6);
      path(d,null,"#78caff",4);path(d,null,"#fff",2);
      path("M-21 -74L-6 -54L-7 -64L25 -48",null,"#d3ffff",2);
    });
  });
  layer("surge",62,122,()=>{
    path("M0 -110L-24 -47L-3 -56L-12 -23L-3 -26L0 0L7 -38L-1 -35L23 -73L-9 -65Z",
      vertical(-110,0,"#7b35eb","#6962ff","#ceffff"),"#382483",2.2);
    path("M0 -110L-18 -53L-1 -60L-6 -28L3 -31L0 0L7 -38L-1 -35L16 -68L-9 -65Z","#e8ffff");
  },31,116);
  // 终阶天幕。边缘压暗，中央透出道路。翼冠的两翼各自以根部为铰点。
  layer("veil",144,210,()=>{
    const g=c.createRadialGradient(0,0,14,0,0,125);
    g.addColorStop(0,"#fff6");g.addColorStop(.63,"#ffffffb3");g.addColorStop(1,"#fff");
    c.fillStyle=g;c.fillRect(-72,-105,144,210);
  },72,105,1);
  layer("pinion",242,125,()=>{
    for(let i=3;i>=0;i--){
      c.save();
      c.translate(0,i*4);c.rotate(.105*i);c.scale(1-.135*i,1-.10*i);
      path("M0 -8Q58 -36 103 -33Q166 -48 221 -86Q189 -27 130 -14L159 -18Q116 13 52 3L25 12Z",
        vertical(-78,12,"#fffad4","#ffc54b","#fff1a0","#e57d2c","#733138"),"#783b32",2.1);
      path("M6 -6Q75 -29 108 -28Q159 -39 212 -77Q165 -13 95 -10L60 -6L36 1Z",
        vertical(-40,1,"#fff6b3","#fffef0","#feb039","#d66724"));
      path("M20 -8Q113 -19 172 -45Q117 -13 20 -8Z","#fff");
      path("M88 -19Q119 -33 127 -43L118 -29L159 -45L114 -20Z","#fffadd");
      c.restore();
    }
  },9,90);
  layer("diadem",158,158,()=>{
    halo(0,0,77,"#fff4bd","#ffaa4490","#ff910000");
    arc(44,"#632842",7);arc(44,"#ffdb65",4);arc(49,"#fff6ce",1.6);
    for(let i=0;i<8;i++)turn(i*tau/8,()=>{
      c.scale(1,i%2?.74:1);
      path("M0 -73L11 -31L27 -22L8 -16L0 -8L-8 -16L-27 -22L-11 -31Z",
        vertical(-73,-11,"#fffbd3","#ffb630","#fff39b","#b54527"),"#723237",1.8);
      path("M0 -69L0 -18L-9 -31Z","#fffde2");
    });
    path("M0 -37L27 0L0 37L-27 0Z","#4a2341","#fff2aa",3);
    path("M0 -28L19 0L0 28L-19 0Z","#fff");
  });
  // 斜俯视的地面裁决印。内圈与凹口保留透明，元素光从下面透出。
  layer("edict",264,264,()=>{
    arc(104,"#5d213d66",13);arc(110,"#ffe181",2);arc(98,"#ffec9d",2);
    for(let i=0;i<8;i++)turn(i*tau/8,()=>{
      arc(115,"#ffefa8",1.8,-.29,.29);
      path("M-17 -106L0 -126L17 -106L0 -83Z",
        vertical(-126,-83,"#fffac0","#ffd350","#c05b16","#fff68a"),"#8c4321",1.8);
      path("M0 -120L7 -106L0 -92L-7 -106Z","#ffffe6");
      path("M-24 -102L0 -77L24 -102L0 -89Z","#fff2a4");
      for(let j=1;j<5;j++)turn(j*tau/40,()=>path("M0 -107L0 -101",null,"#fffdda",2));
    });
  });
  // 细束从天幕落向印心，向上消失。外晕随元素着色，中央留出金白刃。
  layer("ray",94,410,()=>{
    path("M-42 -405H42L17 -38L0 0L-17 -38Z",vertical(-405,0,"#ffffff00","#ffffff2e","#ffffffe6"));
    path("M-22 -405H22L6 -40L0 0L-6 -40Z",vertical(-405,0,"#ffffff00","#ffffff70","#fff"));
    for(let i of [-1,1]){
      c.save();c.scale(i,1);
      path("M19 -300L12 -77L27 -264L24 -239L38 -367Z",vertical(-364,-70,"#fff0","#ffffffe6","#fff0"));
      c.restore();
    }
  },47,406,1);
  layer("pyre",138,226,()=>{
    halo(0,-64,64,"#fff886","#ff78289e","#ff330000");
    path("M0 0Q-53 -20 -52 -74L-30 -51Q-42 -122 -66 -144L-25 -121L-7 -208L7 -125Q42 -160 62 -200L40 -72L60 -104Q60 -23 0 0Z",
      vertical(-205,0,"#ff282200","#f32125c0","#ff6a16","#ffe74c"));
    path("M0 0Q-24 -17 -42 -63L-18 -45L-20 -109L-6 -76L0 -156L9 -85L42 -144L22 -48L44 -80Q40 -30 0 0",
      vertical(-159,0,"#ff861900","#ffb31f","#fff889","#fff"));
    path("M0 0L-26 -64L-9 -38L-3 -110L9 -52L32 -93L16 -26Z","#ffffd8");
  },69,219);
  // 电链以左端为根，横轴严格连接两个着点。
  layer("link",248,96,()=>{
    const d="M0 0L45 -8L31 6L92 -15L81 2L124 -4L114 18L163 -1L156 11L203 -7L191 4L236 0";
    for(const [width,color] of [[17,"#733bff38"],[9,"#4428b6"],[6,"#ac8fff"],[3,"#ffffff"]])
      path(d,null,color,width);
    path("M114 18L84 22L90 29L57 38M163 -1L158 -21L175 -19L162 -38",null,"#d8faff",2.2);
  },6,48);
  return art;
};
