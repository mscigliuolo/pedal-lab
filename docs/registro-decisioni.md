# Registro decisioni — Pedal Lab Desktop

Righe "Ruling:" = decisioni prese durante il piano; "minor (deferred)" = problemi piccoli rinviati.
Build e test: `desktop/scripts/bt.sh [filtro-ctest]` (prima stava in .superpowers/, non versionato).

# SDD ledger — plan: docs/superpowers/plans/2026-12-07-pedal-lab-desktop.md
Spec: docs/superpowers/specs/2026-12-07-pedal-lab-desktop-design.md
Setup: Ruling: lavoro sul branch `desktop-mvp` invece di un worktree — repo appena creato, nessun remoto, utente ha scelto Native — costo se sbagliato: nessuno, il merge su main resta una scelta dell'utente.
Setup: Ruling: ASIO SDK non ancora scaricato (serve download da Steinberg, da autorizzare) → build con PEDALLAB_ASIO=OFF (solo WASAPI) — costo: latenza più alta finché non si aggiunge l'SDK; l'opzione CMake lo abilita senza modifiche al codice.
Pre-flight: T4 produce LoadResult → T5 consuma: coerente.
Pre-flight: T1–T5 producono i blocchi → T6 SignalChain consuma: firme coerenti (prepare/process/reset; IrBlock/NamBlock process mono in place).
Pre-flight: T6 produce ID parametri/ChainParams → T7 Preset consuma: mappatura web→ID esplicita nel piano, coerente.
Pre-flight: T6+T7 → T8 render tool e T9 processor: coerenti (loadPresetFile, SignalChain).
Pre-flight: T9 produce loadNam/loadIr/loadPreset/savePreset → T10 bridge consuma: coerente.
Setup: Ruling: dopo il motore, l'interfaccia vera avrà una fase dedicata (richiesta utente) — nel Task 10 solo bridge funzionante + UI essenziale — costo: nessuno, la grafica viene rifatta comunque.
Task 0: Ruling: JUCE fissato a 8.0.18-security (ultima 8.x; esiste la 9.x ma la spec dice JUCE 8) — costo: aggiornamento a 9 da valutare in seguito.
Setup: Ruling: nuovi requisiti utente (UI responsive, telefono come telecomando via rete locale, app mobile) aggiunti alla spec; nel Task 10 il bridge usa messaggi JSON indipendenti dal trasporto così il Piano 5 li riusa via WebSocket — costo: minimo.
Task 0: complete (commits bfa68f6..041bcdb, tests: ctest --test-dir desktop/build -C Release → Total Test time (real) =   0.03 sec)
Task 1: complete (commits 041bcdb..90f4679, tests: desktop/scripts/bt.sh → 100% tests passed out of 4)
Task 2: complete (commits 90f4679..17334a1, tests: desktop/scripts/bt.sh → 100% tests passed out of 7)
Task 3: Ruling: juce::Reverb moltiplica dry×2 e wet×3 internamente → dryLevel=(1-mix)/2, wetLevel=mix/3 (il piano diceva wet=mix, dry=1-mix) e bypass completo a mix 0 per avere uscita = ingresso — costo se sbagliato: livello del riverbero diverso da quello atteso, si ritocca la scala.
Task 3: complete (commits 17334a1..c72d518, tests: desktop/scripts/bt.sh → 100% tests passed out of 12)
Task 4: Ruling: low cut a 20 Hz e high cut a 20 kHz = filtro disattivato (il test "cut al minimo/massimo è trasparente" non può passare con un passa-basso reale a 20 kHz) — costo: nessuno, sono gli estremi del range.
Task 4: Ruling: aggiunto IrBlock::latencySamples() (il piano parla di "latenza dichiarata" senza definirla; serve anche al Task 9) e LoadResult spostato in dsp/LoadResult.h (riusato dal Task 5) — costo: nessuno.
Task 4: Ruling: i WAV di test sono generati dal test in una cartella temporanea invece di stare in tests/data — costo: nessuno.
Task 4: complete (commits c72d518..77ed382, tests: desktop/scripts/bt.sh → 100% tests passed out of 16)
Task 5: Ruling: NAM core collegato con $<LINK_LIBRARY:WHOLE_ARCHIVE,…> — le architetture si registrano con inizializzatori statici che il linker scartava ("No config parser registered for WaveNet") — costo: binario un po' più grande.
Task 5: Ruling: std::atomic<std::shared_ptr> su MSVC usa un piccolo spinlock interno (non strettamente lock-free); contesa solo nell'istante dello scambio — costo se sbagliato: rarissimi micro-ritardi durante il caricamento di un modello; alternativa futura: puntatore grezzo + epoch.
Task 5: Ruling: /utf-8 per tutto il progetto + helper tr() per i testi italiani (la "è" veniva corrotta) — corretto anche il messaggio dell'IR — costo: nessuno.
Task 5: complete (commits 77ed382..c9add6b, tests: desktop/scripts/bt.sh → 100% tests passed out of 21)
Task 6: Ruling: ChainParams ha anche set(id,v)/get(id)/defaults() e paramSpecs()/findSpec() come fonte unica dei range — servono a Task 7 (clamp dei preset) e Task 10 (setParam) — costo: nessuno.
Task 6: complete (commits c9add6b..4749695, tests: desktop/scripts/bt.sh → 100% tests passed out of 26)
Task 7: Ruling: ImportReport ha anche ok (bool) ed error (String) — richiesto dal test di loadPresetFile per i formati non riconosciuti (indicazione utente) — costo: nessuno.
Task 7: Ruling: il test "unknown format" chiamava emptyLibrary() due volte, cancellando il file appena scritto → usa una sola cartella — costo: nessuno.
Task 7: Ruling: JSON del formato proprio con "nam":{"path"} e "ir":{"path"} come nei Global Constraints (il brief parlava di namPath/irPath, che restano i nomi dei campi della struct) — costo: nessuno.
Task 7: Ruling: l'import web parte dai default con tutti i blocchi spenti e accende quelli presenti e attivi; VOL usa la prima chiave fra level/volume/gain per out_gain; le etichette dei blocchi non supportati sono Comp/Drive/Amp/Cab/Mod/Wah/Pitch — costo: etichette da allineare se il web usa nomi diversi.
Task 7: complete (commits 4749695..1321c4d, tests: desktop/scripts/bt.sh → exit 0 — 100% tests passed out of 33 (log: task-7-tests.log))
Task 8: Ruling: di_riff.wav non è nei dati ma generato al momento del test da un piccolo eseguibile di test (pedallab_wavtool make-di), che fa anche da lettore ("info") per verificare canali/campioni/bit — CMake da solo non sa leggere WAV — costo: un target in più nei test.
Task 8: Ruling: aggiunto codice di uscita 5 (scrittura fallita) oltre a 0/2/3/4; testati anche 2/3/4 e l'avviso su file mancante — costo: nessuno.
Task 8: Ruling: ascolto manuale non possibile da qui → verificato che l'uscita non sia muta (RMS −42 dB con il modello di prova wavenet.nam); l'ascolto con un modello vero resta all'utente — costo: un problema timbrico passerebbe inosservato.
Task 8: complete (commits 1321c4d..11e6d9a, tests: desktop/scripts/bt.sh → exit 0 — 100% tests passed out of 34 (log: task-8-tests.log))
Task 9: Ruling: i test compilano PluginProcessor.cpp/PluginEditor.cpp dentro pedallab_tests (niente libreria separata, eviterebbe moduli JUCE doppi nel plugin) — costo: dal Task 10 l'editor porta WebView nei test.
Task 9: Ruling: processBlock legge i parametri da puntatori atomici con ID String precostruite (ChainParams::fromApvts allocava stringhe) — costo: nessuno.
Task 9: Ruling: loadPreset riporta al default i parametri assenti dal preset; libreria catture predefinita = Documenti\Pedal Lab (la spec non la fissa) — costo: cartella da spostare se si sceglie altro.
Task 9: Ruling: aggiunto test "save and load preset" e accessori const nam()/ir() in SignalChain — costo: nessuno.
Task 9: Ruling: Step 5 (verifica manuale con chitarra, ASIO buffer 128) resta all'utente; ASIO non compilato (SDK assente) → solo WASAPI; verificato che l'exe parta e resti aperto — costo: crepitii/latenza non verificati.
Task 9: complete (commits 11e6d9a..7ee2113, tests: desktop/scripts/bt.sh → exit 0 — 100% tests passed out of 37 (log: task-9-tests.log))
Task 10: Ruling: JUCE index.js importa ./check_native_interop.js → anche quel file va in BinaryData (era la causa della UI vuota); verificato a mano: catena, fader, latenza, pulsante Impostazioni audio, accensione EQ — costo: nessuno.
Task 10: Ruling: funzioni con finestre native chiamate chooseAndLoad/chooseAndLoadPreset/chooseAndSavePreset (loadPreset/savePreset del bridge prendono un percorso, riusabili via WebSocket); test usano EditorStub.cpp (editor generico) — costo: nessuno.
Task 10: complete (commits 7ee2113..0f3d8d3, tests: desktop/scripts/bt.sh → exit 0 — 100% tests passed out of 41 (log: task-10-tests.log))
Task 11: Ruling: Step 3 (installare/disinstallare, aprire il VST3 in Reaper) resta all'utente: l'installazione chiede i permessi di amministratore (UAC), che l'agente non può accettare; verificato solo Successful compile e Setup da 7,4 MB — costo: errori di percorso dell'installer scoperti solo al primo uso.
Task 11: Ruling: l'installer include anche pedallab-render.exe e il README come LEGGIMI.md; ISCC sta in %LOCALAPPDATA%\Programs\Inno Setup 6 (installazione per utente), il README indica entrambi i percorsi — costo: nessuno.
Task 11: complete (commits 0f3d8d3..fb44778, tests: desktop/scripts/bt.sh → exit 0 — 100% tests passed out of 41 (log: task-11-tests.log))
Final review: self-review (no subagent tool) — l'utente non ha chiesto subagent.
Final: fixed EQ e filtri IR allocavano coefficienti (new) sul thread audio a ogni cambio di valore — test "changing parameters does not allocate on the audio thread" RED (9 allocazioni)→GREEN, suite 42/42.
Final: minor (deferred): un preset senza NAM/IR lascia caricati il modello e l'IR precedenti (i parametri invece tornano ai default).
Final: minor (deferred): il bridge accetta un percorso vuoto o relativo in loadFile/savePreset (via WebSocket): in Debug JUCE lancia un'asserzione; in Release risponde con un errore.
Final: minor (deferred): con la finestra bassa l'intestazione fissa copre la riga dei file NAM/IR finché non si scorre la pagina.

