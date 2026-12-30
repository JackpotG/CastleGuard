// 斜照叠在建筑原画上，保留剪影、门洞与瓦缝。仅出图时逐像素采样。
"use strict";
const {createCanvas}=require('@napi-rs/canvas');

// 从屋顶主坡到檐下的分界、半宽、檐口亮边与门柱。坐标与街区原画一致。
const surfaces={
  'workshop-court':{axis:184,width:68,eave:406,edge:[[117,405,134,382],[236,355,251,405]],post:[130,237]},
  'clocktower-court':{axis:528,width:39,eave:350,edge:[[490,349,516,308],[522,307,561,348]],post:[501,555]},
  'archive-court':{axis:104,width:59,eave:605,edge:[[68,582,104,541],[104,541,140,582]],post:[57,150]}
};
const clamp=v=>Math.max(0,Math.min(1,v));

function sunlitFace(picture,lot,surface,dawn) {
  const {canvas,density,ax,ay}=picture;
  const {width:w,height:h}=canvas;
  const [,x,y,z]=lot;
  const {axis,width,eave}=surface;
  const side=dawn?-1:1;
  const light=dawn?[255,225,146]:[255,170,69];
  const shade=dawn?[32,69,114]:[44,30,80];
  const result=createCanvas(w,h),ctx=result.getContext('2d');
  const data=canvas.getContext('2d').getImageData(0,0,w,h).data;
  // 在独立缓冲中写光色，取样时仍能读到迎光方向的原始轮廓。
  const output=ctx.createImageData(w,h),out=output.data;
  for(let j=0;j<h;j++)for(let i=0;i<w;i++){
    const k=(j*w+i)*4;
    if(!data[k+3])continue;
    const u=x+(i-ax)*z/density, v=y+(j-ay)*z/density;
    const roof=v<eave;
    const facing=side*(u-axis)/width;
    // 檐下留一条投影，正面保留石料原色，转角和上坡瓦面向阳。
    const exposure=facing+(roof ? .29 : .04)-(v>=eave&&v<eave+10 ? .44 : 0);
    const toward=clamp(exposure), away=clamp(-exposure);
    const open=i+side*6;
    const rim=j>4&&open>=0&&open<w&&data[((j-5)*w+open)*4+3]<60;
    const warm=exposure>0||rim;
    // 铜边、石灰和瓦片各自留住笔触，深色勾线不被高光盖住。
    const value=(data[k]+2*data[k+1]+data[k+2])/1020;
    // 画稿的左坡自带日光，黄昏让背光瓦面冷下来，右坡才能显出晚霞的方向。
    const sun=toward*(roof ? (dawn ? .55 : .66) : .47);
    const shadow=!dawn&&roof ? Math.sqrt(away)*.65 : away*.34;
    const strength=warm ? (rim ? .79 : sun)*(.44+value*.86) : shadow;
    // 迎光处使用滤色，保住日光下的白色石灰与亮金饰边。
    for(let channel=0;channel<3;channel++){
      const base=data[k+channel];
      out[k+channel]=warm ? base+(255-base)*light[channel]/255 : shade[channel];
    }
    out[k+3]=data[k+3]*strength;
  }
  ctx.putImageData(output,0,0);
  return {...picture,canvas:result};
}

module.exports=function sunlight({paintLayer,halo,line,grad,shine},landmarks,frames,dawn) {
  const side=dawn?-1:1;
  const gold=dawn?'#ffed9c':'#ff993c';
  for(const lot of landmarks){
    const [key,x,y,z]=lot;
    const surface=surfaces[key];
    const {axis,width,eave,edge,post}=surface;
    const pillar=post[dawn?0:1], [a,b,c,d]=edge[dawn?0:1];
    paintLayer(sunlitFace(frames.get(key).picture,lot,surface,dawn),x,y,z);
    // 光从迎光面的瓦脊顺着柱边落到石阶和草地，侧向渐弱。
    halo(axis+side*width*.74,eave-21,width*.92,52,gold,dawn ? .19 : .23);
    line(a,b,c,d,grad(a,b,c,d,gold+'80','#fff7c6eb',gold+'96'),2.2);
    shine(dawn?a:c,dawn?b:d,3.3,.69);
    halo(pillar,(eave+y)/2,20,(y-eave)/2,gold,.28);
    halo(pillar,y+4,74,21,gold,dawn ? .34 : .42);
  }
};
