// Draws the hotel, the ghosts and the hunter on a canvas. Ported from src/GUI/Game/WorldRenderer.cpp and SpriteArt.cpp.
import { executedAt, roomCenter } from "./engine.js";

export const COLORS = { background: "#0f1a19", panel: "#182722", border: "#495544", ink: "#eadfc3", quiet: "#a0ab97", gold: "#d8af66", cyan: "#91c7a8", pink: "#d0745e" };
export const GHOSTS = ["#91c7a8", "#d7b370", "#afbad3", "#d0745e", "#89b8be", "#cac290"];

const { background, ink, quiet, gold, cyan, pink } = COLORS;
export const VIEW = { x: 38, y: 108, w: 1204, h: 610 };   // the part of the world that is shown
const TAU = Math.PI * 2;

const rgb = (hex) => [1, 3, 5].map((i) => parseInt(hex.slice(i, i + 2), 16));
const alpha = (hex, a) => `rgba(${rgb(hex).join(",")},${Math.max(0, Math.min(1, a / 255))})`;

function tools(g) {
  const rect = (x, y, w, h, color) => { g.fillStyle = color; g.fillRect(x, y, w, h); };
  const outline = (x, y, w, h, color, width = 1) => { g.strokeStyle = color; g.lineWidth = width; g.strokeRect(x, y, w, h); };
  const line = (x1, y1, x2, y2, color, width = 1) => {
    g.strokeStyle = color; g.lineWidth = width; g.beginPath(); g.moveTo(x1, y1); g.lineTo(x2, y2); g.stroke();
  };
  const ellipse = (x, y, w, h, color) => { g.fillStyle = color; g.beginPath(); g.ellipse(x + w / 2, y + h / 2, w / 2, h / 2, 0, 0, TAU); g.fill(); };
  const ring = (x, y, r, color, width = 1) => { g.strokeStyle = color; g.lineWidth = width; g.beginPath(); g.arc(x, y, r, 0, TAU); g.stroke(); };
  const polygon = (points, color) => { g.fillStyle = color; g.beginPath(); points.forEach(([x, y]) => g.lineTo(x, y)); g.closePath(); g.fill(); };
  const glow = (x, y, r, color, strength = 80) => {
    const light = g.createRadialGradient(x, y, 0, x, y, r);
    light.addColorStop(0, alpha(color, strength)); light.addColorStop(1, alpha(color, 0));
    g.fillStyle = light; g.beginPath(); g.arc(x, y, r, 0, TAU); g.fill();
  };
  const label = (text, x, y, size, color, bold = true) => {
    g.font = `${bold ? "700 " : ""}${size}px Consolas, ui-monospace, Menlo, monospace`;
    g.textAlign = "center"; g.textBaseline = "middle"; g.fillStyle = color; g.fillText(text, x, y);
  };
  const meter = (x, y, w, h, fraction, color) => { rect(x, y, w, h, "#302a40"); if (fraction > 0) rect(x, y, w * Math.min(1, fraction), h, color); };
  const across = (x, w, from, to) => { const c = g.createLinearGradient(x, 0, x + w, 0); c.addColorStop(0, from); c.addColorStop(1, to); return c; };
  return { rect, outline, line, ellipse, ring, polygon, glow, label, meter, across };
}

// ---------- the building: drawn once per floor and size ----------

function drawBuilding(g, game) {
  const { rect, outline, line, label, glow } = tools(g);
  rect(38, 108, 1204, 610, "#141e1a");
  for (let row = 0; row < 15; row++)
    for (let col = 0; col < 31; col++) {
      const x = 42 + col * 39, y = 132 + row * 38;
      rect(x, y, 37, 36, (row + col) % 2 ? "#333d31" : "#2f392e");
      line(x + 2, y + 2, x + 35, y + 2, "#404737");
    }
  rect(45, 379, 1189, 70, "#5c3427");
  rect(45, 385, 1189, 2, "#a37b45");
  rect(45, 441, 1189, 2, "#a37b45");
  g.strokeStyle = "#845531"; g.lineWidth = 1; g.beginPath();
  for (let x = 58; x < 1220; x += 38) { g.moveTo(x, 416); g.lineTo(x + 9, 404); g.lineTo(x + 18, 416); g.lineTo(x + 9, 428); g.closePath(); }
  g.stroke();
  for (let room = 0; room < 6; room++) drawRoom(g, game.level, room);
  game.furniture.forEach((f) => drawFurniture(g, f));
  for (const { x, y, w, h } of game.architecture) {
    rect(x + 5, y + 9, w, h + 2, "rgba(0,0,0,.53)");
    rect(x, y, w, h, "#364333");
    rect(x, y, w, 3, "#927f53");
    if (w > 20) for (let i = 14; i < w - 8; i += 20) line(x + i, y + 4, x + i, y + h - 2, "#4c553d");
    else rect(x + 2, y + 4, 2, h - 6, "#576348");
  }
  rect(571, 113, 138, 29, "#222c20"); outline(571, 113, 138, 29, gold); label("NIGHT RECEPTION", 640, 128, 13, gold);
  rect(589, 688, 103, 25, "#1d402d"); label("EXIT", 640, 701, 13, cyan);
  for (let c = 0; c < 3; c++) glow(230 + c * 410, 405, 77, gold, 20);
}

