# Catena libera: Fila e Griglia — Progetto

Data: 2026-12-24 · Stato: approvato in chat ("Approvo, procedi")

"Utente" = richiesto in chat. "Scelta mia" = proposta da confermare con l'approvazione.

## Perché

Oggi la catena ha sei pedali in ordine fisso. L'utente vuole costruirla, salvarla e usare la stessa app sia per imparare sia per suonare in modo professionale.

## Cosa deve fare

- (Utente) Aggiungere, togliere, spostare e accendere i pedali; la catena si salva.
- (Utente) Due modalità: **Fila** (una riga) e **Griglia** (percorsi paralleli, come le pedaliere Fractal).
- (Utente) Una serie di catene pronte e una serie di spazi liberi personalizzabili.
- (Utente) Ogni pedale ha una grafica propria, riconoscibile da cosa fa.

## Fuori da questo lavoro

- I pedali nuovi (compressore, drive, ampli, cassa, modulazioni, wah, pitch): lavoro 2.
- TONE3000: lavoro 3. Area Impara: lavoro 4.
- Telefono come telecomando, MIDI, cambio scena durante il brano.

Non deve diventare: una copia dell'aspetto, dei nomi o dei loghi Fractal; un'app in cui un principiante si trova davanti la griglia vuota.

## Strade considerate

1. **Un solo motore a griglia, due viste** (scelta): la Fila è una griglia con una riga. Stesso suono, un solo formato di preset, un solo codice da provare. Costa di più all'inizio.
2. **Due motori separati**: Fila pronta prima, ma doppio codice e rischio di suoni diversi tra le modalità.
3. **Solo Fila, Griglia dopo**: più veloce, ma motore e preset andrebbero rifatti.

L'utente ha chiesto entrambe le modalità; la strada 1 è una scelta mia.

## Come si usa

```text
[Fila | Griglia]   Preset 07 «Ambient mio»   [Salva] [Annulla]      CPU 23%

FILA      [Gate]─[NAM]─[IR]─[EQ]─[Delay]─[Riverbero]─(+)

GRIGLIA   [Gate]─┬─[NAM 1]─[IR 1]─┬─[EQ]─[Delay]─[Riverbero]
                 └─[NAM 2]─[IR 2]─┘

DELAY  (Tempo)  (Feedback)  (Mix)            acceso ⏻   duplica   elimina
```

- **Fila:** (+) apre l'elenco dei pedali; si trascina per spostare. Al tocco e da tastiera ci sono anche i comandi "sposta a sinistra/destra".
- **Griglia:** 4 righe × 12 colonne. Si mette un pedale in una casella e lo si collega a uno o più pedali delle colonne successive. Il segnale va solo da sinistra a destra, quindi non si possono creare anelli. Dove più linee arrivano allo stesso punto si sommano; ogni ingresso ha il suo volume.
- **Da Fila a Griglia:** sempre possibile, il suono non cambia.
- **Da Griglia a Fila:** immediato se c'è un solo percorso. Se ci sono percorsi paralleli l'app avvisa e crea una copia con il percorso principale (quello più in alto); l'originale resta intatto.
- **Annulla** riporta indietro le ultime 20 modifiche alla catena.

## Preset

- **Catene pronte** (sola lettura, incluse nell'app). Nel lavoro 1 usano i sei pedali di oggi: Clean, Crunch, Lead, Ambient in Fila; Due ampli, Due casse, Asciutto + effetti, Doppio delay in Griglia. Il lavoro 2 le completa.
- NAM e IR non sono inclusi per motivi di licenza: la catena pronta mostra "scegli un suono" sui blocchi vuoti, che nel frattempo lasciano passare il segnale.
- **Spazi liberi:** 32, divisi in 8 banchi da 4. Si possono salvare, rinominare, copiare, svuotare. Modificare una catena pronta e salvarla la mette in uno spazio libero.
- Sono file JSON in `Documenti\Pedal Lab\preset`. Restano "Esporta" e "Importa".
- Prima di sovrascrivere o di lasciare modifiche non salvate, l'app chiede.

## Grafica dei pedali

Grafica nostra, coerente con quella attuale. Forma e colore dicono la funzione; le manopole sono uguali ovunque.

| Famiglia | Aspetto |
|---|---|
| Dinamica (gate) | pedale basso con spia di livello |
| Ampli (NAM) | testata con griglia |
| Cassa (IR) | cassa con cono |
| EQ | pannello con cursori verticali |
| Ambiente (delay, riverbero) | pedale largo con piccolo display |

Il lavoro 2 aggiunge le altre famiglie con lo stesso criterio. Il nome della funzione è sempre scritto: il colore da solo non basta.

## Regole tecniche

- **Limiti:** 24 blocchi, di cui al massimo 2 NAM e 4 IR. L'app mostra il carico della CPU e avvisa sopra il 70%.
- **Stereo:** il segnale parte mono e diventa stereo dal primo blocco stereo. NAM somma in mono e l'app lo segnala; gli altri blocchi conservano lo stereo. EQ e IR, oggi mono, vanno estesi.
- **Percorsi paralleli allineati:** se un blocco introduce ritardo, gli altri percorsi vengono compensati.
- **Cambi mentre si suona:** la nuova catena si prepara fuori dal thread audio e si scambia con una dissolvenza breve. I pedali non toccati conservano il loro stato (code di delay e riverbero). Nessuna allocazione nel thread audio.
- **Automazione VST3:** i parametri di un plugin devono essere fissi. Ci sono quindi 24 posti, ognuno con accensione e 8 controlli generici, più volume di ingresso e uscita. Un pedale tiene il suo posto anche quando viene spostato.
- **Formato preset v2:** modalità, elenco dei blocchi (id, tipo, modello, riga, colonna, acceso, valori, file) ed elenco dei collegamenti con volume. I file v1 e quelli di Pedal Lab web si aprono come Fila e suonano come prima.
- **File rovinati:** blocchi sconosciuti sono segnalati e saltati; collegamenti non validi sono scartati; se il file è illeggibile resta il suono corrente.
- Tutte le operazioni passano dal bridge a messaggi, così il telefono (Piano 5) le potrà usare.

## Quando è finito

- Un preset v1 dà la stessa uscita di prima, a parte differenze di arrotondamento.
- Fila e Griglia con gli stessi pedali danno la stessa uscita.
- Due percorsi uguali sommati si allineano al campione.
- Aggiungere, togliere e spostare pedali mentre l'audio scorre non produce click, NaN o allocazioni nel thread audio.
- Salva e riapri restituisce la stessa catena; vale anche per lo stato del VST3.
- L'interfaccia si usa con mouse, tocco e tastiera, da 360 px di larghezza in su.
- I test attuali restano verdi.

## Lasciato a chi costruisce

Struttura del codice, durata della dissolvenza, disegno dei singoli pedali, valori delle catene pronte (da rifinire a orecchio con l'utente).

## Rapporto con la beta 0.1.0

Questo lavoro sta nel ramo `catena-libera`, partito da `beta-0.1`. La beta non dipende da questo e può uscire prima; la catena libera sarà la versione 0.2.0.
