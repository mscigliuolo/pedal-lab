// Interfaccia di Pedal Lab Desktop: Fila, Griglia, manopole e preset.
// Trasporto: dentro l'app usa le funzioni native di JUCE (WebView2); fuori (Piano 5) userà un WebSocket
// con gli stessi messaggi {id, fn, args} → {id, result} ed eventi {event, data}.
import { COLORS, drawKnob, drawPedal, modelOf, onSwitch, setCatalog, skins, turnKnob, updatePedal, warm } from "./pedals.js";
import { END_HELP, LINK_HELP, MANUAL, PEDAL_HELP, TOUR } from "./help.js";

// ---- Trasporto ----
async function makeTransport() {
  if (window.__JUCE__) {
    const juce = await import("./juce.js");
    const fns = {};
    const invoke = (fn, ...args) => (fns[fn] ??= juce.getNativeFunction(fn))(...args);
    const on = (handler) => window.__JUCE__.backend.addEventListener("pedallab", (m) => handler(m.event, m.data));
    const has = (fn) => window.__JUCE__.initialisationData.__juce__functions.includes(fn);
    return { invoke, on, has };
  }
  const ws = new WebSocket(`ws://${location.host}/ws`);
  const pending = new Map();
  let next = 1, listener = () => {};
  ws.onmessage = (e) => {
    const m = JSON.parse(e.data);
    if (m.event) listener(m.event, m.data);
    else if (pending.has(m.id)) { pending.get(m.id)(m.result); pending.delete(m.id); }
  };
  await new Promise((ok) => ws.addEventListener("open", ok, { once: true }));
  const invoke = (fn, ...args) => new Promise((ok) => { const id = next++; pending.set(id, ok); ws.send(JSON.stringify({ id, fn, args })); });
  return { invoke, on: (h) => (listener = h), has: () => false };
}

// ---- Attrezzi ----
const $ = (s, root = document) => root.querySelector(s);
const SVG = "http://www.w3.org/2000/svg";

// Crea un elemento. I figli sono testo o nodi: i nomi scritti dall'utente non diventano mai HTML.
function h(tag, props = {}, ...kids) {
  const [name, ...classes] = tag.split(".");
  const e = document.createElement(name);
  if (classes.length) e.className = classes.join(" ");
  for (const [k, v] of Object.entries(props)) {
    if (v === undefined || v === false || v === null) continue;
    if (k.startsWith("on")) e.addEventListener(k.slice(2), v);
    else if (k === "art") typeof v === "string" ? e.insertAdjacentHTML("afterbegin", v) : e.prepend(v); // solo disegni di pedals.js
    else if (k === "value") e.value = v;
    else e.setAttribute(k, v === true ? "" : v);
  }
  e.append(...kids.flat(Infinity).filter((x) => x !== null && x !== undefined && x !== false));
  return e;
}

const decimals = (step) => (step < 1 ? 1 : 0);
const fmt = (v, step, unit) => `${Number(v).toFixed(decimals(step)).replace(".", ",").replace("-", "−")} ${unit}`;
const parse = (s) => parseFloat(String(s).replace("−", "-").replace(",", "."));
const same = (a, b) => String(a) === String(b);

function toast(kind, text) {
  const t = h("div.toast." + kind, {}, text);
  $("#toasts").append(t);
  setTimeout(() => t.remove(), kind === "err" ? 7000 : 3500);
}

// ---- Stato ----
let api, catalog, state;
let selected = null;   // {block} | {link:[da,a]} | {end:"in"|"out"} | null
let linking = null;    // da dove parte il collegamento in corso
let shown = null;      // ultimo pedale scelto portato in vista
let dragged = false;   // il clic che segue un trascinamento va ignorato
const holding = new Set(); // controlli che l'utente sta muovendo

const typeOf = (b) => catalog.types.find((t) => t.key === b.type);
const block = (id) => state.blocks.find((b) => same(b.id, id));
const isGrid = () => state.mode === "grid";
const label = (id) => {
  if (id === "in") return "Ingresso";
  if (id === "out") return "Uscita";
  const b = block(id), n = state.blocks.filter((x) => x.type === b.type).sort((x, y) => x.col - y.col || x.row - y.row);
  return typeOf(b).name + (n.length > 1 ? ` ${n.indexOf(b) + 1}` : "");
};

async function call(fn, ...args) {
  const r = await api.invoke(fn, ...args);
  if (r && !r.ok && !r.cancelled && !r.confirm) toast("err", r.error || "Operazione non riuscita");
  return r ?? {};
}

async function refresh() {
  state = await api.invoke("getState");
  if (selected?.block && !block(selected.block)) selected = null;
  if (selected?.link && !state.links.some((l) => same(l.from, selected.link[0]) && same(l.to, selected.link[1]))) selected = null;
  if (linking && linking !== "in" && !block(linking)) linking = null;
  if (!selected && state.blocks.length) selected = { block: [...state.blocks].sort((a, b) => a.col - b.col || a.row - b.row)[0].id };
  render();
}

async function change(fn, ...args) {
  const r = await call(fn, ...args);
  await refresh();
  return r;
}

// Un invio per fotogramma: trascinando una manopola non si accodano centinaia di messaggi.
const queue = new Map();
function send(key, fn, ...args) {
  if (!queue.size) requestAnimationFrame(() => { for (const [f, ...a] of queue.values()) call(f, ...a); queue.clear(); });
  queue.set(key, [fn, ...args]);
  if (!state.modified) { state.modified = true; renderHeader(); }
}

function setValue(b, id, v) {
  b.values[id] = v;
  send(`${b.id}.${id}`, "setParam", b.id, id, v);
  redrawPedal(b);
}
function setOn(b, on) {
  b.on = on;
  send(`${b.id}.on`, "setParam", b.id, "on", on);
  render();
}

// ---- Disegno ----
function render() {
  const key = document.activeElement?.dataset?.k;
  const scroll = $("#stage").scrollLeft;
  renderHeader();
  renderNotices();
  $("#stage").replaceChildren(isGrid() ? gridView() : rowView());
  $("#stage").scrollLeft = scroll;
  const used = new Set(state.blocks.map(artKey));
  for (const k of arts.keys()) if (!used.has(k)) arts.delete(k);
  if (selected?.block && !same(selected.block, shown)) $(`.pedal[data-id="${selected.block}"]`)?.scrollIntoView({ block: "nearest", inline: "nearest" });
  shown = selected?.block;
  if (isGrid()) drawWires();
  renderPanel();
  if (key) document.querySelector(`[data-k="${CSS.escape(key)}"]`)?.focus({ preventScroll: true });
}

