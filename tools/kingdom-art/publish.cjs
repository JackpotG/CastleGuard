// 把一批生成结果交给素材馆发布。原件存进 generated/game，游戏目录得到副本，内容没变的跳过。
"use strict";
const fs = require("node:fs");
const os = require("node:os");
const path = require("node:path");
const {execFileSync} = require("node:child_process");

// files 的键是「类别/文件名」，例如 audio/coin.wav。
module.exports = function publish(files, source, command) {
  if (!files.size) return;
  const stage = fs.mkdtempSync(path.join(os.tmpdir(), "castleguard-art-"));
  try {
    for (const [name, bytes] of files) {
      const target = path.join(stage, name);
      fs.mkdirSync(path.dirname(target), {recursive:true});
      fs.writeFileSync(target, bytes);
    }
    const script = path.resolve(__dirname, "../asset-library/publish.py");
    execFileSync(process.platform === "win32" ? "python" : "python3",
      [script, stage, "--source", source, "--how", "由 `" + command + "` 生成，参数写在脚本中。"], {stdio:"inherit"});
  } finally {
    fs.rmSync(stage, {recursive:true, force:true});
  }
};
