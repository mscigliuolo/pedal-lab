# Catena libera (Fila e Griglia) — Piano

> **For agentic workers:** REQUIRED SUB-SKILL: superpowers:executing-plans. Esecuzione Native: niente subagent (CLAUDE.md).

**Goal:** pedali da aggiungere, togliere, spostare e collegare, in Fila o Griglia, con catene pronte e 32 spazi salvabili.

**Architecture:** un modello puro (`chain/ChainModel`, `chain/ChainEdit`) descrive la catena; `chain/ChainEngine` la compila in un grafo fuori dal thread audio e lo scambia con una breve dissolvenza. Il processor tiene la struttura nel modello e i valori nei parametri fissi del plugin; il bridge espone le operazioni all'interfaccia.

**Tech Stack:** C++20, JUCE 8.0.18, NeuralAmpModelerCore, Catch2; interfaccia HTML/CSS/JS senza librerie.

**Spec:** docs/superpowers/specs/2026-12-24-catena-libera-design.md

## Global Constraints

- Griglia 4 righe × 12 colonne; massimo 24 blocchi, 2 NAM, 4 IR. In Fila quindi al massimo 12 blocchi (devono stare in una riga).
- Collegamenti solo verso colonne successive; ogni collegamento ha un volume (−60…+12 dB).
- Parametri VST3 fissi: `in_gain`, `out_gain`, `sNN_on`, `sNN_p1…p8` (NN 01–24, 0…1).
- 32 spazi in 8 banchi da 4, file in `Documenti\Pedal Lab\preset`; Annulla 20 passi; avviso CPU sopra il 70%.
- Nessuna allocazione nel thread audio. Preset v1 e Pedal Lab web si aprono come Fila e suonano come prima.
- Testi in italiano; grafica nostra, nessun riferimento all'aspetto Fractal. Interfaccia da 360 px, con mouse, tocco e tastiera.

## Review Focus

1. File NAM/IR assente (disco esterno staccato): il percorso resta nel preset, il blocco lascia passare il segnale e lo segnala (Task 3).
2. Griglia senza percorso fino all'uscita: silenzio, nessun crash, avviso visibile (Task 1, 2, 5).
3. Preset rovinato in uno spazio: non risulta "vuoto" e non viene sovrascritto senza chiedere (Task 4).
4. Cambi di preset ravvicinati mentre si suona o ad audio fermo: vince l'ultimo, niente perdite di memoria (Task 2).
5. Nomi con caratteri speciali o HTML: mostrati come testo (Task 5).

## Task 1: modello e formato v2

**Files:** Create `src/chain/ChainModel.{h,cpp}`, `src/chain/ChainEdit.{h,cpp}`, `tests/test_chain_model.cpp`. Modify `src/preset/Preset.{h,cpp}`.

**Produces:** `BlockTypeSpec{key,name,family,usesFile,controls}`, `blockTypes()`, `findBlockType(key)`; `Block{slot,uid,type,row,col,on,values[8],file}`, `Link{from,to,gainDb}` (`kIn=-1`, `kOut=-2`), `Chain{mode,blocks,links,inGain,outGain}`; `sanitize(Chain&) → StringArray`; `chainToJson/chainFromJson`; `chainFromLegacy(Preset)`. Operazioni che restituiscono il testo dell'errore (vuoto = riuscita): `addBlock`, `removeBlock`, `moveBlock`, `duplicateBlock`, `connect`, `disconnect`, `setLinkGain`; `isSinglePath`, `mainPath`. `loadPresetFile` riempie anche `report.chain`.

- [x] Test: andata e ritorno JSON; tipi ignoti, valori non numerici, celle doppie, limiti e collegamenti all'indietro scartati e segnalati; v1 → 6 blocchi in fila con gli stessi valori; inserimento/spostamento/eliminazione in Fila rinumera e ricollega; in Griglia l'eliminazione ricuce i vicini; percorso principale = quello più in alto.
- [x] Rosso → implementazione → verde → commit.

## Task 2: motore