function slotLabel(n) { return Math.ceil(n / 4) + "ABCD"[(n - 1) % 4]; }

function renderHeader() {
  const s = state.source;
  $("#preset-where").textContent = (s.kind === "slot" ? `Spazio ${slotLabel(s.index)}` : s.kind === "factory" ? "Catena pronta" : s.kind === "file" ? "Da file" : "Non salvata")
    + (state.modified ? ", modificata" : "");
  $("#preset-name").textContent = state.name;
  $("#btn-undo").disabled = !state.canUndo;
  $("#mode-row").setAttribute("aria-pressed", !isGrid());
  $("#mode-grid").setAttribute("aria-pressed", isGrid());
}

function renderNotices() {
  const out = [];
  const add = (text, err) => out.push(h("div.note" + (err ? ".err" : ""), {}, text));
  if (linking) out.push(h("div.note", {}, `Scegli dove mandare il segnale di ${label(linking)}. `, h("button", { onclick: () => { linking = null; render(); } }, "Lascia stare")));
  if (!tourSeen()) out.push(h("div.note", {}, "È la prima volta? In un minuto vedi come funziona. ", h("button.main", { onclick: tour }, "Inizia il giro"), " ", h("button", { onclick: () => { markTour(); renderNotices(); } }, "No, grazie")));
  if (!state.sounding) add("Nessun percorso arriva all'uscita: non si sente niente. Collega l'ultimo pedale all'uscita.", true);
  const loose = state.blocks.filter((b) => !b.connected);
  if (state.sounding && loose.length) add(`${loose.map((b) => label(b.id)).join(", ")}: ${loose.length > 1 ? "non sono collegati e non si sentono" : "non è collegato e non si sente"}.`);
  for (const b of state.blocks) {
    if (b.missing) add(`${label(b.id)}: non trovo il file ${b.fileName}. Il pedale lascia passare il segnale.`, true);
    else if (b.message) add(`${label(b.id)}: ${b.message}`, true);
    if (b.loaded && b.warning) add(`${label(b.id)}: ${b.warning}`);
    if (b.summed) add(`${label(b.id)} viene dopo un riverbero o un chorus: le catture sono mono, quindi qui il suono perde la larghezza stereo.`);
  }
  $("#notices").replaceChildren(...out);
}

function subtitle(b) {
  if (!typeOf(b).file) return b.on ? "" : "spento";
  if (b.missing || b.message) return "file da controllare";
  return b.loaded ? b.fileName : "scegli un suono";
}

// Il disegno di un pedale resta lo stesso elemento finché non cambia aspetto: spostandolo non sfarfalla.
let arts = new Map();
const artKey = (b) => `${b.id}.${b.type}.${modelOf(b.type, b.values)}.${isGrid()}`;
function art(b) {
  const key = artKey(b);
  let e = arts.get(key);
  if (e) updatePedal(e, b.type, b.values, b.on, isGrid());
  else {
    const t = document.createElement("template");
    t.innerHTML = drawPedal(b.type, b.values, b.on, isGrid());
    arts.set(key, e = t.content.firstChild);
  }
  return e;
}
const overSwitch = (ev, b) => { // clic sull'interruttore disegnato (nella Griglia è troppo piccolo)
  if (isGrid() || linking || !ev.detail) return false;
  const r = arts.get(artKey(b)).getBoundingClientRect(); // il primo clic ha già ridisegnato la fila: il pulsante può essere quello vecchio
  return onSwitch(b.type, (ev.clientX - r.left) / r.width, (ev.clientY - r.top) / r.height);
};

function pedal(b) {
  const sub = subtitle(b), todo = typeOf(b).file && !b.loaded;
  const e = h(`button.pedal${b.on ? "" : ".off"}${b.connected ? "" : ".loose"}`, {
    "data-k": `b${b.id}`, "data-id": b.id, title: typeOf(b).hint,
    "aria-pressed": same(selected?.block, b.id), "aria-label": `${label(b.id)}${b.on ? "" : ", spento"}${sub ? `, ${sub}` : ""}`,
    art: art(b),
    onclick: (ev) => { if (dragged) return; if (overSwitch(ev, b)) { selected = { block: b.id }; setOn(b, !b.on); } else pick(b.id); },
    ondblclick: (ev) => { if (!overSwitch(ev, b)) setOn(b, !b.on); },
    onpointerdown: (ev) => startDrag(ev, b),
  }, h("span.nm", {}, label(b.id)));
  if (!isGrid()) e.append(h("span.sub" + (todo ? ".todo" : ""), {}, sub || "\u00a0"));
  else {
    if (todo || b.summed) e.append(h("span.flag", { title: todo ? sub : "Stereo sommato a mono" }, "!"));
    e.append(h("span.port", { title: "Trascina per collegare", onpointerdown: (ev) => startLink(ev, b.id) }));
  }
  return e;
}

function redrawPedal(b) {
  const svg = $(`.pedal[data-id="${b.id}"] svg`);
  if (svg && arts.get(artKey(b)) === svg) updatePedal(svg, b.type, b.values, b.on, isGrid());
  else if (svg) svg.replaceWith(art(b)); // cambiato modello
}

function jack(end) {
  const gain = end === "in" ? state.in_gain : state.out_gain;
  return h("button.jack", { "data-k": end, "data-id": end, "aria-pressed": selected?.end === end, title: end === "in" ? "Volume di ingresso" : "Volume di uscita",
    onclick: () => { if (!dragged) pick(end); }, onpointerdown: end === "in" && isGrid() ? (ev) => startLink(ev, "in") : undefined },
    end === "in" ? "IN" : "OUT", h("span", {}, Number(gain).toFixed(1).replace(".", ",").replace("-", "−")));
}

function pick(id) {
  if (linking) {
    const from = linking;
    linking = null;
    if (same(from, id)) return render();
    selected = id === "out" || id === "in" ? { end: id } : { block: id };
    return change("connect", from, id);
  }
  selected = id === "in" || id === "out" ? { end: id } : { block: id };
  render();
}

// ---- Fila ----
function rowView() {
  const blocks = [...state.blocks].sort((a, b) => a.col - b.col);
  const full = blocks.length >= catalog.cols;
  const plus = (i) => h("button.add", { "data-k": `add${i}`, "data-at": i, disabled: full, title: full ? "La Fila è piena" : "Aggiungi un pedale qui", "aria-label": `Aggiungi un pedale in posizione ${i + 1}`, onclick: () => addPedal(0, i) }, h("i", {}, "+"));
  return h("div.row", {}, jack("in"), plus(0), blocks.flatMap((b, i) => [pedal(b), plus(i + 1)]), jack("out"));
}

