// Superfici dei pedali: ogni materiale è un rilievo calcolato punto per punto e illuminato da una luce radente.
// Le immagini si creano una volta sola, qui nell'app: nessun file da scaricare.
// ---- Rumore ----
const TB = new Float32Array(65536); { let s = 11; for (let i = 0; i < 65536; i++) { s = (s * 16807) % 2147483647; TB[i] = s / 2147483647; } }
const rn = (x, y) => TB[((y & 255) << 8) | (x & 255)], cl = (x, a = 0, b = 1) => (x < a ? a : x > b ? b : x), ss = (a, b, x) => { x = cl((x - a) / (b - a)); return x * x * (3 - 2 * x); };
const vn = (x, y) => { const xi = Math.floor(x), yi = Math.floor(y); let u = x - xi, v = y - yi; u = u * u * (3 - 2 * u); v = v * v * (3 - 2 * v); const a = rn(xi, yi), b = rn(xi + 1, yi), c = rn(xi, yi + 1), d = rn(xi + 1, yi + 1); return a + (b - a) * u + (c - a) * v + (a - b - c + d) * u * v; };
const fbm = (x, y) => .53 * vn(x, y) + .27 * vn(x * 2.1 + 9, y * 2.1) + .13 * vn(x * 4.3, y * 4.3 + 5) + .07 * vn(x * 8.7, y * 8.7);
let F1 = 0, F2 = 0, FI = 0;
const cells = (x, y) => { const xi = Math.floor(x), yi = Math.floor(y); F1 = F2 = 9; for (let j = -1; j < 2; j++) for (let i = -1; i < 2; i++) { const a = xi + i, b = yi + j, dx = a + rn(a, b) - x, dy = b + rn(a + 91, b + 37) - y, d = dx * dx + dy * dy; if (d < F1) { F2 = F1; F1 = d; FI = rn(a + 17, b + 5); } else if (d < F2) F2 = d; } F1 = Math.sqrt(F1); F2 = Math.sqrt(F2); };
const ga = (x, c, w) => { x = (x - c) / w; return Math.exp(-x * x); };
// Lo studio che si riflette nei metalli: una grande luce in alto, un taglio a destra, il buio all'orizzonte.
const env = (x, y, ro) => { let v = .16 + .16 * (1 - y); v += 1.7 * ss(-1, -.66, y) * (1 - ss(-.5, -.16, y)) * (1 - ss(.3, .95, Math.abs(x + .12))); v *= 1 - .62 * ga(y, .1, .13); v += .5 * ga(y, .56, .17); v += .8 * ga(x, .76, .1); return v + (.44 - .34 * y - .1 * x - v) * ro; };
const hex = (h) => [1, 3, 5].map((i) => (parseInt(h.slice(i, i + 2), 16) / 255) ** 2);
const rr = (x, y, x0, y0, w, h, r) => { const qx = Math.abs(x - x0 - w / 2) - w / 2 + r, qy = Math.abs(y - y0 - h / 2) - h / 2 + r; return r - Math.hypot(Math.max(qx, 0), Math.max(qy, 0)) - Math.min(Math.max(qx, qy), 0); }; // >0 dentro
const round = (d, R) => (d >= R ? R : d <= 0 ? 0 : Math.sqrt(R * R - (R - d) * (R - d))); // bordo arrotondato

/* Disegna una superficie. shade(x, y, o) descrive ogni punto: o.h altezza, o.c colore, o.m metallo, o.ro ruvidità,
   o.coat vernice lucida sopra (segue o.hc, la forma senza grana), o.a trasparenza. La luce arriva radente dall'alto a sinistra. */