**Files:** Create `src/chain/BlockProcessor.{h,cpp}`, `src/chain/ChainEngine.{h,cpp}`, `tests/test_engine.cpp`. Modify `src/dsp/NoiseGate.*` (rilevatore stereo). Move `src/dsp/SignalChain.*` → `tests/legacy/` come riferimento per il confronto.

**Produces:** `ChainEngine::prepare(sr,block)`, `setChain(const Chain&) → vector<LoadIssue>`, `beginEdit()`, `bindSlot(slot,on,values)`, `setSlotValues(const Chain&)`, `process(in,L,R,n)`, `setGains(inDb,outDb)`, `setLinkGain(from,to,db)`, `info(slot)`, `latencySamples()`, `reset()`.

Regole: dissolvenza 5 ms in uscita, scambio, 5 ms in entrata; le istanze si riusano per `uid`; on/off con rampa di 10 ms; ritardi per collegamento per allineare i percorsi; le catture si caricano prima della pubblicazione.

- [x] Test: uguale a SignalChain v1 (1e-5) con tutti i blocchi accesi; Fila = Griglia; due percorsi uguali a −6,0206 dB = uno solo; percorso con blocco in ritardo di 32 campioni allineato; coda del delay conservata dopo spostamento; nessun salto oltre la soglia durante 200 cambi; nessuna allocazione in `process` anche durante lo scambio; stereo conservato da EQ/IR, sommato da NAM; blocchi scollegati = silenzio; NaN-free con valori casuali; buffer 1/37/512; 44,1/48/96 kHz.
- [x] Rosso → implementazione → verde → commit.

## Task 3: processor, stato, bridge, render

**Files:** Modify `src/plugin/PluginProcessor.*`, `src/plugin/Bridge.*`, `src/plugin/PluginEditor.cpp`, `src/dsp/Params.*`, `src/tools/render_main.cpp`, test relativi.

**Produces (bridge):** `getCatalog`, `getState`, `setParam(slot,ctrl|"on",v)`, `setGain("in"|"out",v)`, `addBlock`, `removeBlock`, `duplicateBlock`, `moveBlock`, `connect`, `disconnect`, `setLinkGain`, `setMode(mode,force)`, `undo`, `loadFile(slot,path)`, `loadPreset(path)`, `savePreset(path,name)`. Eventi: `levels{in,out,cpu}`, `paramChanged{slot,ctrl,value}`, `stateChanged`.

- [x] Test: stato VST3 andata e ritorno con griglia; stato della beta 0.1.0 convertito; undo 20 passi che conserva i valori attuali dei blocchi rimasti; argomenti sbagliati rifiutati con errore; file mancante conserva il percorso; render v2.
- [x] Rosso → implementazione → verde → commit.

## Task 4: catene pronte e spazi

**Files:** Create `src/preset/PresetLibrary.{h,cpp}`, `src/preset/FactoryPresets.{h,cpp}`, `tests/test_library.cpp`. Modify processor e bridge.

**Produces (bridge):** `listPresets`, `loadFactory(i)`, `loadSlot(n)`, `saveSlot(n,name)`, `renameSlot`, `copySlot(from,to)`, `clearSlot(n)` (nel Cestino).

- [x] Test: 8 catene pronte (4 Fila, 4 Griglia) già valide e con uscita non muta; 32 spazi; salva/riapri uguale; file rovinato segnalato e non vuoto; numeri fuori 1–32 rifiutati.
- [x] Rosso → implementazione → verde → commit.

## Task 5: interfaccia

**Files:** Rewrite `ui/index.html`, `ui/style.css`, `ui/app.js`; Create `ui/pedals.js` (disegni).

- [x] Fila con (+) e trascinamento; Griglia con linee, collegamenti e volumi; pannello con manopole; elenco preset; finestre di conferma; avvisi (scollegato, file mancante, NAM dopo stereo, CPU).
- [x] Prova nell'app vera via debug di WebView2: costruire una griglia, salvarla, riaprirla; 360, 1000 e 1600 px; tastiera; nome con `<b>`.
- [x] Commit.

## Task 6: chiusura

- [x] Suite completa, versione 0.2.0, installer, README, registro decisioni, commit.
