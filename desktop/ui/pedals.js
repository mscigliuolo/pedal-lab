// Disegni dei pedali. Il corpo (materiale, viti, scritte) è un'immagine creata una volta sola; sopra si muovono
// solo lancette, luci e schermi. Le misure sono in un riquadro alto 300; la larghezza dipende dal pedale.
import { MAT, STEEL, cl, fbm, ga, hex, put, round, rr, scratchAt, scratches, short, ss, surface, vn } from "./materials.js";

// Colore del nome e delle manopole nel pannello.
export const COLORS = { gate: "#6c8cf0", nam: "#ffb547", ir: "#c98a55", eq: "#5fd39a", dly: "#4fb9d0", rvb: "#a983e6",
  comp: "#5aa9e6", sust: "#7fb8d8", wah: "#d4c24a", harm: "#e0709c", oct: "#d15f8c", whammy: "#e5566d", boost: "#e9dcc0", od: "#f0a03c", dist: "#e2603a", fuzz: "#b8508f",
  amp: "#e0b98a", cab: "#a88a68", chorus: "#4fc3c8", phaser: "#8fcf6a", flanger: "#5f9fe0", trem: "#e8c65a", vol: "#a7adb8" };

const FONT = "Bahnschrift,'DIN Alternate','Segoe UI',sans-serif", MONO = "Consolas,ui-monospace,monospace";
const f1 = (x) => Number(x).toFixed(1), sin = (t) => Math.sin(2 * Math.PI * t), num = (v, d = 0) => Number(v).toFixed(d).replace(".", ",");

// ---- I 23 pedali: forma, materiale e regolazioni mostrate sul pedale ----
const box = (mat, color, knobs, screen, more = {}) => ({ kind: "box", w: 200, mat, color, knobs, screen, ...more });
const wide = (mat, color, knobs, screen, more = {}) => box(mat, color, knobs, screen, { w: 290, knob: "dark", ...more });
const rocker = (mat, color, name, control) => ({ kind: "rocker", w: 190, mat, color, name, control, knobs: [] });
const SPEC = {
  gate: box("wrinkle", "#6478e0", ["thresh", "release"], "gate", { name: "GATE" }),
  comp: box("hammer", "#3f8fd6", ["thresh", "ratio", "level"], "comp", { name: "COMPRESSORE", glow: "#9fd4ff" }),
  sust: box("satin", "#8cbcd6", ["sustain", "tone", "level"], "sust", { name: "SUSTAINER", glow: "#c4e9ff", ink: 0 }),
  wah: rocker("wrinkle", "#46474d", "WAH", "pos"),
  harm: box("flake", "#dc5a94", ["shift", "mix", "level"], "harm", { name: "ARMONIZZ.", glow: "#ffb3d2" }),
  oct: box("hammer", "#a83468", ["sub", "up", "dry"], "oct", { name: "OCTAVER", glow: "#ff9cc4" }),
  whammy: rocker("flake", "#d02c40", "PITCH", "pos"),
  boost: box("satin", "#e6d9b6", ["boost"], "boost", { name: "BOOSTER", glow: "#fff0c4", ink: 0 }),
  od: box("flake", "#e8901c", ["gain", "tone", "level"], "od", { name: "OVERDRIVE", glow: "#ffd08a" }),
  dist: box("carbon", "#30333a", ["gain", "tone", "level"], "dist", { name: "DISTORSORE", glow: "#ff8a6a" }),
  fuzz: box("wrinkle", "#a8469c", ["fuzz", "tone", "level"], "fuzz", { name: "FUZZ", glow: "#ff9ce6" }),
  amp: { kind: "amp", w: 380, name: "AMPLI", knob: "gold", knobs: ["gain", "bass", "mid", "treble", "presence", "master"] },
  nam: { kind: "amp", w: 380, name: "NAM", knob: "gold", knobs: ["in", "out"] },
  cab: { kind: "cab", w: 290, name: "CASSA", knobs: [] },
  ir: { kind: "cab", w: 290, name: "IR", knobs: [] },
  eq: { kind: "box", w: 230, mat: "brushed", color: "#58c493", name: "EQ", knobs: [], faders: ["b100", "b400", "b800", "b1600", "b3200", "level"] },
  chorus: box("hammer", "#2fa6ac", ["rate", "depth", "mix"], "chorus", { name: "CHORUS", glow: "#8ff6f6" }),
  phaser: box("flake", "#68a83a", ["rate", "depth", "feedback"], "phaser", { name: "PHASER", glow: "#d0f8ac" }),
  flanger: box("brushed", "#6c9cf0", ["rate", "depth", "feedback"], "flanger", { name: "FLANGER", glow: "#bcd8ff" }),
  trem: box("satin", "#dfb23a", ["rate", "depth"], "trem", { name: "TREMOLO", glow: "#ffe9a0", ink: 0 }),
  dly: wide("brushed", "#39b4c8", ["time", "feedback", "mix"], "dly", { name: "DELAY", glow: "#8ff0ff" }),
  rvb: wide("flake", "#7c54c8", ["decay", "mix"], "rvb", { name: "RIVERBERO", glow: "#d6c0ff" }),
  vol: rocker("plate", "#b4b6bd", "VOLUME", "level"),
};
let RANGE = {}; // dal catalogo: minimo, massimo e nome di ogni regolazione
export function setCatalog(types) { RANGE = Object.fromEntries(types.map((t) => [t.key, Object.fromEntries(t.controls.map((c) => [c.id, c]))])); }
const part = (type, id, v) => { const c = RANGE[type][id]; return cl((v[id] - c.min) / (c.max - c.min)); };
const knobAt = (type) => { // posizione e raggio delle manopole sul pedale
  const s = SPEC[type], n = s.knobs.length;
  if (s.kind === "amp") return s.knobs.map((id, i) => ({ id, x: n === 6 ? 43 + i * 51 : 60 + i * 70, y: 50, r: 17 }));
  const X = { 1: [.5], 2: [.29, .71], 3: s.w > 250 ? [.207, .5, .793] : [.225, .5, .775] }[n] ?? [];
  return s.knobs.map((id, i) => ({ id, x: Math.round(X[i] * s.w), y: 60, r: n === 1 ? 27 : s.w > 250 || n === 2 ? 23 : 21 }));
};
const screenAt = (s) => (s.faders ? [20, 30, 190, 128] : s.w > 250 ? [32, 113, 226, 44] : [30, 115, 140, 42]);
const footAt = (s) => (s.kind !== "box" ? null : s.faders ? [122, 238] : s.w > 250 ? [148, 233] : [105, 233]);

