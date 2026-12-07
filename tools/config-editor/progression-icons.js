// Shared vector catalog; the Axmol renderer consumes the same shapes.
const ProgressionIconLibrary = (() => {
  function resolve(icons, node) {
    return icons.find((i) => i.id === node.icon) ||
      icons.find((i) => i.id === node.id || i.aliases.includes(node.id)) ||
      icons.find((i) => i.id === node.effects?.[0]?.attribute || i.aliases.includes(node.effects?.[0]?.attribute)) ||
      icons.find((i) => i.id === "generic");
  }
  function svg(icon) {
    if (!icon) return "";
    const palette = {main: icon.color, light: icon.highlight, shadow: "#142421"};
    const shapes = icon.shapes.map((s) => {
      const color = palette[s.tone];
      if (s.type === "circle") return `<circle cx="${s.center[0]}" cy="${s.center[1]}" r="${s.radius}" fill="${s.fill ? color : "none"}" stroke="${color}" stroke-width="${s.fill ? 0 : s.width}"/>`;
      const tag = s.type === "polygon" ? "polygon" : "polyline";
      return `<${tag} points="${s.points.map((p) => p.join(",")).join(" ")}" fill="${tag === "polygon" ? color : "none"}" stroke="${tag === "polyline" ? color : "none"}" stroke-width="${s.width ?? 0}" stroke-linejoin="round" stroke-linecap="round"/>`;
    }).join("");
    return `<svg class="progression-icon" viewBox="-30 -30 60 60" aria-hidden="true"><g transform="scale(1,-1)">${shapes}</g></svg>`;
  }
  return {resolve, svg};
})();
if (typeof module !== "undefined") module.exports = ProgressionIconLibrary;
