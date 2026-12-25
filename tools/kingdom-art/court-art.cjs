// 与城楼共用琉璃瓦、黄铜包边、窗棂和翼徽。这里的图层都不烘焙文字或交互状态。
"use strict";
module.exports = function court({
  plate, place, around, alpha, path, poly, stroke, line, rect, box, oval, dot, arc, masked,
  across, down, radial, grad, halo, shine, brass, bronze, jade, gem, sigil, herald, bolt,
  plinth, wallFront, pier, portico, mullion, eave, trim, diary, rand, between, pick
}) {
  const paint = (key,w,h,fn,d=1.5)=>plate("court",key,-w/2,-h/2,w,h,d,fn);
  const mirror = fn=>{ for (const side of [-1,1]) place(0,0,side,1,fn) };
  const gold = '#ffdf8c', ivory='#fff7ce', rim='#563a2d';
  // 门口台阶和两座大建筑使用同一局部坐标原点。书页替代钟腔，轮廓收在花园地块内。
  plate('court','archive',-120,-210,240,242,2,()=>{
    plinth(144);
    wallFront(-3,-6,136,83);
    for(const s of [-1,1]){
      pier(s*64,-6,79,.68);
      mullion(s*44,-27,19,40,true);
      herald(s*45,-83,.49,'#ae3a42');
    }
    portico(0,-5,55,69,true);
    eave(0,-83,168,60,87,6);
    // 两侧书架和铜铆钉衬出窄高的中央山墙。
    for(const s of [-1,1]){
      trim(s*46-13,-20,26,5);
      for(let k=0;k<3;k++)bolt(s*(44+8*k),-81,1.5);
    }
    path('M-39 -77L-37 -115 0 -158 37 -115 39 -77Z',down(-150,80,'#f5e5b0','#b88650','#975439'),rim,2.8);
    path('M-34 -76V-116L0 -150 34 -116V-76Z',jade(-154,89),'#fae5ae',2.35);
    path('M-48 -111L0 -165 48 -111 37 -113 0 -151 -37 -113Z',brass(-166,51),'#6a432b',2.8);
    stroke([-49,-113,0,-167,49,-113],ivory,1.5);
    trim(-41,-80,82,7);
    halo(0,-111,47,44,'#ffdd6d',.53);
    place(0,-108,1.19,1.17,diary);
    gem(0,-159,6.8,12,.57);
    shine(-4,-161,5);
    for(const s of [-1,1])halo(s*43,-41,21,28,'#ffc356',.29);
  });

  paint('gate-stage',248,68,()=>{
    path('M-111 -18H111L103 0 111 18H-111L-104 0Z','#682737','#422132',3);
    mirror(()=>{
      path('M85 -18H117L108 0 117 18H85Z',across(85,36,'#501d2a','#aa3745','#752438'),'#d9944c',1.65);
      stroke([96,-14,111,-14,104,0,111,14,96,14],'#ffcf75',1.2);
    });
    path('M-81 -24H81L99 0 81 24H-81L-99 0Z',brass(-24,50),'#523525',3);
    path('M-79 -20H79L94 0 79 20H-79L-94 0Z',down(-20,40,'#3d777e','#224457','#11273a'),'#623f2e',1.7);
    mirror(()=>{
      stroke([61,-18,78,-18,89,0,78,18,61,18],'#96b6ad',1.4);
      gem(75,0,7,11,.39);
      line(5,-21,62,-21,ivory,1);
    });
    shine(-67,-22,5);
  },2);
  paint('ledger',530,72,()=>{
    mirror(()=>{
      path('M8 0L23 -7 47 -7V7H23Z',brass(-8,15),rim,1);
      path('M156 -6H196L213 0 196 6H156Z','#183343','#d89e5c',2);
      stroke([199,0,222,0,228,-5,252,-5],'#342a2a',4);
      stroke([199,0,222,0,228,-5,252,-5],gold,1.6);
      gem(216,0,4,6,.1);
    });
    path('M0 -24L20 0 0 24 -20 0Z',jade(-24,48),'#523521',4);
    path('M0 -24L20 0 0 24 -20 0Z',null,gold,1.85);
    gem(0,0,9,15,.6);
  });
  paint('guidance',600,80,()=>{
    // 深色薄雾和消失在草地上的金线，不用整块实色挡板。
    rect(-300,-28,600,56,across(-300,600,'#0a212900','#10273575','#0e243294','#0d263a99','#0e243294','#10273575','#0a212900'));
    for(const y of [-27,27]) line(-294,y,294,y,across(-294,588,'#f8cb6600','#e8c67982','#fff0acb0','#e8c67982','#f8cb6600'),1.2);
    for(const s of [-1,1]){
      gem(s*258,0,5,8,.2);
      line(s*268,0,s*283,0,'#ffdf8ca6',1.5);
      dot(s*287,0,1.7,'#f6d4989a');
    }
  },1.5);
  paint('sun-orb',152,152,()=>{
    halo(0,0,75,75,'#ffa321',.77);
    halo(0,0,51,51,'#ffcc29',.94);
    for(let i=0;i<8;i++)around(0,0,Math.PI*i/4,()=>{
      poly([0,-(i%2?31:57),3,-14,0,0,-3,-14],down(-48,50,'#fff19228','#fff488','#fff9b1'));
      dot(0,-(i%2?37:47),1.65,'#fff19c');
    });
    dot(0,0,25,null,'#ffdf84bb',1.15);
    arc(0,0,29,-1.27,.42,ivory,2.4);
    arc(0,0,29,2.02,3.67,ivory,2.4);
    dot(0,0,18,radial(-4,-4,25,'#ffffff','#ffffdd','#ffde41','#ffab00'),'#ffec65',2.4);
    shine(-7,-11,13);
  },1);

  // 外框与所有内衬的四角宽度固定。运行时仅拉伸平直部分。
  function cut(w,h,r=12) {
    const x=w/2,y=h/2;
    return [-x+r,-y,x-r,-y,x,-y+r,x,y-r,x-r,y,-x+r,y,-x,y-r,-x,-y+r];
  }
  function litEdge(w,h,r,colors) {
    poly(cut(w,h,r),down(-h/2,h,...colors),'#322836',1.45);
    stroke([-w/2,-h/2+r,-w/2+r,-h/2,w/2-r,-h/2,w/2,-h/2+r],ivory,1.3);
  }
  function gildedCorner(x,y,s,t) {
    place(x,y,s,t,()=>{
      path('M0 33V13L13 0H34L28 5H17L6 16V28Z',brass(0,34),rim,1.1);
      path('M7 23L7 11 11 7H23L17 12 13 12 12 17Z',gold,rim,.9);
      gem(9,9,5.1,6.4,.28);
      bolt(1,41,2.2);
      bolt(41,1,2.2);
    });
  }
  const bevel=['#fce4a0','#b57945','#623c2e','#d7964d','#f6df95'];
  paint('court-frame',650,1020,()=>{
    poly(cut(648,1018,22),'#101b2b',rim,2);
    litEdge(643,1013,20,bevel);
    poly(cut(635,1005,18),down(-503,1006,'#224055','#0e2536','#263c43','#101d2f','#192e3d'),'#472d28',2);
    poly(cut(627,997,16),down(-500,1000,'#356c72','#163345','#112635','#122a3b','#172a36'),'#e0b870',1.4);
    // 城楼高窗透入的一束光与星尘，刻意压低图案的对比度，给树线、题记留出阅读空间。
    masked('M-313 -482L-296 -498H296L313 -482V482L296 498H-296L-313 482Z',()=>{
      halo(-40,-280,430,511,'#70cbc3',.14);
      halo(0,357,340,427,'#c0935b',.12);
      for(let i=0;i<8;i++){
        const x=between(-85,290),w=between(18,81);
        poly([x,-499,x+w,-499,x+w-378,286,x-403,286],down(-499,785,'#f3f2c00a','#ffe7b400'));
      }
      for(let x=-500;x<=500;x+=60){
        line(x-176,-465,x+39,498,'#94c3c109',1);
        line(x+176,-465,x-39,498,'#94c3c109',1);
      }
      for(let i=0;i<153;i++){
        const x=between(-310,310),y=between(-499,482);
        alpha(between(.08,.44),()=>{
          if(i%17===0)shine(x,y,between(3,6));
          else dot(x,y,between(.45,1.45),pick([ivory,gold,'#b9e6df']));
        });
      }
      // 顶部短帷幕与书页上的红色旌旗同色。两边留出关闭按钮和页签间隙。
      rect(-313,-498,626,81,down(-498,81,'#081424a9','#1024368c','#18354700'));
      halo(0,-466,260,88,'#7bdfc8',.15);
      for(const s of [-1,1])place(0,0,s,1,()=>{
        herald(225,-500,.69,'#ae3744');
        stroke([139,-472,156,-472,164,-477,201,-477],'#945931',3.2);
        stroke([139,-473,156,-473,164,-478,201,-478],gold,1.35);
        line(163,-470,198,-470,'#ffe69b96',1.1);
        gem(159,-474,5,7.6,.27);
        line(252,-423,298,-423,'#d6bf8396',1.3);
        line(188,-423,199,-423,'#d6bf8396',1.3);
        gem(225,-423,3.6,5.3);
        for(let y=-307;y<=308;y+=308)gem(318,y,3.3,7);
      });
      // 内层的细镶线给 9 宫切片留下平直的滚边。
      for(const s of [-1,1])line(s*307,-431,s*307,457,'#85b3b335',1);
    });
    for(const s of [-1,1])for(const t of [-1,1])gildedCorner(-s*320,-t*505,s,t);
    for(const t of [-1,1])place(0,-502*t,1,t,()=>{
      path('M-50 -2H50L31 2H14L0 10 -14 2H-31Z',brass(-4,14),rim,1);
      gem(0,1,7,8,.35);
    });
    shine(-310,-497,7);
    shine(309,496,5);
  },1);

  paint('court-inset',272,144,()=>{
    poly(cut(269,141,12),down(-71,142,'#765539','#e9c583','#66412e','#c38d53'),'#0c1721',2);
    poly(cut(263,135,11),down(-67,136,'#12293a','#132837','#193844'),'#efd59b',.85);
    poly(cut(255,127,8),null,'#61868c89',1);
    for(const s of [-1,1])for(const t of [-1,1])bolt(s*125,t*61,2.55);
  });
  paint('court-line',544,26,()=>{
    line(-270,0,270,0,across(-270,540,'#ffde7e00','#f6c478aa','#ffe7ac','#f6c478aa','#ffde7e00'),1.6);
    mirror(()=>poly([6,0,24,-2,40,0,24,2],gold));
    gem(0,0,7,10,.33);
  });
  // 法术、工坊和守钟匠共用同一套选项状态。冷灰仍有足够的文字对比度。
  const button = (key,colors,light,outline,tabs=false) => {
    paint(key,204,60,()=>{
      const metal=outline||bevel;
      poly(cut(202,58,12),'#0b1e2a','#111622',1.5);
      poly(cut(199,55,11),down(-28,56,...metal),'#432e29',1.3);
      poly(cut(193,49,9),down(-25,50,...colors),'#332932',1.7);
      stroke([-94,-13,-85,-22,85,-22,94,-13],light,1.6);
      line(-83,21,83,21,'#021a2773',1.2);
      mirror(()=>{
        if(!tabs) {
          poly([80,0,86,-6,92,0,86,6],down(-6,12,...metal),'#2829309c',1);
          dot(86,0,1.8,light);
        } else {
          stroke([83,-17,91,-9,91,9,83,17],light,1.5);
        }
      });
    },1.5);
  };
  button('court-primary',['#439386','#327974','#1a575d','#154355'],'#88dccc');
  button('court-secondary',['#446779','#2b5065','#1c3c50','#162f40'],'#92b4be');
  button('court-danger',['#ab4a50','#853441','#702d3c','#461f32'],'#f48d78');
  button('court-muted',['#455565','#394957','#323e4a','#283440'],'#788995',['#83959a','#4b5e69','#363a3f','#69777f']);
  button('court-tab',['#ffeab6','#f4d494','#eab876','#d59050'],'#fff2cb',bevel,true);
  button('court-tab-idle',['#254356','#1a3345','#142f41','#102739'],'#718c94',['#9f8860','#a28c68','#916b45','#8a6a4c'],true);

  function tile(key,colors,rims,light) {
    paint(key,124,110,()=>{
      poly(cut(122,108,15),down(-54,108,...rims),'#0d1b27',1.6);
      poly(cut(116,102,12),down(-51,102,...colors),'#132232',1.5);
      halo(-3,-14,55,41,light,.20);
      poly(cut(109,95,10),null,light+'77',1.15);
      line(-48,16,48,16,across(-48,96,light+'00',light+'88',light+'00'),1);
      for(const s of [-1,1]){
        stroke([s*31,49,s*45,49,s*56,38,s*56,26],light+'cc',1.6);
        dot(s*44,46,1.4,light);
      }
    },2);
  }
  tile('tile-lit',['#325363','#18394a','#122e3a'],bevel,'#ffe4a3');
  tile('tile-ready',['#326863','#1b4950','#123741'],['#fff0b1','#74e5d5','#429d9d','#d4ffdb'],'#86f6cf');
  tile('tile-locked',['#243b4e','#1d3448','#1a2d40'],['#8096a7','#486978','#405361','#56727e'],'#91b6c5');
  paint('tile-focus',148,134,()=>{
    poly(cut(131,117,17),null,'#ffb3514f',9.5);
    poly(cut(131,117,17),null,brass(-58,116),3.2);
    for(const s of [-1,1]) {
      gem(s*65,0,5,9,.6);
      stroke([-42,s*58,-21,s*58,0,s*63,21,s*58,42,s*58],gold,1.75);
    }
    shine(-53,-54,8);shine(51,55,6);
  },2);

  // 玩法徽章。靶场、王城与无尽沙漏使用相同的金属外圈，内图各自独立。
  const seal=(name,glow,draw)=>paint(name,184,184,()=>{
    halo(0,0,89,89,glow,.27);
    dot(0,0,68,brass(-67,134),'#302731',2.8);
    dot(0,0,64,radial(-11,-19,91,glow+'73','#163748','#0b2033'),'#4e322a',2.5);
    dot(0,0,57,null,'#ffdb8c79',1.25);
    for(let i=0;i<36;i++)around(0,0,Math.PI*i/18,()=>{
      line(0,-62,0,i%3===0?-56:-59,'#fce29c9f',i%3===0?1.65:1);
    });
    for(let i=0;i<4;i++)around(0,0,Math.PI*i/2,()=>gem(0,-66,5,8,.45));
    for(let i=0;i<17;i++) {
      const a=rand()*Math.PI*2, r=between(31,55);
      dot(Math.cos(a)*r,Math.sin(a)*r,between(.6,1.9),'#fff8cfb4');
    }
    draw();
    shine(-40,-52,9);
  },2);
  seal('mode-range','#ee9656',()=>{
    for(const s of [-1,1]){
      line(s*8,13,s*24,44,'#402e2e',10);
      line(s*8,13,s*24,44,'#b97236',6);
    }
    dot(-3,-4,40,brass(-44,80),rim,2);
    for(let i=0;i<5;i++)dot(-3,-4,34-7*i,i%2===0?'#b7383b':'#ffe8aa','#6e282e',1);
    place(-3,-4,1,1,()=>{
      path('M0 0L5 -14 14 -6Z','#73e1f2','#083b52',1.6);
      line(8,-8,43,-43,'#693b2a',5);
      line(8,-9,43,-44,ivory,2.35);
      path('M27 -27L30 -40 49 -53 44 -42 55 -46 42 -30Z',jade(-53,24),gold,1.7);
      line(27,-27,50,-50,ivory,2.1);
    });
  });
  seal('mode-keep','#69d0ce',()=>{
    line(-3,-29,-3,-64,rim,4);line(-4,-29,-4,-64,gold,1.9);
    path('M-2 -63Q8 -68 16 -61T34 -62L28 -53 35 -45Q23 -40 11 -46L-2 -48Z',
          down(-63,19,'#e85245','#882337'),'#ffd079',1.25);
    wallFront(-3,31,60,58);
    eave(-3,-26,51,17,11,3);
    portico(-3,32,24,33);
    for(const s of [-1,1]){
      wallFront(s*28,32,21,40);
      eave(s*28,-10,26,23,2,3);
      mullion(s*28,16,6,15,true);
      trim(s*28-12,24,24,5);
    }
    trim(-44,31,88,5);
    gem(-3,-13,5,8,.39);
  });
  seal('mode-endless','#9674d5',()=>{
    halo(0,0,58,53,'#7864e8',.52);
    path('M-22 -33C-21 -8 -5 -9 -5 0C-5 10 -24 12 -22 33H22C22 12 5 10 5 0C5 -10 22 -8 22 -33Z',
         down(-33,66,'#488dad','#21557d','#388ca0','#153e69'),'#f9e8a9',2.3);
    for(const s of [-1,1]){
      line(s*29,-31,s*29,31,rim,8);
      line(s*29,-31,s*29,31,gold,4);
      place(0,0,1,s,()=>{
        trim(-37,-41,74,9);
        trim(-29,-46,58,5);
        for(const x of [-29,29])bolt(x,-36,2.8);
        gem(0,-36,6,9,.33);
      });
    }
    path('M-16 -21Q-6 -18 15 -21Q15 -16 0 -3Q-14 -15 -16 -21 M-17 29Q-13 23 0 16Q13 22 17 29Z',
         down(-21,50,'#fff5bb','#f3ab43','#fff57a','#fa9c38'),gold,1.3);
    line(0,-4,0,10,'#fff8be',2);
    halo(0,1,27,24,'#ffd652',.7);
    shine(0,1,10);shine(-28,14,5);
  });


  // 中央留透空的玻璃条，填充比例和数值由战场实时绘制。
  paint("meter-rim",176,34,()=>{
    const frame="M-78 -13H78L83 0 78 13H-78L-83 0Z M-77 -9V9H77V-9Z";
    path(frame,down(-13,26,'#ffe9ac','#bb7936','#865128','#dfa85c'),'#432c24',1.35);
    rect(-77,-9,154,18,down(-9,18,'#fff7c95c','#c8fbff18','#10233c21','#14283999'));
    line(-75,-8,75,-8,'#e2fff787',1.35);
    line(-75,8,75,8,'#0c162b91',1.2);
    for(const s of [-1,1]){
      poly([s*75,-9,s*79,-1,s*75,9,s*80,9,s*82,0,s*79,-9],brass(-9,18),rim,1);
      bolt(s*79.5,0,1.7);
    }
  },2);
};
