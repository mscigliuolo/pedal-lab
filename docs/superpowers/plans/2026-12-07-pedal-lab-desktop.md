# Pedal Lab Desktop (MVP) Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Un'app Windows installabile (più plugin VST3) che elabora la chitarra in tempo reale: noise gate → NAM → IR → EQ → delay → riverbero, con preset compatibili con Pedal Lab.

**Architecture:** Un core DSP in C++ senza dipendenze dalla UI (`src/dsp`, `src/preset`), testato con Catch2 e con un tool di rendering offline. Il core è avvolto da un `juce::AudioProcessor`, che JUCE compila sia come app standalone (ASIO/WASAPI) sia come VST3. L'interfaccia è una pagina web incorporata (WebView2) che parla con il processor tramite un piccolo bridge di funzioni native ed eventi.

**Tech Stack:** C++20, CMake ≥ 3.25, MSVC (Visual Studio 2022 Build Tools), JUCE 8 (FetchContent), NeuralAmpModelerCore + Eigen (FetchContent), Catch2 v3, Steinberg ASIO SDK, Inno Setup 6 per l'installer.

**Spec:** `docs/superpowers/specs/2026-12-07-pedal-lab-desktop-design.md`

## Global Constraints

- Sistema: Windows 11 x64; compilatore MSVC (VS 2022 Build Tools, workload "Sviluppo di applicazioni desktop C++").
- Standard: C++20. Tutto il codice nuovo sta sotto `desktop/` nella cartella del progetto.
- Le dipendenze sono scaricate da CMake con FetchContent e **fissate a un tag o a un commit** registrato in `desktop/cmake/Dependencies.cmake` (mai a un branch).
- Nessuna allocazione, lock bloccante o I/O dentro `processBlock`. I file si caricano sul thread dei messaggi o su un thread di lavoro; lo scambio con l'audio avviene con un puntatore atomico.
- Ogni `process` inizia con `juce::ScopedNoDenormals`.
- Parametri e range (ID esatti, coincidono con il catalogo di Pedal Lab web):

| ID | Range | Default | Unità |
|---|---|---|---|
| `in_gain` | −24…24 | 0 | dB |
| `gate_on` | bool | true | |
| `gate_thresh` | −90…0 | −60 | dB |
| `gate_release` | 5…500 | 80 | ms |
| `nam_on` | bool | true | |
| `nam_in` / `nam_out` | −24…24 | 0 | dB |
| `ir_on` | bool | true | |
| `ir_lowcut` | 20…300 | 80 | Hz |
| `ir_highcut` | 2000…20000 | 8000 | Hz |
| `ir_mix` | 0…100 | 100 | % |
| `eq_on` | bool | false | |
| `eq_b100`, `eq_b400`, `eq_b800`, `eq_b1600`, `eq_b3200` | −12…12 | 0 | dB (peaking, Q 1.0) |
| `eq_level` | −12…12 | 0 | dB |
| `dly_on` | bool | false | |
| `dly_time` | 20…2000 | 380 | ms |
| `dly_feedback` | 0…95 | 30 | % (massimo 95: mai auto-oscillazione infinita) |
| `dly_mix` | 0…100 | 25 | % |
| `rvb_on` | bool | false | |
| `rvb_decay` | 0.1…10 | 2 | s |
| `rvb_mix` | 0…100 | 25 | % |
| `out_gain` | −40…12 | 0 | dB |

- Formato preset proprio: JSON `{"format":"pedal-lab-desktop-preset","version":1,"name":…,"params":{ID:valore…},"nam":{"path":…},"ir":{"path":…}}`.
- Testi della UI in italiano.

## Review Focus

