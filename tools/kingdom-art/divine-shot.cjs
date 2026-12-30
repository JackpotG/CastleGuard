// 一次离弦是一声连贯的破风，弓臂回弹只在风声前轻轻托一下。机架只改变起音。
"use strict";
const Sound = require("./sound-design.cjs");

// 渐入越慢，爆破感越轻。总时长固定，换起音时后续风声仍取到同一段随机噪声。
function onset(s, start, end, width, span, gain) {
  const attack = .003;
  s.air(0, start, end, width, attack, (span-attack)/8, gain);
}

module.exports = function divineShot(rapid=false, variation=0, mounted=false) {
  const s = new Sound(rapid ? .095 : .24, 1437 + variation * 81, 32000);
  const k = [1, .95, 1.06][variation];
  const speed = rapid ? .62 : 1;

  // 机架咬合声更短、更硬。低频只留一点重量，不形成独立的冲击。
  if (mounted) onset(s, 3400, 1230, 950, .0366, .45);
  else onset(s, 5190, 1460, 2300, .0488, .34);
  s.thump(.002, 111*k, .36, .024);

  // 箭羽擦过，亮的气流先到，较厚的气流稍晚追上，共同向低频收束。
  // 连射收尾快，风头反而要起得更缓，否则每一箭都像一次爆响。
  s.air(.001, 4110*k, 480, 1220, rapid ? .013 : .008, .034*speed, .87);
  s.air(.003, 1520*k, 126, 316, .026*speed, .049*speed, 1.36);
  s.air(.001, 2860*k, 152, 186, .024*speed, .042*speed, 1.12);

  // 在归一化之后轻收总音量，混入少量低通声，磨掉风头的尖锐感。
  const alpha = 1 - Math.exp(-2*Math.PI*2650/s.rate);
  let low = 0;
  return s.wav(rapid ? .03 : .055, 1.45, sample => {
    low += alpha * (sample - low);
    return .87 * (.64*sample + .36*low);
  });
};
