// 白金圣弓的离弦声。与守城配乐同用降 B 和 F，短弦击、低频弓身、破风和高泛音独立衰减。
"use strict";
module.exports = function shotSound() {
  const rate=22050, count=Math.round(rate*.39);
  const bytes=Buffer.alloc(44+count*2);
  bytes.write("RIFF",0);bytes.writeUInt32LE(bytes.length-8,4);
  bytes.write("WAVEfmt ",8);bytes.writeUInt32LE(16,16);
  bytes.writeUInt16LE(1,20);bytes.writeUInt16LE(1,22);
  bytes.writeUInt32LE(rate,24);bytes.writeUInt32LE(rate*2,28);
  bytes.writeUInt16LE(2,32);bytes.writeUInt16LE(16,34);
  bytes.write("data",36);bytes.writeUInt32LE(count*2,40);
  let seed=31975,low=0,mid=0,wind=0,peak=0;
  const a=new Float64Array(count),tau=2*Math.PI;
  const sin=cycles=>Math.sin(tau*cycles);
  for(let i=0;i<count;i++){
    const t=i/rate;
    seed=(Math.imul(seed,1664525)+1013904223)>>>0;
    const n=seed/2147483648-1;
    low+=.072*(n-low);mid+=.48*(n-mid);
    const crack=(n-mid)*Math.exp(-t*172)*.66+(mid-low)*Math.exp(-t*49)*.64;
    const body=sin(84*t+2.73*(1-Math.exp(-t*57)))*Math.exp(-t*26)*.77;
    const pluck=233.08*t+1.41*(1-Math.exp(-t*61));
    const string=(sin(pluck)+.56*sin(2.012*pluck)+.27*sin(3.08*pluck))*Math.exp(-t*32)*.37;
    wind+=(.24*Math.exp(-t*14)+.06)*(n-wind);
    const air=(wind-low)*Math.exp(-t*14)*(1-Math.exp(-t*85))*1.78;
    const chime=(sin(698.46*t)+.47*sin(932.32*t)+.24*sin(1399.7*t))*
      (1-Math.exp(-t*55))*Math.exp(-t*10.5)*.146;
    const fadeIn=Math.min(1,t*2700),fadeOut=Math.min(1,(count-1-i)/(rate*.055));
    a[i]=Math.tanh((crack+body+string+air+chime)*1.17)*fadeIn*fadeOut;
    peak=Math.max(peak,Math.abs(a[i]));
  }
  for(let i=0;i<count;i++)bytes.writeInt16LE(Math.round(27851*a[i]/peak),44+2*i);
  return bytes;
};
