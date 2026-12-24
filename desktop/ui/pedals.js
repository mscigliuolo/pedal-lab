// Disegni dei pedali: la forma dice a cosa servono. Solo numeri nel disegno, mai testo dell'utente.
export const COLORS = { gate: "#6c8cf0", nam: "#ffb547", ir: "#c98a55", eq: "#5fd39a", dly: "#4fb9d0", rvb: "#a983e6",
  comp: "#5aa9e6", sust: "#7fb8d8", wah: "#d4c24a", harm: "#e0709c", oct: "#d15f8c", whammy: "#e5566d", boost: "#e9dcc0", od: "#f0a03c", dist: "#e2603a", fuzz: "#b8508f",
  amp: "#e0b98a", cab: "#a88a68", chorus: "#4fc3c8", phaser: "#8fcf6a", flanger: "#5f9fe0", trem: "#e8c65a", vol: "#a7adb8" };

const led = (x, y, on) => `<circle cx="${x}" cy="${y}" r="3.2" fill="${on ? "#ff4a3d" : "#40201d"}"/>${on ? `<circle cx="${x}" cy="${y}" r="7" fill="#ff4a3d" opacity=".25"/>` : ""}`;
const foot = (x, y) => `<circle cx="${x}" cy="${y}" r="9" fill="#17171a"/><circle cx="${x}" cy="${y}" r="7" fill="#b9b9c2"/><circle cx="${x - 1.5}" cy="${y - 2}" r="4" fill="#e6e6ec"/>`;
const knob = (x, y, r, t) => {
  const a = (-135 + 270 * t) * Math.PI / 180;
  return `<circle cx="${x}" cy="${y}" r="${r}" fill="#1b1b1f" stroke="#000"/><line x1="${x}" y1="${y}" x2="${(x + Math.sin(a) * r * .8).toFixed(1)}" y2="${(y - Math.cos(a) * r * .8).toFixed(1)}" stroke="#fff" stroke-width="1.8" stroke-linecap="round"/>`;
};
const body = (x, y, w, h, c, r = 8) =>
  `<rect x="${x}" y="${y + 3}" width="${w}" height="${h}" rx="${r}" fill="#000" opacity=".45"/><rect x="${x}" y="${y}" width="${w}" height="${h}" rx="${r}" fill="${c}"/><rect x="${x + 1}" y="${y + 1}" width="${w - 2}" height="${h * .45}" rx="${r - 1}" fill="#fff" opacity=".1"/>`;
const screen = (x, y, w, h, inner) => `<rect x="${x}" y="${y}" width="${w}" height="${h}" rx="3" fill="#0a0b09" stroke="#000"/>${inner}`;
const num = (v, d = 0) => Number(v).toFixed(d).replace(".", ",");

// Pedale compatto: in alto le manopole, al centro una finestra che mostra cosa fa al suono, sotto l'interruttore.
const stomp = (c, on, knobs, picture) => body(24, 6, 72, 92, c)
  + knobs.map((t, i) => knob(60 + (i - (knobs.length - 1) / 2) * 20, 20, 7.5, t)).join("")
  + `<rect x="31" y="33" width="58" height="27" rx="3" fill="#0a0b09" stroke="#000"/><g opacity="${on ? 1 : .4}">${picture}</g>` + led(34, 72, on) + foot(60, 79);
// Curva dentro la finestra: f(t) da −1 a 1, con t da 0 a 1.
const curve = (f, color, w = 2) => {
  let d = "";
  for (let i = 0; i <= 54; i++) d += `${i ? "L" : "M"}${33 + i} ${(46.5 - 11 * Math.max(-1, Math.min(1, f(i / 54)))).toFixed(1)}`;
  return `<path d="${d}" fill="none" stroke="${color}" stroke-width="${w}" stroke-linejoin="round"/>`;
};
const sin = (t) => Math.sin(2 * Math.PI * t);
// Pedale a bilanciere visto di lato: la tavoletta si inclina con il valore.
const rocker = (c, on, t, extra) => `<ellipse cx="60" cy="92" rx="48" ry="4" fill="#000" opacity=".45"/><path d="M14 90 L106 90 L98 72 L22 72 Z" fill="#26262b" stroke="#000"/>`
  + `<g transform="rotate(${(-17 + 25 * t).toFixed(1)} 60 64)"><rect x="12" y="55" width="96" height="13" rx="5" fill="${c}" stroke="#0008"/>`
  + Array.from({ length: 11 }, (_, i) => `<rect x="${20 + i * 7.6}" y="51" width="4" height="6" rx="1" fill="#17171a"/>`).join("") + `</g>` + led(60, 81, on) + extra;