// Il punto (0..1, 0..1) del disegno cade sull'interruttore? Così si accende il pedale come dal vero.
export function onSwitch(type, fx, fy) {
  const s = SPEC[type], x = fx * (s.w + 4) - 2, y = fy * 300, f = footAt(s);
  return f ? Math.hypot(x - f[0], y - f[1]) < 32 : s.kind === "amp" && x > 330 && x < 364 && y > 24 && y < 100;
}

// ---- Pezzi piccoli ----
const FR = 5, FL = 20; // la zigrinatura gira davvero: cinque fotogrammi per ogni dente
function knobSprite(kind, f, R, res) {
  const cap = { alu: hex("#dfe1e6"), gold: hex("#e9c37a"), dark: hex("#4a4b52") }[kind], z = R * 1.06;
  return surface(z * 2, z * 2, res, (x, y, o) => {
    x -= z; y -= z; const r = Math.hypot(x, y) / R, a = Math.atan2(y, x); if (r > 1.03) { o.a = 0; return; }
    const tooth = Math.cos((a - f / FR * 2 * Math.PI / FL) * FL), edge = .965 + .03 * tooth; o.a = ss(edge + .02, edge - .02, r);
    if (r > .7) { o.h = R * .42 * Math.sqrt(cl(1 - ((r - .7) / .34) ** 2)) + R * .05 * tooth * ss(.72, .84, r); const g = .02 + .012 * vn(x * 60 / R, y * 60 / R); put(o, [g, g, g * 1.1]); o.ro = .3; return; }
    if (r > .64) { o.h = R * .42 + R * .09 * Math.sin((r - .64) / .06 * Math.PI); put(o, cap, .9); o.m = 1; o.ro = .12; return; }
    // Alluminio tornito: i riflessi formano spicchi che partono dal centro.
    const lobe = Math.pow(Math.abs(Math.cos(a - .95)), 7) * 1.25 + Math.pow(Math.abs(Math.cos(a + .35)), 16) * .5, ring = .85 + .3 * vn(r * R * 5, 3); put(o, cap, (.17 + lobe) * ring * 1.05); o.h = R * .4 - R * .05 * r; o.ro = .55;
  });
}
const cache = new Map(), once = (key, make) => { if (!cache.has(key)) cache.set(key, make()); return cache.get(key); };
const knobImg = (kind, f, big) => once(`k${kind}${f}${big}`, () => short(knobSprite(kind, f, 24, big ? 4 : 2)));
const PARTS = {
  screw: () => surface(14, 14, 3, (x, y, o) => { x -= 7; y -= 7; const r = Math.hypot(x, y); o.a = ss(6.2, 5.6, r); const cross = Math.max(ss(1.1, .6, Math.abs(x + y * .25)), ss(1.1, .6, Math.abs(y - x * .25))) * ss(4.1, 3.4, r); o.h = 2.6 * Math.sqrt(cl(1 - (r / 6.6) ** 2)) - 2.2 * cross; put(o, STEEL, 1 - .85 * cross); o.m = 1; o.ro = .22; }),
  foot: () => surface(64, 64, 3, (x, y, o) => { x -= 32; y -= 32; const r = Math.hypot(x, y); let d = 99; for (let i = 0; i < 6; i++) d = Math.min(d, 24 - x * Math.cos(i * Math.PI / 3 + .3) - y * Math.sin(i * Math.PI / 3 + .3)); const washer = 30.5 - r;
    o.m = 1; o.ro = .14; put(o, STEEL);
    if (r < 14.6) { o.h = 9 + 11 * Math.sqrt(cl(1 - (r / 15.6) ** 2)); o.ro = .5; put(o, STEEL, 1.15 + 1.5 * ga(Math.hypot(x + 5, y + 6), 0, 5.5) - .5 * ga(r, 14.6, 3)); return; }
    if (r < 18) { o.h = 9 + 1.6 * Math.sin(r * 4.2); put(o, STEEL, .6); return; }
    if (d > 0) { o.h = 5 + round(Math.min(d, 28 - r), 3.5); o.ro = .2; const sc = vn(x * .15 + y * 1.6, y * .3); put(o, STEEL, 1 + .35 * sc); return; }
    o.h = round(washer, 1.6); o.a = ss(0, .8, washer); put(o, STEEL, .7); o.ro = .35; }, null, (g, s) => { g.filter = `blur(${2 * s}px)`; g.strokeStyle = "#0009"; g.lineWidth = 4; g.beginPath(); g.arc(33, 34, 18, 0, 7); g.stroke(); }),
  ring: () => surface(20, 20, 3, (x, y, o) => { const r = Math.hypot(x - 10, y - 10); o.a = ss(9, 8.3, r); o.h = 2.4 * Math.sqrt(cl(1 - ((r - 7) / 2.1) ** 2)); put(o, STEEL, r < 5.4 ? .05 : 1); o.m = 1; o.ro = .12; }),
  plug: () => surface(40, 26, 2.5, (x, y, o) => { const metal = x > 14, H = x < 5 ? 11.5 : metal ? 8.6 : 10.2, v = (y - 13) / H; o.a = ss(1, .93, Math.abs(v)) * ss(40, 38.5, x); o.h = H * Math.sqrt(cl(1 - v * v)); if (x < 5) { put(o, STEEL); o.m = 1; o.ro = .16; o.h += 1.2 * Math.sin(y * 1.2); } else if (metal) { put(o, [.012, .012, .014]); o.ro = .4; o.h += .5 * Math.sin(x * 2.2); } else { put(o, STEEL, .9); o.m = 1; o.ro = .12; o.h += (x < 12.5 ? .7 * (Math.sin((x + y * 2) * 1.9) + Math.sin((x - y * 2) * 1.9)) : 0); } }),
  // Microfono da studio: impugnatura conica e testa in rete.
  mic: () => surface(130, 40, 2.4, (x, y, o) => { const head = x < 40, R = head ? 17 * Math.sqrt(cl(1 - ((x - 21) / 21) ** 4)) : 14.5 - (x - 40) * .055, v = (y - 20) / Math.max(R, .1); o.a = R < 1 ? 0 : ss(1, .92, Math.abs(v)) * ss(130, 128, x); o.h = R * Math.sqrt(cl(1 - v * v)); if (head) { const g = Math.abs(Math.sin((x + y) * 1.15)) * Math.abs(Math.sin((x - y) * 1.15)); o.h += 1.1 * g; put(o, STEEL, .25 + .9 * g); o.m = .9; o.ro = .25; } else if (x < 46) { put(o, STEEL); o.m = 1; o.ro = .14; o.h += 1.5; } else { put(o, [.022, .022, .026], .8 + .4 * vn(x * .9, y * .9)); o.ro = .42; } }),
};
const sprite = (name) => once(name, () => short(PARTS[name]()));
// ---- Corpi ----
const shadowOf = (list) => (g, s) => { g.filter = `blur(${3.5 * s}px)`; g.fillStyle = "#000"; for (const [x, y, r, k = .8] of list) { g.globalAlpha = k; g.beginPath(); g.arc(x + r * .16, y + r * .3, r * 1.12, 0, 7); g.fill(); } };
const write = (g, t, x, y, size, ls = 0, color = "#fff", max = undefined) => { g.font = `700 ${size}px ${FONT}`; g.letterSpacing = `${ls}px`; g.textAlign = "center"; g.fillStyle = color; g.fillText(t, x + ls / 2, y, max); };
const ticks = (g, x, y, r) => { g.strokeStyle = "#fff"; g.lineWidth = r * .07; for (let i = 0; i < 11; i++) { const a = (-225 + 27 * i) * Math.PI / 180; g.beginPath(); g.moveTo(x + Math.cos(a) * (r + 4), y + Math.sin(a) * (r + 4)); g.lineTo(x + Math.cos(a) * (r + 8), y + Math.sin(a) * (r + 8)); g.stroke(); } };
function metalBox(p, seed, spec, res) { // scatola verniciata con bordi consumati
  const ink = p.ink ?? .8, col = hex(p.color), L = scratches(seed, p.w, 280, p.mat === "carbon" ? 9 : 16), w = p.w, scr = spec.screen, m = MAT[p.mat], side = p.mat === "carbon" ? hex("#1b1c20") : col;
  return surface(w, 296, res, (x, y, o) => {
    const dA = rr(x, y, 0, 0, w, 296, 17), d = rr(x, y, 0, 0, w, 283, 16); o.a = ss(0, 1.1, dA);
    if (d < .4) { o.h = -10 + round(dA, 8); put(o, side, .16); o.ro = .4; o.sp = 0; return; }
    const form = 1.15 * round(d, 11); m(x, y, o, col); o.h = o.h * ss(1, 9, d) + form; o.hc += form;
    // Vernice saltata sui bordi, di più negli angoli: sotto c'è il metallo.
    const corner = ss(70, 0, Math.min(Math.hypot(x, y), Math.hypot(w - x, y), Math.hypot(x, 283 - y), Math.hypot(w - x, 283 - y))), wear = fbm(x * .13 + seed * 7, y * .13) + .16 * corner + .32 * ss(7, 1.5, d) - .1 * ss(3, 0, d);
    const chip = ss(.83, .87, wear) * ss(13, 8, d), scr1 = scratchAt(L, x, y);
    if (chip > 0) { const k = 1 - chip; for (let i = 0; i < 3; i++) o.c[i] = o.c[i] * k + STEEL[i] * .5 * chip; o.m = Math.max(o.m, chip); o.ro = o.ro * k + .34 * chip; o.coat *= k; o.h -= .8 * chip; }
    if (scr1 > 0) { o.h -= .7 * scr1; for (let i = 0; i < 3; i++) o.c[i] += (.55 - o.c[i]) * scr1 * .38; o.coat *= 1 - scr1 * .7; }
    const dirt = fbm(x * .03 + seed, y * .03); for (let i = 0; i < 3; i++) o.c[i] *= .8 + .35 * dirt; // non tutto uguale
    if (o.d > 0) { const k = o.d * (1 - .3 * ss(.68, .78, fbm(x * .22 + 50, y * .22 + seed)) ) * (1 - scr1); for (let i = 0; i < 3; i++) o.c[i] += (ink - o.c[i]) * k; o.m *= 1 - k; o.h += (form + .55 - o.h) * o.d; o.coat *= 1 - .5 * k; }
    if (scr) { const e = rr(x, y, ...scr, 7); if (e > -4) { o.h = form + 1.8 * Math.sin(ss(-4, 0, e) * Math.PI) - 4 * ss(-.5, 2.5, e); const k = ss(-4.2, -3.4, e); put(o, [.03, .03, .034]); o.ro = .3; o.coat = 0; o.m = 0; if (e > 1) put(o, [.004, .004, .005]); if (k < 1) o.ro = .3; } }
  }, spec.decal, spec.shadow);
}
const shortLabel = (t) => t.toUpperCase().replace("OTTAVA ", "").replace("PROFONDITÀ", "PROFOND."); // le scritte devono stare fra due manopole
const seedOf = (type) => Object.keys(SPEC).indexOf(type) + 1;
function boxBody(type, s, mini) {
  const p = SPEC[type], K = knobAt(type), scr = screenAt(p), [fx, fy] = footAt(p), R = RANGE[type];
  return metalBox(p, seedOf(type), { screen: scr, decal: (g) => {
    if (mini) return;
    const room = K.length > 1 ? K[1].x - K[0].x - 5 : 130;
    for (const { id, x, y, r } of K) { ticks(g, x, y, r); write(g, shortLabel(R[id].label), x, y + 41 + (r > 24 ? 5 : 0), 10.8, .5, "#fff", room); }
    if (p.faders) { p.faders.forEach((id, i) => write(g, (id === "level" ? "LIV" : id.slice(1).replace("1600", "1,6k").replace("3200", "3,2k")), 45 + i * 28, 176, 10.8, .2)); write(g, p.name, 46, 220, 28, 4); }
    else write(g, p.name, p.w / 2, 190, p.w > 250 ? 25 : p.name.length > 9 ? 20 : 23, p.w > 250 ? 4 : 1.4);
  }, shadow: shadowOf([...K.map(({ x, y, r }) => [x, y, r]), [fx, fy, 28], [ledAt(p)[0], ledAt(p)[1], 7, .5]]) }, s);
}
const ledAt = (p) => (p.faders ? [46, 243] : p.w > 250 ? [62, 235] : [38, 235]);
const rockerBody = (type, s) => metalBox(SPEC[type], seedOf(type), { shadow: (g, k) => { g.filter = `blur(${6 * k}px)`; g.fillStyle = "#000"; g.globalAlpha = .9; g.beginPath(); g.roundRect(22, 22, 156, 248, 20); g.fill(); } }, s);
const VINYL = (x, y, o, w, col, seed) => { // vinile con spigoli consumati
  const d = rr(x, y, 0, 0, w, 296, 15), form = 1.2 * round(d, 13); o.a = ss(0, 1.1, d); MAT.tolex(x, y, o, col); o.h = o.h * ss(0, 6, d) + form;
  const wear = ss(.6, .82, fbm(x * .1 + seed, y * .1) + .34 * ss(12, 3, d) * ss(0, 2, d)); for (let i = 0; i < 3; i++) o.c[i] += ([.2, .15, .1][i] - o.c[i]) * wear * .55; return d; };
