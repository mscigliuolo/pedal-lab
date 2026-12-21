// Interfaccia essenziale di Pedal Lab Desktop.
// Trasporto: dentro l'app usa le funzioni native di JUCE (WebView2); fuori (Piano 5) userà un WebSocket
// con gli stessi messaggi {id, fn, args} → {id, result} ed eventi {event, data}.

const PEDALS = [
  { key: "gate", name: "Gate", color: "#6c8cf0", on: "gate_on", params: [["gate_thresh", "Soglia", -90, 0, 1, "dB"], ["gate_release", "Rilascio", 5, 500, 1, "ms"]] },
  { key: "nam", name: "NAM", color: "#ffb547", on: "nam_on", params: [["nam_in", "Ingresso", -24, 24, 0.1, "dB"], ["nam_out", "Uscita", -24, 24, 0.1, "dB"]] },
  { key: "ir", name: "IR", color: "#c27a4a", on: "ir_on", params: [["ir_lowcut", "Low cut", 20, 300, 1, "Hz"], ["ir_highcut", "High cut", 2000, 20000, 10, "Hz"], ["ir_mix", "Mix", 0, 100, 1, "%"]] },
  { key: "eq", name: "EQ", color: "#5fd39a", on: "eq_on", params: [["eq_b100", "100 Hz", -12, 12, 0.1, "dB"], ["eq_b400", "400 Hz", -12, 12, 0.1, "dB"], ["eq_b800", "800 Hz", -12, 12, 0.1, "dB"], ["eq_b1600", "1,6 kHz", -12, 12, 0.1, "dB"], ["eq_b3200", "3,2 kHz", -12, 12, 0.1, "dB"], ["eq_level", "Livello", -12, 12, 0.1, "dB"]] },
  { key: "dly", name: "Delay", color: "#4fb3c9", on: "dly_on", params: [["dly_time", "Tempo", 20, 2000, 1, "ms"], ["dly_feedback", "Feedback", 0, 95, 1, "%"], ["dly_mix", "Mix", 0, 100, 1, "%"]] },
  { key: "rvb", name: "Reverb", color: "#a77be0", on: "rvb_on", params: [["rvb_decay", "Decadimento", 0.1, 10, 0.1, "s"], ["rvb_mix", "Mix", 0, 100, 1, "%"]] },
];
const GLOBAL = [["in_gain", "Gain ingresso", -24, 24, 0.1, "dB"], ["out_gain", "Volume uscita", -40, 12, 0.1, "dB"]];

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
  // Fuori dall'app: WebSocket sullo stesso host (Piano 5).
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

// ---- Stato ----
const params = {};
let selected = "nam";
let api;

const $ = (s) => document.querySelector(s);
const fmt = (v, step) => (step < 1 ? Number(v).toFixed(1) : Math.round(v)).toString().replace(".", ",");
const fileName = (p) => (p ? p.split(/[\\/]/).pop() : "");

