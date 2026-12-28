// 一次离弦只激励一根弦。两种射速共用起音，连射提前止振。
"use strict";

const RATE=32000;
const fade=x=>{x=Math.min(1,Math.max(0,x));return x*x*(3-2*x)};

function render(rapid) {
  const samples=new Float64Array(Math.round(RATE*(rapid ? .095 : .165)));
  const string=new Float64Array(samples.length);
  let seed=4081, damped=0, attack=0, body=0, dc=0, peak=0;
  for(let i=0;i<samples.length;i++){
    const t=i/RATE;
    // 短促的拨弦激励。弦恢复原长时张力下降，每次反射都会损失一部分高频。
    seed=(Math.imul(1664525,seed)+1013904223)>>>0;
    const impulse=(seed/2147483648-1)*fade(t/.0012)*Math.exp(-t*90);
    const delay=RATE/(228+54*Math.exp(-t*72));
    const at=i-delay, left=Math.floor(at);
    const reflection=left<0 ? 0 : string[left]+(string[left+1]-string[left])*(at-left);
    damped+=.42*(reflection-damped);
    string[i]=impulse+.82*damped;

    // 只修整这一次振动的明暗和尾部，不再另叠气浪、低音或合声。
    attack+=.55*(string[i]-attack);
    body+=.26*(attack-body);
    dc+=.016*(body-dc);
    const remaining=(samples.length-1-i)/RATE;
    samples[i]=(body-dc)*fade(remaining/(rapid ? .046 : .065));
    peak=Math.max(peak,Math.abs(samples[i]));
  }
  for(let i=0;i<samples.length;i++)samples[i]=Math.tanh(1.42*samples[i]/peak);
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