// Un aspetto per ogni modello: più distorce, più è scuro. L'ultimo è la testata delle catture NAM.
const AMPS = [["#efe2be", "#a99f86", "#7a4c36"], ["#e6bd6b", "#b58c4c", "#6a4a36"], ["#dd8a58", "#7a5648", "#5a3430"], ["#a9abb4", "#5c5d66", "#3c3c42"], ["#c9a862", "#54483a", "#3a3634"]];
function ampBody(type, model, s, mini) {
  const p = SPEC[type], K = knobAt(type), [plate, net, skin] = AMPS[type === "nam" ? 4 : model], brass = hex(plate), L = scratches(41 + model, 380, 104, 12), cloth = hex(net), brown = hex(skin), gold = hex(type === "nam" || model === 3 ? "#cfd0d6" : "#e6bd6b");
  return surface(380, 296, s, (x, y, o) => {
    const d = VINYL(x, y, o, 380, brown, 3), pn = rr(x, y, 17, 18, 346, 82, 5), cl0 = rr(x, y, 17, 110, 346, 172, 6), lg = rr(x, y, 34, 124, 112, 30, 4);
    if (pn > 0) { o.h = 12 + round(pn, 2.5); const b = .5 * vn(x * .03, y * 2.4) + .5 * vn(x * .08, y * 4.6), age = fbm(x * .022 + 4, y * .05), sc = scratchAt(L, x, y); o.h += .35 * b - .5 * sc; put(o, brass, (.6 + .6 * b) * (.62 + .75 * age)); o.c[2] *= .75 + .5 * age; o.m = .92; o.ro = .34 + .25 * age; if (o.d > 0) { put(o, [.012, .008, .004], 1); o.m = 1 - o.d; o.h -= .6 * o.d; } return; }
    if (pn > -3 && pn <= 0) { put(o, [.01, .008, .006]); o.h = 9; return; }
    if (cl0 > 0) {
      if (cl0 < 5.5) { const t = cl0 / 5.5; o.h = 12 + 3.4 * Math.sin(t * Math.PI) + .5 * Math.sin((x + y) * 1.5); put(o, gold); o.m = 1; o.ro = .2; return; } // cordoncino
      if (lg > 0) { o.h = 13 + round(lg, 3); const b = vn(x * .05, y * 2.8); put(o, gold, .7 + .5 * b); o.m = .95; o.ro = .25; if (o.d > 0) { put(o, [.012, .008, .004]); o.m = 1 - o.d; o.h -= 1.1 * o.d; } return; }
      const r = Math.hypot(x - 190, y - 197); o.h = 0; MAT.cloth(x, y, o, cloth); const cone = .5 + .5 * ss(84, 76, r) * (1 - .55 * ss(46, 20, r)) - .3 * ga(r, 82, 4); for (let i = 0; i < 3; i++) o.c[i] *= (r < 90 ? .62 + .5 * cone : .95) * (.75 + .45 * fbm(x * .02, y * .02)) * (.5 + .5 * ss(5, 22, cl0)); return; }
    if (cl0 > -3) { put(o, [.01, .008, .006]); o.h = 9; }
  }, (g) => { if (mini) return; for (const { id, x } of K) write(g, RANGE[type][id].label.toUpperCase(), x, 92, 10.2, .3, "#000", K.length > 2 ? 47 : 66); write(g, p.name, 90, 146, 20, 5, "#000"); if (type === "nam") write(g, "CATTURA NEURALE", 245, 57, 13, 2, "#000"); g.strokeStyle = "#000"; g.lineWidth = .8; g.strokeRect(21.5, 22.5, 337, 73); }, (g, k) => { shadowOf([...K.map(({ x, y, r }) => [x, y, r]), [347, 75, 9, .6]])(g, k); g.globalAlpha = .75; g.fillRect(20, 108, 340, 10); g.fillRect(14, 112, 9, 170); g.beginPath(); g.roundRect(36, 128, 114, 32, 4); g.fill(); });
}
const CONES = [[[145, 148, 112]], [[84, 148, 61], [206, 148, 61]], [[84, 91, 57], [206, 91, 57], [84, 211, 57], [206, 211, 57]]];
function cabBody(type, model, s, mini) { // tanti coni quanti ne ha il modello
  const p = SPEC[type], W = 290, black = hex(type === "ir" ? "#6e4a34" : "#4b4b50"), cloth = hex(type === "ir" ? "#a8875a" : "#77787f"), chrome = STEEL, sp = CONES[type === "ir" ? 0 : model], up = type === "ir" || model < 2 ? 100 : 0;
  return surface(W, 296, s, (x, y, o) => {
    VINYL(x, y, o, W, black, 9); const c0 = rr(x, y, 19, 20, W - 38, 256, 7), lg = rr(x, y, 94, 137 + up, 102, 28, 4), cx = Math.min(x, W - x), cy = Math.min(y, 296 - y);
    // Angolari in metallo stampato, un po' graffiati.
    const k = 40 - Math.hypot(Math.max(cx - 14, 0), Math.max(cy - 14, 0)) * 1.35 - Math.max(cx, cy) * .28, arm = Math.min(k, 60);
    if (arm > 0 && c0 < -1.5) { const e = rr(x, y, 0, 0, W, 296, 15), rv = Math.hypot(cx - 11, cy - 11); o.h = 14 + round(Math.min(arm, e), 6) * 1.2; const g = fbm(x * .5, y * .12); put(o, chrome, .72 + .4 * g); o.m = 1; o.ro = .16 + .25 * ss(.5, .7, g); if (rv < 4.6) { o.h += 3 * Math.sqrt(cl(1 - (rv / 4.6) ** 2)); if (rv > 3.9) put(o, [.02, .02, .02]); } return; }
    if (c0 > 0) {
      if (c0 < 4.5) { o.h = 12 + 3 * Math.sin(c0 / 4.5 * Math.PI); put(o, STEEL, .85); o.m = 1; o.ro = .22; return; }
      if (lg > 0) { o.h = 13 + round(lg, 3); const b = vn(x * .05, y * 2.8); put(o, STEEL, .65 + .45 * b); o.m = .95; o.ro = .24; if (o.d > 0) { put(o, [.006, .006, .008]); o.m = 1 - o.d; o.h -= 1.1 * o.d; } return; }
      o.h = 0; MAT.cloth(x, y, o, cloth); let m = .8; for (const [a, b, q] of sp) { const r = Math.hypot(x - a, y - b) / q; if (r < 1.09) m = .34 + .5 * ss(1.02, .91, r) * (1 - .6 * ss(.6, .25, r)) + .12 * ga(r, .27, .03) - .22 * ga(r, 1, .05); } for (let i = 0; i < 3; i++) o.c[i] *= m * (.5 + .5 * ss(4, 22, c0)) * (.75 + .5 * fbm(x * .02 + 8, y * .02)); return; }
    if (c0 > -3) { put(o, [.008, .008, .01]); o.h = 9; }
  }, (g) => { if (!mini) write(g, p.name, 145, 158 + up, 18, 4, "#000"); }, (g, k) => { g.filter = `blur(${4 * k}px)`; g.fillStyle = "#000"; g.globalAlpha = .75; g.fillRect(20, 16, W - 40, 11); g.fillRect(15, 20, 9, 256); g.beginPath(); g.roundRect(96, 141 + up, 104, 30, 4); g.fill(); });
}
function treadle(name, s) { // tavoletta del wah: cornice lucida e gomma a costole
  return surface(150, 246, s, (x, y, o) => { const d = rr(x, y, 0, 0, 150, 246, 20); o.a = ss(0, 1, d); o.h = 10 + round(d, 7) - 5 * ss(7, 10, d); put(o, STEEL); o.m = 1; o.ro = .13 + .2 * ss(.55, .75, fbm(x * .3, y * .06)); if (d < 9) return;
    const lg = rr(x, y, 37, 105, 76, 34, 5); if (lg > 0) { o.h = 14 + round(lg, 3); const b = vn(x * .05, y * 2.8); put(o, STEEL, .65 + .45 * b); o.ro = .24; if (o.d > 0) { put(o, [.006, .006, .008]); o.m = 1 - o.d; o.h -= 1.1 * o.d; } return; }
    const v = ((y - 14) / 15.4) % 1, rib = ss(.12, .3, v) * ss(.88, .7, v) * ss(11, 17, d), worn = ss(.42, .68, fbm(x * .035, y * .03) + .18 * ga(y, 70, 50)); o.m = 0; o.h = 6 + 5 * rib + .7 * vn(x * .9, y * .9) * (1 - worn * .6); const g = .016 + .03 * rib * worn; put(o, [g, g, g * 1.05]); o.ro = .72 - .3 * worn * rib; }, (g) => write(g, name, 75, 129, name.length > 5 ? 17 : 21, name.length > 5 ? 1.5 : 4, "#000"), (g, k) => { g.filter = `blur(${3 * k}px)`; g.fillStyle = "#000"; g.globalAlpha = .7; g.fillRect(8, 7, 134, 7); g.fillRect(7, 8, 6, 230); g.beginPath(); g.roundRect(39, 110, 80, 36, 5); g.fill(); });
}

