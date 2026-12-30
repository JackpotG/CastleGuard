// 王城街上的居民面向画面右上方。右侧街区由场景镜像。脚底、肩、颈与旗杆都是独立挂点。
"use strict";
module.exports = ({plate,rect,arc,path,line,poly,oval,dot,place,around,halo,down,across,grad,shine}) => {
  const tile=(key,x,y,w,h,draw,d=3)=>plate('welcome','home-'+key,x,y,w,h,d,draw);
  const rim='#3e2930',gold='#f6bf58',ivory='#fff1bc',skin='#ffc585';
  const cloth=[['#561e39','#b63540','#ef6852'],['#153548','#146278','#4db7b1'],['#743521','#d27030','#ffbb51'],['#17324b','#246092','#80bdd9']];
  tile('shade',-21,-8,42,16,()=>{oval(0,0,19,6,'#35182f33');oval(-1,0,13,4,'#391f3050');});
  tile('boot',-6,-10,15,14,()=>{
    path('M-4 -8H3L4 -4Q10 -2 6 1L-4 2Z',down(-8,10,'#ba7241','#472333'),rim,1.5);
    line(-2,-2,1,-2,gold,1.1);
  });
  cloth.forEach(([shadow,mid,light],i)=>{
    tile('coat'+i,-19,-48,39,51,()=>{
      // 法袍、腰封、手工缝制的短斗篷。
      path('M-8 -26Q-3 -32 8 -26L10 -18L8 -15L12 -6Q2 -1 -12 -6L-8 -15Z',
           across(-10,19,shadow,mid,light,mid),rim,1.7);
      path('M-11 -8Q1 -4 11 -8',null,gold,1.6);
      path('M-6 -17L10 -18L9 -14L-7 -13Z','#693827',rim,1);
      poly([5,-18,9,-19,10,-15,6,-14],gold,rim,.8);
      path('M-9 -26Q-3 -25 2 -22L-5 -10L-16 -11Q-11 -16 -9 -26Z',down(-24,15,light,mid,shadow),rim,1.25);
      path('M-12 -13L-7 -12L-2 -20',null,ivory,1);
      path('M-10 -27L10 -28L9 -23L2 -21L-10 -24Z',down(-28,7,ivory,gold,'#954329'),rim,1.2);
      if(i===3) {
        path('M-9 -22L10 -23L9 -16L1 -12L-9 -16Z',down(-23,11,'#e1eeed','#64718e'),rim,1.2);
        poly([-2,-19,2,-22,5,-19,2,-15],gold,rim,.7);
      }
    });
    plate('welcome','home-head'+i,-20,-59,41,40,3,()=>{
      oval(3,-33,10,9.6,down(-42,18,'#ffeda1',skin,'#ca673e'),rim,1.6);
      oval(9,-34,1.15,2.1,rim);dot(9.2,-35,.56,'white');
      line(9,-29.3,11,-30.3,'#924332',1);
      oval(6,-30.7,2,1.1,'#f08a55');
      const hair=['#633429','#402632','#874126','#493735'][i];
      const crown=['#d6843d','#735042','#f6bc5b','#a09085'][i];
      path('M-6 -24Q-15 -27 -12 -37Q-8 -47 5 -44Q11 -45 15 -37Q13 -35 8 -37L4 -35L3 -30L0 -30L-1 -25Z',
           down(-44,18,crown,hair),rim,1.6);
      path('M-9 -37Q-6 -42 4 -42L-3 -39L-9 -34Z','#ffdda264');
      oval(1,-31,2.3,2.7,skin,hair,1);
      if(i===3){
        path('M-6 -44Q-10 -53 -16 -50Q-11 -58 -3 -54L3 -46Z','#ce3745',rim,1.5);
        path('M-13 -29L-14 -39Q-5 -57 12 -42L16 -36L4 -34L2 -26L-8 -23Z',
          across(-14,30,'#172b47','#7497b8','#eff8ed','#497490'),rim,1.6);
        path('M-12 -36Q1 -40 16 -36L17 -33Q7 -35 -11 -33Z',gold,rim,1.1);
        poly([3,-37,6,-43,9,-37,6,-33],'#31d7eb',rim,1);
      }else if(i===1){
        path('M-14 -34Q-14 -47 2 -46L10 -42L14 -36Q3 -42 -14 -34Z',
             down(-46,11,ivory,'#d49d6c'),rim,1.2);
        path('M-9 -36L-15 -27L-9 -29L-6 -37Z',ivory,rim,1.3);
      }else if(i===0){
        path('M-13 -35Q-14 -46 0 -46Q8 -46 11 -40L6 -38Z',down(-46,12,light,mid,shadow),rim,1.4);
        path('M-13 -35Q-4 -41 12 -39L15 -36Q1 -39 -11 -32Z',gold,rim,1);
      }else{
        path('M-10 -38L-4 -46L-3 -42L5 -46L4 -40',crown,hair,1.25);
      }
    },0,-24);
    tile('arm'+i,-6,-6,24,14,()=>{
      path('M-2 -4Q1 -6 7 -3L11 -4V3L4 4Q-4 5 -3 0Z',down(-4,8,light,mid,shadow),rim,1.4);
      line(8,-3,8,3,ivory,1.4);
      oval(13,-1,3.5,3.5,skin,rim,1.15);
      dot(12,-3,1.8,'#ffe0ab');
    });
  });
  // 绸布在靠杆端固定，褶皱沿长度传递。旗帜的金边、菱纹一起移动。
  for(let n=0;n<8;n++)tile('flag'+n,-5,-40,45,50,()=>{
    line(0,6,0,-35,rim,3.4);line(0,6,0,-35,gold,1.4);
    poly([0,-39,2,-35,0,-31,-2,-35],ivory,rim,1);
    const p=n*Math.PI/4, at=(x,y)=>[x,.19*x+y+Math.sin(.19*x-p)*x*.116];
    const band=(a,b,c)=>{const pts=[];
      for(let x=0;x<=35;x++)pts.push(...at(x,a));
      pts.push(...at(29,(a+b)/2));
      for(let x=35;x>=0;x--)pts.push(...at(x,b));
      poly(pts,c,rim,1);
    };
    band(-32,-14,'#ffc556');band(-30,-16,across(0,36,'#91233d','#ea524d','#9a243a','#cb3237'));
    poly([...at(14,-29),...at(20,-23),...at(14,-17),...at(8,-23)],ivory);
    poly([...at(14,-26),...at(17,-23),...at(14,-20),...at(11,-23)],'#b93930');
  });
  for(let i=0;i<3;i++)tile('petal'+i,-7,-5,15,11,()=>{
    path('M-6 0Q-1 -6 6 -2L4 0L6 2Q-2 6 -6 0Z',
      down(-4,8,ivory,['#fabc30','#eb3953','#fff0bf'][i]),['#c6651d','#bf2547','#c98050'][i],.6);
  });
  // 旧版演出原稿留在图库，归来只创建守军与居民。
  // 俯视白鸽。躯干朝上，羽片绕翼根摆动。
  tile('dove',-12,-19,24,43,()=>{
    path('M0 2L10 19Q0 24 -10 19Z',down(0,20,'#597797','#fffadc'),rim,1);
    path('M-5 -7Q-11 4 0 14Q10 4 5 -8Z',across(-6,12,'#91a6bd','#f9f4dd','#fffcf3','#a8cfdf'),rim,1.2);
    poly([-3,-12,0,-18,3,-12],gold,rim,1);
    oval(0,-10,5.4,5.9,down(-16,11,'#fffde7','#d6e2e2'),'#537188',1);
    for(const x of [-4,4])dot(x,-11,1,rim);
  });
  tile('wing',-2,-19,39,36,()=>{
    path('M0 -5Q11 -12 19 -11L35 -17Q34 -10 29 -6L32 -7Q30 -2 25 1L28 1Q25 5 20 6L22 7Q16 14 1 10Z',
      down(-16,28,'#fff4cf','#fffef7','#aec1cc','#6e93ac'),'#41526b',1.2);
    for(let n=0;n<4;n++)line(9+n*2,7-3*n,19+n*3,7-4*n,'#7997ad',1.15);
    path('M1 -4Q10 -11 23 -10L13 -4L16 -4Q9 4 1 5Z','#fffdf3');
  });
  tile('ray',-7,-2,14,174,()=>{
    poly([-1,0,1,0,7,170,-7,170],down(0,171,'#ffffff00','#ffdf97cc','#ffdf9700'));
  },2);
  tile('spark',-20,-22,40,44,()=>{
    halo(0,0,18,18,'#ffffff',.6);shine(0,0,7,1,'#ffffff');dot(0,0,2,'white');
  },2);
  tile('comet',-10,-8,20,58,()=>{
    halo(0,0,8,8,'#ffffff',.86);
    poly([-2,0,2,0,0,48],down(0,48,'#ffffffff','#ffffff00'));
    dot(0,0,2.3,'white');
  },2);
  tile('entry',-17,-40,34,42,()=>{
    path('M-14 0V-21Q-14 -36 0 -36Q14 -36 14 -21V0Z',down(-36,36,'#150e22','#351b1e','#ac6b32'),rim,2);
    line(-13,1,13,1,'#ffc275',1.7);
    path('M-11 -25L-2 -29V-6L-11 0Z','#964521',rim,.95);
  });
  tile('spear',-8,-49,16,78,()=>{
    line(0,26,0,-31,rim,4);line(-.4,25,-.4,-32,gold,1.8);
    poly([0,-48,5,-36,0,-31,-5,-36],ivory,rim,1.4);
    poly([0,-46,4,-36,0,-32],'#4288ac');
    poly([0,-29,-6,-22,-3,-16,1,-26],'#e43934',rim,.8);
    line(-3,-30,3,-30,gold,2.4);
  });
  // 提柄接在手中，篮底和灯坠留在脚面之上。
  tile('basket',-13,-5,26,24,()=>{
    path('M-8 8 Q0 -9 8 8',null,rim,2.8);
    path('M-8 8 Q0 -9 8 8',null,gold,1.15);
    for(const [x,y,c] of [[-5,6,'#d23d23'],[1,5,'#a1bd46'],[6,6,'#fb922a']])
      dot(x,y,3.3,c,rim,.9);
    path('M-11 6H11L8 15Q0 18 -8 15Z',down(6,11,'#ffde81','#b96a26','#80452d'),rim,1.4);
    for(const x of [-6,-2,2,6])line(x,7,x*.8,15,'#fdd778',1.2);
    line(-9,11,9,11,'#78432e',1.4);
  });
  tile('lantern',-31,-22,62,64,()=>{
    halo(0,9,30,30,'#ff921b',.48);
    halo(0,9,19,19,'#ffcb46',.65);
    path('M-5 5Q0 -6 5 5',null,rim,1.7);
    path('M-6 5L0 2L6 5L4 16H-4Z',down(4,12,'#ff9718','#ffffb3','#ff9829'),rim,1.4);
    rect(-7,4,14,2,gold,rim,1);
    rect(-5,15,10,2,gold,rim,1);
    halo(0,10,8,8,'#fffbd0',.95);
  });
  tile('book',-12,-13,25,24,()=>{
    path('M-10 -9L6 -12L10 6L-6 9Z','#26445e',rim,1.6);
    line(-6,7,9,4,ivory,2.5);line(-8,-8,-5,5,gold,1.5);
    poly([-3,-4,0,-9,4,-5,1,0],gold,rim,.8);
  });
  tile('hammer',-11,-23,23,34,()=>{
    line(0,9,0,-17,rim,4);line(0,9,0,-17,'#d88439',2);
    path('M-9 -20L7 -21L10 -11L-8 -10Z',down(-21,11,'#a9daef','#586783','#2a2a40'),rim,1.55);
    line(-3,-20,-2,-11,gold,2);
  });
  // 盾形的翼徽与圣弓同轴。下方的石道铭纹保持地面透视。
  tile('halo',-120,-49,240,98,()=>{
    halo(0,0,116,46,'#fff4aa',.47);
    oval(0,0,84,30,'#22658540','#ffc658',1.6);
    oval(0,0,78,27,null,'#fff6c1',1.5);
    oval(0,0,57,19,null,'#89f0e4',1);
    for(let j=0;j<16;j++){
      const a=j*Math.PI/8,x=Math.cos(a)*83,y=Math.sin(a)*30;
      poly([x-3,y,x,y-3,x+3,y,x,y+3],ivory,'#ce8c37',1);
    }
    for(const s of [-1,1]) poly([s*65,0,s*87,-4,s*111,0,s*87,4],ivory,gold,1);
  },2);
  tile('seal',-99,-65,198,130,()=>{
    halo(0,0,98,65,'#ffe998',.76);halo(0,0,52,58,'#fff7d2',.76);
    for(const s of [-1,1])place(0,0,s,1,()=>{
      for(let n=3;n>=0;n--)place(0,n*8,1-n*.103,1,()=>{
        path('M10 -3Q36 -4 81 -39Q66 -6 19 10Z',down(-37,47,'#fffdfa','#fff9c1','#f4b747'),'#b77628',1.45);
        path('M18 3Q57 -11 72 -30',null,ivory,1.5);
      });
    });
    poly([-24,0,0,-40,24,0,0,41],down(-40,81,'#fffcdf','#f9c254','#fff9b8','#aa6027'),'#a06422',2);
    poly([-16,0,0,-28,16,0,0,29],across(-16,32,'#105383','#23dce4','#e1ffeb','#0c7093'),'#21536b',1.6);
    poly([-7,0,0,-18,7,0,0,18],'#edffdd');
    shine(0,0,8);
  },2);
  // 字幕先读题头，再读正文。两端淡入街景，金线与角饰沿用关卡匾额的铜金色。
  tile('inscription',-342,-55,684,110,()=>{
    const fade=(c)=>across(-340,680,c+'00',[.14,c+'d8'],[.32,c+'f6'],[.68,c+'f6'],[.86,c+'d8'],c+'00');
    path('M-340 -26Q-243 -40 -99 -36L0 -42L99 -36Q243 -40 340 -26V32Q192 42 0 41Q-192 42 -340 32Z',fade('#0a1624'));
    rect(-340,-28,680,58,fade('#112c38'));
    for(const s of [-1,1])place(0,0,s,1,()=>{
      line(81,-19,282,-19,across(81,201,'#f5ca7c','#b36f2600'),1.5);
      line(12,35,281,35,across(12,269,'#c69249','#db973300'),1.1);
      poly([63,-19,69,-23,76,-19,69,-15],gold);
      poly([79,-19,90,-21,127,-19,90,-17],ivory);
      poly([2,35,16,33,39,35,16,37],gold);
    });
    poly([-6,35,0,30,6,35,0,40],'#7fe9e6',gold,1.15);
  },1.5);
};
