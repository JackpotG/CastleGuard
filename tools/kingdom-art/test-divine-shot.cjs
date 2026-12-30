"use strict";

const assert = require("node:assert/strict");
const fs = require("node:fs");
const path = require("node:path");
const test = require("node:test");
const gameSounds = require("./game-sounds.cjs");
const divineShot = require("./divine-shot.cjs");

const game = path.resolve(__dirname, "../../code/axmol/CastleGuard");
const audio = path.join(game, "Content/audio");

test("all generated effects match the client, end at silence and leave mixing headroom", () => {
  gameSounds((name, wav) => {
    assert.ok(wav.equals(fs.readFileSync(path.join(audio, name))), name);
    assert.equal(wav.toString("ascii", 0, 4), "RIFF");
    assert.equal(wav.toString("ascii", 8, 16), "WAVEfmt ");
    assert.equal(wav.readUInt16LE(20), 1);
    assert.equal(wav.readUInt16LE(22), 1);
    assert.equal(wav.readUInt16LE(34), 16);
    assert.equal(wav.readUInt32LE(40), wav.length - 44);
    assert.equal(wav.readInt16LE(44), 0);
    assert.equal(wav.readInt16LE(wav.length - 2), 0);
    let peak = 0;
    for (let i=44; i<wav.length; i+=2) peak=Math.max(peak,Math.abs(wav.readInt16LE(i)));
    if (/^(divine-|bow-)/.test(name)) assert.ok(peak > 22000 && peak < 24000, name);
    else assert.ok(peak > 25000 && peak < 29000, name);
  });
});

function rms(wav, start, end) {
  let sum = 0;
  for (let i=start*32; i<end*32; ++i) sum += (wav.readInt16LE(44+i*2)/32768)**2;
  return Math.sqrt(sum / ((end-start)*32));
}

// 用相邻样本变化量和原信号的能量比检查风声是否由亮转沉，排除音量衰减本身的影响。
function brightness(wav, start, end) {
  let energy = 0;
  for (let i=start*32; i<end*32; ++i) {
    const offset = 44+i*2;
    energy += ((wav.readInt16LE(offset)-wav.readInt16LE(offset-2))/32768)**2;
  }
  return Math.sqrt(energy/((end-start)*32)) / rms(wav,start,end);
}

test("player and machine have a soft onset, falling wind and no ringing tail", () => {
  for (const rapid of [false,true]) {
    const length = rapid ? 95 : 240;
    const takes = [0,1,2].map(i=>divineShot(rapid,i));
    const machine = divineShot(rapid,rapid ? 1 : 0,true);
    for (const clip of [...takes,machine]) {
      assert.equal(clip.readUInt32LE(24),32000);
      assert.equal((clip.length-44)/64,length);
      // 起音必须低于风声主体。曾经的爆破版本两者相等，甚至起音更响。
      const wind = rms(clip,30,55);
      assert.ok(wind > .16 && wind < .32);
      assert.ok(rms(clip,0,10) < wind*(rapid ? .8 : .6));
      assert.ok(rms(clip,0,30) > rms(clip,55,80));
      assert.ok(brightness(clip,8,27) > brightness(clip,55,80)*1.3);
      assert.ok(rms(clip,length-12,length) < .015);
    }
    for (const [i,clip] of takes.entries()) {
      assert.ok(!clip.equals(takes[(i+1)%takes.length]));
      assert.ok(!clip.equals(machine));
    }
  }
});

test("the game has no missing or unused clips, music fits the Axmol static loop buffer", () => {
  const dir = path.join(game,"Source/Audio");
  const paths = fs.readdirSync(dir).flatMap(file =>
    Array.from(fs.readFileSync(path.join(dir,file),"utf8").matchAll(/"audio\/([\w-]+\.(?:wav|ogg))"/g),m=>m[1]));
  const resources = fs.readdirSync(audio).filter(file=>/\.(wav|ogg)$/.test(file));
  assert.deepEqual([...new Set(paths)].sort(), resources.sort());
  const loops = resources.filter(file=>file.endsWith(".ogg"));
  assert.equal(loops.length, 4);
  for (const name of loops) {
    const data = fs.readFileSync(path.join(audio,name));
    assert.equal(data.toString("ascii",29,35),"vorbis");
    const frames = Number(data.readBigUInt64LE(data.lastIndexOf("OggS")+6));
    assert.ok(frames > 24*data.readUInt32LE(40));
    assert.ok(frames*data[39]*2 <= 1048576, name);
  }
});