1. **NAM a una frequenza diversa da quella della scheda** (es. modello 48 kHz, scheda 44,1 kHz): il modello si carica, la UI mostra l'avviso "Il modello è a 48000 Hz, la scheda a 44100 Hz: imposta la scheda a 48000 Hz", l'audio non si interrompe. *Test in Task 5.*
2. **File .nam o .wav corrotto o del tipo sbagliato**: `load` restituisce un errore leggibile e il modello precedente continua a suonare. *Test in Task 4 e 5.*
3. **Caricare un modello mentre l'audio gira**: nessun crash, nessun blocco; il vecchio modello viene liberato fuori dal thread audio. *Test in Task 5.*
4. **Buffer di dimensione variabile o cambio di frequenza** (1, 37, 512 campioni; 44,1/48/96 kHz): la catena produce audio valido e la lunghezza del delay resta corretta in millisecondi. *Test in Task 6.*
5. **Preset che punta a file spostati o mancanti** (anche dopo l'import da Pedal Lab web): il preset si carica comunque, i parametri vengono applicati e la UI elenca i file non trovati. *Test in Task 7.*

---

### Task 0: Strumenti, repository e scheletro del progetto

**Prerequisiti manuali (li fa l'utente, servono permessi di amministratore):**
1. Installare **Visual Studio 2022 Build Tools** con il workload "Sviluppo di applicazioni desktop con C++".
2. Installare **CMake** (≥ 3.25) e **Inno Setup 6**.
3. Scaricare lo **Steinberg ASIO SDK** e decomprimerlo in `desktop/third_party/asiosdk/` (la cartella è ignorata da git).

**Files:**
- Create: `.gitignore` (radice del progetto: `desktop/build/`, `desktop/third_party/asiosdk/`, `trascrizioni/`, `riferimenti/indice-trascrizioni.js`, `catture/**/*.nam`, `catture/**/*.wav`)
- Create: `desktop/CMakeLists.txt`, `desktop/cmake/Dependencies.cmake`
- Create: `desktop/src/plugin/PluginProcessor.h/.cpp`, `desktop/src/plugin/PluginEditor.h/.cpp` (vuoti ma compilabili)
- Create: `desktop/tests/CMakeLists.txt`, `desktop/tests/test_smoke.cpp`

**Interfaces:**
- Produces: target CMake `pedallab_core` (libreria statica: `src/dsp`, `src/preset`), `PedalLab` (plugin JUCE con formati `Standalone VST3`, nome prodotto "Pedal Lab"), `pedallab_tests` (Catch2), opzione `PEDALLAB_ASIO` (ON se esiste `third_party/asiosdk/common/iasiodrv.h`, definisce `JUCE_ASIO=1` e aggiunge l'include). `pedallab_core` collega `juce::juce_dsp`, `juce::juce_audio_formats` e `NeuralAmpModelerCore` (sorgenti `NAM/*.cpp` + include Eigen).

- [ ] **Step 1:** `git init` nella cartella del progetto, aggiungere `.gitignore`, primo commit con i file esistenti (index.html, index-v2.html, guida/, strumenti/, docs/).
- [ ] **Step 2: Test di fumo** — `TEST_CASE("smoke: core links")` che istanzia `juce::dsp::Gain<float>` e verifica `REQUIRE(true)`.
- [ ] **Step 3:** Configurare e compilare.
  Run: `cmake -S desktop -B desktop/build -G "Visual Studio 17 2022" -A x64` poi `cmake --build desktop/build --config Release`
  Expected: build completata; esistono `PedalLab_artefacts/Release/Standalone/Pedal Lab.exe` e `VST3/Pedal Lab.vst3`.
- [ ] **Step 4:** Run: `ctest --test-dir desktop/build -C Release --output-on-failure` → Expected: `100% tests passed`.
- [ ] **Step 5:** Avviare `Pedal Lab.exe`: si apre una finestra vuota senza errori.
- [ ] **Step 6: Commit** — `chore: scaffold Pedal Lab Desktop (JUCE + NAM core + Catch2)`

---

### Task 1: Noise gate

**Files:**
- Create: `desktop/src/dsp/NoiseGate.h/.cpp`
- Test: `desktop/tests/test_noise_gate.cpp`

**Interfaces:**
- Produces: `class NoiseGate { void prepare(double sampleRate); void setThresholdDb(float); void setReleaseMs(float); void process(float* mono, int numSamples) noexcept; void reset(); };` — inviluppo con attacco fisso 1 ms, hold fisso 10 ms, rilascio regolabile; il guadagno scende a −80 dB (non a zero assoluto).

- [ ] **Step 1: Test**
  - `gate closes below threshold`: sinusoide 1 kHz a −70 dBFS, soglia −60 → dopo 200 ms l'RMS di uscita è < −120 dBFS.
  - `gate passes above threshold`: sinusoide a −20 dBFS → dopo 50 ms l'uscita differisce dall'ingresso per meno di 0,1 dB di RMS.
  - `release time is respected`: segnale da −20 dBFS a silenzio con rilascio 100 ms → a 50 ms dopo lo stop (oltre l'hold) il guadagno è ancora > −40 dB; a 300 ms è ≤ −79 dB.
- [ ] **Step 2:** Eseguire i test → FAIL (classe non definita).
- [ ] **Step 3:** Implementare `NoiseGate` (inviluppo peak a un polo su |x|, coefficienti calcolati in `prepare` e nei setter).
- [ ] **Step 4:** `ctest … -R noise` → PASS.
- [ ] **Step 5: Commit** — `feat(dsp): noise gate`

---

### Task 2: EQ a 5 bande

**Files:**
- Create: `desktop/src/dsp/Eq5Band.h/.cpp`
- Test: `desktop/tests/test_eq.cpp`

**Interfaces:**
- Produces: `class Eq5Band { void prepare(double sampleRate); void setBandDb(int band /*0..4*/, float db); void setLevelDb(float); void process(float* mono, int n) noexcept; void reset(); };` — frequenze `{100, 400, 800, 1600, 3200}` Hz, filtri peaking `juce::dsp::IIR::Coefficients<float>::makePeakFilter`, Q 1.0. I coefficienti si ricalcolano solo quando il valore cambia.

- [ ] **Step 1: Test**
  - `flat eq is transparent`: tutte le bande a 0 dB → rumore bianco in = out entro 1e-4.
  - `band boost hits its frequency`: banda 2 (800 Hz) a +12 dB → guadagno misurato su sinusoide 800 Hz tra +11,5 e +12,5 dB; su sinusoide 100 Hz < +1,5 dB.
  - `level applies broadband`: level −6 dB → guadagno a 1 kHz = −6 ± 0,1 dB.
- [ ] **Step 2:** Eseguire → FAIL.
- [ ] **Step 3:** Implementare `Eq5Band`.
- [ ] **Step 4:** Eseguire → PASS.
- [ ] **Step 5: Commit** — `feat(dsp): 5-band EQ`

---

### Task 3: Delay e riverbero

**Files:**
- Create: `desktop/src/dsp/DelayBlock.h/.cpp`, `desktop/src/dsp/ReverbBlock.h/.cpp`
- Test: `desktop/tests/test_time_fx.cpp`

**Interfaces:**
- Produces:
  - `class DelayBlock { void prepare(double sr, int maxBlock); void setTimeMs(float); void setFeedback(float /*0..0.95*/); void setMix(float /*0..1*/); void process(const float* in, float* outL, float* outR, int n) noexcept; void reset(); };` — buffer allocato in `prepare` per 2000 ms; il tempo cambia con smoothing di 50 ms (niente click); uscita mono duplicata su L/R.
  - `class ReverbBlock { void prepare(double sr, int maxBlock); void setDecaySeconds(float); void setMix(float); void process(float* L, float* R, int n) noexcept; void reset(); };` — basato su `juce::dsp::Reverb`; mappatura `roomSize = clamp(0.3 + 0.07 * decay, 0, 0.98)`, `damping = 0.5`, `wet = mix`, `dry = 1 - mix`.

- [ ] **Step 1: Test**
  - `delay echo lands at the set time`: impulso, tempo 250 ms, mix 1, feedback 0 a 48 kHz → il picco dell'uscita è al campione 12000 ± 1.
  - `delay feedback decays`: feedback 0.95, impulso, 30 s di render → nessun valore non finito, picco nell'ultimo secondo < picco della prima eco.
  - `delay time is in ms at any sample rate`: a 44100 Hz l'eco di 250 ms cade al campione 11025 ± 1.
  - `reverb mix 0 is dry`: mix 0 → uscita = ingresso entro 1e-5.
  - `reverb tail grows with decay`: energia tra 0,5 e 1,5 s dopo un impulso con decay 8 s > energia con decay 0,5 s.
- [ ] **Step 2:** Eseguire → FAIL.
- [ ] **Step 3:** Implementare i due blocchi.
- [ ] **Step 4:** Eseguire → PASS.
- [ ] **Step 5: Commit** — `feat(dsp): delay and reverb blocks`

---

### Task 4: Blocco IR (convoluzione)

**Files:**
- Create: `desktop/src/dsp/IrBlock.h/.cpp`
- Test: `desktop/tests/test_ir.cpp`, `desktop/tests/data/ir_impulse.wav` (generato dal test fixture: 1 campione a 1.0 seguito da 511 zeri, 48 kHz mono), `desktop/tests/data/not_audio.wav` (file di testo rinominato)

**Interfaces:**
- Produces: `struct LoadResult { bool ok; juce::String message; double fileSampleRate = 0; int lengthSamples = 0; };`
  `class IrBlock { void prepare(double sr, int maxBlock); LoadResult load(const juce::File&); void setLowCutHz(float); void setHighCutHz(float); void setMix(float); void process(float* mono, int n) noexcept; void reset(); bool hasIr() const; };`
  `load` legge il file sul thread chiamante con `juce::AudioFormatManager`, poi lo passa a `juce::dsp::Convolution::loadImpulseResponse(..., Stereo::no, Trim::no, Normalise::yes)` (la convoluzione di JUCE gestisce scambio e ricampionamento in sicurezza). Low/high cut: un filtro Butterworth del 2° ordine ciascuno, dopo la convoluzione. `LoadResult` è definito qui ed è riusato dal Task 5.

- [ ] **Step 1: Test**
  - `identity ir is transparent`: IR impulso, cut al minimo/massimo, mix 1 → uscita ≈ ingresso (rumore, correlazione > 0,999) dopo la latenza dichiarata dalla convoluzione.
  - `invalid file keeps previous ir`: carica `ir_impulse.wav` poi `not_audio.wav` → secondo `LoadResult.ok == false`, `message` contiene "non è un file audio valido", `hasIr()` resta true.
  - `reports length and rate`: `lengthSamples == 512`, `fileSampleRate == 48000`.
  - `no ir means passthrough`: senza IR caricata l'uscita = ingresso.
- [ ] **Step 2:** Eseguire → FAIL.
- [ ] **Step 3:** Implementare `IrBlock`.
- [ ] **Step 4:** Eseguire → PASS.
- [ ] **Step 5: Commit** — `feat(dsp): IR convolution block`

---

### Task 5: Blocco NAM

**Files:**
- Create: `desktop/src/dsp/NamBlock.h/.cpp`
- Test: `desktop/tests/test_nam.cpp` (usa i modelli di esempio del repository NeuralAmpModelerCore, cartella `example_models/`, copiati in `desktop/tests/data/` da CMake)

**Interfaces:**
- Consumes: `LoadResult` (Task 4).
- Produces: `class NamBlock { void prepare(double sr, int maxBlock); LoadResult load(const juce::File&); void setInputDb(float); void setOutputDb(float); void process(float* mono, int n) noexcept; bool hasModel() const; double modelSampleRate() const; juce::String sampleRateWarning(double deviceRate) const; };`
  Caricamento fuori dal thread audio con `nam::get_dsp(path)`, `prewarm()`, poi pubblicazione con `std::atomic<std::shared_ptr<nam::DSP>>`; il modello vecchio viene rilasciato da una coda "garbage" svuotata dal thread dei messaggi (mai `delete` nel thread audio). `sampleRateWarning` restituisce stringa vuota se le frequenze coincidono, altrimenti esattamente: `"Il modello è a {M} Hz, la scheda a {D} Hz: imposta la scheda a {M} Hz"`. I file senza `sample_rate` valgono 48000 Hz (stessa regola di Pedal Lab web).

- [ ] **Step 1: Test**
  - `loads example wavenet model`: `load(example wavenet)` → `ok`, `hasModel()`, uscita finita e non tutta zero su rumore −20 dBFS.
  - `corrupt file keeps previous model`: carica un modello valido, poi un JSON troncato → `ok == false`, il messaggio contiene "file .nam non valido", `hasModel()` resta true e l'uscita è identica al caso senza secondo caricamento.
  - `sample rate warning text`: modello 48000, scheda 44100 → stringa esatta della specifica; scheda 48000 → stringa vuota.
  - `swap while processing`: un thread chiama `process` in loop per 2 s mentre un altro carica 20 volte alternando due modelli → nessun crash, nessun campione non finito.
  - `in/out gain`: output +6 dB → RMS +6 ± 0,1 dB rispetto a 0 dB.
- [ ] **Step 2:** Eseguire → FAIL.
- [ ] **Step 3:** Implementare `NamBlock`.
- [ ] **Step 4:** Eseguire → PASS.
- [ ] **Step 5: Commit** — `feat(dsp): NAM block with lock-free model swap`

---

### Task 6: Catena e parametri

**Files:**
- Create: `desktop/src/dsp/Params.h/.cpp`, `desktop/src/dsp/SignalChain.h/.cpp`
- Test: `desktop/tests/test_chain.cpp`

**Interfaces:**
- Consumes: tutti i blocchi dei Task 1–5.
- Produces:
  - `juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();` con gli ID e i range della tabella in Global Constraints.
  - `struct ChainParams { /* un campo per ID, stesse unità */ static ChainParams fromApvts(const juce::AudioProcessorValueTreeState&); };`
  - `class SignalChain { void prepare(double sr, int maxBlock); void setParams(const ChainParams&); void process(const float* in, float* outL, float* outR, int n) noexcept; NamBlock& nam(); IrBlock& ir(); float inputPeak() const; float outputPeak() const; };` — ordine fisso: in_gain → gate → NAM → IR → EQ → (mono→stereo) delay → riverbero → out_gain; un blocco spento viene saltato; picchi in/out aggiornati per i meter (atomic). `process` accetta qualunque `n` ≤ `maxBlock` e suddivide internamente se serve.

- [ ] **Step 1: Test**
  - `all blocks off is unity`: tutti `*_on = false`, gain 0 → out L = out R = in entro 1e-6.
  - `chain is NaN-free at extremes`: per 200 combinazioni casuali di parametri (seed fisso 1234) su rumore a 0 dBFS → nessun valore non finito.
  - `variable block sizes`: render dello stesso segnale a blocchi di 512 e poi a blocchi alternati di 1, 37, 512 → uscite uguali entro 1e-5 (con delay e riverbero attivi).
  - `sample rates`: con `prepare` a 44100, 48000 e 96000 l'eco del delay a 380 ms cade a `round(0.38 * sr) ± 1`.
  - `layout matches spec`: `createParameterLayout()` contiene tutti gli ID della tabella con range e default esatti (un controllo per ID).
- [ ] **Step 2:** Eseguire → FAIL.
- [ ] **Step 3:** Implementare `Params` e `SignalChain`.
- [ ] **Step 4:** Eseguire → PASS.
- [ ] **Step 5: Commit** — `feat(dsp): signal chain and parameter layout`

---

### Task 7: Preset (formato proprio e import da Pedal Lab web)

**Files:**
- Create: `desktop/src/preset/Preset.h/.cpp`
- Test: `desktop/tests/test_preset.cpp`, `desktop/tests/data/pedallab_web_preset.json` (esportato da `index-v2.html` con il template "NAM su pedaliera compatta")

**Interfaces:**
- Consumes: `ChainParams`, ID dei parametri (Task 6).
- Produces:
  - `struct Preset { juce::String name; std::map<juce::String, float> params; juce::String namPath, irPath; };`
  - `juce::var toJson(const Preset&);` / `std::optional<Preset> fromJson(const juce::var&, juce::String& error);`
  - `struct ImportReport { Preset preset; juce::StringArray unsupportedBlocks; juce::StringArray missingFiles; };`
  - `ImportReport importPedalLabWeb(const juce::var& json, const juce::File& libraryRoot);` — mappa il **primo blocco attivo** di ogni tipo: `NR`→gate, `NAM`→nam, `IR`→ir, `EQ`→eq, `DLY`→delay, `RVB`→reverb, `VOL`→`out_gain`; le chiavi dei parametri web coincidono (`thresh`→`gate_thresh`, `release`→`gate_release`, `in`/`out`→`nam_in`/`nam_out`, `lowcut`/`highcut`/`mix`→`ir_*`, `b100`…`b3200`/`level`→`eq_*`, `time`/`feedback`/`mix`→`dly_*`, `decay`/`mix`→`rvb_*`); i tipi non supportati (`COMP`, `DRV`, `AMP`, `CAB`, `MOD`, `WAH`, `PITCH`) finiscono in `unsupportedBlocks` con la dicitura "{label} · {modello}". Le catture del preset web sono solo metadati: il file si cerca per `fileName` in `libraryRoot/catture/nam` e `libraryRoot/catture/ir`; se non c'è finisce in `missingFiles`.
  - `ImportReport loadPresetFile(const juce::File&, const juce::File& libraryRoot);` — riconosce i due formati dal campo `format`; per il formato proprio controlla che `namPath`/`irPath` esistano.

- [ ] **Step 1: Test**
  - `round trip`: `fromJson(toJson(p))` restituisce gli stessi parametri e percorsi.
  - `imports pedal lab web preset`: il file di test → `gate_on == 1`, `nam_on == 1`, `eq_on == 1`, `rvb_on == 1`, `dly_time == 380`, `unsupportedBlocks` contiene "Comp · Studio Comp".
  - `missing capture files are reported`: preset web con cattura `amp.nam` assente → `missingFiles == {"amp.nam"}` e i parametri sono comunque applicati.
  - `unknown format is rejected`: `{"format":"altro"}` → errore "formato non riconosciuto".
  - `out of range values are clamped`: `dly_feedback: 400` → 95.
- [ ] **Step 2:** Eseguire → FAIL.
- [ ] **Step 3:** Implementare `Preset.cpp`.
- [ ] **Step 4:** Eseguire → PASS.
- [ ] **Step 5: Commit** — `feat(preset): JSON presets and Pedal Lab web import`

---

### Task 8: Tool di rendering offline

**Files:**
- Create: `desktop/src/tools/render_main.cpp` (target `pedallab-render`, console app)
- Test: `desktop/tests/test_render_cli.cmake` (test CTest che esegue il tool)

**Interfaces:**
- Consumes: `SignalChain`, `loadPresetFile`.
- Produces: comando `pedallab-render <input.wav> <preset.json> <output.wav> [--library <cartella>]` → WAV a 24 bit, stessa frequenza dell'ingresso, stereo. Codici di uscita: 0 ok, 2 argomenti errati, 3 file di ingresso illeggibile, 4 preset non valido. Stampa su stderr gli avvisi (`unsupportedBlocks`, `missingFiles`, avviso di frequenza del NAM).

- [ ] **Step 1: Test CTest** — renderizza `tests/data/di_riff.wav` (10 s di DI generato dal fixture: accordi sintetici) con un preset che usa il modello di esempio → codice 0, il file di uscita esiste, dura 10 s ± 1 campione, è stereo.
- [ ] **Step 2:** Eseguire → FAIL.
- [ ] **Step 3:** Implementare `render_main.cpp` (lettura e scrittura con `juce::AudioFormatManager`, blocchi da 256).
- [ ] **Step 4:** Eseguire → PASS. Ascoltare a mano `output.wav`: deve suonare come l'ampli del modello.
- [ ] **Step 5: Commit** — `feat(tools): offline render CLI`

---

### Task 9: Processor e app standalone

**Files:**
- Modify: `desktop/src/plugin/PluginProcessor.h/.cpp`
- Test: `desktop/tests/test_processor.cpp`

**Interfaces:**
- Consumes: `SignalChain`, `createParameterLayout`, `Preset`.
- Produces: `class PedalLabProcessor : public juce::AudioProcessor` con `juce::AudioProcessorValueTreeState apvts` (layout del Task 6); bus d'ingresso mono e uscita stereo; `LoadResult loadNam(const juce::File&)`, `LoadResult loadIr(const juce::File&)`, `ImportReport loadPreset(const juce::File&)`, `bool savePreset(const juce::File&, const juce::String& name)`; `getStateInformation`/`setStateInformation` salvano parametri **e** percorsi NAM/IR (riaperta l'app, il suono è lo stesso); `getLatencySamples` riporta la latenza della convoluzione.
  Standalone: la finestra delle impostazioni audio di JUCE permette di scegliere ASIO/WASAPI, ingresso, uscita, frequenza e buffer.

- [ ] **Step 1: Test**
  - `state round trip`: imposta parametri e percorsi, `getStateInformation` → nuovo processor `setStateInformation` → parametri uguali, `hasModel()` true.
  - `processBlock handles mono in stereo out`: buffer 1 in / 2 out con tutti i blocchi spenti → L = R = ingresso.
- [ ] **Step 2:** Eseguire → FAIL.
- [ ] **Step 3:** Implementare il processor.
- [ ] **Step 4:** Eseguire → PASS.
- [ ] **Step 5: Verifica manuale (utente, con chitarra):** avviare `Pedal Lab.exe`, Opzioni → Impostazioni audio → ASIO, buffer 128 → la chitarra si sente pulita senza crepitii. Annotare la latenza mostrata.
- [ ] **Step 6: Commit** — `feat(app): audio processor and standalone app`

---

### Task 10: Interfaccia web incorporata

**Files:**
- Modify: `desktop/src/plugin/PluginEditor.h/.cpp`
- Create: `desktop/ui/index.html`, `desktop/ui/app.js`, `desktop/ui/style.css` (stili presi da `index-v2.html`: token `:root`, pedali `.blk`, fader `.prm`, display LCD, header con LED)
- Test: `desktop/tests/test_bridge.cpp`

**Interfaces:**
- Consumes: `PedalLabProcessor`.
- Produces: `juce::WebBrowserComponent` (backend WebView2, risorse servite da `juce::BinaryData` tramite `withResourceProvider`) con queste funzioni native, tutte con risposta JSON:
  - `getState()` → `{params:{ID:valore}, nam:{path, sampleRate, warning}, ir:{path, length, sampleRate}, latencyMs}`
  - `setParam(id, value)` → `{ok}` (passa per `apvts`, così host e automazioni restano coerenti)
  - `chooseAndLoad(kind /*"nam"|"ir"*/)` → apre `juce::FileChooser` nativo, restituisce il `LoadResult` come JSON
  - `loadPreset()` / `savePreset(name)` → `ImportReport` / `{ok, path}`
  - `openAudioSettings()` (solo standalone)
  Eventi verso la pagina: `levels` `{in, out}` a 30 Hz, `paramChanged` `{id, value}` quando un parametro cambia dall'host.
  Pagina: catena orizzontale di 6 pedali (Gate, NAM, IR, EQ, Delay, Reverb) con LED on/off; clic su un pedale apre i suoi fader; barra in alto con preset, carica NAM/IR, impostazioni audio, meter in/out e latenza; avvisi (frequenza del NAM, file mancanti, blocchi non supportati) nello stile `.warn` di Pedal Lab.

- [ ] **Step 1: Test** — `bridge setParam updates apvts`: chiamare l'handler nativo di `setParam("dly_time", 500)` → `apvts` restituisce 500; `getState` contiene `"dly_time":500`. `bridge rejects unknown id`: `setParam("xyz", 1)` → `{ok:false}`.
- [ ] **Step 2:** Eseguire → FAIL.
- [ ] **Step 3:** Implementare editor, bridge e pagina.
- [ ] **Step 4:** Eseguire → PASS.
- [ ] **Step 5: Verifica manuale:** dall'app caricare un `.nam` "amp + cab" e suonare; spegnere/accendere i pedali senza click; caricare un `.nam` a 48 kHz con la scheda a 44,1 kHz → compare l'avviso; importare un preset esportato da Pedal Lab web → appare l'elenco dei blocchi non supportati.
- [ ] **Step 6: Commit** — `feat(ui): embedded web interface with native bridge`

---

### Task 11: Installer e documentazione

**Files:**
- Create: `desktop/installer/pedallab.iss`, `desktop/README.md`
- Modify: `README.md` (radice: sezione "Pedal Lab Desktop")

**Interfaces:**
- Consumes: gli artefatti Release del Task 0.
- Produces: `PedalLab-Setup-0.1.0.exe` che installa `Pedal Lab.exe` in `Program Files\Pedal Lab`, il VST3 in `Common Files\VST3`, crea collegamento nel menu Start e disinstallazione; verifica la presenza del runtime WebView2 e, se manca, rimanda al download ufficiale Microsoft.

- [ ] **Step 1:** Scrivere `pedallab.iss` (versione `0.1.0`, AppId GUID fisso generato una volta).
- [ ] **Step 2:** Run: `"%ProgramFiles(x86)%\Inno Setup 6\ISCC.exe" desktop\installer\pedallab.iss` → Expected: `Successful compile` e il file setup in `desktop/installer/Output/`.
- [ ] **Step 3: Verifica manuale:** installare, avviare dal menu Start, aprire il VST3 in una DAW (es. Reaper), disinstallare → nessun file rimasto in Program Files.
- [ ] **Step 4:** `desktop/README.md`: compilazione, ASIO SDK, uso del render tool, limiti dell'MVP, licenza JUCE da verificare prima di distribuire.
- [ ] **Step 5: Commit** — `build: Windows installer and docs`

---

## Piani successivi (non in questo piano)

- **Piano 2 — Ponte MIDI verso le pedaliere:** uscita MIDI dall'app (Program Change per il preset, Control Change per accendere/spegnere i blocchi), tabella di mappatura per dispositivo configurabile dall'utente (i numeri CC del GP-50 vanno presi dal manuale).
- **Piano 3 — Editing via USB:** solo dopo aver decifrato il protocollo di un modello alla volta (cattura del traffico USB del software ufficiale + Laboratorio formato).
- **Piano 4 — Più blocchi e catena libera:** drive, compressore, modulazioni, ordine modificabile, ricampionamento NAM; schede Riferimenti e Guida dentro l'app.
