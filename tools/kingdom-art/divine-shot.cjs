// 圣弓的两种出箭声共用同一股气流。连续齐射压缩尾声，保留冲击。
"use strict";

const RATE=32000, TAU=2*Math.PI;
const sin=cycles=>Math.sin(TAU*cycles);
const fade=x=>{x=Math.min(1,Math.max(0,x));return x*x*(3-2*x)};

// 白噪声经过两层带通，中心频率随气浪前沿移动。低 Q 值避免窄带的金属余响。
function windBand() {
  let low=0,high=0,output=0;
  return (air,hz)=>{
    const a=1-Math.exp(-TAU*hz/RATE);
    low+=a*(air-low);
    high+=a*.29*(low-high);
    output+=a*(low-high-output);
    return output/Math.sqrt(a);
  };
}

function choir(t) {
  // 降 B、F 与八度组成开阔和声。气流过后才从远处浮起，各声部略微错开。
  let mix=0;
  for(const [i,note] of [174.61,233.08,349.23,466.16].entries()){
    const entry=t-.019-i*.011;
    if(entry<=0)continue;
    const f=note*(entry-.003*(1-Math.exp(-entry*19)));
    const env=fade(entry/.095)*Math.exp(-entry*4.9);
    for(let j=-1;j<=1;j++){
      const drift=.032*sin(3.35*entry+.31*i+.42*j);
      const phase=f*(1+.006*j)+drift+.26*i+.21*j;
      mix+=env*(sin(phase)+.37*sin(2*phase)+.18*sin(3*phase)+.07*sin(4*phase));
    }
  }
  return mix;
}

function render(rapid) {
  const samples=new Float64Array(Math.round(RATE*(rapid ? .305:.81)));
  const thunder=windBand(), pressure=windBand(), gust=windBand(), stream=windBand(), silk=windBand();
  let seed=0x1eb983;
  const noise=()=>{seed=(Math.imul(1664525,seed)+1013904223)>>>0;return seed/2147483648-1};
  let floor=0;
  for(let i=0;i<samples.length;i++){
    const t=i/RATE;
    const u=t*(rapid?1.38:1);
    const open=fade(t/.009);
    const kick=58*t+2.25*(1-Math.exp(-t*62));
    // 前沿先撞开空气，随后重心移向低频。二次谐波让小扬声器也能听到力量。
    const mass=(.58*sin(kick)+.24*sin(2*kick+.07))*open*Math.exp(-u*19);
    const rumble=thunder(noise(),143)*.96*open*Math.exp(-u*9.4);
    const push=pressure(noise(),240+880*Math.exp(-u*29))*.99*open*Math.exp(-u*12);
    const surge=fade(u/.048)*Math.exp(-u*7);
    const wash=gust(noise(),360+1350*Math.exp(-u*11))*surge*1.07;
    const edge=stream(noise(),1100+5100*Math.exp(-u*22))*fade(t/.003)*Math.exp(-u*12)*.55;
    const breath=silk(noise(),2800+1300*sin(u*2))*.23*fade(u/.065)*Math.exp(-u*6);
    const chord=choir(t)*(rapid ? .033:.087);
    const wave=mass+rumble+push+wash+edge+breath+chord;
    floor+=.005*(wave-floor);
    const distance=(samples.length-1-i)/RATE;
    samples[i]=Math.tanh((wave-floor)*1.36)*fade(distance/(rapid ? .14:.22))*fade(t/.002);
  }
  return samples;
}

module.exports=function divineShot(rapid=false) {
  const samples=render(rapid);
  const bytes=Buffer.alloc(44+samples.length*2);
  bytes.write("RIFF",0);
  bytes.writeUInt32LE(bytes.length-8,4);
  bytes.write("WAVEfmt ",8);
  bytes.writeUInt32LE(16,16);
  bytes.writeUInt16LE(1,20);
  bytes.writeUInt16LE(1,22);
  bytes.writeUInt32LE(RATE,24);
  bytes.writeUInt32LE(RATE*2,28);
  bytes.writeUInt16LE(2,32);
  bytes.writeUInt16LE(16,34);
  bytes.write("data",36);
  bytes.writeUInt32LE(samples.length*2,40);
  for(let i=0;i<samples.length;i++)bytes.writeInt16LE(Math.round(29000*samples[i]),44+2*i);
  return bytes;
};