function drawRoom(g, level, room) {
  const { rect, outline, line, label, polygon, glow } = tools(g);
  const x = 70 + (room % 3) * 410, y = room < 3 ? 155 : 465;
  rect(x + 8, y + 8, 304, 190, level === 2 ? "#3a3e37" : level === 3 ? "#585b4d" : "#453a2b");
  if (level === 3) {
    for (let r = 0; r < 6; r++) for (let c = 0; c < 10; c++) rect(x + 10 + c * 30, y + 10 + r * 30, 29, 29, (r + c) % 2 ? "#6c715b" : "#3a493e");
    outline(x + 15, y + 15, 290, 175, gold);
  } else {
    for (let i = 0; i < 15; i++) {
      const xx = x + 11 + i * 20;
      rect(xx, y + 11, 1, 181, "#2b271e");
      for (let j = 0; j < 3; j++) { const yy = y + 17 + j * 58 + (i % 3) * 5; rect(xx + 2, yy, 17, 1, "#645032"); rect(xx + 5, yy + 18, 1, 13, "#4f422c"); }
    }
  }
  if (level !== 2 && level !== 3) {   // rug
    rect(x + 107, y + 51, 142, 108, "#212d25");
    outline(x + 110, y + 54, 136, 102, "#8f6d3d", 2);
    outline(x + 116, y + 60, 124, 90, "#53684a");
    for (let j = 0; j < 4; j++) for (let i = 0; i < 6; i++) { const px = x + 126 + i * 19, py = y + 70 + j * 21; line(px, py + 4, px + 4, py, "#706a46"); line(px + 4, py, px + 8, py + 4, "#706a46"); }
    for (let i = 0; i < 15; i++) { line(x + 104, y + 54 + i * 7, x + 100, y + 54 + i * 7, quiet); line(x + 252, y + 54 + i * 7, x + 256, y + 54 + i * 7, quiet); }
  }
  if (level === 2) {   // steam pipe
    line(x + 15, y + 160, x + 290, y + 160, "#2d312c", 10);
    line(x + 15, y + 156, x + 290, y + 156, "#735e39", 5);
    for (let i = 0; i < 4; i++) rect(x + 31 + i * 68, y + 151, 5, 14, "#a2824a");
  }
  rect(x + 122, y + 12, 112, 22, "#242b22"); outline(x + 122, y + 12, 112, 22, "#967845"); label(String(101 + room), x + 178, y + 23.5, 14, gold);
  rect(x + 292, y + 88, 10, 44, "#293838"); rect(x + 295, y + 90, 4, 40, "#6c8b85");
  for (let r = 0; r < 4; r++) rect(x + 292, y + 89 + r * 11, 10, 2, background);
  polygon([[x + 291, y + 90], [x + 292, y + 128], [x + 224, y + 148], [x + 211, y + 112]], "rgba(151,190,177,.07)");
  const px = x + 87, py = room % 2 ? y + 22 : y + 142;
  rect(px, py, 22, 28, "#846636"); rect(px + 3, py + 3, 16, 22, "#2c3428");
  line(px + 5, py + 21, px + 11, py + 9, "#7c8b63", 3); line(px + 11, py + 9, px + 17, py + 18, "#7c8b63", 3);
  rect(x + 273, y + 13, 8, 4, "#574928"); rect(x + 276, y + 5, 3, 9, gold); glow(x + 277, y + 6, 53, gold, 52);
  for (let i = 0; i < 2; i++) { const xx = x + 212 + i * 25, yy = y + 149 + ((room * 13 + i * 7) % 17); rect(xx, yy, 13, 8, "#a39b76"); line(xx + 2, yy + 3, xx + 10, yy + 3, quiet); }
}

