/* Pedal Lab — Guida: dall'analogico al digitale.
   Articoli originali scritti per Pedal Lab, con fonti in fondo a ciascuno.
   Le animazioni sono SVG (SMIL) o widget interattivi (data-widget) gestiti da index-v2.html. */
window.PEDAL_GUIDE = {
updated: '2026-11-20',
articles: [

/* ------------------------------------------------------------------ 1 */
{
id: 'timeline', title: 'Dal valvolare al neurale', kicker: 'Storia', level: 'Base', min: 9,
summary: 'Ottant\'anni di suono di chitarra in quattro rivoluzioni: valvole, transistor, DSP e reti neurali. Cosa è cambiato davvero ogni volta.',
body: `
<p class="lead">Ogni salto tecnologico nel suono di chitarra ha cercato di risolvere lo stesso problema: avere <b>quel</b> suono (la saturazione calda di un ampli valvolare spinto) senza i suoi costi, cioè volume, peso, fragilità e prezzo. La storia è una corsa a catturare un comportamento fisico sempre più complesso con strumenti sempre più astratti.</p>

<figure class="g-fig">
<svg viewBox="0 0 720 150" class="g-svg" role="img" aria-label="Il segnale attraversa quattro epoche: valvola, transistor, chip DSP, rete neurale">
  <path id="tl-path" d="M30 95 H690" class="g-wire"/>
  <g class="g-era" transform="translate(70,95)"><circle r="26" class="g-box"/><path d="M-9 10 V-6 a9 9 0 0 1 18 0 V10 Z" class="g-ico"/><text y="48" class="g-cap">Valvola</text><text y="64" class="g-small">anni '40–'60</text></g>
  <g class="g-era" transform="translate(260,95)"><circle r="26" class="g-box"/><path d="M-10 0 H-2 M2 -10 V10 M2 -4 L10 -10 M2 4 L10 10" class="g-ico"/><text y="48" class="g-cap">Transistor</text><text y="64" class="g-small">anni '60–'80</text></g>
  <g class="g-era" transform="translate(450,95)"><rect x="-22" y="-22" width="44" height="44" rx="5" class="g-box"/><path d="M-12 -12 h24 v24 h-24z M-22 -6 h-6 M-22 6 h-6 M22 -6 h6 M22 6 h6" class="g-ico"/><text y="48" class="g-cap">DSP</text><text y="64" class="g-small">1998 →</text></g>
  <g class="g-era" transform="translate(640,95)"><circle r="26" class="g-box"/><g class="g-ico"><circle cx="-10" cy="-8" r="3"/><circle cx="-10" cy="8" r="3"/><circle cx="10" cy="0" r="3"/><path d="M-7 -8 L7 0 M-7 8 L7 0"/></g><text y="48" class="g-cap">Rete neurale</text><text y="64" class="g-small">2019 →</text></g>
  <circle r="6" class="g-pulse"><animateMotion dur="5s" repeatCount="indefinite"><mpath href="#tl-path"/></animateMotion></circle>
  <path d="M30 40 q 15 -18 30 0 t 30 0 t 30 0 t 30 0 t 30 0 t 30 0 t 30 0 t 30 0 t 30 0 t 30 0 t 30 0 t 30 0 t 30 0 t 30 0 t 30 0 t 30 0 t 30 0 t 30 0 t 30 0 t 30 0 t 30 0 t 30 0" class="g-wave"><animate attributeName="stroke-dashoffset" from="0" to="-120" dur="2s" repeatCount="indefinite"/></path>
</svg>
<figcaption>Lo stesso segnale di chitarra attraversa quattro epoche. Cambia il "motore", l'obiettivo resta il suono.</figcaption>
</figure>

<h3>1. L'era delle valvole (anni '40–'60)</h3>
<p>Il primo amplificatore per chitarra nasce per un motivo pratico: farsi sentire in un'orchestra. Le valvole (tubi a vuoto) erano l'unico dispositivo di amplificazione disponibile. La distorsione era un <i>difetto</i>: si otteneva alzando il volume oltre il previsto, finché gli stadi saturavano. Le valvole però saturano in modo morbido e progressivo, aggiungono armoniche gradevoli e "comprimono" i picchi. Il risultato era piacevole e i chitarristi iniziarono a cercarlo apposta.</p>
<p>Da questo periodo vengono i circuiti che ancora oggi tutti modellano: i Fender "tweed" e poi "blackface", il Vox AC30, i Marshall derivati dal Fender Bassman. Il fatto che il Marshall nasca copiando un Fender è il primo esempio di una storia che si ripete: si parte sempre da un circuito esistente e lo si modifica.</p>

<h3>2. Transistor e pedali (anni '60–'80)</h3>
<p>Il transistor è più piccolo ed economico, funziona a batteria e non scalda. Gli ampli a stato solido dei primi tempi però suonavano duri, perché i transistor tagliano il segnale in modo netto (vedi l'articolo sul clipping). Il vero successo del transistor arriva nei <b>pedali</b>: fuzz all'inizio degli anni '60, poi overdrive e distorsori. Il caso più studiato è il Tube Screamer di fine anni '70: un amplificatore operazionale con due diodi nel feedback che imitano la saturazione morbida delle valvole.</p>
<p class="g-note">È il primo vero "modello": un circuito analogico costruito per <b>comportarsi come</b> un altro circuito, senza esserlo.</p>

<h3>3. L'emulazione analogica (1989)</h3>
<p>Nel 1989 il SansAmp di Tech 21 porta l'idea all'estremo: un pedale tutto analogico che ricrea il suono di un ampli microfonato, cassa compresa, da collegare direttamente al mixer. Per la prima volta l'obiettivo non è "distorcere" ma <b>sostituire l'ampli</b>.</p>

<h3>4. Il DSP: la modellazione digitale (1998 →)</h3>
<p>Con processori di segnale (DSP) abbastanza potenti, l'ampli può essere descritto con equazioni. Il Line 6 POD (1998) rende la modellazione popolare nelle camerette e negli studi. Seguono macchine sempre più potenti, come il Fractal Axe-Fx (2006) e il Line 6 Helix (2015), che simulano i circuiti stadio per stadio: valvole, tone stack, trasformatore, interazione con l'alimentazione.</p>
<p>Nel 2011 il Kemper cambia approccio: invece di simulare il circuito, lo <b>misura</b>. Manda segnali di test nell'ampli reale e ne ricava un "profilo", cioè una fotografia del suono con quelle regolazioni.</p>

<h3>5. Le reti neurali (2019 →)</h3>
<p>Il passo successivo è lasciare che sia una rete neurale a imparare il comportamento dell'ampli ascoltando coppie di registrazioni: segnale pulito in ingresso, suono dell'ampli in uscita. Neural Amp Modeler (NAM) nasce nel 2019 come progetto open source di Steven Atkinson e nel 2022 inizia a battere nei confronti i sistemi commerciali (Kemper, Quad Cortex, ToneX). Nel 2023 nasce ToneHunt, oggi TONE3000, la più grande libreria condivisa di catture. Nel 2026 arriva l'architettura A2, pensata per girare anche su pedaliere economiche.</p>

<div class="g-timeline">
  <div><b>Anni '50</b><span>Fender tweed: la saturazione nasce come "difetto"</span></div>
  <div><b>Anni '60</b><span>Vox AC30, Marshall, primi fuzz a transistor</span></div>
  <div><b>Fine '70</b><span>Tube Screamer: diodi che imitano la valvola</span></div>
  <div><b>1989</b><span>SansAmp: l'ampli emulato in un pedale analogico</span></div>
  <div><b>1998</b><span>Line 6 POD: la modellazione digitale per tutti</span></div>
  <div><b>2006</b><span>Fractal Axe-Fx: simulazione dei circuiti ad alta fedeltà</span></div>
  <div><b>2011</b><span>Kemper: il "profiling" di un ampli reale</span></div>
  <div><b>2019</b><span>Nasce Neural Amp Modeler (open source)</span></div>
  <div><b>2022</b><span>ToneX; NAM supera i sistemi commerciali nei confronti</span></div>
  <div><b>2023</b><span>ToneHunt (oggi TONE3000): libreria condivisa di catture</span></div>
  <div><b>2026</b><span>NAM A2: catture neurali native anche su chip economici</span></div>
</div>

<h3>Cosa ci insegna questa storia</h3>
<ul>
<li><b>Il riferimento è sempre l'analogico.</b> Ogni tecnologia nuova si misura sulla capacità di suonare (e reagire al tocco) come un ampli vero.</li>
<li><b>Si passa da "costruire" a "misurare".</b> All'inizio si progettavano circuiti simili, poi si scrivevano equazioni, oggi si registra l'originale e si lascia imparare una rete.</li>
<li><b>Il costo del calcolo scende.</b> Quello che nel 2006 richiedeva un rack da migliaia di euro oggi gira su un pedale tascabile, anche se a volte in versione "convertita" e semplificata (vedi l'articolo sui file).</li>
</ul>`,
sources: [
 ['Amplifier modeling — Wikipedia (storia, SansAmp 1989, POD)', 'https://en.wikipedia.org/wiki/Amplifier_modeling'],
 ['Past is Present: Amp Modeling and the Contemporary Player — Reverb', 'https://reverb.com/news/past-is-present-amp-modeling-and-the-contemporary-player'],
 ['The History of Multi-Effects: From Rack Units to Smart Amps — Chaos Audio', 'https://chaosaudio.com/blogs/whats-new/the-history-of-multi-effects-from-rack-units-to-smart-amps'],
 ['The History of NAM — Steven Atkinson', 'https://www.neuralampmodeler.com/post/the-history-of-nam'],
 ['Introducing NAM Architecture 2 (A2) — TONE3000', 'https://www.tone3000.com/blog/introducing-neural-amp-modeler-nam-architecture-2-a2']
]
},

/* ------------------------------------------------------------------ 2 */
{
id: 'valvole', title: 'Dentro un ampli valvolare', kicker: 'Elettronica', level: 'Intermedio', min: 12,
summary: 'Preamplificatore, tone stack, invertitore di fase, finale, trasformatore e alimentazione: il viaggio del segnale e dove nasce il "carattere".',
body: `
<p class="lead">Un ampli valvolare è una catena di stadi: alcuni guadagnano, altri attenuano. Il suono nasce da come questi stadi <b>saturano</b> e da come <b>interagiscono</b> fra loro. Per modellarlo bene bisogna capire ogni anello.</p>

<figure class="g-fig">
<svg viewBox="0 0 760 210" class="g-svg" role="img" aria-label="Percorso del segnale in un ampli valvolare con le tensioni a ogni stadio">
  <path id="amp-path" d="M20 120 H740" class="g-wire"/>
  <g transform="translate(60,120)"><rect x="-38" y="-24" width="76" height="48" rx="6" class="g-box"/><text class="g-cap" y="5">Ingresso</text></g>
  <g transform="translate(160,120)"><rect x="-38" y="-24" width="76" height="48" rx="6" class="g-box g-hot"/><text class="g-cap" y="-2">Preamp</text><text class="g-small" y="13">V1A ×43</text></g>
  <g transform="translate(260,120)"><rect x="-38" y="-24" width="76" height="48" rx="6" class="g-box"/><text class="g-cap" y="-2">Tone stack</text><text class="g-small" y="13">perde ~÷34</text></g>
  <g transform="translate(360,120)"><rect x="-38" y="-24" width="76" height="48" rx="6" class="g-box g-hot"/><text class="g-cap" y="-2">Preamp 2</text><text class="g-small" y="13">V1B ×57</text></g>
  <g transform="translate(460,120)"><rect x="-38" y="-24" width="76" height="48" rx="6" class="g-box"/><text class="g-cap" y="-2">Inv. fase</text><text class="g-small" y="13">LTP</text></g>
  <g transform="translate(560,120)"><rect x="-38" y="-24" width="76" height="48" rx="6" class="g-box g-hot"/><text class="g-cap" y="-2">Finale</text><text class="g-small" y="13">push-pull</text></g>
  <g transform="translate(660,120)"><rect x="-38" y="-24" width="76" height="48" rx="6" class="g-box"/><text class="g-cap" y="-2">Trasform.</text><text class="g-small" y="13">÷31 V, ×31 I</text></g>
  <g class="g-volts">
    <text x="60" y="76">37 mV</text><text x="160" y="76">1,6 V</text><text x="260" y="76">47 mV</text><text x="360" y="76">2,7 V</text><text x="460" y="76">~22 V</text><text x="560" y="76">~174 V</text><text x="660" y="76">11 V</text>
  </g>
  <circle r="7" class="g-pulse"><animateMotion dur="4s" repeatCount="indefinite"><mpath href="#amp-path"/></animateMotion><animate attributeName="r" values="4;5;4;7;7;9;9" keyTimes="0;.15;.3;.45;.6;.75;1" dur="4s" repeatCount="indefinite"/></circle>
  <text x="380" y="190" class="g-small">valori misurati su un Fender Deluxe Reverb '65 con segnale di test a 1 kHz (fonte: Rob Robinette)</text>
</svg>
<figcaption>Il punto luminoso è il segnale e cresce dove c'è guadagno. Le etichette mostrano la tensione a ogni stadio.</figcaption>
</figure>

<h3>Il preamplificatore: guadagno di tensione</h3>
<p>Il segnale di un pickup è piccolo: da circa 60–200 mV per un single coil a 200–600 mV per un humbucker, con picchi più alti sulla pennata. Il primo triodo (metà di una 12AX7) lo moltiplica di decine di volte: nell'esempio della figura, da 37 mV a 1,6 V (×43). Ogni stadio successivo può moltiplicare ancora. Gli ampli high gain mettono in fila 3, 4 o 5 stadi così, e a un certo punto il segnale è più grande di quanto lo stadio possa gestire: la valvola <b>satura</b>.</p>
<p>La saturazione di un triodo è <b>asimmetrica</b>: da un lato il segnale si "schiaccia" dolcemente quando la valvola si avvicina all'interdizione, dall'altro quando la griglia diventa positiva e assorbe corrente. Questa asimmetria genera <b>armoniche pari</b> (ottava, ottava più quinta…), percepite come calde e musicali.</p>

<h3>Il tone stack: un filtro che toglie</h3>
<p>Bass, Middle e Treble di un Fender o di un Marshall sono un filtro <b>passivo</b> (resistenze e condensatori): non aggiungono nulla, possono solo togliere. Per questo nell'esempio il segnale crolla da 1,6 V a 47 mV. I controlli <b>interagiscono</b>: girando il Bass cambia anche la risposta dei medi. Il tipico "scavo" sui medi del Fender blackface nasce proprio dalla topologia del circuito. Un buon modello digitale deve riprodurre questa interazione, non tre equalizzatori indipendenti.</p>
<p class="g-note">La posizione del tone stack conta. Prima della distorsione (come in molti ampli high gain moderni) cambia <i>cosa</i> distorce. Dopo, cambia il <i>colore</i> della distorsione già creata. Per questo un EQ messo prima o dopo un blocco ampli suona così diverso.</p>

<h3>L'invertitore di fase (LTP)</h3>
<p>Il finale "push-pull" usa due valvole che lavorano a turno, una sulla semionda positiva e una sulla negativa. Serve quindi un circuito che produca due copie del segnale, una diritta e una capovolta. Il più comune è il <b>long tail pair</b>, che oltre a sdoppiare amplifica (circa ×24 in totale nell'esempio). Qui entra anche la <b>retroazione negativa</b> presa dall'uscita dell'ampli. Il controllo <b>Presence</b> agisce proprio su questa retroazione: togliendo gli acuti dalla retroazione, gli acuti in uscita aumentano.</p>

<h3>Il finale e il trasformatore d'uscita</h3>
<p>Le valvole finali (EL34, 6L6, EL84…) amplificano <b>potenza</b>, cioè tensione e corrente. Producono grandi escursioni di tensione (centinaia di volt) ma poca corrente, mentre l'altoparlante vuole il contrario. Il <b>trasformatore d'uscita</b> fa da "cambio": nell'esempio riduce la tensione di circa 31 volte e aumenta la corrente di altrettanto. Il trasformatore non è perfetto: satura sui bassi, ha risonanze e interagisce con l'impedenza dell'altoparlante, che cambia con la frequenza. Molto del "feel" di un ampli spinto vive qui.</p>
<p>Nel push-pull le armoniche pari delle due metà tendono a cancellarsi, e restano soprattutto le <b>dispari</b>: è il ruggito più aggressivo della distorsione di finale, diverso da quella di preamp.</p>

<h3>L'alimentazione e il "sag"</h3>
<figure class="g-fig g-fig-sm">
<svg viewBox="0 0 520 150" class="g-svg" role="img" aria-label="La tensione di alimentazione cala sugli attacchi forti e risale">
  <text x="10" y="20" class="g-small g-left">Tensione di alimentazione B+</text>
  <path d="M10 50 H510" class="g-grid"/>
  <path class="g-line g-acc" d="M10 50 H80 Q95 50 100 78 T130 58 T170 52 H250 Q262 52 268 86 T300 60 T350 51 H420 Q430 51 436 70 T460 55 T510 50">
    <animate attributeName="stroke-dashoffset" from="600" to="0" dur="3s" repeatCount="indefinite"/></path>
  <g class="g-hits"><rect x="96" y="110" width="6" height="30" rx="2"/><rect x="264" y="100" width="6" height="40" rx="2"/><rect x="432" y="118" width="6" height="22" rx="2"/></g>
  <text x="10" y="145" class="g-small g-left">pennate</text>
</svg>
<figcaption>Più forte è la pennata, più la tensione cala per un istante: il suono si comprime e "fiorisce".</figcaption>
</figure>
<p>Quando suoni forte il finale chiede molta corrente. Se l'alimentazione (soprattutto con raddrizzatore a valvola) non riesce a fornirla subito, la tensione cala per un istante. Il risultato è una compressione naturale e un attacco morbido, che i chitarristi chiamano <b>sag</b> o "bloom". È un comportamento <b>dinamico</b>, che dipende da quanto e da come suoni. Per questo è difficile da catturare con una semplice fotografia del suono.</p>

<h3>Cosa significa per i modeler</h3>
<ul>
<li>Un <b>modello a componenti</b> deve simulare ogni stadio e le loro interazioni (carico, retroazione, alimentazione).</li>
<li>Una <b>cattura</b> (Kemper, NAM, ToneX) registra il risultato complessivo con <i>una</i> regolazione: se giri il Treble dell'ampli vero, serve una nuova cattura (a meno di modelli "parametrici").</li>
<li>Sag e saturazione del trasformatore emergono solo se l'ampli è spinto davvero durante la cattura: le catture fatte a volume basso spesso suonano più "rigide".</li>
</ul>
<p class="g-warn">Attenzione: dentro un ampli valvolare ci sono tensioni letali (centinaia di volt) anche a spina staccata, per via dei condensatori di filtro. Non aprirlo senza preparazione specifica.</p>`,
sources: [
 ['How Amps Work — Rob Robinette (percorso del segnale, guadagno per stadio, LTP, trasformatore)', 'https://robrobinette.com/How_Amps_Work.htm'],
 ['Tube Amp Sag and Preamp vs Power Amp Distortion — Hughes & Kettner', 'https://hughes-and-kettner.com/news/blog-of-tone-tube-amp-sag-and-preamp-vs-power-amp-distortion-explained/'],
 ['Tube Screamer Analysis (livelli tipici dei pickup) — ElectroSmash Archive', 'https://electrosmash.mas-effects.com/tube-screamer-analysis.html']
]
},

/* ------------------------------------------------------------------ 3 */
{
id: 'clipping', title: 'Clipping: perché il suono distorce', kicker: 'Elettronica', level: 'Base', min: 10,
summary: 'Soft, hard e asimmetrico: come la forma del "taglio" decide le armoniche. Con un oscilloscopio interattivo da provare.',
body: `
<p class="lead">Distorcere significa <b>cambiare la forma dell'onda</b>. Quando un circuito non riesce a seguire il segnale oltre un certo livello, ne "taglia" le cime: è il clipping. Il modo in cui le taglia decide quali armoniche nascono, e quindi il carattere del suono.</p>

<div class="g-widget" data-widget="clip"></div>

<h3>Le tre forme fondamentali</h3>
<ul>
<li><b>Soft clipping</b>: la curva si piega gradualmente. È il comportamento delle valvole e dei diodi nel feedback di un amplificatore operazionale (Tube Screamer). Suona morbido e dinamico: suonando piano resta quasi pulito.</li>
<li><b>Hard clipping</b>: oltre la soglia il segnale viene tagliato netto, come un muro. È tipico dei diodi verso massa (RAT, DS-1) e degli stadi a transistor saturati. Produce molte armoniche alte: aggressivo, più "zanzaroso".</li>
<li><b>Asimmetrico</b>: le due semionde vengono tagliate in modo diverso. Nascono armoniche <b>pari</b>, più "calde". Le valvole a singolo stadio sono asimmetriche per natura; nei pedali si ottiene mettendo diodi diversi sui due lati.</li>
</ul>

<h3>Armoniche pari e dispari</h3>
<p>Un'onda simmetrica tagliata produce solo armoniche <b>dispari</b> (3ª, 5ª, 7ª…): la 3ª è un'ottava più una quinta sopra la fondamentale e dà spinta, ma tante armoniche dispari alte suonano dure. L'asimmetria aggiunge le <b>pari</b> (2ª = ottava, 4ª = due ottave), che si fondono con la nota e suonano più piene. Prova nel widget: con "asimmetrico" lo spettro mostra anche le barre pari.</p>

<h3>Il caso Tube Screamer, in numeri</h3>
<p>Nel Tube Screamer la distorsione nasce nel <b>feedback</b> dell'operazionale: due diodi in antiparallelo. Finché il segnale è piccolo i diodi non conducono e lo stadio guadagna da circa 12 (drive al minimo) a circa 118 (drive al massimo). Quando l'uscita supera la tensione di soglia dei diodi, questi iniziano a condurre, la resistenza di feedback crolla e il guadagno scende verso 1. Ne risulta un taglio <b>morbido</b>. Con il drive al minimo, un segnale sotto i ~90 mV di picco resta pulito: ecco perché un single coil suonato leggero "pulisce".</p>
<p class="g-note">Il TS taglia anche i bassi prima di distorcere: lo stadio di clipping contiene un filtro passa-alto intorno ai 720 Hz. È l'origine della famosa "gobba sui medi": distorce soprattutto i medi, così i bassi restano definiti quando lo metti davanti a un ampli già saturo.</p>

<h3>Perché conta per il digitale</h3>
<p>Il clipping crea armoniche che possono superare il limite di frequenza del sistema digitale (metà della frequenza di campionamento). Queste armoniche "rimbalzano" all'indietro come frequenze stonate: è l'<b>aliasing</b>. I buoni modeler lavorano in <b>sovracampionamento</b> (2×, 4×, 8×) proprio negli stadi che distorcono. Ne parla l'articolo sul passaggio dall'analogico al digitale.</p>`,
sources: [
 ['Tube Screamer Analysis — ElectroSmash Archive (diodi nel feedback, guadagno 12–118)', 'https://electrosmash.mas-effects.com/tube-screamer-analysis.html'],
 ['An Analysis of the Ibanez TS-9 Clipping Circuit — Stompbox Electronics', 'https://stompboxelectronics.com/2023/04/03/an-analysis-of-the-ibanez-ts-9-clipping-circuit/'],
 ['Building and Modding a Tube Screamer on a Breadboard (clipping asimmetrico) — Crazy Chicken', 'https://crazychickenguitarpedals.com/guitar-pedal-blog/guitar-pedal-builds/building-and-modding-a-tube-screamer-on-a-breadboard/']
]
},

/* ------------------------------------------------------------------ 4 */
{
id: 'mappatura', title: 'Mappare un circuito: dallo schema ai blocchi', kicker: 'Elettronica', level: 'Avanzato', min: 14,
summary: 'Come si legge uno schema e lo si scompone in blocchi funzionali, e come i modeler trasformano quei blocchi in equazioni (nodi, DK-method, WDF).',
body: `
<p class="lead">Davanti a uno schema elettrico il trucco è non guardare i singoli componenti, ma i <b>blocchi</b>: ogni gruppo di componenti svolge una funzione (buffer, guadagno, filtro, clipping, uscita). Questa "mappa" è anche il primo passo per modellare un circuito in digitale.</p>

<figure class="g-fig">
<svg viewBox="0 0 760 230" class="g-svg" role="img" aria-label="Mappa a blocchi del Tube Screamer con i blocchi che si illuminano in sequenza">
  <path d="M20 110 H740" class="g-wire"/>
  <g transform="translate(95,110)"><rect class="g-box g-seq" x="-62" y="-36" width="124" height="72" rx="8"><animate attributeName="opacity" values=".35;1;1;.35;.35;.35;.35;.35" dur="8s" repeatCount="indefinite"/></rect><text class="g-cap" y="-8">Buffer ingresso</text><text class="g-small" y="10">transistor, guadagno ≈1</text><text class="g-small" y="25">impedenza alta</text></g>
  <g transform="translate(265,110)"><rect class="g-box g-seq" x="-72" y="-36" width="144" height="72" rx="8"><animate attributeName="opacity" values=".35;.35;1;1;.35;.35;.35;.35" dur="8s" repeatCount="indefinite"/></rect><text class="g-cap" y="-8">Stadio di clipping</text><text class="g-small" y="10">op-amp, G = 12…118</text><text class="g-small" y="25">diodi nel feedback · HP 720 Hz</text></g>
  <g transform="translate(445,110)"><rect class="g-box g-seq" x="-62" y="-36" width="124" height="72" rx="8"><animate attributeName="opacity" values=".35;.35;.35;.35;1;1;.35;.35" dur="8s" repeatCount="indefinite"/></rect><text class="g-cap" y="-8">Controllo di tono</text><text class="g-small" y="10">passa-basso + stadio</text><text class="g-small" y="25">attivo (Tone)</text></g>
  <g transform="translate(625,110)"><rect class="g-box g-seq" x="-62" y="-36" width="124" height="72" rx="8"><animate attributeName="opacity" values=".35;.35;.35;.35;.35;.35;1;1" dur="8s" repeatCount="indefinite"/></rect><text class="g-cap" y="-8">Buffer uscita</text><text class="g-small" y="10">Level + transistor</text><text class="g-small" y="25">impedenza bassa</text></g>
  <g class="g-small"><text x="95" y="180">1 · isola il pickup</text><text x="265" y="180">2 · guadagna e distorce</text><text x="445" y="180">3 · colora</text><text x="625" y="180">4 · pilota il cavo</text></g>
  <text x="380" y="215" class="g-small">bypass a interruttori JFET (non mostrato)</text>
</svg>
<figcaption>Lo schema del Tube Screamer ridotto a quattro blocchi. Ognuno si illumina nell'ordine in cui il segnale lo attraversa.</figcaption>
</figure>

<h3>Metodo: come leggere uno schema</h3>
<ol>
<li><b>Trova l'ingresso e l'uscita</b> e segui il percorso del segnale con il dito. Ignora per ora l'alimentazione (le linee a 9 V, i condensatori di filtro).</li>
<li><b>Individua gli elementi attivi</b> (transistor, operazionali, valvole): ognuno è quasi sempre il cuore di un blocco.</li>
<li><b>Guarda cosa c'è intorno</b>: resistenze e condensatori nel feedback di un op-amp decidono guadagno e frequenze, condensatori in serie tagliano i bassi (passa-alto), condensatori verso massa tagliano gli acuti (passa-basso).</li>
<li><b>Cerca le non-linearità</b>: diodi, LED, transistor portati in saturazione. Lì nasce la distorsione.</li>
<li><b>Annota i potenziometri</b>: dicono quali parametri il modello dovrà rendere regolabili.</li>
</ol>

<h3>Esempio di calcolo: il guadagno del TS</h3>
<p>Nello stadio di clipping l'op-amp è in configurazione non invertente. Il guadagno vale <code>G = 1 + Rf / Rg</code>, dove Rf è la resistenza di feedback e Rg quella verso massa. Nel TS Rg = 4,7 kΩ e Rf = 51 kΩ più il potenziometro Drive da 500 kΩ:</p>
<div class="g-formula">Drive al minimo: G = 1 + 51k / 4,7k ≈ <b>12</b><br>Drive al massimo: G = 1 + 551k / 4,7k ≈ <b>118</b><br>Passa-alto su Rg: f = 1 / (2π · 4,7k · 47nF) ≈ <b>720 Hz</b></div>
<p>Con tre formule hai spiegato i due tratti più famosi del pedale: quanto distorce e perché enfatizza i medi.</p>

<h3>Dalla mappa al modello digitale</h3>
<p>Per trasformare il circuito in codice ci sono diversi approcci. Sono gli stessi studiati nella letteratura sul <i>virtual analog</i>:</p>
<ul>
<li><b>Analisi nodale / spazio degli stati</b>: si scrivono le equazioni di Kirchhoff del circuito e si risolvono campione per campione. Il <b>DK-method</b> (Discrete Kirchhoff) è una tecnica nota per farlo in modo efficiente con le non-linearità.</li>
<li><b>Wave Digital Filters (WDF)</b>: ogni componente diventa un piccolo blocco digitale che scambia "onde" con i vicini. È modulare: puoi sostituire un diodo o un potenziometro senza riscrivere tutto.</li>
<li><b>Modelli a blocchi (Wiener–Hammerstein)</b>: si approssima il circuito come filtro lineare → non-linearità statica → filtro lineare. È più semplice ma perde le interazioni dinamiche.</li>
</ul>
<p>Sono tutti approcci <b>white-box</b>: partono dallo schema. Il vantaggio è che i controlli funzionano come sull'originale, il limite è che serve conoscere bene ogni componente (le valvole e i trasformatori sono difficili). L'articolo "Tre modi di imitare un ampli" li mette a confronto con le catture neurali.</p>

<h3>Mappare il tuo pedale</h3>
<p>Il metodo vale anche per i <b>file</b>: nel Laboratorio formato di Pedal Lab mappi i byte di un preset come mapperesti un circuito. Cambi un parametro alla volta, osservi cosa cambia, annoti. È la stessa logica: isolare le funzioni una per una.</p>`,
sources: [
 ['Tube Screamer Analysis — ElectroSmash Archive', 'https://electrosmash.mas-effects.com/tube-screamer-analysis.html'],
 ['ElectroSmash Archive — analisi di pedali, ampli e chip', 'https://electrosmash.mas-effects.com/'],
 ['Differentiable White-Box Virtual Analog Modeling — Esqueda et al., DAFx 2021', 'https://dafx.de/paper-archive/2021/proceedings/papers/DAFx20in21_paper_39.pdf'],
 ['Block-oriented Gray Box Modeling of Guitar Amplifiers — Eichas et al., DAFx 2017', 'https://dafx17.eca.ed.ac.uk/papers/DAFx17_paper_35.pdf'],
 ['Neural Grey-Box Guitar Amplifier Modelling With Limited Data (RNN + DK-method) — Aalto', 'https://aaltodoc.aalto.fi/server/api/core/bitstreams/828b9c66-83b2-4ba8-bee6-2a77ffb1e865/content']
]
},

/* ------------------------------------------------------------------ 5 */
{
id: 'digitale', title: 'Dall\'onda ai numeri: campionamento, latenza, aliasing', kicker: 'Digitale', level: 'Intermedio', min: 11,
summary: 'Cosa succede quando la chitarra entra in un convertitore: frequenza di campionamento, bit, latenza e perché i distorsori digitali hanno bisogno di sovracampionare.',
body: `
<p class="lead">Una pedaliera digitale lavora su numeri. Il convertitore analogico-digitale (ADC) misura la tensione del cavo migliaia di volte al secondo; il processore calcola; il convertitore digitale-analogico (DAC) ricostruisce l'onda. Ogni passaggio ha regole e limiti precisi.</p>

<div class="g-widget" data-widget="sample"></div>

<h3>Frequenza di campionamento</h3>
<p>È quante misure al secondo vengono fatte: 44.100 (44,1 kHz) o 48.000 (48 kHz) sono gli standard. Il teorema di Nyquist dice che si può rappresentare fedelmente solo ciò che sta sotto la <b>metà</b> della frequenza di campionamento: 22 kHz a 44,1 kHz, oltre il limite dell'udito. Per un segnale pulito di chitarra è più che sufficiente.</p>
<p class="g-note">Le pedaliere compatte come Valeton GP-5/GP-50 e Sonicake Smart Box lavorano a 24 bit / 44,1 kHz. Le IR e i NAM pensati per 48 kHz vanno ricampionati, e la pedaliera lo fa al caricamento o tramite il suo software.</p>

<h3>Profondità in bit</h3>
<p>Ogni misura è un numero: con 24 bit ci sono oltre 16 milioni di livelli possibili, per una gamma dinamica teorica di circa 144 dB. In pratica il rumore del convertitore e dei pickup è molto più alto, ma i 24 bit garantiscono margine: puoi tenere il livello d'ingresso prudente senza perdere dettaglio.</p>

<h3>Latenza</h3>
<p>Il processore lavora a blocchi di campioni (buffer). Un buffer di 64 campioni a 48 kHz dura <code>64 / 48.000 ≈ 1,3 ms</code>; a questo si sommano conversione AD/DA (spesso circa 1 ms in totale) ed eventuali blocchi aggiuntivi. Sotto i 5 ms la maggior parte dei chitarristi non avverte ritardo: è come stare a un metro e mezzo dalla cassa, visto che il suono percorre circa 34 cm al millisecondo. Collegare più modeler in serie somma le latenze.</p>

<h3>Aliasing: il problema dei distorsori digitali</h3>
<p>Un distorsore genera armoniche molto alte: una nota a 1 kHz tagliata duramente produce componenti fino a decine di kHz. Tutto ciò che supera la metà della frequenza di campionamento non sparisce: si <b>riflette</b> sotto il limite come frequenze non armoniche, inarmoniche e sgradevoli (quel "frizz" digitale). La soluzione è il <b>sovracampionamento</b>: lo stadio non lineare lavora a 4× o 8× la frequenza, poi si filtra e si torna alla frequenza normale. Costa calcolo, ed è uno dei motivi per cui i modeler economici a volte suonano più "ruvidi" in high gain.</p>

<h3>Il percorso completo</h3>
<figure class="g-fig g-fig-sm">
<svg viewBox="0 0 640 110" class="g-svg" role="img" aria-label="Chitarra, convertitore AD, processore, convertitore DA, uscita">
  <path id="dig-path" d="M20 55 H620" class="g-wire"/>
  <g transform="translate(70,55)"><rect x="-45" y="-22" width="90" height="44" rx="6" class="g-box"/><text class="g-cap" y="5">Chitarra</text></g>
  <g transform="translate(200,55)"><rect x="-45" y="-22" width="90" height="44" rx="6" class="g-box g-hot"/><text class="g-cap" y="5">ADC</text></g>
  <g transform="translate(330,55)"><rect x="-45" y="-22" width="90" height="44" rx="6" class="g-box"/><text class="g-cap" y="5">DSP</text></g>
  <g transform="translate(460,55)"><rect x="-45" y="-22" width="90" height="44" rx="6" class="g-box g-hot"/><text class="g-cap" y="5">DAC</text></g>
  <g transform="translate(585,55)"><rect x="-35" y="-22" width="70" height="44" rx="6" class="g-box"/><text class="g-cap" y="5">Uscita</text></g>
  <circle r="5" class="g-pulse"><animateMotion dur="3s" repeatCount="indefinite"><mpath href="#dig-path"/></animateMotion></circle>
  <g class="g-dots"><circle cx="265" cy="30" r="2.5"><animate attributeName="opacity" values="0;1;0" dur=".5s" repeatCount="indefinite"/></circle><circle cx="275" cy="24" r="2.5"><animate attributeName="opacity" values="0;1;0" dur=".5s" begin=".1s" repeatCount="indefinite"/></circle><circle cx="285" cy="30" r="2.5"><animate attributeName="opacity" values="0;1;0" dur=".5s" begin=".2s" repeatCount="indefinite"/></circle><circle cx="395" cy="30" r="2.5"><animate attributeName="opacity" values="0;1;0" dur=".5s" begin=".3s" repeatCount="indefinite"/></circle><circle cx="405" cy="24" r="2.5"><animate attributeName="opacity" values="0;1;0" dur=".5s" begin=".4s" repeatCount="indefinite"/></circle></g>
</svg>
<figcaption>Tra ADC e DAC il segnale esiste solo come numeri (i punti). Ogni passaggio aggiunge un po' di latenza.</figcaption>
</figure>
<p>Un dettaglio spesso trascurato: <b>il livello d'ingresso</b>. Se l'ADC riceve un segnale troppo forte, va in clipping digitale (duro e brutto); se troppo debole, un modello di ampli "vede" meno segnale di quanto vedrebbe l'ampli vero e distorce meno. È il motivo della <b>calibrazione</b> nei player NAM: dire al software quanti dBu corrispondono al fondo scala del convertitore.</p>`,
sources: [
 ['Real-Time Black-Box Modelling With Recurrent Neural Networks — Wright et al., DAFx 2019', 'https://dafx.de/paper-archive/2019/DAFx2019_paper_43.pdf'],
 ['NAM Calibration Guide — TONE3000', 'https://www.tone3000.com/guides/nam-calibration'],
 ['IR Lengths revisited (campioni, millisecondi, frequenze) — The Gear Page', 'https://www.thegearpage.net/board/index.php?threads/ir-lengths-revisited.2646047/']
]
},

/* ------------------------------------------------------------------ 6 */
{
id: 'approcci', title: 'Tre modi di imitare un ampli', kicker: 'Modellazione', level: 'Intermedio', min: 10,
summary: 'White-box (simulare il circuito), profiling (misurare una regolazione), cattura neurale (imparare dagli esempi): pregi, limiti e quando scegliere cosa.',
body: `
<p class="lead">Tutti i modeler moderni rispondono alla stessa domanda, "che suono esce se entra questo segnale?", ma ci arrivano da tre direzioni diverse. Capirle ti spiega perché un Helix, un Kemper e un NAM si comportano diversamente sotto le dita.</p>

<figure class="g-fig">
<svg viewBox="0 0 720 230" class="g-svg" role="img" aria-label="Tre corsie: modellazione dei circuiti, profiling, cattura neurale">
  <g transform="translate(0,20)">
    <text x="20" y="22" class="g-cap g-left">White-box</text><text x="20" y="38" class="g-small g-left">simula il circuito</text>
    <path d="M170 18 H690" class="g-wire"/>
    <g transform="translate(260,18)"><rect x="-40" y="-16" width="80" height="32" rx="5" class="g-box"/><text class="g-small" y="4">schema</text></g>
    <g transform="translate(420,18)"><rect x="-50" y="-16" width="100" height="32" rx="5" class="g-box g-hot"/><text class="g-small" y="4">equazioni</text></g>
    <g transform="translate(600,18)"><rect x="-55" y="-16" width="110" height="32" rx="5" class="g-box"/><text class="g-small" y="4">tutti i controlli</text></g>
    <circle r="5" class="g-pulse" cy="18"><animate attributeName="cx" values="170;690" dur="3.2s" repeatCount="indefinite"/></circle>
  </g>
  <g transform="translate(0,95)">
    <text x="20" y="22" class="g-cap g-left">Profiling</text><text x="20" y="38" class="g-small g-left">misura una regolazione</text>
    <path d="M170 18 H690" class="g-wire"/>
    <g transform="translate(260,18)"><rect x="-40" y="-16" width="80" height="32" rx="5" class="g-box"/><text class="g-small" y="4">ampli reale</text></g>
    <g transform="translate(420,18)"><rect x="-50" y="-16" width="100" height="32" rx="5" class="g-box g-hot"/><text class="g-small" y="4">segnali test</text></g>
    <g transform="translate(600,18)"><rect x="-55" y="-16" width="110" height="32" rx="5" class="g-box"/><text class="g-small" y="4">"fotografia"</text></g>
    <circle r="5" class="g-pulse" cy="18"><animate attributeName="cx" values="170;690" dur="3.2s" begin=".6s" repeatCount="indefinite"/></circle>
  </g>
  <g transform="translate(0,170)">
    <text x="20" y="22" class="g-cap g-left">Cattura neurale</text><text x="20" y="38" class="g-small g-left">impara dagli esempi</text>
    <path d="M170 18 H690" class="g-wire"/>
    <g transform="translate(260,18)"><rect x="-40" y="-16" width="80" height="32" rx="5" class="g-box"/><text class="g-small" y="4">DI + uscita</text></g>
    <g transform="translate(420,18)"><rect x="-50" y="-16" width="100" height="32" rx="5" class="g-box g-hot"/><text class="g-small" y="4">training</text></g>
    <g transform="translate(600,18)"><rect x="-55" y="-16" width="110" height="32" rx="5" class="g-box"/><text class="g-small" y="4">rete (.nam)</text></g>
    <circle r="5" class="g-pulse" cy="18"><animate attributeName="cx" values="170;690" dur="3.2s" begin="1.2s" repeatCount="indefinite"/></circle>
  </g>
</svg>
<figcaption>Tre corsie, tre filosofie. La prima parte dallo schema, le altre due dal suono registrato.</figcaption>
</figure>

<h3>1. White-box: simulare il circuito</h3>
<p>Il produttore studia lo schema e scrive un modello matematico di ogni stadio (vedi "Mappare un circuito"). È l'approccio di Fractal, Line 6 Helix e della maggior parte dei plugin "amp sim".</p>
<ul><li><b>Pro:</b> tutti i controlli funzionano davvero e interagiscono come sull'originale; puoi esplorare regolazioni che nessuno ha mai registrato; puoi persino "cambiare le valvole" o la tensione.</li>
<li><b>Contro:</b> richiede mesi di lavoro di ingegneri DSP per ogni ampli; ciò che il modello non prevede (un trasformatore particolare, un esemplare "fortunato") non c'è.</li></ul>

<h3>2. Profiling: la fotografia di una regolazione</h3>
<p>Introdotto dal Kemper nel 2011: il dispositivo manda segnali di test all'ampli vero, ascolta la risposta e regola un proprio modello interno finché combacia. Il risultato è un profilo che riproduce l'ampli <b>con quelle manopole</b>.</p>
<ul><li><b>Pro:</b> cattura l'esemplare specifico, compresa cassa e microfono; è veloce.</li>
<li><b>Contro:</b> i controlli del profilo sono un'approssimazione; per un'altra regolazione serve un altro profilo; l'accuratezza dipende dal modello interno.</li></ul>

<h3>3. Cattura neurale: imparare dagli esempi</h3>
<p>Si registra un segnale noto attraverso l'ampli (in ingresso) e il risultato (in uscita), poi una rete neurale impara a trasformare il primo nel secondo. È l'approccio di NAM, ToneX, Neural DSP (Neural Capture) e Line 6 Proxy. È un metodo <b>black-box</b>: la rete non sa nulla di valvole o trasformatori, impara solo il comportamento.</p>
<ul><li><b>Pro:</b> precisione altissima su dinamica, compressione e saturazione; chiunque può catturare la propria attrezzatura in pochi minuti.</li>
<li><b>Contro:</b> come il profiling, cattura <b>una</b> regolazione. I modelli <b>parametrici</b> (addestrati su più posizioni delle manopole) sono la frontiera attuale.</li></ul>

<h3>Grey-box: le vie di mezzo</h3>
<p>La ricerca combina gli approcci: struttura del circuito nota (filtri, ordine degli stadi) e parti non lineari apprese dai dati, oppure reti neurali agganciate a equazioni di circuito (DK-method + RNN). L'obiettivo è avere i controlli reali del white-box con la precisione delle catture.</p>

<h3>Quale scegliere</h3>
<table class="g-table">
<tr><th>Se ti serve…</th><th>Meglio</th></tr>
<tr><td>Girare le manopole e sperimentare</td><td>Modelli a circuito</td></tr>
<tr><td>Il suono esatto di un ampli specifico</td><td>Cattura neurale / profilo</td></tr>
<tr><td>Una libreria enorme e gratuita</td><td>NAM (TONE3000)</td></tr>
<tr><td>Pochi preset solidi dal vivo</td><td>Catture "amp + cab" ben fatte</td></tr>
</table>`,
sources: [
 ['Neural Amp Modeler: the definitive guide — TONE3000 (confronto con gli amp sim)', 'https://www.tone3000.com/guides/neural-amp-modeler'],
 ['Real-Time Black-Box Modelling With Recurrent Neural Networks — DAFx 2019', 'https://dafx.de/paper-archive/2019/DAFx2019_paper_43.pdf'],
 ['Block-oriented Gray Box Modeling of Guitar Amplifiers — DAFx 2017', 'https://dafx17.eca.ed.ac.uk/papers/DAFx17_paper_35.pdf'],
 ['Differentiable black-box and gray-box modeling of nonlinear audio effects — Comunità et al.', 'https://arxiv.org/pdf/2502.14405'],
 ['Parametric Neural Amp Modeling with Active Learning (PANAMA)', 'https://arxiv.org/html/2509.26564v1']
]
},

/* ------------------------------------------------------------------ 7 */
{
id: 'nam', title: 'NAM: come funziona una cattura neurale', kicker: 'Modellazione', level: 'Avanzato', min: 15,
summary: 'Segnale di sweep, registrazione, training, errore ESR, WaveNet e LSTM, A1 e A2, calibrazione e conversioni sulle pedaliere economiche.',
body: `
<p class="lead">Neural Amp Modeler è un progetto open source che addestra una rete neurale a comportarsi come un pezzo di attrezzatura analogica. Non simula valvole o transistor: impara una <b>funzione</b> che, dato il segnale in ingresso, predice quello in uscita.</p>

<figure class="g-fig">
<svg viewBox="0 0 740 220" class="g-svg" role="img" aria-label="Processo di cattura NAM: sweep, ampli, registrazione, training, file .nam">
  <path id="nam-path" d="M30 110 H710" class="g-wire"/>
  <g transform="translate(80,110)"><rect x="-50" y="-28" width="100" height="56" rx="7" class="g-box"/><text class="g-cap" y="-4">Sweep</text><text class="g-small" y="12">input.wav</text></g>
  <g transform="translate(220,110)"><rect x="-50" y="-28" width="100" height="56" rx="7" class="g-box g-hot"/><text class="g-cap" y="-4">Ampli reale</text><text class="g-small" y="12">reamp</text></g>
  <g transform="translate(360,110)"><rect x="-50" y="-28" width="100" height="56" rx="7" class="g-box"/><text class="g-cap" y="-4">Registrazione</text><text class="g-small" y="12">output.wav</text></g>
  <g transform="translate(520,110)">
    <rect x="-62" y="-50" width="124" height="100" rx="8" class="g-box g-hot"/>
    <g class="g-net">
      <circle cx="-35" cy="-25" r="5"/><circle cx="-35" cy="0" r="5"/><circle cx="-35" cy="25" r="5"/>
      <circle cx="0" cy="-30" r="5"/><circle cx="0" cy="-10" r="5"/><circle cx="0" cy="10" r="5"/><circle cx="0" cy="30" r="5"/>
      <circle cx="35" cy="0" r="6"/>
      <path d="M-30 -25 L-5 -30 M-30 -25 L-5 -10 M-30 0 L-5 -10 M-30 0 L-5 10 M-30 25 L-5 10 M-30 25 L-5 30 M5 -30 L30 0 M5 -10 L30 0 M5 10 L30 0 M5 30 L30 0"/>
    </g>
    <circle cx="0" cy="-10" r="5" class="g-fire"><animate attributeName="opacity" values="0;1;0" dur="1.1s" repeatCount="indefinite"/></circle>
    <circle cx="0" cy="30" r="5" class="g-fire"><animate attributeName="opacity" values="0;1;0" dur="1.1s" begin=".4s" repeatCount="indefinite"/></circle>
    <circle cx="35" cy="0" r="6" class="g-fire"><animate attributeName="opacity" values="0;1;0" dur="1.1s" begin=".7s" repeatCount="indefinite"/></circle>
    <text class="g-small" y="68">training 5–20 min</text>
  </g>
  <g transform="translate(665,110)"><rect x="-38" y="-28" width="76" height="56" rx="7" class="g-box"/><text class="g-cap" y="5">.nam</text></g>
  <circle r="6" class="g-pulse"><animateMotion dur="5s" repeatCount="indefinite"><mpath href="#nam-path"/></animateMotion></circle>
</svg>
<figcaption>Il segnale di test passa nell'ampli, si registra la risposta, la rete impara a trasformare l'uno nell'altra.</figcaption>
</figure>

<h3>1. Il segnale di training</h3>
<p>Si usa un file audio standard (lo "sweep") che contiene toni a tutte le frequenze, rumore, accordi e passaggi a livelli diversi: deve "interrogare" l'ampli in ogni condizione in cui lo userai. Si fa passare nell'attrezzatura con un reamp e si registra l'uscita (microfonata o da load box). In alternativa c'è il metodo <b>dry/wet</b>: registri insieme la tua chitarra pulita e il suono dell'ampli mentre suoni.</p>
<p class="g-note">La regola d'oro: il livello con cui il segnale entra nell'ampli durante la cattura deve corrispondere a quello della tua chitarra. Per questo i file .nam possono contenere il livello d'ingresso in dBu e i player offrono la <b>calibrazione</b>.</p>

<h3>2. Il training</h3>
<p>La rete parte con pesi casuali. Per ogni pezzetto di audio predice l'uscita, la confronta con quella reale e corregge i pesi per ridurre l'errore. Si ripete migliaia di volte. Il misuratore principale è l'<b>ESR</b> (error-to-signal ratio): l'energia della differenza divisa per l'energia del segnale vero. Più è basso, meglio è; valori molto piccoli indicano una cattura praticamente indistinguibile. Una parte dell'audio viene tenuta da parte per la <b>validazione</b>, così si verifica che la rete abbia imparato il comportamento e non memorizzato il file.</p>

<h3>3. Le architetture: WaveNet e LSTM</h3>
<ul>
<li><b>WaveNet</b> (default di NAM): una pila di convoluzioni "dilatate". Ogni strato guarda campioni sempre più distanti nel passato, così la rete vede una finestra di qualche millisecondo di storia, dove vivono attacchi, compressione e risonanze. Nella ricerca risulta la scelta migliore per gli ampli.</li>
<li><b>LSTM</b>: una rete ricorrente con "memoria" interna che si aggiorna campione per campione. È più leggera, va bene per i pedali e per gli effetti che variano nel tempo.</li>
</ul>
<p>Le dimensioni contano: modelli più grandi sono più precisi ma consumano più CPU. Per questo esistono varianti di peso diverso: in A1 standard, lite, feather e nano.</p>

<figure class="g-fig g-fig-sm">
<svg viewBox="0 0 560 170" class="g-svg" role="img" aria-label="Convoluzioni dilatate: ogni livello vede campioni più lontani">
  <g class="g-small"><text x="12" y="150" class="g-left">ingresso (campioni nel tempo) →</text></g>
  <g class="g-net">
    <path d="M520 30 L488 70 M520 30 L456 70 M488 70 L472 105 M488 70 L456 105 M456 70 L440 105 M456 70 L424 105 M472 105 L464 135 M472 105 L456 135 M456 105 L448 135 M440 105 L432 135"/>
    <circle cx="520" cy="30" r="6"/><circle cx="488" cy="70" r="5"/><circle cx="456" cy="70" r="5"/>
    <circle cx="472" cy="105" r="4"/><circle cx="456" cy="105" r="4"/><circle cx="440" cy="105" r="4"/><circle cx="424" cy="105" r="4"/>
  </g>
  <g class="g-samples">
    <rect x="20" y="132" width="440" height="6" rx="3"/>
  </g>
  <rect x="300" y="128" width="168" height="14" rx="4" class="g-window"><animate attributeName="x" values="20;300;20" dur="6s" repeatCount="indefinite"/></rect>
  <text x="520" y="18" class="g-small">uscita</text>
  <text x="200" y="60" class="g-small">ogni livello "salta" il doppio dei campioni</text>
</svg>
<figcaption>Con la dilatazione bastano pochi strati per guardare lontano nel tempo: la finestra evidenziata è ciò che la rete "vede" per produrre un campione.</figcaption>
</figure>

<h3>4. A1 e A2</h3>
<p>La prima architettura (A1) era pensata per girare nei computer. Nel 2026 TONE3000, insieme all'autore di NAM, ha presentato <b>A2</b>, ricostruita per essere più precisa e molto più leggera. Secondo i test pubblicati da TONE3000:</p>
<ul>
<li><b>A2-Full</b>: massima precisione per il pro audio, con il 30–40% di CPU in meno rispetto ad A1.</li>
<li><b>A2-Lite</b>: pensata per pedaliere e ampli, gira al 50% su un chip ARM Cortex-M7 da 600 MHz che costa pochi dollari.</li>
<li>Nei loro confronti (metriche ESR, MAE, log-mel, MRSTFT su 39 suoni) e in un test d'ascolto alla cieca MUSHRA con oltre 1.000 partecipanti, A2 risulta più vicina all'originale di Neural Capture V2, ToneX e Proxy. I dati grezzi del test sono pubblicati.</li>
</ul>
<p class="g-note">Sono test dell'azienda che sviluppa A2: utili, ma da leggere sapendo chi li ha fatti. Il punto pratico è un altro: A2 è open source e pensata per i chip economici, quindi arriverà su molte più pedaliere <b>in modo nativo</b>.</p>

<h3>5. "Nativo" o "convertito"</h3>
<p>Fino ad A2 molte pedaliere economiche non avevano potenza per far girare un NAM standard. Valeton (GP-5, GP-50) e Sonicake <b>convertono</b> il file in un formato proprietario più leggero (Valeton lo chiama Snaptone): suona bene, ma con una perdita di dettaglio. Inoltre su questi dispositivi il blocco NAM spegne ampli e cab, quindi servono catture <b>amp + cab</b>. Pedal Lab ti avvisa di entrambe le cose quando scegli questi profili dispositivo.</p>

<h3>6. Snapshot e parametrico</h3>
<p>Una cattura normale è una <b>snapshot</b>: una regolazione fissa. Per avere "lo stesso ampli con più gain" si pubblicano pacchetti di catture (gain 3, 5, 7…). I modelli <b>parametrici</b> imparano anche l'effetto delle manopole, addestrandosi su molte regolazioni diverse. NAM lo supporta da tempo nella ricerca, ma la maggior parte dei file in circolazione è ancora snapshot.</p>`,
sources: [
 ['Neural Amp Modeler: the definitive guide — TONE3000', 'https://www.tone3000.com/guides/neural-amp-modeler'],
 ['Introducing NAM Architecture 2 (A2) — TONE3000', 'https://www.tone3000.com/blog/introducing-neural-amp-modeler-nam-architecture-2-a2'],
 ['The History of NAM — Steven Atkinson', 'https://www.neuralampmodeler.com/post/the-history-of-nam'],
 ['Neural Amp Modeler — sito ufficiale (plugin gratuito)', 'https://www.neuralampmodeler.com/'],
 ['WaveNet: A Generative Model for Raw Audio — van den Oord et al.', 'https://arxiv.org/abs/1609.03499'],
 ['Parametric Neural Amp Modeling with Active Learning (WaveNet vs LSTM)', 'https://arxiv.org/html/2509.26564v1'],
 ['Capture your gear with NAM: sweep method — TONE3000', 'https://www.tone3000.com/guides/capture-your-gear-with-nam-sweep-method']
]
},

/* ------------------------------------------------------------------ 8 */
{
id: 'ir', title: 'IR: la cassa in un file', kicker: 'Modellazione', level: 'Intermedio', min: 11,
summary: 'Impulso, risposta e convoluzione. Perché una IR cattura cassa, microfono e stanza, ma non la distorsione. Lunghezze, fase e abbinamenti con il NAM.',
body: `
<p class="lead">Una <b>Impulse Response</b> (IR) è una registrazione brevissima che descrive come un sistema "colora" il suono: una cassa microfonata, un riverbero, una stanza. Applicarla al tuo segnale con la <b>convoluzione</b> equivale a far suonare la chitarra attraverso quel sistema.</p>

<div class="g-widget" data-widget="conv"></div>

<h3>Impulso e risposta</h3>
<p>Un impulso è un "clic" istantaneo che contiene tutte le frequenze alla stessa intensità. Se lo mandi in una cassa microfonata, all'uscita non trovi più un clic: trovi una piccola coda di pochi millisecondi, con picchi e avvallamenti. Quella coda è l'IR, l'impronta digitale del sistema.</p>

<h3>La convoluzione, intuitivamente</h3>
<p>Il tuo segnale è una sequenza di campioni, e ogni campione può essere visto come un piccolo impulso con una sua altezza. La convoluzione sostituisce ogni campione con una copia dell'IR scalata della sua altezza, poi somma tutte le copie sovrapposte. Il widget qui sopra lo mostra: ogni barra d'ingresso "lascia una scia" a forma di IR e la somma è il suono finale.</p>

<h3>Cosa cattura e cosa no</h3>
<ul>
<li><b>Sì:</b> risposta in frequenza dell'altoparlante e della cassa, posizione e tipo del microfono, risonanze del mobile, la stanza (se l'IR è abbastanza lunga).</li>
<li><b>No:</b> tutto ciò che non è <b>lineare</b>. Un altoparlante spinto forte si comprime e distorce un po' (breakup); l'interazione elettrica fra finale e altoparlante cambia la risposta dell'ampli. Una IR è sempre la stessa, qualunque sia il volume. Per questo nelle catture "amp + cab" (con NAM) il suono può risultare più vivo: la rete cattura anche quella parte.</li>
</ul>

<h3>Lunghezza, frequenza e fase</h3>
<table class="g-table">
<tr><th>Campioni</th><th>A 48 kHz</th><th>Uso tipico</th></tr>
<tr><td>512</td><td>~11 ms</td><td>Pedaliere molto limitate: si perde un po' di basso</td></tr>
<tr><td>1024</td><td>~21 ms</td><td>Standard su molte pedaliere: cassa senza stanza</td></tr>
<tr><td>2048</td><td>~42 ms</td><td>Ottimo per le casse, anche sui modeler economici</td></tr>
<tr><td>Migliaia o più</td><td>secondi</td><td>Riverberi e stanze (convolution reverb)</td></tr>
</table>
<p>La risposta di una cassa si esaurisce quasi del tutto in poche decine di millisecondi: per questo 1024–2048 campioni bastano. Se il dispositivo tronca un'IR più lunga, si perde soprattutto la coda (stanza) e un po' di definizione sulle basse. Pedal Lab legge la lunghezza delle tue IR e ti avvisa se il profilo del dispositivo ne accetta di più corte.</p>
<p>Molte IR sono distribuite in versione <b>minimum phase</b>: l'energia viene spostata il più possibile all'inizio, così si può troncare senza perdere l'attacco. E la <b>frequenza di campionamento</b> deve combaciare con quella del dispositivo: una IR a 48 kHz letta come se fosse a 44,1 kHz suona leggermente più bassa e più lunga.</p>

<h3>NAM + IR: le combinazioni</h3>
<ul>
<li><b>Cattura "Amp + Cab"</b>: contiene già la cassa. Non serve IR (e su Valeton/Sonicake è l'unica opzione con il NAM acceso).</li>
<li><b>Cattura "Amp Head"</b>: solo testata. Va <b>sempre</b> seguita da un'IR di cassa, altrimenti suona sottile e aspra.</li>
<li><b>Mix di IR</b>: due IR (ad esempio un microfono dinamico e uno a nastro) sommate danno corpo; attenzione alla fase, che può svuotare i medi.</li>
</ul>`,
sources: [
 ['What Are Impulse Responses (IRs) and Why Do They Matter? — Chaos Audio', 'https://chaosaudio.com/blogs/whats-new/what-are-impulse-responses-irs-and-why-do-they-matter'],
 ['The Pros & Cons of Impulse Responses for Guitar Cabinet Modeling — Blue Cat Audio', 'https://www.bluecataudio.com/Blog/tip-of-the-day/the-pros-cons-of-impulse-responses-ir-for-guitar-cabinet-modeling/'],
 ['IR Lengths revisited — The Gear Page', 'https://www.thegearpage.net/board/index.php?threads/ir-lengths-revisited.2646047/'],
 ['Convolution reverb: impulse responses explained live — Sounds Like You', 'https://soundslikeyoumusic.com/learn/convolution-reverb'],
 ['What\'s the difference between NAM and IRs? — TONE3000', 'https://www.tone3000.com/guides/neural-amp-modeler']
]
},

/* ------------------------------------------------------------------ 9 */
{
id: 'file', title: 'I file: .nam e .wav, guida pratica', kicker: 'Pratica', level: 'Base', min: 9,
summary: 'Com\'è fatto un file .nam, cosa dicono i suoi metadati, come leggere le categorie di TONE3000 e come scegliere i file giusti per la tua pedaliera.',
body: `
<p class="lead">Le catture e le IR sono semplici file che puoi scaricare, organizzare e condividere. TONE3000 è oggi il riferimento: una libreria gratuita con centinaia di migliaia di catture NAM e IR, divise per categoria. Sapere leggere i file ti evita molti tentativi a vuoto.</p>

<h3>Le categorie (come su TONE3000)</h3>
<div class="g-cards">
  <div><b>NAM · Amp + Cab</b><span>combo e stack completi: pronti all'uso, nessuna IR necessaria</span></div>
  <div><b>NAM · Amp Head</b><span>solo testata: serve un'IR di cassa dopo</span></div>
  <div><b>NAM · Pedal / Outboard</b><span>overdrive, fuzz, preamp, compressori da studio</span></div>
  <div><b>IR · Cabinet</b><span>casse microfonate</span></div>
  <div><b>IR · Reverb / Room</b><span>riverberi e ambienti, IR lunghe</span></div>
</div>

<h3>Dentro un file .nam</h3>
<p>Un .nam è un file di testo in formato JSON. Contiene la ricetta della rete e i suoi numeri:</p>
<figure class="g-fig g-fig-code">
<pre class="g-code"><span class="k">{</span>
  <span class="a" style="--d:0s">"version"</span>: "…",              <span class="c">// versione del formato</span>
  <span class="a" style="--d:.6s">"architecture"</span>: "WaveNet",       <span class="c">// tipo di rete</span>
  <span class="a" style="--d:1.2s">"config"</span>: { … },                <span class="c">// struttura: strati, canali, dilatazioni</span>
  <span class="a" style="--d:1.8s">"weights"</span>: [0.0132, -0.27, …],  <span class="c">// i numeri imparati nel training</span>
  <span class="a" style="--d:2.4s">"sample_rate"</span>: 48000,
  <span class="a" style="--d:3s">"metadata"</span>: {
    "name": "…", "modeled_by": "…",
    <span class="a" style="--d:3.6s">"gear_type"</span>: "amp_cab",       <span class="c">// amp, amp_cab, pedal…</span>
    "gear_make": "…", "gear_model": "…",
    "tone_type": "crunch",
    <span class="a" style="--d:4.2s">"input_level_dbu"</span>: 12.0,     <span class="c">// per la calibrazione</span>
    "output_level_dbu": …, "loudness": …
  }
<span class="k">}</span></pre>
<figcaption>I campi evidenziati, uno alla volta, sono quelli che Pedal Lab legge quando trascini un .nam nella scheda Catture.</figcaption>
</figure>
<ul>
<li><b>gear_type</b> è il più importante per le pedaliere economiche: se dice solo "amp", ti serve un'IR; su Valeton GP-5/GP-50 e Sonicake Smart Box, dove il NAM spegne la cassa, scegli file con "cab".</li>
<li><b>sample_rate</b>: se manca, vale 48 kHz. Le pedaliere a 44,1 kHz convertono.</li>
<li><b>input_level_dbu</b>: se presente, il player può calibrare il livello e far "vedere" alla rete lo stesso segnale che vedeva l'ampli.</li>
</ul>

<h3>Dentro una IR (.wav)</h3>
<p>È un normale file audio, quasi sempre mono, a 44,1 o 48 kHz, con poche migliaia di campioni. Pedal Lab ne legge frequenza, bit, canali e lunghezza, così sai subito se il tuo dispositivo la accetta intera o la tronca.</p>

<h3>Checklist per scaricare bene</h3>
<ol>
<li><b>Parti dalle "Amp + Cab"</b>: suonano subito, nessuna configurazione.</li>
<li><b>Guarda il tipo di attrezzatura e il tone type</b> (clean, crunch, high gain), non solo il nome dell'ampli.</li>
<li><b>Ascolta con la stessa chitarra</b>: la cattura reagisce al livello dei tuoi pickup.</li>
<li><b>Preferisci A2</b> se la tua pedaliera o il plugin lo supportano in modo nativo.</li>
<li><b>Tieni ordinata la cartella</b>: in Pedal Lab i file veri stanno in <code>catture/nam</code> e <code>catture/ir</code>, l'app salva solo i metadati.</li>
</ol>

<h3>Risorse gratuite</h3>
<div class="g-cards g-links">
  <a href="https://www.tone3000.com/search" target="_blank" rel="noopener"><b>TONE3000 — libreria</b><span>catture NAM e IR gratuite, filtrabili per categoria</span></a>
  <a href="https://www.tone3000.com/plugin" target="_blank" rel="noopener"><b>TONE3000 Plugin</b><span>plugin e app standalone gratuiti, supporta A2</span></a>
  <a href="https://www.neuralampmodeler.com/users" target="_blank" rel="noopener"><b>Neural Amp Modeler</b><span>plugin ufficiale gratuito e open source</span></a>
  <a href="https://www.tone3000.com/capture" target="_blank" rel="noopener"><b>Cattura la tua attrezzatura</b><span>training gratuito online su TONE3000</span></a>
</div>`,
sources: [
 ['TONE3000 — home e FAQ (categorie NAM e IR)', 'https://www.tone3000.com/'],
 ['Neural Amp Modeler: the definitive guide — TONE3000', 'https://www.tone3000.com/guides/neural-amp-modeler'],
 ['Get Started with TONE3000', 'https://www.tone3000.com/guides/get-started-with-tone3000'],
 ['NAM Calibration Guide — TONE3000', 'https://www.tone3000.com/guides/nam-calibration'],
 ['Tone Sharing Guidelines — TONE3000', 'https://www.tone3000.com/guides/tone-sharing-guidelines']
]
}
]};