const cone = (x, y, r) => `<circle cx="${x}" cy="${y}" r="${r}" fill="#141210"/><circle cx="${x}" cy="${y}" r="${r * .84}" fill="none" stroke="#4a4038" stroke-width="1.6"/><circle cx="${x}" cy="${y}" r="${r * .35}" fill="#5a4e44"/>`;

const DRAW = {
  // Onda grande che entra e onda contenuta che esce, fra due limiti.
  comp: (v, on, c) => {
    const h = .95 - .55 * (-v.thresh / 60) * (1 - 1 / v.ratio);
    return stomp(c, on, [(v.thresh + 60) / 60, (v.ratio - 1) / 19, v.level / 100], curve((t) => (t < .45 ? .95 : h) * sin(t * 6), "#8fd0ff", 1.6)
      + `<path d="M58 ${(46.5 - 11 * h).toFixed(1)}H87M58 ${(46.5 + 11 * h).toFixed(1)}H87" stroke="#ff8a5c" stroke-dasharray="3 2"/>`);
  },
  // Una nota che dura: più sustain, più tardi si spegne.
  sust: (v, on, c) => stomp(c, on, [v.sustain / 100, v.tone / 100, v.level / 100],
    curve((t) => Math.exp(-t * (4.5 - 4.3 * v.sustain / 100)) * sin(t * 9), "#b9e6ff", 1.5)),
  wah: (v, on, c) => rocker(c, on, v.pos / 100, `<path d="M22 34 Q${(38 + v.pos * .34).toFixed(1)} ${(26 - v.q * .2).toFixed(1)} ${(60 + v.pos * .3).toFixed(1)} 34" fill="none" stroke="${c}" stroke-width="3" stroke-linecap="round" opacity="${on ? 1 : .4}"/>`),
  // Due voci parallele alla distanza scelta.
  harm: (v, on, c) => stomp(c, on, [(v.shift + 24) / 48, v.mix / 100, v.level / 100],
    [[0, "#fff"], [v.shift / 24 * 9, "#ff9cc4"]].map(([d, col]) => `<g fill="${col}" stroke="${col}"><ellipse cx="${d ? 68 : 50}" cy="${(48 - d).toFixed(1)}" rx="4" ry="3"/><path d="M${d ? 71.6 : 53.6} ${(48 - d).toFixed(1)}v-8" stroke-width="1.5"/></g>`).join("")),
  // Tre altezze: sotto, nota, sopra.
  oct: (v, on, c) => stomp(c, on, [v.sub / 100, v.up / 100, v.dry / 100],
    [[v.up, 37, "#ffd0e2"], [v.dry, 44.5, "#fff"], [v.sub, 52, "#ff7fb0"]].map(([a, y, col]) => `<rect x="36" y="${y}" width="${(4 + a * .44).toFixed(1)}" height="4.5" rx="2" fill="${col}"/>`).join("")),
  whammy: (v, on, c) => rocker(c, on, v.pos / 100, `<path d="M60 ${v.shift >= 0 ? 40 : 14} V${v.shift >= 0 ? 16 : 38}" stroke="${c}" stroke-width="4" stroke-linecap="round"/><path d="M52 ${v.shift >= 0 ? 23 : 31} L60 ${v.shift >= 0 ? 14 : 40} L68 ${v.shift >= 0 ? 23 : 31}" fill="none" stroke="${c}" stroke-width="4" stroke-linecap="round" stroke-linejoin="round"/>`),
  // La stessa onda, più alta.
  boost: (v, on, c) => stomp(c, on, [v.boost / 20], curve((t) => .3 * sin(t * 3), "#777", 1.4) + curve((t) => (.3 + .032 * v.boost) * sin(t * 3), "#fff3d0")),
  // Onda arrotondata in cima.
  od: (v, on, c) => stomp(c, on, [v.gain / 100, v.tone / 100, v.level / 100], curve((t) => .85 * Math.tanh((1 + v.gain / 30) * sin(t * 2.5)), "#ffc56e")),
  // Onda tagliata netta.
  dist: (v, on, c) => stomp(c, on, [v.gain / 100, v.tone / 100, v.level / 100], curve((t) => Math.max(-.8, Math.min(.8, (1.2 + v.gain / 12) * sin(t * 2.5))), "#ff7d55", 2.4)),
  // Onda storta e frastagliata.
  fuzz: (v, on, c) => stomp(c, on, [v.fuzz / 100, v.tone / 100, v.level / 100], curve((t) => { const s = sin(t * 2.5); return (s > 0 ? .9 : -.55) * (.75 + .25 * Math.sin(t * (60 + v.fuzz))); }, "#ff8fe0", 1.8)),
  // Combo: pannello con le manopole vere sopra la tela; il colore del pannello cambia con il modello.
  amp: (v, on, c) => body(8, 14, 104, 82, "#33291f", 7) + `<rect x="13" y="20" width="94" height="17" rx="2" fill="${["#d9d2c0", "#d8a860", "#c9643c", "#8d8d98"][v.model]}"/>`
    + ["gain", "bass", "mid", "treble", "presence", "master"].map((k, i) => knob(23 + i * 13, 28.5, 5, v[k] / 100)).join("") + led(101, 28, on)
    + `<rect x="13" y="42" width="94" height="49" rx="3" fill="#4a3d2c"/><g opacity=".75">${cone(60, 66, 21)}</g><path d="M13 50H107M13 58H107M13 66H107M13 74H107M13 82H107" stroke="${c}" stroke-width=".7" opacity=".45"/>`,
  // Cassa: tanti coni quanti ne ha il modello.
  cab: (v, on, c) => body(14, 8, 92, 90, "#2a2320", 6) + `<rect x="20" y="14" width="80" height="78" rx="3" fill="${c}" opacity="${on ? .5 : .28}"/>`
    + (v.model === 0 ? cone(60, 53, 30) : v.model === 1 ? cone(40, 53, 18.5) + cone(80, 53, 18.5) : [[41, 34], [79, 34], [41, 72], [79, 72]].map(([x, y]) => cone(x, y, 17.5)).join("")) + led(94, 19, on),
  // Due onde quasi uguali, leggermente sfasate.
  chorus: (v, on, c) => stomp(c, on, [v.rate / 10, v.depth / 100, v.mix / 100], curve((t) => .7 * sin(t * 2.5), "#fff", 1.6) + curve((t) => .7 * sin(t * 2.5 - .04 - v.depth * .0016), "#6ff0f0", 1.6)),
  // Avvallamenti che scorrono.
  phaser: (v, on, c) => stomp(c, on, [v.rate / 10, v.depth / 100, v.feedback / 100], curve((t) => .8 - 1.5 * [.2, .5, .8].reduce((a, x) => a + Math.exp(-(((t - x) * (16 + v.feedback * .2)) ** 2)), 0), "#c4f59d")),
  // Pettine fitto.
  flanger: (v, on, c) => stomp(c, on, [v.rate / 10, v.depth / 100, v.feedback / 100, v.mix / 100].slice(0, 3), curve((t) => -.75 + 1.5 * Math.abs(Math.cos(Math.PI * 7 * t ** 1.3)) ** (.4 + v.feedback / 60), "#a9d0ff", 1.6)),
  // Volume che pulsa.
  trem: (v, on, c) => stomp(c, on, [(v.rate - .5) / 14.5, v.depth / 100], curve((t) => (1 - v.depth / 100 * (.5 - .5 * Math.cos(4 * Math.PI * t))) * sin(t * 14), "#ffe58a", 1.3)),
  vol: (v, on, c) => rocker(c, on, (v.level + 40) / 52, `<path d="M34 40 L86 40 L86 18 Z" fill="#3a3a42"/><path d="M34 40 L${(34 + 52 * (v.level + 40) / 52).toFixed(1)} 40 L${(34 + 52 * (v.level + 40) / 52).toFixed(1)} ${(40 - 22 * (v.level + 40) / 52).toFixed(1)} Z" fill="${c}" opacity="${on ? 1 : .4}"/>`),
  // Pedale basso con la scala di luci: quanto più è alta la soglia, tante più luci.
  gate: (v, on, c) => {
    const lit = Math.round(((v.thresh + 90) / 90) * 7);
    let bars = "";
    for (let i = 0; i < 7; i++) bars += `<rect x="${24 + i * 10.6}" y="40" width="8" height="14" rx="1.5" fill="${on && i < lit ? (i > 5 ? "#ff5d52" : i > 3 ? "#ffc552" : "#5fd39a") : "#0d1220"}"/>`;
    return body(12, 30, 96, 62, c) + `<rect x="20" y="36" width="80" height="22" rx="3" fill="#0008"/>` + bars + led(24, 76, on) + foot(60, 75) + knob(94, 76, 7, (v.release - 5) / 495);
  },
  // Testata: maniglia, fila di manopole, griglia.
  nam: (v, on, c) => {
    let weave = "";
    for (let x = 14; x < 110; x += 6) weave += `<path d="M${x} 56 L${x + 6} 88 M${x + 6} 56 L${x} 88" stroke="#6b5a35" stroke-width=".8"/>`;
    return `<path d="M42 24 q18 -10 36 0" fill="none" stroke="#111" stroke-width="5" stroke-linecap="round"/>` + body(6, 24, 108, 70, "#26221d", 7)
      + `<rect x="11" y="30" width="98" height="20" rx="2" fill="${c}"/>` + knob(36, 40, 6.5, (v.in + 24) / 48) + knob(56, 40, 6.5, .6) + knob(76, 40, 6.5, (v.out + 24) / 48)
      + led(98, 40, on) + `<rect x="11" y="54" width="98" height="35" rx="2" fill="#15120d"/>${weave}<rect x="40" y="66" width="40" height="11" rx="2" fill="${on ? c : "#5a4a2a"}"/>`;
  },
  // Cassa con il cono e il microfono davanti.
  ir: (v, on, c) => body(16, 14, 88, 82, "#2a2320", 6) + `<rect x="22" y="20" width="76" height="70" rx="3" fill="${c}" opacity="${on ? .55 : .3}"/>`
    + `<circle cx="58" cy="55" r="30" fill="#141210"/><circle cx="58" cy="55" r="26" fill="none" stroke="#3b342e" stroke-width="3"/><circle cx="58" cy="55" r="18" fill="#26211d"/><circle cx="58" cy="55" r="9" fill="#4a4038"/><circle cx="55" cy="52" r="3" fill="#8a7c70"/>`
    + `<path d="M116 86 L88 66" stroke="#8d8d96" stroke-width="4" stroke-linecap="round"/><path d="M90 67 L78 59" stroke="#d6d6de" stroke-width="9" stroke-linecap="round"/>` + led(94, 26, on),
  // Pannello con i cursori verticali nella posizione vera.
  eq: (v, on, c) => {
    let s = "";
    ["b100", "b400", "b800", "b1600", "b3200", "level"].forEach((k, i) => {
      const x = 23 + i * 14.8 + (i === 5 ? 1 : 0), y = 55 - (v[k] / 12) * 20;
      s += `<rect x="${x - 1.2}" y="32" width="2.4" height="46" rx="1.2" fill="#000"/><rect x="${x - 5.5}" y="${(y - 3.5).toFixed(1)}" width="11" height="7" rx="1.5" fill="${i === 5 ? "#fff" : "#dff7ea"}" stroke="#0008"/>`;
    });
    return body(10, 16, 100, 80, c) + `<rect x="15" y="26" width="90" height="58" rx="3" fill="#0009"/><line x1="16" x2="104" y1="55" y2="55" stroke="#fff" opacity=".2" stroke-dasharray="2 3"/>` + s + led(20, 90, on);
  },
  // Pedale largo con lo schermo: gli echi che si allontanano.
  dly: (v, on, c) => {
    let dots = "", a = 1;
    const gap = 9 + (v.time / 2000) * 22;
    for (let x = 22, i = 0; x < 98 && i < 9 && a > .06; x += gap, i++) { dots += `<rect x="${x.toFixed(1)}" y="${(48 - 11 * a).toFixed(1)}" width="4" height="${(11 * a).toFixed(1)}" rx="1" fill="#8fe6f7" opacity="${on ? Math.max(a, .25) : .25}"/>`; a *= i ? v.feedback / 100 : Math.max(v.mix / 100, .15); }
    return body(6, 24, 108, 70, c) + screen(14, 30, 92, 23, dots) + `<text x="102" y="39" text-anchor="end" font-size="8" fill="#8fe6f7" opacity="${on ? 1 : .4}" font-family="Consolas,monospace">${num(v.time)}</text>`
      + led(20, 78, on) + foot(40, 76) + foot(80, 76) + knob(60, 66, 6, v.mix / 100) + led(100, 78, on);
  },
  // Pedale largo con lo schermo: la coda che sfuma.
  rvb: (v, on, c) => {
    const w = 14 + (v.decay / 10) * 72;
    const tail = `<path d="M18 50 L20 33 Q${(20 + w * .3).toFixed(1)} 47 ${(20 + w).toFixed(1)} 50 Z" fill="#c9aefc" opacity="${on ? .9 : .3}"/>`;
    return body(6, 24, 108, 70, c) + screen(14, 30, 92, 23, tail) + `<text x="102" y="39" text-anchor="end" font-size="8" fill="#c9aefc" opacity="${on ? 1 : .4}" font-family="Consolas,monospace">${num(v.decay, 1)}s</text>`
      + led(20, 78, on) + knob(44, 74, 9, v.decay / 10) + knob(68, 74, 9, v.mix / 100) + foot(94, 76);
  },
};

export function drawPedal(type, values, on) {
  return `<svg viewBox="0 0 120 104" aria-hidden="true" focusable="false">${DRAW[type](values, on, COLORS[type])}</svg>`;
}