function drawFurniture(g, { kind, box: { x, y, w, h } }) {
  const { rect, outline, line, ellipse, glow, across } = tools(g);
  rect(x + 5, y + 7, w, h, "rgba(0,0,0,.41)");
  if (kind === "books") {
    rect(x, y, w, h, "#412e21"); outline(x, y, w, h, "#916c43", 2);
    for (let shelf = 0; shelf < 4; shelf++) {
      const sy = y + 6 + shelf * (h - 8) / 4;
      for (let book = 0; book < Math.trunc(w / 7); book++) {
        rect(x + 5 + book * 6, sy, 4, 15 + ((book * 7 + shelf) % 9), ["#874834", "#506a4e", "#9b8551"][(book + shelf) % 3]);
        rect(x + 5 + book * 6, sy + 3, 4, 1, alpha(gold, 110));
      }
      rect(x + 3, sy + 24, w - 6, 3, "#7d5631");
    }
  } else if (kind === "boiler") {
    rect(x, y, w, h, across(x, w, "#5b635b", "#2c3531"));
    for (let i = 0; i < 5; i++) rect(x + 5 + i * (w - 10) / 5, y + 9, 2, h - 18, "#757d6b");
    outline(x, y + 7, w, h - 14, "#918562", 2);
    glow(x + w / 2, y + h * 0.6, 45, "#c25b2a", 35);
    ellipse(x + w / 2 - 8, y + 13, 16, 16, ink); line(x + w / 2, y + 21, x + w / 2 + 4, y + 16, pink, 2);
    rect(x - 6, y + 32, 7, 10, "#786040");
  } else if (kind === "pillar") {
    rect(x - 4, y + h - 7, w + 8, 10, "#5c5c4e");
    rect(x + 3, y + 3, w - 6, h - 4, across(x, w, "#aaa489", "#556256"));
    rect(x - 3, y, w + 6, 7, "#b3a984");
    for (let i = 0; i < 4; i++) rect(x + 8 + i * 6, y + 9, 1, h - 13, "#707b65");
  } else if (kind === "bed") {
    rect(x, y, w, h, "#553926"); rect(x + 4, y + 4, w - 8, h - 8, "#c0b494"); rect(x + 8, y + 8, w - 16, 18, "#dbd1b1"); rect(x + 6, y + 33, w - 12, h - 39, "#4d6657");
    for (let j = 0; j < 4; j++) line(x + 9, y + 40 + j * 9, x + w - 9, y + 40 + j * 9, "#60755e");
  } else if (kind === "sofa") {
    const cushion = (h - 25) / 2;
    rect(x, y, w, h, "#553e28"); rect(x + 4, y + 4, w - 8, h - 8, "#704b37"); rect(x + 10, y + 11, w - 17, cushion, "#80563d"); rect(x + 10, y + 16 + cushion, w - 17, cushion, "#80563d"); rect(x + 1, y + 4, 7, h - 8, "#966946");
  } else {
    rect(x, y, w, h, "#704e2f"); outline(x + 3, y + 3, w - 6, h - 6, "#a37948"); rect(x + 9, y + 13, 15, 19, ink); line(x + 12, y + 18, x + 20, y + 18, quiet);
  }
}

// ---------- characters ----------

export function drawGhost(g, x, y, scale, color, target = false) {
  const { rect, line, ellipse, glow } = tools(g);
  const [red, green, blue] = rgb(color);
  g.save();
  g.translate(x, y); g.scale(scale, scale);
  ellipse(-21, 23, 42, 10, "rgba(0,0,0,.39)");
  if (target) glow(0, 0, 59, gold, 40);
  const cloth = g.createLinearGradient(-24, -25, 24, 27);
  cloth.addColorStop(0, color); cloth.addColorStop(1, `rgba(${red >> 1},${green >> 1},${blue >> 1},.78)`);
  g.beginPath(); g.moveTo(-21, 23); g.bezierCurveTo(-25, -40, 25, -40, 21, 23);
  for (const [px, py] of [[13, 17], [8, 29], [1, 20], [-7, 28], [-13, 18]]) g.lineTo(px, py);
  g.closePath(); g.fillStyle = cloth; g.fill(); g.strokeStyle = alpha(ink, 160); g.lineWidth = 1; g.stroke();
  ellipse(-11, -10, 8, 11, background); ellipse(4, -10, 8, 11, background);
  rect(-8, -8, 2, 4, ink); rect(7, -8, 2, 4, ink);
  g.strokeStyle = alpha(background, 70); g.beginPath();
  g.moveTo(-16, 5); g.bezierCurveTo(-9, 12, -14, 20, -9, 22); g.moveTo(13, 4); g.bezierCurveTo(8, 13, 15, 18, 9, 20); g.stroke();
  if (red > 190 && green > 150) {   // top hat
    rect(-14, -27, 29, 4, background); rect(-10, -40, 21, 14, background); line(-10, -29, 10, -29, gold, 2);
  } else if (blue > 190) {          // antennae
    line(-20, -18, -30, -28, color, 3); line(20, -18, 30, -28, color, 3);
  }
  g.restore();
}

