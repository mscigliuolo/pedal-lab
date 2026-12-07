# Pedal Lab Desktop — Specifica (MVP)

Data: 2026-12-07 · Stato: approvata in chat ("Sì, prepara il piano")

## Obiettivo

Un'app installabile per Windows che elabora la chitarra in tempo reale tramite la scheda audio del PC (o un mixer/una pedaliera usata come interfaccia USB). Carica catture NAM e IR e ha una catena di effetti con i preset di Pedal Lab. Lo stesso codice produce anche un plugin VST3.

## Decisioni

- **Strada scelta:** il software elabora l'audio da sé (strada B). Il controllo delle pedaliere via MIDI è un **piano successivo** (Piano 2); l'editing via USB è un piano ancora successivo (Piano 3), solo dopo aver decifrato i protocolli.
- **Piattaforma:** Windows 11 x64. App standalone + VST3 dallo stesso progetto.
- **Linguaggio e framework:** C++20, JUCE 8 (CMake). Licenza JUCE: AGPLv3 per uso personale/open source; per la vendita serve la licenza commerciale (da verificare prima di distribuire).
- **Motore NAM:** NeuralAmpModelerCore (licenza MIT), file `.nam` nativi (nessuna conversione).
- **IR:** convoluzione di JUCE (`juce::dsp::Convolution`), con ricampionamento automatico.
- **Audio:** ASIO (driver della scheda) e WASAPI. Ingresso mono (chitarra), uscita stereo.
- **Interfaccia:** pagina web dentro l'app (WebView2 tramite `juce::WebBrowserComponent`), con la grafica "hardware da studio" di `index-v2.html`.
- **Preset:** JSON proprio (`pedal-lab-desktop-preset`, v1) + **importazione** dei preset esportati da Pedal Lab web (`pedal-lab-preset`, v1).
- **Verifica senza chitarra:** tool a riga di comando `pedallab-render` che applica un preset a un file WAV.

## Catena MVP (ordine fisso)

Ingresso → Noise gate → NAM → IR → EQ 5 bande → Delay → Riverbero → Uscita. Ogni blocco ha un interruttore on/off. I nomi e i range dei parametri coincidono con il catalogo di Pedal Lab web (vedi tabella nel piano).

## Fuori dall'MVP

Controllo pedaliere MIDI/USB, blocchi drive/ampli/cab/modulazioni, ordine della catena modificabile, ricampionamento dei modelli NAM, schede Riferimenti/Guida dentro l'app, firma digitale dell'installer.

## Aggiunte richieste (2026-12-07, dopo l'approvazione)

- **Interfaccia vera e propria in una fase dedicata**, dopo il motore audio. Nell'MVP la UI è solo funzionale.
- **UI adattiva** a PC, tablet e telefono (layout responsive, controlli usabili al tocco).
- **Telefono/tablet come telecomando** (Piano 5): l'app sul PC serve la stessa UI sulla rete locale (HTTP + WebSocket), installabile sul telefono come web app; il bridge del Task 10 va progettato in modo che gli stessi messaggi viaggino sia dentro la WebView sia via rete.
- **App mobile completa** (iOS/Android con motore audio): da valutare dopo, piano separato.

## Requisiti di qualità

- Nessun crash o silenzio caricando file sbagliati: errore chiaro, il modello precedente resta attivo.
- Nessun click o blocco dell'audio quando si carica un NAM/IR mentre si suona.
- Uscita sempre priva di NaN/Inf, con qualsiasi combinazione di parametri.
- Funziona con qualsiasi buffer (anche 1 campione o dimensioni variabili) e a 44,1/48/96 kHz.