// ---- Griglia ----
function gridView() {
  const g = h("div.grid" + (linking ? ".linking" : ""), {});
  const wires = document.createElementNS(SVG, "svg");
  wires.setAttribute("aria-hidden", "true");
  g.append(wires);
  const inJack = jack("in"), outJack = jack("out");
  inJack.style.gridColumn = 1;
  outJack.style.gridColumn = catalog.cols + 2;
  g.append(inJack);
  for (let r = 0; r < catalog.rows; r++)
    for (let c = 0; c < catalog.cols; c++) {
      const b = state.blocks.find((x) => x.row === r && x.col === c);
      const e = b ? pedal(b) : h("button.cell", { "data-k": `c${r}.${c}`, "data-row": r, "data-col": c, title: "Aggiungi un pedale qui", "aria-label": `Casella libera, riga ${r + 1}, colonna ${c + 1}: aggiungi un pedale`,
        onclick: () => { if (linking) { linking = null; render(); } else if (!dragged) addPedal(r, c); } }, h("i"));
      e.style.gridArea = `${r + 1} / ${c + 2}`;
      g.append(e);
    }
  g.append(outJack);
  return g;
}

function anchor(id, right) {
  const g = $(".grid").getBoundingClientRect(), box = $(`.grid [data-id="${id}"]`), r = ($("svg", box) ?? box).getBoundingClientRect(); // la linea arriva al disegno del pedale
  return { x: (right ? r.right - 1 : r.left + 1) - g.left, y: r.top + r.height / 2 - g.top };
}
const curve = (a, b) => { const d = Math.max(10, (b.x - a.x) / 2); return `M${a.x} ${a.y} C${a.x + d} ${a.y} ${b.x - d} ${b.y} ${b.x} ${b.y}`; };

function wirePath(cls, d) {
  const p = document.createElementNS(SVG, "path");
  p.setAttribute("class", cls);
  p.setAttribute("d", d);
  return p;
}

function wireEnds(l) {
  let a, b;
  if (l.from !== "in") a = anchor(l.from, true);
  if (l.to !== "out") b = anchor(l.to, false);
  // Ingresso e uscita sono alti quanto la griglia: la linea resta dritta sulla riga del pedale.
  a ??= { x: anchor("in", true).x, y: b?.y ?? 26 };
  b ??= { x: anchor("out", false).x, y: a.y };
  return [a, b];
}

function drawWires() {
  const svg = $(".grid>svg");
  if (!svg) return;
  svg.replaceChildren();
  const alive = (id) => id === "in" || id === "out" || block(id).connected;
  for (const l of state.links) {
    const [a, b] = wireEnds(l);
    const d = curve(a, b), sel = selected?.link && same(selected.link[0], l.from) && same(selected.link[1], l.to);
    const hit = wirePath("hit", d);
    hit.addEventListener("click", () => { selected = { link: [l.from, l.to] }; render(); });
    svg.append(hit, wirePath(`wire${alive(l.from) && alive(l.to) ? "" : " dead"}${sel ? " sel" : ""}`, d));
  }
}

// ---- Trascinamento (mouse e penna; con il dito ci sono i comandi nel pannello) ----
function track(ev, onMove, onDrop) {
  if (ev.button !== 0 || ev.pointerType === "touch") return;
  const x0 = ev.clientX, y0 = ev.clientY;
  let active = false, target = null;
  const move = (e) => {
    if (!active && Math.hypot(e.clientX - x0, e.clientY - y0) < 6) return;
    active = dragged = true;
    target?.classList.remove("drop");
    // Le linee coprono le caselle: si guarda anche sotto.
    target = onMove(e, document.elementsFromPoint(e.clientX, e.clientY).map((x) => x.closest(".cell,.pedal,.jack")).find(Boolean));
    target?.classList.add("drop");
  };
  const end = (e) => {
    removeEventListener("pointermove", move);
    removeEventListener("pointerup", end);
    removeEventListener("pointercancel", end);
    if (!active) return;
    setTimeout(() => (dragged = false));
    onDrop(e.type === "pointerup" ? target : null);
  };
  addEventListener("pointermove", move);
  addEventListener("pointerup", end);
  addEventListener("pointercancel", end);
}

function startDrag(ev, b) {
  if (linking) return;
  const el = ev.currentTarget;
  track(ev, (_, over) => {
    el.classList.add("dragging");
    return isGrid() ? over?.closest(".cell") : nearestGap(_.clientX);
  }, (target) => {
    el.classList.remove("dragging");
    if (!target) return render();
    selected = { block: b.id };
    if (isGrid()) return change("moveBlock", b.id, Number(target.dataset.row), Number(target.dataset.col));
    const at = Number(target.dataset.at);
    change("moveBlock", b.id, 0, at > b.col ? at - 1 : at);
  });
}

function nearestGap(x) {
  let best = null, d = Infinity;
  for (const g of document.querySelectorAll(".row .add")) {
    const r = g.getBoundingClientRect(), k = Math.abs(r.left + r.width / 2 - x);
    if (k < d) [best, d] = [g, k];
  }
  return best;
}

function startLink(ev, from) {
  ev.stopPropagation();
  let line;
  track(ev, (e, over) => {
    const g = $(".grid").getBoundingClientRect(), to = { x: e.clientX - g.left, y: e.clientY - g.top };
    const a = from === "in" ? { x: anchor("in", true).x, y: to.y } : anchor(from, true);
    if (!line) $(".grid>svg").append(line = wirePath("wire new", ""));
    line.setAttribute("d", curve(a, to));
    const t = over?.closest(".pedal,.jack");
    return t && !same(t.dataset.id, from) ? t : null;
  }, (target) => {
    if (!target) return render();
    selected = { link: [from, target.dataset.id] };
    change("connect", from, target.dataset.id === "out" || target.dataset.id === "in" ? target.dataset.id : Number(target.dataset.id));
  });
}

// ---- Pannello ----
function renderPanel() {
  const p = $("#panel");
  if (selected?.end) return p.replaceChildren(...endPanel(selected.end));
  if (selected?.link) return p.replaceChildren(...linkPanel(...selected.link));
  if (selected?.block) return p.replaceChildren(...blockPanel(block(selected.block)));
  p.replaceChildren(h("p.hint", {}, "La catena è vuota: tocca un + per aggiungere il primo pedale."));
}