export function drawHunter(g, x, y, scale, { dash = false, walking = false, time = 0 } = {}) {
  const { rect, line, ellipse, polygon, glow } = tools(g);
  const step = walking ? Math.sin(time * 17) * 3 : 0;
  g.save();
  g.translate(x, y); g.scale(scale, scale);
  ellipse(-17, 18, 34, 10, "rgba(0,0,0,.55)");
  rect(-9, 9, 7, 13 + step, background); rect(3, 9, 7, 13 - step, background);
  rect(-12, 20 + step, 10, 4, "#151414"); rect(3, 20 - step, 12, 4, "#151414");
  polygon([[-12, -9], [11, -9], [16, 16], [-17, 16]], dash ? ink : "#7f734c");
  line(0, -7, 0, 16, "#474630", 2); line(-9, -8, -2, 2, gold, 2); line(9, -8, 2, 2, gold, 2);
  rect(-15, -5, 5, 15, "#665f40"); rect(11, -5, 5, 15, "#665f40");
  rect(-8, -25, 17, 17, "#c9a074"); rect(-9, -20, 3, 9, "#544333"); rect(6, -18, 2, 2, background);
  rect(-18, -29, 37, 5, "#4f4f35"); rect(-11, -40, 23, 13, "#706d44"); rect(-11, -30, 23, 4, "#303728"); line(-9, -39, 10, -39, gold);
  rect(14, 3, 8, 13, "#343c30"); rect(16, 6, 4, 8, gold); glow(18, 11, 29, gold, 95);
  for (let i = 0; i < 3; i++) rect(3, 3 + i * 4, 2, 2, gold);
  g.restore();
}

// ---------- the moving scene ----------

export class Hotel {
  constructor(canvas) {
    this.canvas = canvas;
    this.g = canvas.getContext("2d");
    this.building = document.createElement("canvas");
  }

  // Page coordinates to world coordinates.
  toWorld(clientX, clientY) {
    const r = this.canvas.getBoundingClientRect();
    return { x: VIEW.x + (clientX - r.left) / r.width * VIEW.w, y: VIEW.y + (clientY - r.top) / r.height * VIEW.h };
  }

  draw(game, { time, walking = false, aim = null, still = false }) {
    const { canvas, building, g } = this;
    const width = Math.round(canvas.clientWidth * Math.min(2, window.devicePixelRatio || 1));
    if (!width) return;
    const height = Math.round(width * VIEW.h / VIEW.w), k = width / VIEW.w;
    if (canvas.width !== width || canvas.height !== height) { canvas.width = width; canvas.height = height; }
    const key = `${game.level} ${width}`;
    if (this.key !== key) {
      this.key = key; building.width = width; building.height = height;
      const b = building.getContext("2d");
      b.setTransform(k, 0, 0, k, -VIEW.x * k, -VIEW.y * k); drawBuilding(b, game);
    }
    const jolt = still ? 0 : game.shake;
    g.setTransform(1, 0, 0, 1, 0, 0); g.fillStyle = background; g.fillRect(0, 0, width, height);
    const dx = Math.sin(time * 81) * jolt, dy = Math.cos(time * 67) * jolt * 0.6;
    g.drawImage(building, dx * k, dy * k);
    g.setTransform(k, 0, 0, k, (dx - VIEW.x) * k, (dy - VIEW.y) * k);
    this.text = Math.max(13, 11 * VIEW.w / canvas.clientWidth);   // labels stay readable on small screens
    this.drawScene(game, time, walking, aim);
  }