function bodyOf(type, model, mini) {
  const p = SPEC[type], s = mini ? .8 : 1.6;
  return once(`b${type}${model}${mini}`, () => short(p.kind === "box" ? boxBody(type, s, mini) : p.kind === "rocker" ? rockerBody(type, s) : p.kind === "amp" ? ampBody(type, model, s, mini) : cabBody(type, model, s, mini)));
}
// ---- Parti che si muovono ----
const img = (href, x, y, w, k, more = "") => `<image href="${href}" x="${x}" y="${y}" width="${w}" height="${k}" ${more}/>`;
const needle = (x, y, r, t, color) => `<g transform="translate(${x} ${y}) rotate(${f1(-135 + 270 * t)})"><path d="M0 ${f1(-r * .2)}V${f1(-r * .93)}" stroke="#000" stroke-opacity=".55" stroke-width="${f1(r * .2)}" stroke-linecap="round"/><path d="M0 ${f1(-r * .22)}V${f1(-r * .92)}" stroke="${color}" stroke-width="${f1(r * .12)}" stroke-linecap="round"/></g>`;
const light = (x, y, on, m = 1) => `<circle cx="${x}" cy="${y}" r="${5.4 * m}" fill="url(#led${on ? "on" : "off"})"/><ellipse cx="${x - 1.6 * m}" cy="${y - 2 * m}" rx="${1.9 * m}" ry="${1.2 * m}" fill="#fff" opacity="${on ? .9 : .35}"/>${on ? `<circle cx="${x}" cy="${y}" r="${34 * m}" fill="url(#glow)" style="mix-blend-mode:screen"/>` : ""}`;
const wave = (x, y, w, h, f, c, on, sw) => { let d = ""; for (let i = 0; i <= 120; i++) d += `${i ? "L" : "M"}${(x + w * i / 120).toFixed(1)} ${(y - h * f(i / 120)).toFixed(1)}`; return (on ? `<path d="${d}" fill="none" stroke="${c}" stroke-width="${sw * 4}" opacity=".16"/><path d="${d}" fill="none" stroke="${c}" stroke-width="${sw * 2.2}" opacity=".35"/>` : "") + `<path d="${d}" fill="none" stroke="${on ? c : "#5a5a5e"}" stroke-width="${sw}" opacity="${on ? 1 : .5}"/>`; };
const text = (x, y, size, color, on, t) => `<text x="${x}" y="${y}" text-anchor="end" font-family="${MONO}" font-size="${size}" font-weight="700" fill="${color}" opacity="${on ? 1 : .2}">${t}</text>`;
const bar = (x, y, w, k, c, a) => `<rect x="${f1(x)}" y="${f1(y)}" width="${f1(w)}" height="${f1(k)}" rx="1.5" fill="${c}" opacity="${f1(a)}"/>`;

