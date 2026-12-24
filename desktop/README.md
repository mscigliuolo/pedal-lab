# Pedal Lab Desktop (beta 0.6.0)

App Windows (più plugin VST3) che elabora la chitarra in tempo reale:

La catena è libera: aggiungi, togli e sposti i pedali come vuoi, in due viste:

- **Fila**: un pedale dopo l'altro. È il modo più semplice per imparare.
- **Griglia**: 4 righe per 12 colonne, con percorsi paralleli che si dividono e si riuniscono (due ampli, due casse, effetti accanto al suono asciutto).

I pedali sono 23:

- **Dinamica**: gate, compressore, sustainer
- **Filtri e pitch**: wah (anche automatico), armonizzatore, octaver, pitch bend
- **Distorsione**: booster, overdrive, distorsore, fuzz
- **Ampli e casse**: ampli (4 modelli), NAM, cassa (3 modelli), IR
- **Altro**: EQ, chorus, phaser, flanger, tremolo, delay, riverbero, volume

Con Ampli e Cassa si suona subito, senza file. Per il suono di un ampli vero carica una cattura NAM e una IR.

Ci sono 23 catene pronte e 32 spazi per salvare le tue. 15 sono per genere (blues, rock, metal, funk, country, jazz, reggae, surf…) e suonano senza file; le altre 8 sono pensate per le tue catture NAM e IR. Il tasto "i" di ognuna spiega perché suona così. L'app apre anche i preset della versione 0.1 e quelli esportati da Pedal Lab web.

## Installare

Avvia `PedalLab-Setup.exe`. L'installer non è firmato, quindi Windows può mostrare un avviso di sicurezza: scaricalo solo dalle Release di questo repository. Il programma di installazione:

- mette `Pedal Lab.exe` (e lo strumento `pedallab-render.exe`) in `C:\Program Files\Pedal Lab`;
- se lo scegli, mette il plugin in `C:\Program Files\Common Files\VST3\Pedal Lab.vst3`;
- crea il collegamento nel menu Start e la voce di disinstallazione;
- controlla che ci sia **Microsoft Edge WebView2 Runtime**, che serve all'interfaccia. Su Windows 11 c'è quasi sempre. Se manca, ti porta alla pagina ufficiale Microsoft per scaricarlo.

Le tue catture vanno in `Documenti\Pedal Lab\catture\nam` (file `.nam`) e `Documenti\Pedal Lab\catture\ir` (file `.wav`). È la cartella che l'app apre di default ed è dove cerca i file quando importi un preset di Pedal Lab web.

## Aggiornare

Nell'app apri **Altro → Aggiornamenti**. Se c'è una versione nuova vedi le novità e il tasto **Aggiorna ora**: l'app scarica l'installer da questo repository, controlla che sia identico a quello pubblicato (SHA-256), si chiude e avvia l'installazione. Prima chiudi la DAW, se usi il plugin. I tuoi suoni e le catture non vengono toccati.

L'app si collega a GitHub solo quando apri quella finestra. In alternativa scarica a mano l'ultimo `PedalLab-Setup.exe`.

## Usare l'app

1. Apri **Altro → Impostazioni audio** e scegli la scheda audio, l'ingresso della chitarra e il buffer (128 campioni è un buon inizio).
2. Clicca il nome in alto per aprire l'elenco: parti da una catena pronta o da uno dei tuoi spazi.
3. Clicca un pedale per regolarlo. Nei pedali NAM e IR premi **Scegli un suono** per caricare la cattura dell'ampli e la cassa.
4. Il **+** aggiunge un pedale. Per spostarlo trascinalo, oppure usa le frecce nel pannello.
5. In Griglia trascina il pallino a destra di un pedale sul pedale da collegare (o usa **Collega a…**). Clicca una linea per cambiarne il volume o scollegarla.
6. **Salva** mette la catena in uno dei 32 spazi; **Annulla** torna indietro fino a 20 modifiche. In **Altro** trovi Importa ed Esporta.

Non sai a cosa serve un pedale? Premi il tasto **i** accanto al suo nome. In **Guida** trovi un giro guidato di un minuto e le istruzioni.

Manopole: trascina su o giù, con Maiusc per andare piano; doppio clic per il valore di partenza; oppure scrivi il numero. Tasti: Canc elimina il pedale, Alt + frecce lo sposta, Ctrl+Z annulla, Ctrl+S salva.

Limiti di una catena: 24 pedali (12 in Fila), di cui al massimo 2 NAM, 4 IR, 4 ampli e 4 pedali di pitch per tipo. Se la CPU supera il 70% l'app avvisa.

I 32 spazi sono file in `Documenti\Pedal Lab\preset` (`01.json` … `32.json`): copiali per farne una copia di sicurezza.

Nel plugin VST3 l'automazione usa parametri fissi: ogni pedale ha un posto (Pedale 1 … 24) con acceso/spento e 8 controlli, e lo mantiene quando lo sposti. I progetti salvati con la 0.1 ritrovano il suono, ma le automazioni vanno ricollegate.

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

ASIO è sempre incluso: non serve scaricare lo SDK di Steinberg, perché JUCE contiene già i file necessari (usati sotto GPLv3). Per usarlo serve il driver ASIO **della tua scheda audio**: installalo dal sito del produttore, poi in **Impostazioni audio** scegli il tipo di dispositivo `ASIO`.

Evita "Realtek ASIO", il driver delle schede integrate nei PC: nelle prove non ha trasmesso audio e può bloccarsi. Senza un driver ASIO della scheda, usa `Windows Audio`.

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
- I modelli NAM sono mono: dopo un riverbero o un chorus sommano il segnale a mono (l'app lo segnala).
- Dai preset di Pedal Lab web si importa tutta la catena. Non hanno effetto le varianti di delay e riverbero (nastro, molla…), il pre-delay e il tono del riverbero e il livello dell'IR.
- I pedali di pitch lavorano meglio su note singole: con gli accordi il suono può tremolare.
- Nessun ricampionamento del modello NAM: la scheda va impostata alla frequenza del modello.
- ASIO non ancora provato con una scheda audio esterna.

## Licenze

Pedal Lab è software libero sotto **AGPLv3** (file `LICENSE` nel repository, `LICENZA.txt` nell'app installata), senza alcuna garanzia. Il codice sorgente è su https://github.com/mscigliuolo/pedal-lab.

JUCE è usato sotto AGPLv3. I testi delle licenze delle altre librerie (NeuralAmpModelerCore, Eigen, VST3 SDK, WebView2 e altre) sono in `LICENZE-TERZE-PARTI.txt`; si rigenera con `desktop/scripts/licenze.sh` quando cambia una dipendenza.