  drawScene(game, time, walking, aim) {
    const { g, text } = this, { rect, outline, line, ellipse, ring, polygon, glow, label, meter } = tools(g);
    const tasks = game.processes, target = game.target(), { player } = game;
    for (let room = 0; room < 6; room++) {   // fear of the most frightened ghost in the room
      let fear = 0;
      for (let i = room; i < tasks.length; i += 6) fear = Math.max(fear, game.fear(i));
      const c = roomCenter(room);
      meter(c.x - 33, (room < 3 ? 155 : 465) + 178, 99, 3, fear / 100, pink);
    }
    game.hazards.forEach(({ position: { x, y } }, i) => {
      const phase = game.hazardPhase(i);
      rect(x - 21, y - 17, 42, 34, "#212723"); outline(x - 22, y - 18, 44, 36, "#85764c", 2);
      for (let j = -2; j <= 2; j++) line(x - 16, y + j * 5, x + 16, y + j * 5, "#626851", 2);
      if (phase) ring(x, y, 31, alpha(phase === 1 ? gold : pink, 180), 2);
      if (phase === 2) for (let puff = 0; puff < 6; puff++) ellipse(x + Math.sin(time * 3 + puff) * 17 - 12, y - (time * 40 + puff * 11) % 65 - 12, 24, 24, "rgba(204,204,171,.31)");
    });
    tasks.forEach((p, i) => {   // ghosts that have not arrived yet
      if (game.arrived(i)) return;
      const c = roomCenter(i % 6), x = c.x + (i >= 6 ? 65 : 0), y = c.y + (i >= 6 ? 18 : -8);
      g.setLineDash([2, 3]); ring(x, y, 22, "rgba(158,170,143,.5)"); g.setLineDash([]);
      label(`G${p.id} at ${p.arrival}`, x, y + 40, text, quiet, false);
    });
    for (const { position: { x, y }, kind } of game.pickups) {
      const color = kind ? pink : cyan;
      glow(x, y, 35, color, 65); rect(x - 8, y - 9, 16, 19, color); label(kind ? "+" : "E", x, y + 1, 14, background);
    }
    if (game.beamStrength > 0.03) {
      const f = game.facing, tip = { x: player.x + f.x * 225, y: player.y + f.y * 225 };
      polygon([[player.x, player.y], [tip.x - f.y * 65, tip.y + f.x * 65], [tip.x + f.y * 65, tip.y - f.x * 65]], alpha(gold, game.beamStrength * 28));
      if (game.onTarget && target >= 0) {
        const end = game.ghostPosition(target);
        line(player.x, player.y, end.x, end.y, alpha(cyan, 70), 15); line(player.x, player.y, end.x, end.y, alpha(cyan, 190), 4); line(player.x, player.y, end.x, end.y, ink, 1);
        glow(end.x, end.y, 72, cyan, 95);
      }
    }
    tasks.forEach((p, i) => {
      if (!game.arrived(i) || game.cleared(i)) return;
      const landlord = game.level === 4 && i === 5 && tasks.length === 8, { x, y } = game.ghostPosition(i);
      drawGhost(g, x, y, landlord ? 1.43 : 1, GHOSTS[i % 6], i === target);
      label(landlord ? "THE LANDLORD" : "G" + p.id, x, y + 32 + text / 2, text, i === target ? gold : quiet);
      if (i !== target) return;
      const top = y - 55 + Math.sin(time * 5) * 3;
      polygon([[x, top], [x + 7, top + 9], [x, top + 18], [x - 7, top + 9]], gold);
      meter(x - 34, y + 38 + text, 68, 5, (p.burst - executedAt(game.schedule, i, game.clock)) / p.burst, gold);
    });
    for (const { position: { x, y } } of game.bullets) { glow(x, y, 24, pink, 100); rect(x - 4, y - 4, 8, 8, pink); }
    for (const p of game.particles) {
      const left = p.life / p.maxLife, s = 1 + 3 * left;
      rect(p.position.x, p.position.y, s, s, alpha([cyan, gold, pink][p.kind], 255 * left));
    }
    if (game.invulnerable <= 0 || Math.trunc(game.elapsed * 15) % 2) drawHunter(g, player.x, player.y, 1, { dash: game.dashTime > 0, walking, time });
    glow(player.x, player.y, 105, gold, 24);
    if (game.dashTime > 0) glow(player.x, player.y, 65, cyan, 65);
    if (game.pulseFlash > 0) ring(player.x, player.y, (0.5 - game.pulseFlash) * 410, alpha(gold, game.pulseFlash * 400), 3);
    if (aim) {
      const c = alpha(gold, 180);
      ring(aim.x, aim.y, 8, c, 1.5); line(aim.x - 12, aim.y, aim.x - 5, aim.y, c, 1.5); line(aim.x + 5, aim.y, aim.x + 12, aim.y, c, 1.5);
    }
  }
}