// Cosa mostra lo schermo: l'effetto sul suono, con i valori veri. (v valori, on acceso, c colore, w linea più spessa nei disegni piccoli)
const line = (f, c, on, w) => wave(37, 136, 126, 13, f, c, on, w);
const SCREEN = {
  gate: (v, on) => { const lit = Math.round((v.thresh + 90) / 90 * 7); return Array.from({ length: 7 }, (_, i) => bar(41 + i * 17.3, 124, 13, 24, on && i < lit ? (i > 5 ? "#ff5d52" : i > 3 ? "#ffc552" : "#5fe39a") : "#5a6080", on && i < lit ? 1 : .3)).join(""); },
  comp: (v, on, c, w) => { const h = .95 - .55 * (-v.thresh / 60) * (1 - 1 / v.ratio); return line((t) => (t < .45 ? .95 : h) * sin(t * 6), c, on, w); },
  sust: (v, on, c, w) => line((t) => Math.exp(-t * (4.5 - 4.3 * v.sustain / 100)) * sin(t * 9), c, on, w * .8),
  harm: (v, on, c) => [[82, 0, "#fff"], [118, v.shift / 24 * 10, c]].map(([x, d, col]) => `<g fill="${col}" stroke="${col}" opacity="${on ? 1 : .3}"><ellipse cx="${x}" cy="${f1(141 - d)}" rx="7" ry="4.6"/><path d="M${x + 6} ${f1(141 - d)}v-13" stroke-width="2.4"/></g>`).join(""),
  oct: (v, on, c) => [[v.up, 121, "#ffd9e8"], [v.dry, 132.5, "#fff"], [v.sub, 144, c]].map(([a, y, col]) => bar(40, y, 6 + a * 1.13, 7, col, on ? 1 : .3)).join(""),
  boost: (v, on, c, w) => line((t) => .3 * sin(t * 3), "#777777", false, w * .8) + line((t) => (.3 + .032 * v.boost) * sin(t * 3), c, on, w),
  od: (v, on, c, w) => line((t) => .85 * Math.tanh((1 + v.gain / 25) * sin(t * 3)), c, on, w),
  dist: (v, on, c, w) => line((t) => Math.max(-.8, Math.min(.8, (1.2 + v.gain / 10) * sin(t * 3))), c, on, w),
  fuzz: (v, on, c, w) => line((t) => { const s = sin(t * 3); return (s > 0 ? .9 : -.55) * (.75 + .25 * Math.sin(t * (60 + v.fuzz))); }, c, on, w),
  chorus: (v, on, c, w) => line((t) => .7 * sin(t * 2.5), "#ffffff", on, w * .8) + line((t) => .7 * sin(t * 2.5 - .04 - v.depth * .0016), c, on, w * .8),
  phaser: (v, on, c, w) => line((t) => .8 - 1.5 * [.2, .5, .8].reduce((a, x) => a + Math.exp(-(((t - x) * (16 + v.feedback * .2)) ** 2)), 0), c, on, w),
  flanger: (v, on, c, w) => line((t) => -.75 + 1.5 * Math.abs(Math.cos(Math.PI * 7 * t ** 1.3)) ** (.4 + v.feedback / 60), c, on, w * .8),
  trem: (v, on, c, w) => line((t) => (1 - v.depth / 100 * (.5 - .5 * Math.cos(4 * Math.PI * t))) * sin(t * 14), c, on, w * .7),
  dly: (v, on, c, w) => { let s = "", a = 1; const gap = 15 + v.time / 2000 * 38; for (let x = 42, i = 0; x < 185 && i < 9 && a > .06; x += gap, i++) { s += bar(x, 150 - 28 * a, 7, 28 * a, c, on ? Math.max(a, .3) : .2); a *= i ? v.feedback / 100 : Math.max(v.mix / 100, .15); } return s + text(250, 145, w > 2.5 ? 32 : 25, c, on, num(v.time)); },
  rvb: (v, on, c, w) => { const k = 24 + v.decay / 10 * 120; return `<path d="M40 151L43 121Q${f1(43 + k * .3)} 146 ${f1(43 + k)} 151Z" fill="${c}" opacity="${on ? .9 : .2}"/>` + text(250, 145, w > 2.5 ? 32 : 25, c, on, `${num(v.decay, 1)}s`); },
};
const glass = ([x, y, w, k]) => `<rect x="${x}" y="${y}" width="${w}" height="${k}" rx="6" fill="url(#glass)"/><path d="M${x + 5} ${y + k - 1.2}H${x + w - 5}" stroke="#fff" stroke-opacity=".28"/>`;