function head(title, color, ...buttons) {
  const e = h("div.head", {}, h("h2", {}, title), ...buttons);
  if (color) e.style.setProperty("--c", color);
  return e;
}

function endPanel(end) {
  const isIn = end === "in", key = isIn ? "in_gain" : "out_gain";
  const c = { id: "gain", label: "Volume", min: isIn ? -24 : -40, max: isIn ? 24 : 12, def: 0, step: 0.1, unit: "dB" };
  return [
    head(isIn ? "Ingresso" : "Uscita", null, infoButton(isIn ? "l'ingresso" : "l'uscita", () => showHelp(END_HELP[end])), isGrid() && isIn && h("button", { onclick: () => { linking = "in"; render(); } }, "Collega a…")),
    h("p.hint", {}, isIn ? "Quanto forte entra la chitarra. Alzalo finché la barra IN si muove bene senza arrivare in fondo." : "Il volume finale. Se la barra OUT arriva in fondo, abbassalo."),
    h("div.knobs", {}, knob(c, state[key], (v) => { state[key] = v; send(end, "setGain", end, v); $(`.jack[data-id=${end}] span`).textContent = v.toFixed(1).replace(".", ",").replace("-", "−"); }, `${end}.gain`)),
    isGrid() ? linkList(end) : null,
  ].filter(Boolean);
}

function blockPanel(b) {
  const t = typeOf(b), grid = isGrid();
  const go = (dr, dc, text, name) => {
    const row = b.row + dr, col = b.col + dc;
    const can = grid ? row >= 0 && row < catalog.rows && col >= 0 && col < catalog.cols && !state.blocks.some((x) => x.row === row && x.col === col)
                     : col >= 0 && col < state.blocks.length;
    return h("button", { "data-k": `mv${text}`, disabled: !can, title: name, "aria-label": name, onclick: () => change("moveBlock", b.id, row, col) }, text);
  };
  const full = state.blocks.length >= (grid ? catalog.maxBlocks : catalog.cols) || state.blocks.filter((x) => x.type === b.type).length >= t.max;
  const title = head(label(b.id), COLORS[b.type],
    infoButton(t.name, () => pedalHelp(t)),
    h("button" + (b.on ? ".main" : ""), { "data-k": "on", role: "switch", "aria-checked": b.on, onclick: () => setOn(b, !b.on) }, b.on ? "Acceso" : "Spento"),
    h("span.gap"),
    go(0, -1, "←", "Sposta a sinistra"), grid && go(-1, 0, "↑", "Sposta in alto"), grid && go(1, 0, "↓", "Sposta in basso"), go(0, 1, "→", "Sposta a destra"),
    grid && h("button", { "data-k": "link", onclick: () => { linking = b.id; render(); } }, "Collega a…"),
    grid && h("button", { "data-k": "room", title: "Sposta a destra questa colonna e le successive", onclick: () => change("makeRoom", b.col) }, "Fai spazio"),
    h("button", { "data-k": "dup", disabled: full, onclick: async () => { const r = await call("duplicateBlock", b.id); if (r.ok) selected = { block: r.id }; refresh(); } }, "Duplica"),
    h("button.danger", { "data-k": "del", onclick: () => change("removeBlock", b.id) }, "Elimina"));

  const controls = t.controls.map((c) => (c.options.length ? choice : b.type === "eq" ? slider : knob)(c, b.values[c.id], (v) => setValue(b, c.id, v), `${b.id}.${c.id}`, COLORS[b.type], b.type));
  const eq = h("div.knobs" + (b.type === "eq" ? ".eq" : ""), {}, controls);
  return [
    title,
    h("p.hint", {}, t.hint),
    t.file && h("div.file", {},
      h("button" + (b.loaded ? "" : ".main"), { "data-k": "file", onclick: () => chooseFile(b) }, b.loaded ? "Cambia suono" : "Scegli un suono"),
      h("span.lcd", { title: b.file }, b.fileName || (b.type === "nam" ? "nessuna cattura .nam" : "nessun file IR (.wav)"))),
    eq,
    grid && linkList(b.id),
  ].filter(Boolean);
}

async function chooseFile(b) {
  const r = await call("chooseAndLoad", b.id);
  if (r.ok) toast("ok", r.message);
  refresh();
}

// Volume e scollegamento di ogni linea, raggiungibili anche senza toccare il disegno.
function linkRow(l, text) {
  const out = h("output", {}, l.gain <= -60 ? "muto" : fmt(l.gain, 0.1, "dB"));
  const num = (e) => (e === "in" || e === "out" ? e : Number(e));
  return h("li", {}, h("span", {}, text),
    h("input", { type: "range", min: -60, max: 12, step: 0.5, value: l.gain, "data-k": `g${l.from}-${l.to}`, "aria-label": `Volume ${text}`,
      oninput: (e) => { l.gain = Number(e.target.value); out.textContent = l.gain <= -60 ? "muto" : fmt(l.gain, 0.1, "dB"); send(`l${l.from}-${l.to}`, "setLinkGain", num(l.from), num(l.to), l.gain); },
      ondblclick: (e) => { e.target.value = 0; e.target.dispatchEvent(new Event("input")); } }),
    out, h("button", { "data-k": `x${l.from}-${l.to}`, onclick: () => change("disconnect", num(l.from), num(l.to)) }, "Scollega"));
}
function linkList(id) {
  const rows = [...state.links.filter((l) => same(l.to, id)).map((l) => linkRow(l, `riceve da ${label(l.from)}`)),
                ...state.links.filter((l) => same(l.from, id)).map((l) => linkRow(l, `manda a ${label(l.to)}`))];
  return h("ul.links", {}, rows.length ? rows : h("li", {}, "Nessun collegamento."));
}
function linkPanel(from, to) {
  const l = state.links.find((x) => same(x.from, from) && same(x.to, to));
  return [head(`${label(l.from)} → ${label(l.to)}`, null, infoButton("le linee", () => showHelp(LINK_HELP))), h("p.hint", {}, "Quanto segnale passa da questa linea. Con due percorsi uguali, −6 dB ciascuno mantiene lo stesso volume."),
    h("ul.links", {}, linkRow(l, "Volume"))];
}

// Valore scritto a mano, comune a manopole e cursori.
function valueBox(c, get, set) {
  const box = h("input.val", { type: "text", inputmode: "decimal", "aria-label": `${c.label}, valore in ${c.unit}`, value: fmt(get(), c.step, c.unit),
    onfocus: () => box.select(),
    onkeydown: (e) => { if (e.key === "Enter") box.blur(); if (e.key === "Escape") { box.value = fmt(get(), c.step, c.unit); box.blur(); } },
    onchange: () => { const v = parse(box.value); if (Number.isFinite(v)) set(v); box.value = fmt(get(), c.step, c.unit); } });
  return box;
}
const fit = (c, v) => Number(Math.min(c.max, Math.max(c.min, Math.round(v / c.step) * c.step)).toFixed(3));