function warn(kind, html) {
  const d = document.createElement("div");
  d.className = `warn ${kind}`;
  d.innerHTML = html;
  const x = document.createElement("button");
  x.className = "x"; x.textContent = "×"; x.title = "Chiudi";
  x.onclick = () => d.remove();
  d.append(x);
  $("#warnings").append(d);
}
const esc = (s) => String(s).replace(/[&<>"]/g, (c) => ({ "&": "&amp;", "<": "&lt;", ">": "&gt;", '"': "&quot;" })[c]);

function renderChain() {
  const chain = $("#chain");
  chain.innerHTML = "";
  PEDALS.forEach((p, i) => {
    if (i) { const a = document.createElement("div"); a.className = "arrow"; chain.append(a); }
    const b = document.createElement("div");
    b.className = `blk ${params[p.on] ? "on" : "off"} ${selected === p.key ? "sel" : ""}`;
    b.style.setProperty("--c", p.color);
    b.innerHTML = `<div class="t">${p.name}</div><div class="m">${esc(subtitle(p))}</div><div class="ctl"><button title="Accendi/spegni">⏻</button></div>`;
    b.onclick = () => { selected = p.key; renderChain(); renderPanel(); };
    b.querySelector("button").onclick = (e) => { e.stopPropagation(); setParam(p.on, params[p.on] ? 0 : 1); };
    chain.append(b);
  });
}

function subtitle(p) {
  if (p.key === "nam") return fileName(state.nam?.path) || "nessun modello";
  if (p.key === "ir") return fileName(state.ir?.path) || "nessuna IR";
  const [id, , , , step, unit] = p.params[0];
  return `${fmt(params[id] ?? 0, step)} ${unit}`;
}

function renderPanel() {
  const p = PEDALS.find((x) => x.key === selected);
  const panel = $("#panel");
  panel.innerHTML = `<h2>${p.name}</h2>`;
  for (const def of [...p.params, ...GLOBAL]) panel.append(fader(def));
}

function fader([id, label, min, max, step, unit]) {
  const row = document.createElement("div");
  row.className = "prm";
  row.innerHTML = `<span>${label}</span><input type="range" min="${min}" max="${max}" step="${step}" data-id="${id}"><output class="lcd" data-out="${id}"></output>`;
  const input = row.querySelector("input"), out = row.querySelector("output");
  input.value = params[id] ?? min;
  out.textContent = `${fmt(input.value, step)} ${unit}`;
  input.oninput = () => { out.textContent = `${fmt(input.value, step)} ${unit}`; setParam(id, Number(input.value)); };
  input.dataset.unit = unit; input.dataset.step = step;
  return row;
}

function showParam(id, value) {
  params[id] = value;
  const input = document.querySelector(`input[data-id="${id}"]`);
  if (input && document.activeElement !== input) {
    input.value = value;
    document.querySelector(`output[data-out="${id}"]`).textContent = `${fmt(value, Number(input.dataset.step))} ${input.dataset.unit}`;
  }
  if (id.endsWith("_on") || PEDALS.some((p) => p.params[0][0] === id)) renderChain();
}

async function setParam(id, value) {
  params[id] = value;
  const r = await api.invoke("setParam", id, value);
  if (!r.ok) warn("err", esc(r.error));
  if (id.endsWith("_on")) renderChain();
}

let state = {};
async function refresh() {
  state = await api.invoke("getState");
  Object.assign(params, state.params);
  $("#latency").textContent = `${Number(state.latencyMs).toFixed(1).replace(".", ",")} ms`;
  $("#nam-file").textContent = fileName(state.nam.path) || "nessun modello";
  $("#ir-file").textContent = fileName(state.ir.path) || "nessuna IR";
  if (state.nam.warning) warn("warn", esc(state.nam.warning));
  renderChain();
  renderPanel();
}

function showReport(r) {
  if (!r || r.cancelled) return;
  if (!r.ok) { warn("err", esc(r.error || r.message)); return; }
  if (r.name !== undefined) warn("ok", `Preset caricato: <b>${esc(r.name)}</b>`);
  if (r.unsupportedBlocks?.length) warn("warn", `Blocchi non supportati (ignorati): ${r.unsupportedBlocks.map(esc).join(", ")}`);
  if (r.missingFiles?.length) warn("warn", `File non trovati: ${r.missingFiles.map(esc).join(", ")}`);
}

async function main() {
  api = await makeTransport();
  api.on((event, data) => {
    if (event === "levels") { $("#m-in").value = data.in; $("#m-out").value = data.out; }
    else if (event === "paramChanged") showParam(data.id, data.value);
  });
  $("#btn-load-nam").onclick = async () => { showReport(await api.invoke("chooseAndLoad", "nam")); refresh(); };
  $("#btn-load-ir").onclick = async () => { showReport(await api.invoke("chooseAndLoad", "ir")); refresh(); };
  $("#btn-load-preset").onclick = async () => { showReport(await api.invoke("chooseAndLoadPreset")); refresh(); };
  $("#btn-save-preset").onclick = async () => {
    const name = prompt("Nome del preset", "Il mio suono");
    if (!name) return;
    const r = await api.invoke("chooseAndSavePreset", name);
    if (r && !r.cancelled) warn(r.ok ? "ok" : "err", r.ok ? `Preset salvato: ${esc(r.path)}` : "Salvataggio non riuscito");
  };
  if (api.has("openAudioSettings")) {
    $("#btn-audio").hidden = false;
    $("#btn-audio").onclick = () => api.invoke("openAudioSettings");
  }
  await refresh();
}

main();
