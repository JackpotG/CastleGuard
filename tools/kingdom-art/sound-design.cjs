// 离线合成。各声部各自起音，所有随机数都来自本地种子。
"use strict";
const tau = Math.PI * 2;
const smooth = x => (x = Math.min(1, Math.max(0, x)), x*x*(3-2*x));

class Sound {
  constructor(seconds, seed, rate=22050) {
    this.rate = rate;
    this.samples = new Float64Array(Math.round(seconds * rate));
    this.seed = seed;
  }

  random() {
    this.seed = (Math.imul(this.seed,1664525)+1013904223) >>> 0;
    return this.seed/4294967296;
  }

  layer(at, attack, decay, gain, sample) {
    const n = Math.round(at*this.rate);
    const end = Math.min(this.samples.length, n+Math.ceil((attack+decay*8)*this.rate));
    for (let i=n; i<end; ++i) {
      const t = (i-n)/this.rate;
      this.samples[i] += gain * smooth(t/attack) * Math.exp(-Math.max(0,t-attack)/decay) * sample(t);
    }
  }

  // 目标频率稳定，起音允许非常短的冲击滑音。
  tone(at, hz, attack, decay, gain, bend=0, time=.02) {
    const phase = this.random();
    this.layer(at, attack, decay, gain,
      t=>Math.sin(tau*(phase+hz*t+bend*time*(1-Math.exp(-t/time)))));
  }

  // 每一股气流保留自己的滤波状态，中心频率和带宽都可以随运动改变。
  bandNoise() {
    let x2=0, x1=0, y1=0, y2=0;
    return (hz, width)=>{
      const r = Math.exp(-Math.PI*width/this.rate);
      const scale = Math.sqrt(1-r*r)*.85;
      const x=this.random()*2-1;
      const y=2*r*Math.cos(tau*hz/this.rate)*y1-r*r*y2+scale*(x-x2);
      x2=x1; x1=x; y2=y1; y1=y;
      return y;
    };
  }

  air(at, start, end, width, attack, decay, gain) {
    const noise = this.bandNoise();
    this.layer(at, attack, decay, gain, t=>{
      const hz=end+(start-end)*Math.exp(-t/(attack+decay*.7));
      return noise(hz,width);
    });
  }

  shimmer(at, hz, gain, decay, attack=.006) {
    for (const [freq,level,life] of [[1,1,1],[1.004,.42,.86],[2.002,.35,.71],[3.011,.19,.54],[4.26,.085,.35]]) {
      if (hz*freq < this.rate*.43) this.tone(at,hz*freq,attack,life*decay,level*gain);
    }
  }

  thump(at, hz, gain, life) {
    this.tone(at,hz,.003,life,gain,hz*1.2,.009);
    this.tone(at,hz*1.93,.002,life*.57,gain*.54,hz*.6,.008);
    this.air(at,600,125,310,.002,life*.8,gain*.86);
  }

  fragments(at, spread, count, hz, gain) {
    for (let i=0; i<count; ++i) {
      const t=at+this.random()*spread, f=hz*(.68+this.random()*.9);
      const strength=gain*(.3+.7*this.random());
      this.air(t,f,f*.75,f*.4,.0005,.004+this.random()*.011,strength);
      this.tone(t,f,.0007,.004+this.random()*.019,strength*.4);
    }
  }

  room(amount) {
    const dry=this.samples.slice();
    for (const delay of [.017,.029,.041,.053,.067,.087,.106,.141,.18,.207,.253,.321]) {
      const n=Math.round(delay*this.rate);
      const level=amount*Math.exp(-delay*8)*(this.random()<.5?-1:1);
      let wall=0;
      for (let i=n; i<dry.length; ++i) {
        wall+=.42*(dry[i-n]-wall);
        this.samples[i]+=level*wall;
      }
    }
  }

  wav(fade=.028, drive=1.65, finish=sample=>sample) {
    const a=this.samples, rate=this.rate;
    let peak=.001, dc=0;
    for (let i=0;i<a.length;++i) {
      dc+=.006*(a[i]-dc);
      a[i]=(a[i]-dc)*smooth(i/(rate*.0005))*smooth((a.length-i-1)/(rate*fade));
      peak=Math.max(peak,Math.abs(a[i]));
    }
    const bytes=Buffer.alloc(44+a.length*2);
    bytes.write("RIFF"); bytes.writeUInt32LE(bytes.length-8,4);
    bytes.write("WAVEfmt ",8); bytes.writeUInt32LE(16,16);
    bytes.writeUInt16LE(1,20); bytes.writeUInt16LE(1,22);
    bytes.writeUInt32LE(rate,24); bytes.writeUInt32LE(rate*2,28);
    bytes.writeUInt16LE(2,32); bytes.writeUInt16LE(16,34);
    bytes.write("data",36); bytes.writeUInt32LE(a.length*2,40);
    for(let i=0;i<a.length;++i) {
      const sample=27900*Math.tanh(drive*a[i]/peak)/Math.tanh(drive);
      bytes.writeInt16LE(Math.round(finish(sample)),44+i*2);
    }
    return bytes;
  }
}
module.exports=Sound;
