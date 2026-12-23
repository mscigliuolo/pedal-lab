# Pedal Lab

Ambiente per modificare e organizzare i preset di una pedaliera multieffetto (Valeton, Sonicake, Hotone…), pensato per passare in seguito ai profili **NAM** (Neural Amp Modeler) con le **IR**.

Si apre con un doppio clic su `index.html`. Non serve installare niente né essere online.

## Cosa fa oggi

| Scheda | A cosa serve |
|---|---|
| **Preset** | Libreria di preset con ricerca per nome e tag. Catena del segnale a blocchi (gate, comp, drive, ampli, NAM, cab, IR, EQ, modulazioni, delay, riverbero, volume) che puoi riordinare, accendere e spegnere. Ogni parametro ha il suo slider. Note e fonte per ogni preset. |
| **Catture NAM / IR** | Trascina file `.nam` e `.wav`: legge i metadati (ampli catturato, tipo, autore, sample rate, durata della IR…) e li rende assegnabili ai blocchi NAM e IR. |
| **Dispositivo** | Inserisci i limiti della tua pedaliera (blocchi massimi, supporto NAM/IR, sample rate, lunghezza IR). L'editor ti avvisa quando un preset non è trasferibile. |
| **Laboratorio formato** | Visualizzatore esadecimale e confronto tra due file, per capire com'è fatto il file di preset della pedaliera (vedi sotto). |

### Novità in `index-v2.html` (grafica "hardware da studio")

| Funzione | Cosa fa |
|---|---|
| **Riferimenti** | Cerca dentro le trascrizioni dei video (`trascrizioni/`): filtri per canale e argomento, minuto del passaggio, settaggi citati, *Crea bozza di preset* da un video. Solo per uso locale: contiene testi di terzi, non va pubblicata. |
| **Avvisi sull'ordine della catena** | Gate/wah/pitch all'inizio, compressore e drive, delay prima del riverbero, modulazioni dopo ampli e cab: ogni avviso ha un link discreto al video di riferimento. |
| **Profili noti** (scheda Dispositivo) | Valeton GP-5, GP-50, Sonicake Smart Box, con la regola "il NAM spegne AMP e CAB": servono catture con cassa inclusa. |
| **Template dai video** | *+ Da template*: ordine consigliato, clean GP-50, shimmer, NAM su pedaliera compatta. |
| **Export per pedaliera** | Accanto a *Esporta*: scegli il dispositivo e ottieni una scheda `.txt` (slot per slot, file da caricare, cosa non è trasferibile) più un `.json`. Il file nativo arriverà quando il formato sarà decifrato nel Laboratorio. |

Quando aggiungi trascrizioni, rigenera l'indice:

```
python strumenti/indicizza_trascrizioni.py
```

### Dove finiscono i dati

- La libreria si salva **nel browser** (localStorage) a ogni modifica. Se cancelli i dati del browser o apri il file con un browser diverso, non la ritrovi.
- **Fai backup** con *Esporta libreria*: ottieni un `.json` che reimporti con *Importa…*.
- I file `.nam` e `.wav` **non** vengono copiati: si salvano solo i metadati. Tieni i file veri in `catture/nam` e `catture/ir`.

## Capire il formato della tua pedaliera

I file di preset di Valeton, Sonicake e Hotone sono quasi sempre binari e senza documentazione. Il metodo per decifrarli è questo:

1. Dal software ufficiale esporta un preset → `A`.
2. Cambia **un solo** parametro di un valore noto (es. Gain da 50 a 65) ed esporta di nuovo → `B`.
3. In *Laboratorio formato* carica A e B: i byte evidenziati codificano quel parametro.
4. Usa *Cerca un valore* (es. `65`) per vedere se è salvato come byte, intero a 16 bit o float.
5. Ripeti per i parametri e i blocchi che ti interessano e annota gli offset.

Quando la mappa è abbastanza completa, si può aggiungere un importatore/esportatore nel formato nativo. Così i preset passano da Pedal Lab alla pedaliera e viceversa.

## Pedal Lab Desktop

Nella cartella `desktop/` c'è un'app Windows (più plugin VST3) che suona davvero: prende la chitarra dalla scheda audio e la fa passare in noise gate → NAM → IR → EQ → delay → riverbero, in tempo reale. Apre anche i preset esportati da questa pagina (i blocchi che non gestisce vengono elencati e ignorati).

Installazione, compilazione, ASIO, render offline e limiti: vedi [desktop/README.md](desktop/README.md).

---
## Roadmap verso NAM

1. **Ora**: catalogare le catture `.nam` e le IR, costruire preset "ibridi" e verificare la compatibilità con il dispositivo.
2. **Formato nativo**: importare ed esportare i file della pedaliera (dopo il lavoro in *Laboratorio*).
3. **Ascolto sul PC**: riprodurre la catena NAM + IR dal browser o con il plugin NAM, per provare le catture prima di caricarle.
4. **Template da riferimenti**: preset di partenza ricavati da appunti e trascrizioni di video (stili, settaggi tipici).

## Struttura

```
index.html      l'applicazione (HTML + CSS + JS in un unico file)
catture/nam     i tuoi file .nam
catture/ir      le tue risposte all'impulso .wav
riferimenti/    appunti, link e indice-trascrizioni.js (generato)
trascrizioni/   trascrizioni dei video (.txt/.vtt) + _elenco.txt per canale
strumenti/      indicizza_trascrizioni.py
```

## Licenza

[AGPLv3](LICENSE). Le librerie usate dall'app desktop hanno le loro licenze: vedi [desktop/LICENZE-TERZE-PARTI.txt](desktop/LICENZE-TERZE-PARTI.txt).