function control(c, value, onSet, key, paint, dial) {
  let v = value;
  const box = valueBox(c, () => v, (x) => set(x));
  const show = () => { paint(v); box.value = fmt(v, c.step, c.unit); };
  const set = (x) => { v = fit(c, x); show(); onSet(v); };
  dial.dataset.k = key;
  dial.addEventListener("dblclick", () => set(c.def));
  dial.update = (x) => { if (!holding.has(key)) { v = x; show(); } };
  dial.dataset.live = key;
  show();
  return { set, get: () => v, el: h("div.ctl", {}, h("span.lb", {}, c.label), dial, box) };
}

function knob(c, value, onSet, key, color = "#ffb547", type = "") {
  const dial = h("div.knob", { role: "slider", tabindex: 0, "aria-label": c.label, "aria-valuemin": c.min, "aria-valuemax": c.max, title: "Trascina su o giù, doppio clic per il valore di partenza" });
  dial.innerHTML = drawKnob(type);
  const ctl = control(c, value, onSet, key, (v) => {
    const from = c.min < 0 && c.max > 0 ? -c.min / (c.max - c.min) : 0; // i valori ± partono dallo zero
    turnKnob(dial.firstChild, (v - c.min) / (c.max - c.min), from, color, type);
    dial.setAttribute("aria-valuenow", v);
    dial.setAttribute("aria-valuetext", fmt(v, c.step, c.unit));
  }, dial);
  const span = c.max - c.min;
  dial.addEventListener("pointerdown", (e) => {
    if (e.button !== 0) return;
    dial.setPointerCapture(e.pointerId);
    holding.add(key);
    let y = e.clientY, pos = ctl.get();
    const move = (m) => { pos = Math.min(c.max, Math.max(c.min, pos + ((y - m.clientY) / (m.shiftKey ? 1400 : 180)) * span)); y = m.clientY; ctl.set(pos); };
    const end = () => { holding.delete(key); dial.removeEventListener("pointermove", move); };
    dial.addEventListener("pointermove", move);
    dial.addEventListener("lostpointercapture", end, { once: true });
  });
  dial.addEventListener("wheel", (e) => { e.preventDefault(); ctl.set(ctl.get() - Math.sign(e.deltaY) * Math.max(c.step, span / 100)); }, { passive: false });
  dial.addEventListener("keydown", (e) => {
    const big = span / 10, small = Math.max(c.step, span / 100);
    const d = { ArrowUp: small, ArrowRight: small, ArrowDown: -small, ArrowLeft: -small, PageUp: big, PageDown: -big }[e.key];
    if (e.altKey || (d === undefined && e.key !== "Home" && e.key !== "End")) return;
    e.preventDefault();
    ctl.set(e.key === "Home" ? c.min : e.key === "End" ? c.max : ctl.get() + d);
  });
  return ctl.el;
}

function slider(c, value, onSet, key, color) {
  const dial = h("input", { type: "range", min: c.min, max: c.max, step: c.step, "aria-label": c.label, title: "Doppio clic per tornare a zero" });
  dial.style.setProperty("--c", color);
  const ctl = control(c, value, onSet, key, (v) => { dial.value = v; }, dial);
  dial.addEventListener("input", () => ctl.set(Number(dial.value)));
  dial.addEventListener("pointerdown", () => holding.add(key));
  for (const e of ["pointerup", "pointercancel", "blur"]) dial.addEventListener(e, () => holding.delete(key));
  return ctl.el;
}

// Scelta del modello.
function choice(c, value, onSet, key) {
  const box = h("select", { "data-k": key, "data-live": key, "aria-label": c.label, onchange: () => onSet(Number(box.value)) }, c.options.map((o, i) => h("option", { value: i }, o)));
  box.update = (x) => { box.value = Math.round(x); };
  box.update(value);
  return h("div.ctl.choice", {}, h("span.lb", {}, c.label), box);
}

// ---- Finestre ----
function openDialog(cls, build) {
  return new Promise((resolve) => {
    let result;
    const d = h("dialog" + cls, { onclose: () => { d.remove(); resolve(result); }, onclick: (e) => { if (e.target === d) d.close(); } });
    const close = (r) => { result = r; d.close(); };
    d.append(h("div", {}, build(close)));
    document.body.append(d);
    d.showModal();
  });
}

const ask = (title, text, buttons) => openDialog(".small", (close) => [h("h2", {}, title), h("p", {}, text),
  h("div.actions", {}, h("button", { onclick: () => close() }, "Lascia stare"), buttons.map(([value, label, cls = ""]) => h("button" + cls, { onclick: () => close(value) }, label)))]);

const askName = (title, value) => openDialog(".small", (close) => {
  const input = h("input", { type: "text", maxlength: 60, value, autofocus: true, "aria-label": "Nome" });
  const go = () => { if (input.value.trim()) close(input.value.trim()); };
  input.addEventListener("keydown", (e) => { if (e.key === "Enter") go(); });
  setTimeout(() => input.select());
  return [h("h2", {}, title), input, h("div.actions", {}, h("button", { onclick: () => close() }, "Lascia stare"), h("button.main", { onclick: go }, "Conferma"))];
});

// I pedali per gruppo, nell'ordine in cui di solito si mettono nella catena.
function families() {
  const groups = new Map();
  for (const t of catalog.types) groups.set(t.family, [...(groups.get(t.family) ?? []), t]);
  return [...groups];
}

async function addPedal(row, col) {
  const type = await openDialog("", (close) => [h("h2", {}, "Aggiungi un pedale"), families().map(([family, types]) => [h("h3", {}, family), h("div.types", {}, types.map((t) => {
    const values = Object.fromEntries(t.controls.map((c) => [c.id, c.def]));
    const full = state.blocks.filter((b) => b.type === t.key).length >= t.max;
    return h("div.type", {}, h("button", { disabled: full, art: drawPedal(t.key, values, true, true), onclick: () => close(t.key) }, h("b", {}, t.name),
      h("span", {}, full ? `Ne puoi usare al massimo ${t.max}.` : t.hint)), infoButton(t.name, () => pedalHelp(t)));
  }))]), h("div.actions", {}, h("button", { onclick: () => close() }, "Chiudi"))]);
  if (!type) return;
  const r = await call("addBlock", type, row, col);
  if (r.ok) selected = { block: r.id };
  refresh();
}

