# Pedali mancanti: progetto breve

Stato: richiesto dall'utente ("Procedi con i pedali", 24/12/2026); i dettagli qui sotto li ha scelti l'agente. Parte 2 di 4 dopo la catena libera.

## Scopo

Avere nella catena tutti i tipi di pedale della versione web, ognuno riconoscibile dal disegno, con la spiegazione del tasto "i". Con ampli e cassa interni l'app suona anche senza file NAM e IR.

## Approcci

1. **Un tipo per ogni effetto** (scelto): Overdrive, Distorsore e Fuzz sono pedali diversi, ognuno con le sue manopole e il suo disegno.
2. Un pedale "Drive" con un selettore: meno voci nell'elenco, ma manopole che cambiano significato e un disegno solo. Scartato.
3. Usare solo catture NAM: niente codice nuovo, ma servono file per ogni suono. Scartato.

Il selettore di modello resta dove le manopole sono le stesse: Ampli (Clean, Crunch, Lead, High Gain) e Cassa (1x12, 2x12, 4x12).

## Pedali nuovi

| Gruppo | Pedali |
|---|---|
| Dinamica | Compressore, Sustainer |
| Filtri e pitch | Wah, Armonizzatore, Octaver, Pitch Bend |
| Distorsione | Booster, Overdrive, Distorsore, Fuzz |
| Ampli e casse | Ampli, Cassa |
| Modulazione | Chorus, Phaser, Flanger, Tremolo |
| Volume | Volume |

Le chiavi delle manopole sono le stesse della versione web, così i preset web si importano senza tabelle di conversione.

## Regole

- Nessun nome o marchio di prodotti reali: modelli generici, suoni costruiti da noi.
- Distorsioni e ampli lavorano a 4 o 8 volte la frequenza (sovracampionamento), per evitare suoni metallici indesiderati. Il ritardo è compensato fra percorsi paralleli.
- Manopole senza scatti; cambio di modello con una breve dissolvenza; nessuna allocazione nel thread audio.
- Con i valori di partenza il volume resta vicino a quello d'ingresso.
- Import web: si tengono ordine, doppioni e pedali spenti. Il blocco Volume diventa un pedale al suo posto.
- Il Chorus esce in stereo, come il riverbero: un NAM messo dopo riporta in mono e l'app lo segnala.
- Il Wah ha in più "Automatico": il filtro segue la forza della mano, perché al PC spesso manca un pedale di espressione.

## Fuori da questo lavoro

Varianti di delay e riverbero (nastro, molla…), pedale di espressione MIDI, catene per genere, TONE3000.

## Verifica

Test per ogni pedale (comportamento misurato, volume, valori estremi, allocazioni), import web, spiegazioni complete, prova nell'app vera.
