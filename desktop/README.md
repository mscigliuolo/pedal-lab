# Pedal Lab Desktop (MVP)

App Windows (più plugin VST3) che elabora la chitarra in tempo reale:

**noise gate → NAM → IR → EQ → delay → riverbero**

I preset sono file JSON. L'app apre anche i preset esportati da Pedal Lab web.

## Installare

Avvia `PedalLab-Setup-0.1.0.exe`. Il programma di installazione:

- mette `Pedal Lab.exe` (e lo strumento `pedallab-render.exe`) in `C:\Program Files\Pedal Lab`;
- se lo scegli, mette il plugin in `C:\Program Files\Common Files\VST3\Pedal Lab.vst3`;
- crea il collegamento nel menu Start e la voce di disinstallazione;
- controlla che ci sia **Microsoft Edge WebView2 Runtime**, che serve all'interfaccia. Su Windows 11 c'è quasi sempre. Se manca, ti porta alla pagina ufficiale Microsoft per scaricarlo.

Le tue catture vanno in `Documenti\Pedal Lab\catture\nam` (file `.nam`) e `Documenti\Pedal Lab\catture\ir` (file `.wav`). È la cartella che l'app apre di default ed è dove cerca i file quando importi un preset di Pedal Lab web.

## Usare l'app

1. Apri **Impostazioni audio** e scegli la scheda audio, l'ingresso della chitarra e il buffer (128 campioni è un buon inizio).
2. **Carica NAM** e **Carica IR** per scegliere ampli e cassa.
3. Clicca un pedale per vederne i controlli; il pulsante ⏻ lo accende o lo spegne.
4. **Salva preset** e **Apri preset** salvano e riaprono il suono.

Se il modello NAM è registrato a una frequenza diversa da quella della scheda (per esempio 48000 Hz contro 44100 Hz), l'app suona lo stesso ma mostra un avviso: imposta la scheda alla frequenza del modello.

## Compilare

Servono:

- Windows 11 x64;
- Visual Studio 2022 Build Tools, con il carico di lavoro "Sviluppo di applicazioni desktop C++";
- CMake 3.25 o successivo.

JUCE, NeuralAmpModelerCore, Eigen, Catch2 e l'SDK WebView2 li scarica CMake da solo, con versioni fissate in `cmake/Dependencies.cmake`.

```powershell
cmake -S desktop -B desktop/build
cmake --build desktop/build --config Release --parallel
ctest --test-dir desktop/build -C Release --output-on-failure
```

Risultati in `desktop/build/PedalLab_artefacts/Release/` (`Standalone/Pedal Lab.exe` e `VST3/Pedal Lab.vst3`) e in `desktop/build/Release/pedallab-render.exe`.

### ASIO (latenza più bassa)

Senza ASIO l'app usa WASAPI, che funziona con tutte le schede ma ha più latenza. Per abilitare ASIO:

1. scarica lo **ASIO SDK** dal sito di Steinberg (richiede di accettare la loro licenza);
2. estrailo in `desktop/third_party/asiosdk`, in modo che esista `desktop/third_party/asiosdk/common/iasiodrv.h`;
3. riconfigura con CMake: l'opzione `PEDALLAB_ASIO` si attiva da sola.

### Installer

Con Inno Setup 6 installato, dopo la build Release:

```powershell
& "$env:LOCALAPPDATA\Programs\Inno Setup 6\ISCC.exe" desktop\installer\pedallab.iss
```

(oppure `%ProgramFiles(x86)%\Inno Setup 6\ISCC.exe`, se è installato per tutti gli utenti). Il file finisce in `desktop/installer/Output/`.

## Render offline (`pedallab-render`)

Applica un preset a un file WAV, senza scheda audio. Serve per provare un suono o per confrontare due preset.

```powershell
pedallab-render chitarra-di.wav mio-preset.json risultato.wav --library "$env:USERPROFILE\Documents\Pedal Lab"
```

- L'ingresso viene sommato in mono (come una chitarra); l'uscita è un WAV stereo a 24 bit alla stessa frequenza.
- `--library` serve solo per i preset di Pedal Lab web, che indicano le catture per nome.
- Codici di uscita: `0` riuscito, `2` argomenti sbagliati, `3` ingresso non leggibile, `4` preset non valido, `5` uscita non scrivibile. I file mancanti del preset sono avvisi, non errori.

## Limiti dell'MVP

- Solo Windows x64.
- Un solo modello NAM e una sola IR alla volta; catena fissa (l'ordine dei pedali non si cambia).
- Dai preset di Pedal Lab web vengono importati gate, NAM, IR, EQ, delay, riverbero e volume. Compressore, drive, ampli, cassa, modulazione, wah e pitch non sono supportati: l'app li elenca e li ignora.
- Nessun ricampionamento del modello NAM: la scheda va impostata alla frequenza del modello.
- ASIO solo se compili con l'SDK di Steinberg (vedi sopra).
- L'interfaccia è essenziale; quella definitiva è prevista in una fase successiva.

## Licenze, da verificare prima di distribuire

- **JUCE** è sotto licenza AGPLv3 oppure commerciale. Se distribuisci l'app senza pubblicare il codice sotto AGPLv3, serve una licenza JUCE adatta. Va verificato prima di dare l'installer ad altri.
- **ASIO SDK**: la licenza Steinberg non permette di ridistribuire l'SDK; i binari compilati con ASIO sono ammessi alle loro condizioni.
- **VST3 SDK** (incluso in JUCE): licenza MIT dalla versione 3.8, ma controlla quella della versione usata.
- **NeuralAmpModelerCore** (MIT) ed **Eigen** (MPL2): richiedono di riportare le note di licenza.
- **WebView2**: l'SDK è di Microsoft; il runtime si installa a parte.