// ---- Aiuto: tasto "i", istruzioni e giro guidato (testi in help.js) ----
const infoButton = (what, open) => h("button.info", { "data-k": "info", title: "A cosa serve e come si usa", "aria-label": `Spiegazione: ${what}`, "aria-haspopup": "dialog", onclick: open }, "i");

function showHelp(help, type) {
  const part = (title, ...kids) => [h("h3", {}, title), ...kids];
  return openDialog(".help", (close) => [
    h("div.helphead", { art: type && drawPedal(type.key, Object.fromEntries(type.controls.map((c) => [c.id, c.def])), true) }, h("h2", {}, help.title ?? type.name)),
    part("A cosa serve", h("p", {}, help.what)),
    help.where && part("Dove metterlo", h("p", {}, help.where)),
    part("Come si usa", h("ol", {}, help.steps.map((s) => h("li", {}, s)))),
    type && part("Le regolazioni", h("dl", {}, type.controls.map((c) => [h("dt", {}, c.label), h("dd", {}, help.controls[c.id])]))),
    part("Attenzione", h("p", {}, help.care)),
    h("div.actions", {}, h("button", { autofocus: true, onclick: () => close() }, "Chiudi"))]);
}
// Perché una catena pronta suona così.
const chainHelp = (f) => openDialog(".help", (close) => [
  h("h2", {}, f.name), h("p", {}, f.about),
  h("h3", {}, "Perché suona così"), h("ul", {}, f.why.map((w) => { const [who, ...rest] = w.split(": "); return h("li", {}, rest.length ? [h("b", {}, `${who}: `), rest.join(": ")] : w); })),
  h("h3", {}, "Prova tu"), h("p", {}, f.tip),
  h("div.actions", {}, h("button", { onclick: () => close() }, "Chiudi"), h("button.main", { autofocus: true, onclick: () => close(true) }, "Apri questa catena"))]);
const pedalHelp = (t) => showHelp(PEDAL_HELP[t.key], t);

async function guide() {
  const what = await openDialog(".help", (close) => [
    h("h2", {}, "Guida"),
    h("p", {}, "Il giro guidato ti mostra i comandi uno per uno, direttamente sullo schermo."),
    h("button.main", { autofocus: true, onclick: () => close("tour") }, "Inizia il giro guidato"),
    h("h3", {}, "Istruzioni"),
    MANUAL.map((s) => h("details", {}, h("summary", {}, s.title),
      s.steps ? h("ol", {}, s.steps.map((x) => h("li", {}, x))) : h("dl", {}, s.pairs.map(([q, a]) => [h("dt", {}, q), h("dd", {}, a)])))),
    h("h3", {}, "I pedali, uno per uno"),
    families().map(([family, types]) => h("div.chips", {}, h("span", {}, family), types.map((t) => h("button", { onclick: () => pedalHelp(t) }, t.name)))),
    h("div.actions", {}, h("button", { onclick: () => close() }, "Chiudi"))]);
  if (what === "tour") tour();
}

// Il giro si propone una volta sola. Se la memoria della pagina non è disponibile, non si propone.
const tourSeen = () => { try { return localStorage.getItem("pedallab.tour") === "1"; } catch { return true; } };
const markTour = () => { try { localStorage.setItem("pedallab.tour", "1"); } catch { /* si riproporrà */ } };

function tour() {
  markTour();
  renderNotices();
  const steps = TOUR.filter((s) => !s.on || $(s.on)); // con la catena vuota alcuni passi non hanno niente da indicare
  let at = 0;
  const spot = h("div.spot"), tip = h("div.tip", { "aria-live": "polite" });
  const d = h("dialog.tour", { "aria-label": "Giro guidato" }, spot, tip);
  const place = () => {
    const target = steps[at].on && $(steps[at].on);
    spot.classList.toggle("none", !target);
    const w = tip.offsetWidth, t = tip.offsetHeight, m = 12;
    if (!target) { tip.style.left = `${(innerWidth - w) / 2}px`; tip.style.top = `${Math.max(m, (innerHeight - t) / 2)}px`; return; }
    target.scrollIntoView({ block: "center", inline: "center" });
    const r = target.getBoundingClientRect(), x = Math.max(4, r.left - 6), y = Math.max(4, r.top - 6);
    const right = Math.min(innerWidth - 4, r.right + 6), bottom = Math.min(innerHeight - 4, r.bottom + 6);
    Object.assign(spot.style, { left: `${x}px`, top: `${y}px`, width: `${right - x}px`, height: `${bottom - y}px` });
    // Sotto se c'è posto, altrimenti sopra, altrimenti in fondo allo schermo.
    const top = bottom + m + t <= innerHeight - m ? bottom + m : y - m - t >= m ? y - m - t : innerHeight - t - m;
    tip.style.top = `${Math.max(m, top)}px`;
    tip.style.left = `${Math.max(m, Math.min(innerWidth - w - m, (x + right) / 2 - w / 2))}px`;
  };
  const go = (n) => {
    if (n >= steps.length) return d.close();
    at = Math.max(0, n);
    const last = at === steps.length - 1;
    const next = h("button.main", { onclick: () => go(at + 1) }, last ? "Fine" : "Avanti");
    tip.replaceChildren(h("h2", {}, steps[at].title), h("p", {}, steps[at].text),
      h("div.actions", {}, h("span.count", {}, `${at + 1} di ${steps.length}`), !last && h("button", { onclick: () => d.close() }, "Chiudi"), at > 0 && h("button", { onclick: () => go(at - 1) }, "Indietro"), next));
    place();
    next.focus({ preventScroll: true });
  };
  d.addEventListener("keydown", (e) => { if (e.key === "ArrowRight" && at < steps.length - 1) go(at + 1); if (e.key === "ArrowLeft") go(at - 1); });
  d.addEventListener("close", () => { removeEventListener("resize", place); d.remove(); });
  addEventListener("resize", place);
  document.body.append(d);
  d.showModal();
  go(0);
}

// ---- Preset ----
function report(r) {
  if (!r.ok) return;
  if (r.name !== undefined) toast("ok", `Aperto: ${r.name}`);
  if (r.unsupportedBlocks?.length) toast("err", `Pedali non ancora disponibili, saltati: ${r.unsupportedBlocks.join(", ")}`);
  if (r.warnings?.length) toast("err", r.warnings.join(". "));
}