function live(type, v, on, mini) {
  const p = SPEC[type], ink = p.knob === "gold" ? "#fff7e0" : "#fdfdf8", big = mini ? 1.6 : 1;
  let s = knobAt(type).map(({ id, x, y, r }) => needle(x, y, mini ? r * 1.15 : r, part(type, id, v), ink)).join("");
  if (p.screen) s += SCREEN[p.screen](v, on, p.glow, mini ? 4 : 1.8) + glass(screenAt(p));
  if (p.faders) {
    s += '<path d="M28 94H202" stroke="#fff" stroke-opacity=".25" stroke-dasharray="3 4"/>';
    p.faders.forEach((id, i) => { const x = 45 + i * 28, y = 94 - (part(type, id, v) - .5) * 92; s += `<rect x="${x - 2}" y="42" width="4" height="104" rx="2" fill="#000" stroke="#fff" stroke-opacity=".14"/><rect x="${x - 9.5}" y="${f1(y - 6)}" width="22" height="17" rx="3" fill="#000" opacity=".6"/><rect x="${x - 11}" y="${f1(y - 8)}" width="22" height="16" rx="2.5" fill="url(#fader)" stroke="#000"/><path d="M${x - 9} ${f1(y)}h18" stroke="${i === 5 ? "#ffb547" : "#0b7a4a"}" stroke-width="${mini ? 5 : 2.2}"/>`; });
  }
  if (p.kind === "box") return s + light(...ledAt(p), on, big);
  if (p.kind === "cab") return light(250, 42, on, mini ? 1.4 : .9);
  if (p.kind === "rocker") { // la luce segue la punta del piede: in alto è aperto, in basso è chiuso
    const y = 238 - 208 * part(type, p.control, v);
    return `<clipPath id="tread"><rect x="29" y="27" width="132" height="228" rx="12"/></clipPath><g clip-path="url(#tread)"><rect x="29" y="${f1(y - 45)}" width="132" height="90" fill="url(#shine)" opacity="${on ? 1 : .5}"/><path d="M29 ${f1(y)}H161" stroke="${on ? "#ffc56e" : "#8a8a90"}" stroke-width="${mini ? 9 : 3.5}"/></g>` + light(95, 274, on, mini ? 1.3 : .75);
  }
  const up = on ? 63 : 89; // levetta dell'ampli
  return s + light(347, 40, on, mini ? 1.2 : .85) + `<path d="M347 76V${up}" stroke="#000" stroke-opacity=".5" stroke-width="8" stroke-linecap="round" transform="translate(1.5 2)"/><path d="M347 76V${up}" stroke="#8b8c94" stroke-width="6.5" stroke-linecap="round"/><path d="M345.6 75V${up}" stroke="#fff" stroke-width="2" stroke-linecap="round"/>`;
}