## Beta 0.1.0 (2026-12-23)
Beta: Ruling: licenza AGPLv3 per tutto il repository (scelta dell'utente; richiesta da JUCE se si distribuisce senza licenza commerciale).
Beta: Ruling: l'installer si chiama sempre PedalLab-Setup.exe, così il link releases/latest/download/PedalLab-Setup.exe non cambia; la versione sta nel tag della Release.
Beta: Ruling: un preset (o lo stato dell'host) senza NAM/IR, o con file mancanti o non validi, toglie le catture precedenti; un preset illeggibile lascia tutto com'era.
Beta: fixed i 3 "minor (deferred)" qui sopra: preset senza NAM/IR, percorsi vuoti o relativi nel bridge, intestazione che copriva la riga dei file (ora non è più fissa sotto 560 px di altezza o 600 di larghezza).
Beta: Ruling: ASIO sempre attivo (JUCE_ASIO=1) con gli header inclusi in JUCE 8.0.18, sotto GPLv3; tolta l'opzione PEDALLAB_ASIO. Provato solo con "Realtek ASIO": il driver si apre ma non consegna audio e con il solo ingresso si blocca. Da provare con una scheda audio esterna.
Beta: da osservare: in una prova su 11 circa la finestra si è chiusa dopo ~3 s, senza crash registrato da Windows e senza ripetersi (forse chiusa a mano). Se ricapita, indagare.

## Catena libera 0.2.0 (2026-12-24)
Catena: Ruling: un solo motore a grafo; la Fila è una griglia con una riga, quindi al massimo 12 pedali (24 in Griglia).
Catena: Ruling: al cambio di struttura il volume scende per 5 ms, si scambia il grafo e risale per 5 ms; accensione e spegnimento sfumano in 10 ms. Sfuma anche l'ingresso di delay, riverbero e IR, altrimenti il taglio si risente nell'eco.
Catena: Ruling: un delay o riverbero spento si azzera: alla riaccensione niente echi vecchi (nella 0.1 restavano).
Catena: Ruling: 218 parametri fissi (2 volumi + 24 posti × 9). Gli ID della 0.1 non ci sono più: lo stato salvato si converte, le automazioni no.
Catena: Ruling: Annulla riguarda la struttura e i file; i pedali rimasti tengono le manopole mosse nel frattempo. I volumi delle linee contano come manopole.
Catena: Ruling: un file mancante resta scritto nel preset (il disco può tornare); il pedale lascia passare il segnale. Cambia la scelta della beta 0.1, che toglieva il percorso.
Catena: Ruling: la vecchia SignalChain sta in desktop/tests/legacy come riferimento: i preset v1 devono suonare uguali (differenza < 2e-5).
Catena: Ruling: le catene pronte sono pareggiate in volume (±1,5 dB con rumore a −18 dB), misurate senza NAM né IR caricati.
Catena: Ruling: test in parallelo (ctest -j 8), ognuno con la sua cartella temporanea.
Catena: verificata nell'app vera con mouse e tastiera simulati (360, 800, 1000, 1600 px). Da provare a mano: tocco, chitarra con NAM/IR veri, VST3 in un host.
Catena: Ruling: aiuto nell'app (richiesta dell'utente): tasto "i" su ogni pedale, ingresso, uscita e linee, più Guida con giro guidato e istruzioni. I testi stanno in desktop/ui/help.js; un test verifica che ogni pedale e ogni controllo del catalogo abbia la sua spiegazione. L'area "Impara" con le ricette resta un lavoro a parte.

## Pedali mancanti 0.3.0 (2026-12-24)
Pedali: Ruling: un tipo per ogni effetto (17 nuovi); il selettore di modello c'è solo in Ampli e Cassa, dove le manopole sono le stesse. Spec: docs/superpowers/specs/2026-12-24-pedali-mancanti-design.md.
Pedali: Ruling: niente nomi che risultano marchi: Whammy → "Pitch Bend", Harmonizer → "Armonizzatore" (le chiavi interne restano whammy e harm).
Pedali: Ruling: distorsioni a 8 volte la frequenza, ampli a 4; il ritardo è compensato anche a pedale spento (ChainEngine ritarda il suono diretto).
Pedali: Ruling: il compressore recupera da solo circa metà del volume tolto; i volumi di partenza sono pareggiati entro 4 dB con rumore a −18 dB.
Pedali: Ruling: l'import web crea direttamente la catena (ordine, doppioni, pedali spenti). Prima un preset web diventava sempre la catena fissa di sei pedali.
Pedali: minor (deferred): varianti di delay e riverbero, pre-delay, tono del riverbero e livello dell'IR dei preset web sono ignorati senza avviso.

## Catene per genere 0.4.0 (2026-12-24)
Catene: Ruling: 15 catene per genere con Ampli e Cassa interni, senza nomi di musicisti o band (nomi e marchi sono tutelati).
Catene: Ruling: le nuove catene stanno in fondo all'elenco, così i numeri delle prime 8 non cambiano; l'interfaccia mostra prima i generi.
Catene: Ruling: volumi pareggiati a circa −20 dB con rumore a −18 dB, come le altre; un pedale spento apposta va spiegato nel testo (c'è un test).
Catene: minor (deferred): suoni regolati con le misure, da riascoltare con una chitarra vera.

## Grafica realistica 0.5.0 (2026-12-24)
Grafica: Ruling: le superfici (vernice grinzosa, martellata, a scaglie, liscia, carbonio, alluminio, lamiera, vinile, tela) sono calcolate dall'app in `ui/materials.js`; nessuna immagine esterna né marchio altrui.
Grafica: Ruling: il corpo di ogni pedale è un'immagine creata una volta sola; si ridisegnano solo lancette, luci e schermi (60 fotogrammi al secondo trascinando una manopola).
Grafica: Ruling: in Fila i pedali sono grandi e la pedaliera scorre di lato; in Griglia e negli elenchi c'è la versione piccola senza scritte.
Grafica: Ruling: in Fila si accende e spegne anche con un clic sull'interruttore disegnato; il doppio clic resta.
Grafica: minor (deferred): l'apertura della finestra impiega circa un secondo in più per creare le superfici.

## Aggiornamenti 0.6.0 (2026-12-24)
Aggiornamenti: Ruling: tasto Altro → Aggiornamenti (richiesta dell'utente), solo nell'app: nel plugin l'installer non potrebbe sostituire il VST3 in uso. L'app si collega a GitHub solo quando si apre quella finestra.
Aggiornamenti: Ruling: l'indirizzo del download si costruisce dal tag, mai da un link letto nella risposta; il file si apre solo se dimensione e SHA-256 coincidono con quelli della Release.
Aggiornamenti: Ruling: ogni Release usa il tag `vX.Y.Z`, contiene `PedalLab-Setup.exe` e non è segnata come pre-release, altrimenti l'app e il link "latest" non la trovano.
Aggiornamenti: provato nell'app vera con un finto GitHub locale (versione uguale, nuova, file alterato, annullamento, errori 403 e 404, avvio dell'installer).
Pubblicazione: 0.6.0 pubblica dal 24/12/2026 (repository pubblico, Release v0.6.0, scheda nel Portfolio di BIM News). Tasto Aggiornamenti provato con la Release vera: scarica il file giusto. Installazione reale ancora da provare.
