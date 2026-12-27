// F5 只在画稿或产物有变化时烘焙。正常构建只读取仓库内的文件，无需下载依赖。
"use strict";
const fs = require("node:fs");
const path = require("node:path");
const { createHash } = require("node:crypto");
const { execFileSync } = require("node:child_process");
const out = path.resolve(__dirname, "../../code/axmol/CastleGuard/Content/kingdom");
const stamp = path.join(__dirname, "bow-build.json");
const hash = data => createHash("sha256").update(data).digest("hex");
const isBow = name => /^oath-bow\d*$/.test(name);

function signature() {
  const files = ["oath-paint.js", "bow-art.cjs", "export.cjs", "package.json"];
  const source = files.map(file => fs.readFileSync(path.join(__dirname, file), "utf8").replaceAll("\r\n","\n"));
  source.push(hash(fs.readFileSync(path.join(out, "../fonts/NotoSansSC-Regular.ttf"))));
  const layers = JSON.parse(fs.readFileSync(path.join(out, "layers.json"), "utf8"));
  const parts = Object.entries(layers).filter(([,v]) => isBow(v[0]));
  const pages = [...new Set(parts.map(([,v]) => v[0]))].sort();
  const atlas = Object.fromEntries(pages.map(name => {
    const file = path.join(out, name + ".png");
    return [name, fs.existsSync(file) ? hash(fs.readFileSync(file)) : null];
  }));
  return JSON.stringify({ source: hash(JSON.stringify(source)), layers: hash(JSON.stringify(parts)), atlas }, null, 2) + "\n";
}

function current() {
  return fs.existsSync(stamp) && fs.readFileSync(stamp, "utf8").replaceAll("\r\n", "\n") === signature();
}

function record(verify) {
  if (verify) {
    if (!current()) throw new Error("圣弓画稿或图集变更，请重新生成圣弓图集。");
  } else fs.writeFileSync(stamp, signature());
}

if (require.main === module) {
  if (!current()) {
    console.log("Updating CastleGuard bow artwork...");
    try {
      require.resolve("sharp");
      require.resolve("@napi-rs/canvas");
    } catch {
      throw new Error("Bow art changed. Install the art tools: npm --prefix tools/kingdom-art install --no-package-lock");
    }
    execFileSync(process.execPath, [path.join(__dirname, "export.cjs"), "--bow"], { stdio: "inherit" });
    record(true);
  }
  console.log("CastleGuard bow atlas is current.");
}

module.exports = { isBow, record };