function surface(w, h, S, shade, decal, shadow) {
  const W = Math.round(w * S), H = Math.round(h * S), N = W * H, A = new Float32Array(N), C = new Float32Array(N), P = new Float32Array(N * 7);
  const layer = (draw, bg) => { const c = document.createElement("canvas"); c.width = W; c.height = H; const g = c.getContext("2d", { willReadFrequently: true }); if (bg) { g.fillStyle = bg; g.fillRect(0, 0, W, H); } g.scale(S, S); draw(g, S); return g.getImageData(0, 0, W, H).data; };
  const D = decal && layer(decal), O = shadow && layer(shadow, "#fff"), o = { c: [0, 0, 0] };
  for (let j = 0, i = 0; j < H; j++) for (let k = 0; k < W; k++, i++) {
    o.h = o.hc = o.m = o.coat = 0; o.ro = .5; o.a = 1; o.sp = .25; o.d = D ? D[i * 4 + 3] / 255 : 0; o.dr = D ? D[i * 4] / 255 : 0;
    shade((k + .5) / S, (j + .5) / S, o); A[i] = o.h; C[i] = o.hc; const p = i * 7; P[p] = o.c[0]; P[p + 1] = o.c[1]; P[p + 2] = o.c[2]; P[p + 3] = o.m; P[p + 4] = o.ro; P[p + 5] = o.coat; P[p + 6] = o.a;
  }
  const cv = document.createElement("canvas"); cv.width = W; cv.height = H; const g = cv.getContext("2d"), im = g.createImageData(W, H), q = S / 2, LX = -.52, LY = -.62, LZ = .588, hl = Math.hypot(LX, LY, LZ + 1), HX = LX / hl, HY = LY / hl, HZ = (LZ + 1) / hl;
  for (let j = 0, i = 0; j < H; j++) for (let k = 0; k < W; k++, i++) {
    const p = i * 7, a = P[p + 6]; if (a <= 0) continue;
    const l = k ? i - 1 : i, r = k < W - 1 ? i + 1 : i, u = j ? i - W : i, d = j < H - 1 ? i + W : i;
    let nx = (A[l] - A[r]) * q, ny = (A[u] - A[d]) * q, nz = 1 / Math.sqrt(1 + nx * nx + ny * ny); nx *= nz; ny *= nz;
    const ao = O ? O[i * 4] / 255 : 1, m = P[p + 3], ro = P[p + 4], coat = P[p + 5], vx = (k / W - .5) * .55, vy = (j / H - .5) * .75;
    const df = Math.max(0, nx * LX + ny * LY + nz * LZ), nh = Math.max(0, nx * HX + ny * HY + nz * HZ), rim = Math.max(0, nx * .75 + ny * .3) * .22;
    const light = (.2 + .12 * -ny + df * 1.35 + rim) * (.35 + .65 * ao) * ao, sp = Math.pow(nh, 6 + 90 * (1 - ro)) * (1 - ro) * .55 * ao;
    const e = m > 0 ? env(2 * nz * nx + vx, 2 * nz * ny + vy, ro) * (.3 + .7 * ao) : 0; let add = sp;
    if (coat > 0) { let cx = (C[l] - C[r]) * q, cy = (C[u] - C[d]) * q; const cz = 1 / Math.sqrt(1 + cx * cx + cy * cy); cx *= cz; cy *= cz; const f = .085 + .6 * Math.pow(1 - cz, 2); add += coat * ao * (env(2 * cz * cx + vx * 1.5, 2 * cz * cy + vy * 1.5, .05) * f + Math.pow(Math.max(0, cx * HX + cy * HY + cz * HZ), 140) * .9); }
    for (let c = 0; c < 3; c++) im.data[i * 4 + c] = 255 * Math.sqrt(cl(P[p + c] * (light * (1 - m) + e * m * 1.25) + add * (m > 0 ? .25 + .75 * P[p + c] : 1)));
    im.data[i * 4 + 3] = 255 * a;
  }
  g.putImageData(im, 0, 0); return cv.toDataURL();
}
// Indirizzo breve per la stessa immagine: ridisegnare un pedale non fa rileggere centinaia di KB.
const short = (url) => { const raw = atob(url.slice(url.indexOf(",") + 1)), a = new Uint8Array(raw.length); for (let i = 0; i < a.length; i++) a[i] = raw.charCodeAt(i); return URL.createObjectURL(new Blob([a], { type: "image/png" })); };
// ---- Materiali: (x, y, o, colore) ----
const put = (o, c, k = 1) => { o.c[0] = c[0] * k; o.c[1] = c[1] * k; o.c[2] = c[2] * k; };
const STEEL = hex("#d5d6dc"), MAT = {
  // Vernice martellata: conche lucide una accanto all'altra.
  hammer(x, y, o, c) { const wx = x + 5 * vn(x * .12, y * .12), wy = y + 5 * vn(x * .12 + 40, y * .12); cells(wx * .17, wy * .17); const b = ss(0, .6, F2 - F1); o.h += .8 * b + .25 * vn(x * .35, y * .35); put(o, c, .62 + .5 * b); o.m = .42; o.ro = .3; o.coat = .5; o.hc += .7 * b; },
  // Vernice a scaglie metalliche sotto uno strato lucido.
  flake(x, y, o, c) { cells(x * .62, y * .62); const s = FI; put(o, c, .62 + .5 * s); if (s > .86) { o.c[0] += .5 * (s - .86) * 7; o.c[1] += .4 * (s - .86) * 7; o.c[2] += .2 * (s - .86) * 7; } o.h += .16 * s; o.m = .35; o.ro = .42; const peel = .55 * vn(x * .16, y * .16); o.hc += peel; o.coat = 1; },
  // Carbonio: trama 2x2, i fili si illuminano in direzioni opposte.
  carbon(x, y, o) { const s = 5.6, i = Math.floor(x / s), j = Math.floor(y / s), up = ((i + j) & 3) < 2, u = x / s - i, v = y / s - j, t = up ? u : v, n = up ? v : u; const f = .5 + .5 * Math.sin((up ? x : y) * 5.2); o.h += (up ? 1.15 : .85) * Math.sqrt(cl(1 - (2 * t - 1) ** 2 * .9)) + .05 * f; const b = (up ? .05 : .012) * (.75 + .5 * f) * (.7 + .5 * Math.sin(Math.PI * n)); put(o, [b, b * 1.02, b * 1.1]); o.m = .25; o.ro = .5; o.hc += .35 * vn(x * .05, y * .05); o.coat = 1.5; },
  // Alluminio anodizzato e spazzolato in orizzontale.
  brushed(x, y, o, c) { /* righe lunghe, dritte e fitte: se sono larghe sembra legno */ const b = .55 * vn(x * .012, y * 3.7) + .45 * vn(x * .03 + 7, y * 6.3); o.h += .24 * b; put(o, c, .78 + .42 * b); o.m = .88; o.ro = .36; },
  // Smalto liscio, con la leggera buccia d'arancia della vernice a spruzzo.
  satin(x, y, o, c) { o.h += .5 * vn(x * .28, y * .28) + .18 * vn(x * .9, y * .9); put(o, c, .82 + .2 * vn(x * .05, y * .05)); o.ro = .38; o.hc += .5 * vn(x * .2, y * .2); o.coat = .7; },
  // Lamiera mandorlata: rilievi a mandorla in direzioni alternate.
  plate(x, y, o, c) { const s = 17, i = Math.floor(x / s), j = Math.floor(y / s), u = x - (i + .5) * s, v = y - (j + .5) * s, k = (i + j) & 1 ? 1 : -1, a = (u + k * v) * .7071, b = (u - k * v) * .7071, e = cl(1 - (a / 8.4) ** 2 - (b / 2.9) ** 2); o.h += 2.4 * Math.sqrt(e) + .25 * vn(x * .9, y * .9); put(o, c, .6 + .5 * ss(0, .5, e) + .3 * fbm(x * .05, y * .05)); o.m = .9; o.ro = .3 + .25 * fbm(x * .1, y * .3); },
  // Smalto grinzoso.
  wrinkle(x, y, o, c) { const wx = x * .19 + 1.5 * vn(x * .1, y * .1), wy = y * .19 + 1.5 * vn(x * .1 + 30, y * .1 + 8), r = 1 - Math.abs(2 * vn(wx, wy) - 1), r2 = 1 - Math.abs(2 * vn(wx * 1.9 + 5, wy * 1.9) - 1), k = .65 * r * r + .35 * r2 * r2; o.h += 2.7 * k; put(o, c, .45 + .8 * k); o.ro = .46; },
  // Vinile da amplificatore: grana a ciottoli con pieghe profonde.
  tolex(x, y, o, c) { const wx = x + 4 * vn(x * .13, y * .13), wy = y + 4 * vn(x * .13 + 60, y * .13); cells(wx * .15, wy * .2); const b = ss(.02, .42, F2 - F1), l = vn(x * .045, y * .045); o.h += 2.5 * b + .7 * vn(x * .55, y * .55); put(o, c, (.22 + .95 * b) * (.8 + .4 * l)); o.ro = .5; },
  // Tela: fili sopra e sotto, uno ogni tanto più chiaro.
  cloth(x, y, o, c) { const s = 3.5, i = Math.floor(x / s), j = Math.floor(y / s), over = (i + j) & 1, u = x / s - i, v = y / s - j, t = over ? v : u, n = over ? u : v, id = over ? rn(3, j) : rn(i, 9), shine = (over ? j : i) % 7 === 0; o.h += 1.15 * Math.sqrt(cl(1 - (2 * t - 1) ** 2)) * (.55 + .45 * Math.sin(Math.PI * n)); put(o, c, (.55 + .4 * id) * (shine ? 1.7 : 1) * (.45 + .55 * Math.sin(Math.PI * n))); o.ro = shine ? .3 : .62; },
};
// Segni d'uso: graffi leggeri, sempre gli stessi per lo stesso pedale.
const scratches = (seed, w, h, n) => { let s = seed * 7919 + 3; const r = () => (s = (s * 16807) % 2147483647) / 2147483647; return Array.from({ length: n }, () => { const x = r() * w, y = r() * h, a = r() < .7 ? -.5 + r() * .7 : r() * 3, l = 8 + r() * r() * 70; return [x, y, x + Math.cos(a) * l, y + Math.sin(a) * l, .15 + r() * .6]; }); };
const scratchAt = (L, x, y) => { let m = 0; for (const [a, b, c, d, k] of L) { const vx = c - a, vy = d - b, t = cl(((x - a) * vx + (y - b) * vy) / (vx * vx + vy * vy)), q = Math.hypot(x - a - vx * t, y - b - vy * t); if (q < .9) m = Math.max(m, k * (1 - q / .9) * Math.sin(Math.PI * cl(t, .06, .94))); } return m; };

export { MAT, STEEL, cl, fbm, ga, hex, put, round, rr, scratchAt, scratches, short, ss, surface, vn };
