// Disegni dei pedali: la forma dice a cosa servono. Solo numeri nel disegno, mai testo dell'utente.
export const COLORS = { gate: "#6c8cf0", nam: "#ffb547", ir: "#c98a55", eq: "#5fd39a", dly: "#4fb9d0", rvb: "#a983e6" };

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

const DRAW = {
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