// Le sfumature comuni stanno una volta sola nella pagina.
function defs() {
  if (document.getElementById("pedal-defs")) return;
  document.body.insertAdjacentHTML("afterbegin", `<svg id="pedal-defs" width="0" height="0" style="position:absolute" aria-hidden="true"><defs>
    <radialGradient id="ledon" cx=".42" cy=".36" r=".7"><stop offset="0" stop-color="#fff"/><stop offset=".3" stop-color="#ff8f7c"/><stop offset="1" stop-color="#d81405"/></radialGradient>
    <radialGradient id="ledoff" cx=".4" cy=".35" r=".7"><stop offset="0" stop-color="#7a3a34"/><stop offset="1" stop-color="#1e0706"/></radialGradient>
    <radialGradient id="glow"><stop offset="0" stop-color="#ff4a30" stop-opacity=".85"/><stop offset=".3" stop-color="#ff2a14" stop-opacity=".34"/><stop offset="1" stop-color="#ff2a14" stop-opacity="0"/></radialGradient>
    <linearGradient id="glass" x2=".7" y2="1"><stop offset="0" stop-color="#fff" stop-opacity=".26"/><stop offset=".4" stop-color="#fff" stop-opacity=".07"/><stop offset=".41" stop-color="#fff" stop-opacity="0"/></linearGradient>
    <linearGradient id="fader" x2="0" y2="1"><stop offset="0" stop-color="#fff"/><stop offset=".45" stop-color="#b9bac2"/><stop offset=".55" stop-color="#74757d"/><stop offset="1" stop-color="#d4d5db"/></linearGradient>
    <linearGradient id="shine" x2="0" y2="1"><stop offset="0" stop-color="#ffb547" stop-opacity="0"/><stop offset=".5" stop-color="#ffb547" stop-opacity=".34"/><stop offset="1" stop-color="#ffb547" stop-opacity="0"/></linearGradient></defs></svg>`);
}

// Ampli e casse cambiano aspetto con il modello.
export const modelOf = (type, v) => (type === "amp" || type === "cab" ? Math.round(v.model) : 0);
export function drawPedal(type, values, on, mini = false) {
  defs();
  const p = SPEC[type], f = footAt(p), w = p.w, L = p.kind === "box" ? [...ledAt(p), mini ? 1.6 : 1] : p.kind === "amp" ? [347, 40, mini ? 1.2 : .85] : p.kind === "cab" ? [250, 42, mini ? 1.4 : .9] : [95, 274, mini ? 1.3 : .75];
  let s = "";
  if (p.kind === "amp" && !mini) s += '<path d="M128 8Q130 -21 148 -21H232Q250 -21 252 8" fill="none" stroke="#0b0807" stroke-width="15"/><path d="M128 5Q130 -24 148 -24H232Q250 -24 252 5" fill="none" stroke="#5a3f2f" stroke-width="7"/>';
  s += img(bodyOf(type, modelOf(type, values), mini), 0, 0, w, 296);
  if (p.kind === "rocker") s += img(once(`t${p.name}${mini}`, () => short(treadle(p.name, mini ? .8 : 1.6))), 20, 18, 150, 246);
  if (p.kind === "box" && !mini) for (const [x, y] of [[19, 20], [w - 19, 20], [19, 264], [w - 19, 264]]) s += `<circle cx="${x + 1}" cy="${y + 2}" r="7.4" fill="#000" opacity=".5"/>` + img(sprite("screw"), x - 6.4, y - 6.4, 12.8, 12.8);
  for (const { x, y, r } of knobAt(type)) { const z = (mini ? r * 1.15 : r) * 1.06; s += img(knobImg(p.knob ?? "alu", 0, false), x - z, y - z, z * 2, z * 2); }
  if (f) s += img(sprite("foot"), f[0] - 32, f[1] - 32, 64, 64);
  if (p.kind === "amp") s += img(sprite("ring"), 337, 66, 20, 20);
  if (type === "ir") s += img(sprite("mic"), 0, 0, 130, 40, 'transform="translate(172 128) rotate(38)"');
  s += img(sprite("ring"), L[0] - 10 * L[2], L[1] - 10 * L[2], 20 * L[2], 20 * L[2]);
  return `<svg viewBox="-2 0 ${w + 4} 300" class="art" data-type="${type}" aria-hidden="true" focusable="false">${s}<g class="live">${live(type, values, on, mini)}</g></svg>`;
}
export function updatePedal(svg, type, values, on, mini = false) { svg.querySelector(".live").innerHTML = live(type, values, on, mini); }

