"use strict";
// 常驻天色。用灯柱、渠岸与石道的位置给夜色开口，住宅窗光留给祈愿。
module.exports=(p,pieces,frames,porchLights)=>{
  const {plate,rect,composite,grad,down,halo,poly,line,shine,place,alpha,paintLayer,lantern,mullion,masked}=p;
  // 晨昏保留原画的瓦色。入夜时只透出部分底色，余下的月色与街巷相接。
  const landmarks=pieces.filter(([key])=>key.endsWith('-court'));
  function reveal(amount) {
    composite('destination-out',()=>alpha(amount,()=>{
      for(const [key,x,y,z] of landmarks)
        paintLayer(frames.get(key).picture,x,y,z);
    }));
  }
  // 沿用喷泉原画的坐标。只让晶石切面透过天色，完整的金环和泉光留给祈愿。
  function fountainLight(strength) {
    p.plaza(()=>alpha(strength,()=>{
      composite('destination-out',()=>halo(360,690,36,46,'#ffffff',.44));
      halo(360,690,30,41,'#7ffaf8',.16);
      shine(356,675,5,.66);
      // 水纹把晶石的倒影截成几段，越靠近池沿越淡。
      halo(360,777,25,12,'#75fff9',.20);
      line(353,774,366,774,'#fff1bd80',1.6);
      line(357,779,369,779,'#c4fff96b',1.5);
      line(354,784,361,784,'#acfff848',1.3);
    }));
  }
  function beacons(strength) {
    alpha(strength,()=>{
      for(const [x,y] of [[219,472],[528,472],[103,674]]){
        halo(x,y-20,33,44,'#ffb839',.51);
        halo(x,y+7,39,10,'#ffe193',.48);
      }
      // 铁砧、铜钟、摊开的书页分别接炉光、金光与蓝白天光。
      halo(166,451,61,52,'#ff912e',.51);
      halo(528,392,32,34,'#ffbd38',.58);
      halo(104,588,38,30,'#ffe296',.48);
      for(const {crest:[x,y]} of courts){
        halo(x,y,19,25,'#81eaff',.55);
        shine(x,y,4,.74);
      }
    });
  }
  // 每座主建筑的左右檐角、檐高、屋徽和两侧花坛。灯光跨过建筑边缘，顺着草地散去。
  const courts=[
    {eaves:[126,235,406],crest:[195,389],beds:[115,261,475],ridge:[165,355,236,355]},
    {eaves:[496,560,350],crest:[528,339],beds:[464,594,475],ridge:[490,349,516,308]},
    {eaves:[53,156,605],crest:[104,551],beds:[50,171,676],ridge:[67,583,104,541]}
  ];

  function courtLight({eaves:[left,right,y],crest:[cx,cy],beds:[a,b,foot],ridge:[x0,y0,x1,y1]}) {
    const mid=(left+right)/2;
    const half=(right-left)/2;
    // 先减去局部遮光，让青瓦、檐下的石柱和墙脚的草仍能看出原本的材质。
    composite('destination-out',()=>{
      halo(mid,(y+foot)/2,half+107,(foot-y)/2+100,'#ffffff',.68);
      halo(cx,cy,half+62,79,'#ffffff',.73);
      halo((x0+x1)/2,(y0+y1)/2,69,43,'#ffffff',.59);
      halo(mid,y-12,half+64,64,'#ffffff',.68);
      halo((a+b)/2,foot-8,(b-a)/2+78,80,'#ffffff',.68);
      for(const x of [left,right])halo(x,y+14,58,74,'#ffffff',.77);
      for(const x of [a,b])halo(x,foot-5,61,45,'#ffffff',.78);
    });
    // 徽记泛青，檐灯泛金。吊环接在梁底，灯下暖光沿立柱向地面拉长。
    // 月光在朝上的瓦面铺开，沿墙体渐暗。反射光从立柱延伸到两侧近地处。
    halo(mid,y-27,half+38,57,'#80cdf2',.21);
    halo(cx,cy,half+12,46,'#63d9fb',.12);
    for(const x of [left,right])halo(x,(y+foot)/2,54,(foot-y)/2+15,'#ffdf94',.13);
    line(x0,y0,x1,y1,grad(x0,y0,x1,y1,'#ffedbc20','#fff0b899','#fff9bc49'),1.35);
    halo(x1,y1,12,11,'#ffcf63',.34);
    halo(cx,cy,18,19,'#a5ffff',.2);
    for(const x of [left,right]){
      halo(x,y+26,30,48,'#ffcc78',.15);
      halo(x,y+9,30,22,'#ffae4d',.2);
      halo(x,y+2,25,4,'#ffdc7c',.57);
      line(x,y+2,x,y+10,'#92633a',1.6);
      lantern(x,y+14,.61,true);
      halo(x,y+14,8,11,'#fff1ab',.91);
    }
    for(const x of [a,b]){
      halo(x,foot-6,56,34,'#ffa13d',.19);
      halo(x,foot,44,14,'#ffbc53',.36);
      lantern(x,foot-5,.42,true);
      halo(x,foot-6,7,8,'#ffdf75',.78);
    }
  }

  const sconces=[[200,444,.57],[505,445,.54],[551,445,.54],[83,640,.57],[125,640,.57]];
  const doorways=[[219,478],[528,478],[104,680]];
  // 巷口的树冠盖住两个靠外的灯位，檐灯留在内侧。
  const visiblePorches=porchLights.filter(([x,y])=>!(y>430&&y<460&&(x<36||x>680)));

  function nightLights() {
    composite('destination-out',()=>{
      for(const [x,y] of sconces)halo(x,y,49,55,'#ffffff',.82);
      for(const [x,y] of doorways)halo(x,y,71,35,'#ffffff',.74);
      for(const [x,y] of visiblePorches)halo(x,y+4,42,36,'#ffffff',.66);
      for(const [x,y,w,h] of [[165,448,76,57],[528,393,43,49],[104,588,43,38],[252,434,26,32]])
        halo(x,y,w,h,'#ffffff',.94);
    });
    halo(166,455,59,49,'#ff9029',.34);
    halo(168,477,64,17,'#ffa13b',.5);
    halo(252,435,21,28,'#ffbe49',.27);
    halo(528,399,31,31,'#ffbb4b',.31);
    halo(104,590,34,27,'#ffcf77',.25);
    for(const {crest:[x,y]} of courts){
      halo(x,y,16,21,'#64dffe',.4);
      shine(x,y,3,.77);
    }
    for(const [x,y,z] of sconces){
      halo(x,y,27,34,'#ff9f36',.29);
      lantern(x,y,z,true);
      halo(x,y,7,10,'#fff5b5',.85);
    }
    // 守钟人与抄书人仍在值夜。侧廊窗框与白天共用原画的尺度，灯光落在窗台下。
    for(const s of [-1,1]){
      for(const [x,y,w,h] of [[528+s*41.6,460,11,22],[104+s*33,655,14.5,30]]){
        halo(x,y-7,28,38,'#ff9435',.32);
        // 只点亮帷幔下方的玻璃，左钟廊还被前方门柱遮住了半扇。
        const opening=y===460
          ? s<0?'M481.8 437H485.5V460H481.8Z':'M564 436H573.5V460H564Z'
          : 'M'+(x-7)+' 638l7 4 7 -4V655h-14Z';
        masked(opening,()=>mullion(x,y,w,h,true));
        halo(x,y-10,16,23,'#ffbd48',.45);
      }
    }
    for(const [x,y] of doorways){
      halo(x,y-14,31,32,'#ffb64a',.18);
      halo(x,y,46,16,'#ffce70',.51);
    }
    for(const [x,y,z,ground] of visiblePorches){
      halo(x,y,22,24,'#ff9036',.36);
      lantern(x,y,z,true);
      halo(x,y,5,7,'#fff4ab',.78);
      halo(x,ground,28,10,'#ffb450',.4);
    }
  }

  function canalLights() {
    // 灯座落在北岸的石墩上。倒影随水纹断开，两岸之间保留蓝绿色的水面。
    for(const x of [96,236,488,628]){
      halo(x,893,53,25,'#ffac36',.4);
      lantern(x,900,.78,true);
      halo(x,900,12,15,'#ffd775',.69);
      halo(x,931,20,24,'#ffb448',.32);
      // 水上的碎光由 CityCanal 跟随水流取样。
    }
  }
  // 晨昏要辨认整栋建筑。夜晚保留屋面的底色，分别检查门灯、檐灯和花坛灯。
  function checkLight({key,canvas,density,ax,ay}) {
    const ctx=canvas.getContext('2d');
    const shade=(x,y)=>ctx.getImageData(Math.round(ax+x*density),Math.round(ay+y*density),1,1).data[3];
    if(key==='home-moonlight'){
      const street=Math.min(shade(190,591),shade(50,453));
      // 离开灯芯取样。瓦面、钟廊和书阁山墙仍带夜色，同时能透出表面纹理。
      for(const [x,y] of [[170,380],[226,375],[510,374],[521,418],[120,589],[80,610]]){
        const ratio=shade(x,y)/street;
        if(ratio<.26||ratio>.84)throw Error('[OathTower][Art] 建筑受光超出夜景范围 '+x+','+y);
      }
      function checkLamp(x,y){
        const [r,g,b]=ctx.getImageData(ax+x,ay+y,1,1).data;
        if(r<215||g<155||r-b<45)throw Error('[OathTower][Art] 夜灯未点亮 '+x+','+y);
      }
      for(const [x,y] of sconces)checkLamp(x,y);
      for(const {eaves:[left,right,y],beds:[a,b,foot]} of courts){
        for(const x of [left,right])checkLamp(x,y+14);
        for(const x of [a,b])checkLamp(x,foot-6);
      }
      return;
    }
    // 晨昏的两侧瓦面应随日出和日落交换明暗。
    const facing=key==='home-dawn'?-1:1;
    for(const {eaves:[l,r,y]} of courts){
      const roof=x=>ctx.getImageData(Math.round(ax+x*density),Math.round(ay+(y-8)*density),1,1).data;
      const left=roof(l+10),right=roof(r-10);
      const [lit,shadow]=facing<0?[left,right]:[right,left];
      if(lit[0]-shadow[0]<60 || lit[3]<45 || lit[3]>205)
        throw Error('[OathTower][Art] '+key+' 屋面光向或明暗错误 '+l+','+y);
    }
  }
  const lamps=pieces.filter(([key])=>key==='street-lamp');
  checkLight(plate('welcome','home-moonlight',0,230,720,1050,1,()=>{
    rect(0,230,720,1050,grad(160,220,465,1250,'#1829579f','#0c2148b5','#170f3cb9'));
    rect(0,230,720,1050,down(230,1080,'#050e351e','#07114600','#06123647'));
    // 月色沿门洞、石桥和水面落下，工坊炉火照到两级台阶。
    composite('destination-out',()=>{
      halo(363,458,155,508,'#ffffff',.43);
      halo(374,930,217,366,'#ffffff',.41);
      for(const [,x,y] of lamps) halo(x,y-20,84,99,'#ffffff',.81);
      for(const [x,y,r] of [[359,690,109],[358,235,63]])
        halo(x,y,r,r,'#ffffff',.78);
    });
    // 在灯芯与反光之前减薄建筑表面的夜色，露出石柱、屋瓦和门廊的固有色。
    reveal(.69);
    for(const court of courts)courtLight(court);
    nightLights();
    halo(360,667,92,130,'#77dbff',.28);
    halo(357,736,113,37,'#4ce0ff',.34);
    fountainLight(1);
    for(const [,x,y] of lamps){
      halo(x,y-42,59,62,'#ff9a35',.53);
      halo(x,y-42,17,24,'#ffbf4e',.69);
      rect(x-3.5,y-49,7,14,'#fff5b8');
      halo(x,y,76,27,'#ffb446',.48);
    }
    for(const center of [206,485]){
      halo(center,948,100,28,'#67cfff',.21);
      for(let i=0;i<19;i++){
        const x=center+Math.sin(3.17*i+i*i)*48,y=926+(i*37%42);
        line(x,y,x+4+i%8,y,'#bdffff6f',.6+i%3*.29);
      }
    }
    canalLights();
    for(const x of [284,436]){
      halo(x,225,37,41,'#ffb735',.42);
      halo(x,232,43,29,'#ffe879',.29);
    }
  }));
  // 日出日落切换光向。街灯与建筑不翻转，瓦面、金边与立柱分别着光。
  for(const dawn of [false,true])checkLight(plate('welcome',dawn?'home-dawn':'home-horizon',0,230,720,1050,.85,()=>{
    place(dawn?720:0,0,dawn?-1:1,1,()=>{
      rect(0,230,720,1050,grad(655,250,122,1140,'#ffbd5668','#de623345','#50245967','#39294e93'));
      for(const [x,w,opacity] of [[322,70,'25'],[455,19,'2c'],[509,133,'38'],[702,42,'2d'],[781,177,'27']]){
        poly([x,228,x+w,228,x+w-412,1160,x-521,1160],
          down(230,930,'#ffdf8e'+opacity,'#ffe59613','#ffbf5100'));
      }
      halo(626,262,465,472,'#ffcb57',.24);
    });
    rect(0,252,720,606,down(252,606,'#30204400','#36254c4d','#44203b4a','#37184000'));
    reveal(.97);
    require('./city-sunlight.cjs')(p,landmarks,frames,dawn);
    beacons(dawn ? .49 : .66);
    fountainLight(.6);
    const side=dawn?-1:1;
    for(const [,x,y] of lamps){
      poly([x-6,y,x+5,y,x-side*33,y+43,x-side*49,y+49],'#64223e40');
      halo(x,y-40,22,26,'#ff9e32',.38);
      rect(x-3,y-49,6,13,'#ffe8a3c0');
    }
    for(const center of [211,530]){
      halo(center,946,114,33,'#ffaf4d',.45);
    }
    shine(dawn?186:534,941,3.8,.8);
  }));
};
