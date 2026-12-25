// 从城内望向城门。门槛与墙脚共用 y=230，路心留给开合的闸门和车队。
"use strict";
module.exports = function gateFoot(p) {
  const {plate,place,alpha,path,poly,stroke,line,rect,box,oval,dot,masked,
    across,down,halo,chalk,tuft,between,pick}=p;

  // 顶面见光，立面承重，右侧接地投影。墙墩的底座分别落在不同的纵深。
  function base(x,y,w,depth,h) {
    const r=w/2;
    place(x,y,1,1,()=>{
      poly([-r,1,r,1,r+11,7,-r+8,7],'#13223473');
      poly([-r,-h,r,-h,r,0,-r,0],across(-r,w,'#9e8267','#b5a080','#a08b73','#796455'),'#4e403c',1);
      poly([-r,-h,-r+depth*.62,-h-depth,r-depth*.62,-h-depth,r,-h],
        down(-h-depth,depth,'#b7a184','#edd3a0'),'#665347',.8);
      line(-r+1,-h,r-1,-h,'#ffe5ae',1.4);
      line(-r+1,-h+1,-r+1,-1,'#ddbf94',1);
      line(-r+1,-1,r,-1,'#625344',1);
      poly([r-4,-h,r,-h,r,-1,r-6,-1],'#563e392e');
      if(w>58)for(const j of [-1,1]){
        const u=j*w*.19;
        line(u-1,-h-depth+1,u,-h,'#a58c6f',1);
        line(u,-h,u,-1,'#645549',.85);
      }
    });
  }

  function threshold() {
    // 平缓的石坡与两侧错开的阶石。青铜轮迹汇入原有石道的两条边线。
    halo(367,234,92,41,'#191b27',.67);
    const apron='M308 228H412L412 251H308Z';
    path(apron,down(227,26,'#665140','#9e8261','#c4a077'),'#735a42',.65);
    masked(apron,()=>{
      for(let row=0;row<3;row++) {
        const y=229+row*7.6;
        for(let i=-2;i<=2;i++){
          const x=360+(i-(row%2)*.5)*31;
          const color=pick(['#a18b71','#a28e76','#ad987c','#b89d7f']);
          box(x,y,30.3,7.2,.8,color);
          line(x+1,y+1,x+29,y+1,'#f4dca879',.85);
        }
      }
      rect(304,227,112,26,down(227,26,'#241924b3','#45303e50','#3e353626'));
    });
    for(let s of [-1,1]){
      place(360,0,s,1,()=>{
        poly([31,229,36,229,37,252,32,252],across(31,5,'#624230','#e6c38b','#9d754d'));
        poly([42,229,55,229,60,255,49,256],down(229,30,'#665042','#45342f'));
        for(let i=0;i<4;i++) base(48+i*1.25,235+i*5.6,17,3,3);
      });
    }
    for(let s of [-1,1]) {
      const x=360+s*34;
      poly([x-2.5,232,x+2.5,232,x+3,250,x-3,250],down(232,19,'#957049','#bf9863','#947f60'),'#573e34',.7);
      line(x,233,x,251,'#ddbb7a',1.6);
      line(x,251,x+s,263,'#bda17d',1.9);
    }
    line(322,230,398,230,'#2b2027',2.1);
    line(325,231.6,395,231.6,'#e0b271',1.05);
    poly([324,230,396,230,408,245,347,242],'#32283133');
    halo(359,228,44,13,'#151928',.38);
    halo(360,248,56,18,'#583d2b',.17);
    line(329,251.5,391,251.5,'#e0be87aa',1.15);
  }

  function buttress(x,w,y) {
    rect(x-w/2,224,w,y-224,chalk(x-w/2,w),'#715c48',1);
    rect(x-w/2,228,w,y-228,down(228,y-228,'#55413c83','#513d360f'));
    base(x,y-4,w+5,3,5);
    base(x,y+4,w+11,3,5);
  }
  function vine(x,y,length,dir) {
    const bend=between(-6,6),k=length/9;
    for(let i=0;i<9;++i){
      const a=x+bend*i/9+Math.sin(i*.86)*1.7;
      const side=i%2?-dir:dir, b=y+i*k;
      const r=between(2,3.4)*(1-.045*i);
      oval(a,b,r*.95,r*1.31,'#162e2bb8',null,0,side*.5);
      oval(a+side*r*.54,b-.6,r*.75,r*1.19,pick(['#456639','#486941','#749441','#386340']),null,0,-side*.76);
      line(a,b-.2,a+side*r,b+.5,'#b2be6e',.7);
    }
  }
  function leaves(x,y,w,h,tone) {
    halo(x+4,y+5,w*1.44,h*1.48,'#112832',.75);
    tuft(x,y,w,h,tone);
    halo(x+2,y,w*1.43,h*1.5,'#152839',.33);
    for(let i=0;i<w*.35;i++){
      const f=between(-.77,.55),u=x+f*w,v=y-h*between(.34,.82);
      oval(u,v,between(1,2.4),between(.7,1.4),pick(['#ebd27d92','#bad07c93','#e6ba7294']),null,0,between(-.8,.8));
    }
  }
  function entrance(){
    // 投影与地砖先跨过底图接缝，城墙外侧和战斗层保持原样。
    for(let x of [0,414])rect(x,227,306,55,down(227,55,'#131e2b5a','#14203127','#1c263600'));
    for(let s of [-1,1]) place(360,0,s,1,()=>{
      poly([57,228,360,225,360,255,82,268,59,257],down(222,41,'#12203165','#12203105'));
      rect(41,222,323,16,down(222,16,'#4c4141','#786459','#4d4342'),'#4f433e',1);
      for(let k=0;k<9;k++)base(61+k*37,242,37.5,4,9);
      base(225,244,91,4,8);
      buttress(176,36,244);
      buttress(123,18,242);
      buttress(95,18,242);
      buttress(47,15,238);
      poly([59,243,108,243,137,268,74,259],'#1623395c');
      for(let i=0;i<7;i++)oval(78+between(-13,12),247+between(1,8),between(3,6),between(1.2,2.3),'#d2a56c39');
    });
    threshold();
    for(const a of [[5,245,55,30,1],[30,229,24,17,3],[59,247,25,19,0],[95,256,25,11,1],
      [141,243,20,10,3],[155,250,26,17,1],[177,253,14,8,0],[202,257,24,12,3],
      [274,253,15,9,1],[289,251,11,7,0],[439,249,18,8,3],[459,256,14,8,1],
      [526,254,27,13,1],[561,253,39,11,3],[587,235,31,17,1],[608,241,17,11,0],
      [631,254,28,16,3],[680,251,36,14,1],[710,239,51,26,0],[722,216,31,18,1]])leaves(...a);
    for(let x of [6,509])alpha(.66,()=>{
      for(let i=0;i<3;i++)halo(x+i*104,238,128,46,'#192a3c',.65);
    });
    for(const [x,y,h,s] of [[36,219,18,1],[142,213,24,-1],[149,212,12,1],[155,213,30,1],[561,211,18,-1],[574,213,21,-1],[666,219,28,-1]])vine(x,y,h,s);
    for(const [x,y,shade] of [[137,252,0],[281,253,1],[511,256,0],[34,232,1],[612,247,0],[229,260,0]]){
      for(let j=0;j<11;++j){
        const xx=x+between(-10,9),yy=y+between(-6,4),s=between(.6,1.4);
        oval(xx+1,yy+2,s*1.6,s,'#1d372a99');
        dot(xx,yy,s,shade?'#efae57':pick(['#ffda89','#c16a39','#f8cb76','#ece2b9']));
      }
    }
    for(let s of [-1,1]){
      const x=360+s*78;
      halo(x,212,29,38,'#ffb036',.30);
      halo(x,236,17,15,'#ffc757',.21);
    }
  }
  plate("light","gate-foot",0,191,720,103,1.5,entrance,0,230);
};