// Prima di lasciare modifiche non salvate chiede cosa farne. True = si può proseguire.
async function leave() {
  state = await api.invoke("getState");
  if (!state.modified) return true;
  const what = await ask("Modifiche non salvate", `"${state.name}" è cambiata. Vuoi salvarla prima?`, [["no", "Non salvare"], ["yes", "Salva", ".main"]]);
  if (what === "yes") return save();
  return what === "no";
}

async function open(fn, ...args) {
  if (!(await leave())) return refresh();
  selected = null;
  const r = await change(fn, ...args);
  report(r);
}

async function save() {
  if (state.source.kind === "slot") {
    const r = await change("saveSlot", state.source.index, state.name, true);
    if (r.ok) toast("ok", `Salvata nello spazio ${slotLabel(state.source.index)}`);
    return !!r.ok;
  }
  return presets(true);
}

async function saveTo(slot) {
  const name = await askName(`Salva nello spazio ${slotLabel(slot.index)}`, state.source.kind === "none" ? "Il mio suono" : state.name);
  if (!name) return false;
  let r = await call("saveSlot", slot.index, name, false);
  if (r.confirm) {
    const ok = await ask("Spazio già occupato", slot.state === "broken" ? "Qui c'è un file che non riesco a leggere. Vuoi sostituirlo?" : `Vuoi sostituire "${r.name}"?`, [["yes", "Sostituisci", ".danger"]]);
    if (!ok) return false;
    r = await call("saveSlot", slot.index, name, true);
  }
  if (r.ok) toast("ok", `Salvata nello spazio ${slotLabel(slot.index)}`);
  await refresh();
  return !!r.ok;
}

async function slotMenu(slot) {
  const what = await openDialog(".small", (close) => [h("h2", {}, `${slotLabel(slot.index)} · ${slot.name || "file non leggibile"}`), h("div.menu", {},
    h("button", { onclick: () => close("save") }, "Salva qui la catena attuale"),
    slot.state === "ok" && h("button", { onclick: () => close("rename") }, "Rinomina"),
    slot.state === "ok" && h("button", { onclick: () => close("copy") }, "Copia in un altro spazio"),
    h("button.danger", { onclick: () => close("clear") }, "Svuota")), h("div.actions", {}, h("button", { onclick: () => close() }, "Chiudi"))]);
  if (what === "save") await saveTo(slot);
  if (what === "rename") { const name = await askName("Nuovo nome", slot.name); if (name) await change("renameSlot", slot.index, name); }
  if (what === "clear" && await ask("Svuotare lo spazio?", `"${slot.name || slotLabel(slot.index)}" finirà nel Cestino di Windows.`, [["yes", "Svuota", ".danger"]])) await change("clearSlot", slot.index);
  if (what === "copy") return presets(false, slot);
  return presets();
}

// Elenco dei preset. saving = scegli dove salvare; copying = scegli dove copiare questo spazio.
async function presets(saving = false, copying = null) {
  const list = await api.invoke("listPresets");
  const choosing = saving || copying;
  const pickd = await openDialog("", (close) => {
    const slot = (s) => h(`div.slot.${s.state}${state.source.kind === "slot" && state.source.index === s.index ? ".here" : ""}`, {},
      h("button.open", { disabled: !choosing && s.state === "empty", "aria-label": `Spazio ${slotLabel(s.index)}: ${s.name || (s.state === "empty" ? "vuoto" : "file non leggibile")}`, onclick: () => close({ slot: s }) },
        h("small", {}, "ABCD"[(s.index - 1) % 4]), h("b", {}, s.state === "empty" ? "vuoto" : s.state === "broken" ? "non leggibile" : s.name), s.state === "ok" && h("span.tag", {}, s.mode === "grid" ? "Griglia" : "Fila")),
      !choosing && s.state !== "empty" && h("button.more", { title: "Rinomina, copia, svuota", "aria-label": `Altro per lo spazio ${slotLabel(s.index)}`, onclick: () => close({ menu: s }) }, "⋯"));
    const banks = [];
    for (let i = 0; i < list.slots.length; i += list.perBank) banks.push(h("div.bank", {}, h("span", {}, String(i / list.perBank + 1)), list.slots.slice(i, i + list.perBank).map(slot)));
    return [
      h("h2", {}, copying ? `Dove copio "${copying.name}"?` : saving ? "Scegli uno spazio in cui salvare" : "Preset"),
      !choosing && [[...new Set(list.factory.map((f) => f.group))].reverse().map((group) => [h("h3", {}, group), h("div.factory", {}, list.factory.filter((f) => f.group === group).map((f) => h("div.type", {},
        h("button", { onclick: () => close({ factory: f }) }, h("b", {}, f.name), h("span", {}, f.about), h("span.tag", {}, f.mode === "grid" ? "Griglia" : "Fila")),
        infoButton(f.name, async () => { if (await chainHelp(f)) close({ factory: f }); }))))]),
        h("h3", {}, "I tuoi spazi")],
      h("div.banks", {}, banks),
      h("div.actions", {}, !choosing && h("button", { onclick: () => close({ save: true }) }, "Salva la catena attuale"), h("button", { onclick: () => close() }, "Chiudi"))];
  });
  if (!pickd) return false;
  if (saving) return saveTo(pickd.slot);
  if (copying) {
    let r = await call("copySlot", copying.index, pickd.slot.index, false);
    if (r.confirm && await ask("Spazio già occupato", `Vuoi sostituire "${r.name || "file non leggibile"}"?`, [["yes", "Sostituisci", ".danger"]])) r = await call("copySlot", copying.index, pickd.slot.index, true);
    if (r.ok) toast("ok", `Copiata nello spazio ${slotLabel(pickd.slot.index)}`);
    return presets();
  }
  if (pickd.menu) return slotMenu(pickd.menu);
  if (pickd.save) return presets(true);
  if (pickd.factory) await open("loadFactory", pickd.factory.index);
  else await open("loadSlot", pickd.slot.index);
  return true;
}

async function more() {
  const what = await openDialog(".small", (close) => [h("h2", {}, "Altro"), h("div.menu", {},
    h("button", { onclick: () => close("new") }, "Nuova catena"),
    h("button", { onclick: () => close("saveas") }, "Salva in un altro spazio"),
    h("button", { onclick: () => close("import") }, "Importa un preset da file"),
    h("button", { onclick: () => close("export") }, "Esporta questa catena in un file"),
    api.has("openAudioSettings") && h("button", { onclick: () => close("audio") }, "Impostazioni audio"),
    api.has("checkUpdates") && h("button", { onclick: () => close("updates") }, "Aggiornamenti")),
    h("p", {}, "Tasti: Canc elimina il pedale, Alt + frecce lo sposta, Ctrl+Z annulla, Ctrl+S salva."),
    h("div.actions", {}, h("button", { onclick: () => close() }, "Chiudi"))]);
  if (what === "new") open("newChain");
  if (what === "saveas") presets(true);
  if (what === "import") open("chooseAndLoadPreset");
  if (what === "export") { const r = await change("chooseAndSavePreset", state.name); if (r.ok) toast("ok", "Catena esportata"); }
  if (what === "audio") api.invoke("openAudioSettings");
  if (what === "updates") updates();
}

