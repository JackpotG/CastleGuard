"use strict";

const assert = require("node:assert/strict");
const fs = require("node:fs");
const path = require("node:path");
const test = require("node:test");
const divineShot = require("./divine-shot.cjs");

const audio = path.resolve(__dirname, "../../code/axmol/CastleGuard/Content/audio");
const rate = 32000;
const header = 44;

for (const rapid of [false, true]) {
  const name = rapid ? "divine-salvo.wav" : "divine-shot.wav";
  test(name + " uses a single decaying attack and ends at silence", () => {
    const wav = fs.readFileSync(path.join(audio, name));
    assert.ok(wav.equals(divineShot(rapid)), "弦响与游戏资源不一致");
    assert.equal(wav.toString("ascii", 0, 4), "RIFF");
    assert.equal(wav.toString("ascii", 8, 16), "WAVEfmt ");
    assert.equal(wav.readUInt16LE(20), 1);
    assert.equal(wav.readUInt16LE(22), 1);
    assert.equal(wav.readUInt32LE(24), rate);
    assert.equal(wav.readUInt16LE(34), 16);
    assert.equal(wav.readUInt32LE(40), wav.length - header);
    assert.equal((wav.length - header) / (2 * rate), rapid ? .095 : .165);
    assert.equal(wav.readInt16LE(header), 0);
    assert.equal(wav.readInt16LE(wav.length - 2), 0);

    // 每 10 毫秒比较一次能量，捕捉尾部重新响起的第二层冲击。
    const step = rate / 100 * 2;
    let previous = Infinity;
    for (let start = header; start + step <= wav.length; start += step) {
      let energy = 0;
      for (let i = start; i < start + step; i += 2)
        energy += wav.readInt16LE(i) ** 2;
      assert.ok(energy < previous, "弦响没有连续衰减");
      previous = energy;
    }
  });
}

test("salvo keeps the same attack and decays before the next allowed release", () => {
  const rapid = divineShot(true).subarray(header);
  const attack = rate * 2 * .04;
  assert.ok(rapid.subarray(0, attack).equals(divineShot().subarray(header, header + attack)));
  assert.ok(rapid.length / (2 * rate) < .105);
});
