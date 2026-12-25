// 使用客户端怪物图集，避免工作台里的造型和实际防御方式脱节。
const MonsterVisual = (() => {
  let art;
  const image = (source) => new Promise((resolve, reject) => {
    const node = new Image();
    node.onload = () => resolve(node);
    node.onerror = reject;
    node.src = source;
  });

  async function draw(canvas, type, baseBodyRadius, bodyScale, detail = false) {
    const context = canvas.getContext("2d");
    const radius = baseBodyRadius * bodyScale;
    if (!Number.isFinite(radius) || radius <= 0) return;
    const {width, height} = canvas;
    const color = "#5b4539";
    context.clearRect(0, 0, width, height);
    try {
      art ??= Promise.all([
        fetch("/api/monster-art").then(r => { if (!r.ok) throw new Error(r.status); return r.json(); }),
        image("/monster-art.png"), image("/monster-veil.png")
      ]);
      const [{cells, veil}, sheet, glow] = await art;
      if (canvas.dataset.monsterArt !== type) return;
      const [x, y, w, h] = cells[type + "-shielded"] || cells[type];
      const size = Math.min(detail ? 24 + radius * .94 : 8 + radius * .34, height / 3.8, width / 4.55);
      const cx = width / 2 + (type === "buckler" ? .20 : type === "summoner" || type === "ranged" ? -.19 : 0) * size;
      const cy = height * (type === "boss" || type === "bomber" ? .61 : .54);
      context.fillStyle = "#24162b38";
      context.beginPath();
      context.ellipse(cx, cy + size, size * .96, size * .21, 0, 0, Math.PI * 2);
      context.fill();
      context.imageSmoothingQuality = "high";
      context.drawImage(sheet, x,y,w,h, cx-size*2.5,cy-size*2.5,size*5,size*5);
      if (type === "shield") for (const [,sx,sy,sw,sh,originX,originY,density] of veil) {
        const k = size / (25*density);
        context.drawImage(glow,sx,sy,sw,sh,cx-originX*k,cy-originY*k,sw*k,sh*k);
      }
    } catch {
      art = undefined;
      context.fillStyle = color;
      context.textAlign = "center";
      context.fillText(detail ? "缺少游戏图集" : "—", width / 2, height / 2);
    }
  }

  return {draw};
})();