// Cerca una versione nuova solo quando lo chiede l'utente.
async function updates() {
  const go = await openDialog(".small", (close) => {
    const body = h("div", { "aria-live": "polite" }, h("p", {}, "Cerco l'ultima versione…"));
    const actions = h("div.actions", {}, h("button", { onclick: () => close() }, "Chiudi"));
    api.invoke("checkUpdates").then((r) => {
      if (!r.ok) return body.replaceChildren(h("p", {}, `Hai la versione ${r.current}.`), h("p", {}, `Non posso cercare aggiornamenti: ${r.error}.`));
      if (!r.newer) return body.replaceChildren(h("p", {}, `Hai la versione ${r.current}: è la più recente.`));
      body.replaceChildren(h("p", {}, `C'è la versione ${r.version}. Tu hai la ${r.current}.`), r.notes && h("div.notes", { tabindex: 0 }, r.notes),
        h("p", {}, `L'app scarica l'installer (${r.megabytes} MB), poi si chiude e parte l'installazione. I tuoi suoni restano al loro posto.`));
      actions.append(h("button.main", { onclick: () => close(true) }, "Aggiorna ora"));
    });
    return [h("h2", {}, "Aggiornamenti"), body, actions];
  });
  if (!go || !(await leave())) return;
  let finished = false;
  await openDialog(".small", (close) => {
    const text = h("p", { role: "status" }, "Scarico l'aggiornamento…"), bar = h("progress", { max: 100, value: 0, "aria-label": "Download" });
    onProgress = (percent) => { bar.value = percent; if (percent === 100) text.textContent = "Controllo il file e avvio l'installazione…"; };
    api.invoke("installUpdate").then((r) => {
      finished = true;
      onProgress = null;
      close();
      if (!r.ok) toast("err", `Aggiornamento non riuscito: ${r.error}.`);
    });
    return [h("h2", {}, "Aggiornamenti"), text, bar, h("div.actions", {}, h("button", { onclick: () => close() }, "Annulla"))];
  });
  if (!finished) api.invoke("cancelUpdate"); // chiuso con Annulla, Esc o un clic fuori
}

async function setMode(mode) {
  if (state.mode === mode) return;
  linking = null;
  const r = await call("setMode", mode, false);
  if (r.confirm && await ask("Tenere un solo percorso?", "In Fila c'è posto per un percorso solo. Creo una copia con il percorso più in alto; la catena in Griglia non viene toccata e puoi tornarci con Annulla.", [["yes", "Crea la copia", ".main"]]))
    await call("setMode", mode, true);
  refresh();
}

// ---- Tastiera ----
function keys(e) {
  if ($("dialog[open]")) return;
  const typing = e.target.matches("input[type=text],select");
  if ((e.ctrlKey || e.metaKey) && !e.altKey) {
    if (e.key.toLowerCase() === "z" && !typing) { e.preventDefault(); if (state.canUndo) change("undo"); }
    if (e.key.toLowerCase() === "s") { e.preventDefault(); save(); }
    return;
  }
  if (e.key === "Escape" && linking) { linking = null; return render(); }
  const b = selected?.block && block(selected.block);
  if (!b || typing) return;
  if (e.key === "Delete") change("removeBlock", b.id);
  const d = e.altKey && { ArrowLeft: [0, -1], ArrowRight: [0, 1], ArrowUp: [-1, 0], ArrowDown: [1, 0] }[e.key];
  if (d) {
    e.preventDefault();
    if (isGrid() || d[1]) {
      const row = b.row + d[0], col = b.col + d[1];
      const inside = isGrid() ? row >= 0 && row < catalog.rows && col >= 0 && col < catalog.cols : col >= 0 && col < state.blocks.length;
      if (inside) change("moveBlock", b.id, row, col);
    }
  }
}

// ---- Avvio ----
let cpu = 0, cpuWarned = false, onProgress = null;
function onEvent(event, data) {
  if (event === "levels") {
    $("#m-in").value = data.in;
    $("#m-out").value = data.out;
    cpu += (data.cpu - cpu) * 0.1;
    $("#cpu").textContent = `CPU ${Math.round(cpu * 100)}%`;
    $("#cpu").classList.toggle("hot", cpu > 0.7);
    if (cpu > 0.7 && !cpuWarned) toast("err", "Il computer fatica a stare al passo: spegni qualche pedale o aumenta il buffer nelle impostazioni audio.");
    cpuWarned = cpu > (cpuWarned ? 0.6 : 0.7);
  } else if (event === "updateProgress") {
    onProgress?.(data);
  } else if (event === "stateChanged") {
    if (state && data.revision !== state.revision) refresh();
  } else if (event === "paramChanged" && state) {
    const key = `${data.block}.${data.control}`;
    if (holding.has(key)) return;
    if (data.block === "in" || data.block === "out") state[`${data.block}_gain`] = data.value;
    else {
      const b = block(data.block);
      if (!b) return;
      if (data.control === "on") { if (b.on !== data.value) { b.on = data.value; render(); } return; }
      b.values[data.control] = data.value;
      redrawPedal(b);
    }
    document.querySelector(`[data-live="${key}"]`)?.update(data.value);
  }
}

async function main() {
  api = await makeTransport();
  catalog = await api.invoke("getCatalog");
  setCatalog(catalog.types);
  skins();
  await refresh();
  api.on(onEvent);
  warm(catalog.types.map((t) => t.key));
  $("#preset").onclick = () => presets();
  $("#btn-save").onclick = () => save();
  $("#btn-undo").onclick = () => change("undo");
  $("#btn-guide").onclick = guide;
  $("#btn-more").onclick = more;
  $("#mode-row").onclick = () => setMode("row");
  $("#mode-grid").onclick = () => setMode("grid");
  addEventListener("keydown", keys);
  new ResizeObserver(() => { if (isGrid()) drawWires(); }).observe($("#stage"));
  document.addEventListener("visibilitychange", () => { if (!document.hidden) refresh(); });
}

main();