// ---- Manopola grande del pannello: la zigrinatura gira davvero ----
const kindOf = (type) => SPEC[type]?.knob ?? "alu";
export function drawKnob(type) {
  const F = Array.from({ length: FR }, (_, f) => img(knobImg(kindOf(type), f, true), -31.8, -31.8, 63.6, 63.6, f ? 'visibility="hidden"' : ""));
  return `<svg viewBox="-50 -50 100 100" aria-hidden="true"><circle cx="4" cy="9" r="32" fill="#000" opacity=".28"/><circle cx="3" cy="6" r="31.5" fill="#000" opacity=".4"/>${F.join("")}<g class="live"></g></svg>`;
}
export function turnKnob(svg, t, from, color, type) {
  const a = -135 + 270 * t, step = 360 / FL, f = Math.floor((((a % step) + step) % step) / step * FR) % FR;
  svg.querySelectorAll("image").forEach((e, i) => e.setAttribute("visibility", i === f ? "visible" : "hidden"));
  const p = (k) => { const b = (-135 + 270 * k) * Math.PI / 180; return `${(43 * Math.sin(b)).toFixed(2)} ${(-43 * Math.cos(b)).toFixed(2)}`; };
  const arc = (t0, t1, col, w) => `<path d="M${p(t0)}A43 43 0 ${270 * (t1 - t0) > 180 ? 1 : 0} 1 ${p(t1)}" fill="none" stroke="${col}" stroke-width="${w}" stroke-linecap="round"/>`;
  svg.querySelector(".live").innerHTML = arc(0, 1, "#0b0b0d", 5) + (Math.abs(t - from) > .002 ? arc(Math.min(t, from), Math.max(t, from), color, 3.4) : "") + needle(0, 0, 30, t, kindOf(type) === "gold" ? "#fff7e0" : "#fdfdf8");
}

// ---- Sfondi: pedaliera, cavi e pannello ----
const blend = (x, w, m, f) => (x >= m ? f(x) : f(x + w) + (f(x) - f(x + w)) * x / m); // si ripete senza giunta
export function skins() {
  const root = document.documentElement.style, dark = hex("#4c4d54"), skin = hex("#35363b"), L = scratches(77, 1000, 300, 30);
  root.setProperty("--board", `url(${short(surface(1000, 300, 1, (x, y, o) => {
    put(o, [.004, .004, .005]); o.ro = .8;
    for (const [a, k] of [[0, 72], [86, 104], [204, 96]]) { const d = Math.min(y - a, a + k - y); if (d > 0) { const b = blend(x, 1000, 80, (q) => .6 * vn(q * .025, y * 2.2) + .4 * vn(q * .07, y * 4.4)), g = blend(x, 1000, 80, (q) => fbm(q * .018, y * .05)), sc = scratchAt(L, x, y), wear = ss(5, 1, d) * ss(.45, .7, g); o.h = 1.3 * round(d, 6) + .12 * b - .5 * sc; put(o, dark, .3 + .16 * b + .06 * g + .5 * wear + sc); o.m = .7; o.ro = .55; return; } }
  }))})`);
  root.setProperty("--skin", `url(${short(surface(360, 240, 1.5, (x, y, o) => {
    const at = (a, b) => { const q = { c: [0, 0, 0], h: 0 }; MAT.wrinkle(a * 1.5, b * 1.5, q, skin); return q; }, a = at(x, y); o.h = a.h * .34; put(o, a.c, .8); o.ro = .72;
    const e = Math.min(x < 40 ? x / 40 : 1, y < 30 ? y / 30 : 1); if (e < 1) { const b = at(x < 40 ? x + 360 : x, y < 30 ? y + 240 : y); o.h = (b.h + (a.h - b.h) * e) * .34; }
  }))})`);
  root.setProperty("--steel", `url(${short(surface(60, 300, 1.5, (x, y, o) => { MAT.brushed(x * 3, y, o, STEEL); const d = rr(x, y, 0, 0, 60, 300, 9); o.a = ss(0, 1, d); o.h = o.h * .5 + round(d, 6); put(o, dark, .8 + .5 * vn(y * 2, 3)); o.ro = .4; }))})`);
  // Il cavo fra due pedali, con gli spinotti.
  const plug = PARTS.plug(), d = "M14 40C24 40 14 62 32 62S40 40 50 40";
  root.setProperty("--cable", `url("data:image/svg+xml,${encodeURIComponent(`<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 64 80" width="64" height="80"><path d="${d}" transform="translate(3 7)" fill="none" stroke="#000" stroke-width="9" opacity=".45"/><path d="${d}" fill="none" stroke="#070708" stroke-width="8"/><path d="${d}" fill="none" stroke="#303036" stroke-width="4.6"/><path d="${d}" transform="translate(-.6 -1.4)" fill="none" stroke="#b4b4bd" stroke-opacity=".6" stroke-width="1.2"/><image href="${plug}" x="-1" y="30" width="24" height="20" preserveAspectRatio="none"/><g transform="translate(65 30) scale(-1 1)"><image href="${plug}" width="24" height="20" preserveAspectRatio="none"/></g></svg>`)}")`);
}
// Prepara tutti i disegni nei momenti liberi, così l'elenco dei pedali e un'altra catena si aprono subito.
export function warm(types) {
  const todo = [true, false].flatMap((mini) => types.map((t) => [t, mini])), step = () => { const t = todo.shift(); if (!t) return; bodyOf(t[0], 0, t[1]); requestIdleCallback(step, { timeout: 4000 }); };
  requestIdleCallback(step, { timeout: 4000 });
}
