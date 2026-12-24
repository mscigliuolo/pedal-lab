// Testi del tasto "i", del giro guidato e delle istruzioni.
// PEDAL_HELP: una voce per tipo di pedale; "controls" usa gli stessi id del catalogo (chain/ChainModel.cpp).
export const PEDAL_HELP = {
  gate: {
    what: "Chiude il suono quando smetti di suonare. Così ronzio e fruscio non si sentono nelle pause.",
    where: "Quasi sempre per primo, prima dell'ampli: lì il rumore è ancora basso e si distingue bene dalle note.",
    steps: ["Smetti di suonare e ascolta il rumore.", "Alza la Soglia finché il rumore sparisce.", "Suona una nota lunga: se viene tagliata, abbassa un po' la Soglia o allunga il Rilascio."],
    controls: { thresh: "Sotto questo livello il gate chiude. Verso 0 taglia di più, verso −90 non taglia quasi niente.", release: "Quanto ci mette a chiudersi. Corto per ritmiche secche, lungo per lasciar morire le note." },
    care: "Se le note si spengono all'improvviso, la Soglia è troppo alta.",
  },
  comp: {
    what: "Abbassa le note troppo forti e recupera volume, così forti e deboli si avvicinano. Il suono è più uniforme e presente.",
    where: "All'inizio, dopo il gate. Molto usato sui suoni puliti.",
    steps: ["Metti la Ratio a 4.", "Abbassa la Soglia finché senti che le note forti si calmano.", "Allunga l'Attacco se vuoi sentire bene il colpo del plettro."],
    controls: { thresh: "Da che livello inizia a lavorare. Più è bassa, più note comprime.", ratio: "Quanto stringe: 2 è leggero, 4 è normale, oltre 10 blocca quasi del tutto.", attack: "Quanto aspetta prima di stringere. Corto ammorbidisce la plettrata, lungo la lascia passare.", level: "Il volume del pedale: a 50 resta quello di partenza, a 0 è muto." },
    care: "Alza anche il rumore di fondo: se lo senti, metti un Gate prima.",
  },
  sust: {
    what: "Tiene vive le note più a lungo. È un compressore forte, comandato da una manopola sola.",
    where: "All'inizio, prima della distorsione o dell'ampli.",
    steps: ["Suona una nota e lasciala durare.", "Alza il Sustain finché dura abbastanza.", "Regola il Tono se il suono è diventato scuro o pungente."],
    controls: { sustain: "Quanto a lungo durano le note. Oltre 80 l'effetto è molto evidente.", tone: "Da scuro (0) a brillante (100).", level: "Il volume del pedale: a 50 resta quello di partenza, a 0 è muto." },
    care: "Le note deboli salgono molto, e con loro il rumore: usa poco Sustain con pickup rumorosi.",
  },
  wah: {
    what: "Un filtro che scorre dai bassi agli acuti: la chitarra sembra dire \"ua-ua\".",
    where: "All'inizio, prima della distorsione. Dopo la distorsione l'effetto è più marcato.",
    steps: ["Con l'Automatico a 50 o più suona piano e poi forte: il filtro si apre da solo.", "Per comandarlo a mano, porta l'Automatico a 0 e muovi la Posizione.", "Alza la Risonanza se vuoi un effetto più vocale."],
    controls: { pos: "Dove si trova il filtro: 0 è chiuso e scuro, 100 è aperto e nasale.", q: "Quanto è stretto il filtro. Più è alta, più il suono parla.", auto: "Quanto il filtro segue la forza della tua mano. A 0 resta fermo sulla Posizione.", level: "Il volume del pedale: a 50 resta quello di partenza, a 0 è muto." },
    care: "Se l'Automatico non si muove, alza il volume dell'ingresso: segue quanto suoni forte.",
  },
  harm: {
    what: "Aggiunge una seconda chitarra che suona le stesse note, più in alto o più in basso.",
    where: "Prima della distorsione per seguire bene le note, dopo per un suono più largo.",
    steps: ["Scegli l'Intervallo: 12 è un'ottava sopra, 7 una quinta, −12 un'ottava sotto.", "Suona una nota alla volta.", "Regola il Mix per dosare la seconda voce."],
    controls: { shift: "Distanza della seconda voce, in semitoni (un tasto della chitarra = 1).", mix: "A 50 le due voci sono uguali, a 100 senti solo quella nuova.", level: "Il volume del pedale: a 50 resta quello di partenza, a 0 è muto." },
    care: "La distanza è fissa: non segue la tonalità del brano. Con gli accordi il suono può diventare tremolante.",
  },
  oct: {
    what: "Aggiunge la stessa nota un'ottava sotto e un'ottava sopra: la chitarra sembra anche un basso o un organo.",
    where: "All'inizio, prima della distorsione.",
    steps: ["Parti con il Diretto a 100 e l'Ottava sotto a 50.", "Suona note singole sulle corde basse.", "Aggiungi un po' di Ottava sopra per un suono da organo."],
    controls: { sub: "Volume della nota un'ottava più bassa.", up: "Volume della nota un'ottava più alta.", dry: "Volume della chitarra originale." },
    care: "Se tutte e tre le manopole sono a 0 non esce niente.",
  },
  whammy: {
    what: "Fa salire o scendere le note scivolando, come una leva del ponte che arriva fino a due ottave.",
    where: "All'inizio, prima della distorsione.",
    steps: ["Scegli l'Intervallo di arrivo, per esempio 12.", "Muovi il Pedale da 0 a 100 mentre suoni.", "In un programma musicale puoi registrare il movimento con l'automazione."],
    controls: { shift: "Dove arriva la nota con il Pedale a 100, in semitoni.", pos: "La posizione della leva: a 0 il suono non cambia.", mix: "A 100 senti solo la nota spostata; più in basso resta anche l'originale." },
    care: "Con il Pedale a 0 sembra spento: è normale.",
  },
  boost: {
    what: "Alza il volume e basta, senza colorare il suono.",
    where: "Prima dell'ampli per farlo distorcere di più, dopo ampli e cassa per alzare il volume di un assolo.",
    steps: ["Mettilo prima dell'ampli e accendilo: il suono si sporca di più.", "Spostalo in fondo alla catena: ora cambia solo il volume.", "Scegli il punto che ti serve."],
    controls: { boost: "Di quanto alza il volume. 6 dB si sentono bene, 12 dB sono tanti." },
    care: "In fondo alla catena controlla la barra OUT: non deve arrivare in fondo.",
  },
  od: {
    what: "Una distorsione morbida e calda. Se suoni piano resta quasi pulita, se suoni forte si sporca.",
    where: "Prima dell'ampli. Con il Gain basso e il Livello alto spinge un ampli già sporco.",
    steps: ["Parti con il Gain a 40.", "Suona piano e poi forte: senti come cambia.", "Regola il Tono finché si adatta al tuo ampli."],
    controls: { gain: "Quanta distorsione.", tone: "Da scuro (0) a brillante (100).", level: "Il volume del pedale: a 50 resta quello di partenza, a 0 è muto." },
    care: "Senza una Cassa (o un IR) dopo, può suonare sottile e pungente.",
  },
  dist: {
    what: "Una distorsione piena e compatta: anche suonando piano resta distorta.",
    where: "Prima di un ampli pulito.",
    steps: ["Scegli il modello Clean nell'Ampli.", "Alza il Gain quanto basta: spesso ne serve meno di quanto sembra.", "Abbassa il Tono se il suono graffia troppo."],
    controls: { gain: "Quanta distorsione. Troppa impasta gli accordi.", tone: "Da scuro (0) a brillante (100).", level: "Il volume del pedale: a 50 resta quello di partenza, a 0 è muto." },
    care: "Alza molto il rumore: metti un Gate prima.",
  },
  fuzz: {
    what: "La distorsione più estrema: l'onda diventa quasi quadrata e il suono ronza e si gonfia.",
    where: "Per primo, anche prima del wah se vuoi un suono più selvaggio.",
    steps: ["Parti con il Fuzz a 70.", "Suona note singole o due corde insieme.", "Usa il Tono per scegliere fra gonfio e tagliente."],
    controls: { fuzz: "Quanto è estremo.", tone: "A 0 è gonfio e scuro, a 100 sottile e tagliente.", level: "Il volume del pedale: a 50 resta quello di partenza, a 0 è muto." },
    care: "Gli accordi pieni diventano confusi: è il suo carattere.",
  },
  amp: {
    what: "Un amplificatore già pronto: suona subito, senza file da scaricare.",
    where: "Dopo i pedali di distorsione e prima della Cassa.",
    steps: ["Scegli il Modello: Clean è pulito, High Gain il più distorto.", "Aggiungi una Cassa subito dopo.", "Regola il Gain, poi Bassi, Medi e Acuti partendo da 50."],
    controls: { model: "Clean è pulito, Crunch appena sporco, Lead per gli assoli, High Gain per il metal.", gain: "Quanta distorsione.", bass: "Corpo e profondità. Con tanta distorsione tienili bassi.", mid: "Fanno uscire la chitarra in mezzo agli altri strumenti.", treble: "Brillantezza e attacco.", presence: "L'aria in cima al suono, sopra gli acuti.", master: "Volume del finale: salendo aggiunge calore e comprime." },
    care: "Senza Cassa suona aspro. Una cattura NAM di solito è più realistica di questo ampli.",
  },
  cab: {
    what: "L'altoparlante e il microfono, già pronti: tolgono il ronzio e danno corpo all'ampli.",
    where: "Subito dopo l'Ampli, o dopo un NAM senza cassa.",
    steps: ["Scegli il Modello: 1x12 è leggera, 4x12 è grossa.", "Alza il Low cut se rimbomba.", "Abbassa l'High cut se fruscia."],
    controls: { model: "Quanti altoparlanti: 1x12 asciutta, 2x12 equilibrata, 4x12 piena di bassi.", lowcut: "Toglie i bassi sotto questa frequenza.", highcut: "Toglie gli acuti sopra questa frequenza.", level: "Volume in uscita dalla cassa." },
    care: "Usa una cassa sola: Cassa e IR insieme suonano chiuse.",
  },
  chorus: {
    what: "Aggiunge una copia leggermente stonata e in ritardo: sembra che suonino due chitarre. Rende il suono stereo.",
    where: "Dopo ampli e cassa, prima di delay e riverbero.",
    steps: ["Parti con Velocità 1,2 e Profondità 50.", "Suona un arpeggio pulito.", "Abbassa la Profondità se il suono ondeggia troppo."],
    controls: { rate: "Quanto è veloce il movimento. Sotto 1 Hz è un'onda lenta.", depth: "Quanto si sente l'ondeggiare.", mix: "A 50 l'effetto è più ricco. A 100 resta solo la copia: diventa un vibrato." },
    care: "Con tanta distorsione il suono può impastarsi.",
  },
  phaser: {
    what: "Un movimento morbido che attraversa il suono, come un respiro.",
    where: "Prima della distorsione è più dolce, dopo è più evidente.",
    steps: ["Parti con la Velocità a 0,5 e suona accordi puliti.", "Alza la Profondità per un movimento più ampio.", "Aggiungi Feedback per un suono più vocale."],
    controls: { rate: "Quanto è veloce il movimento.", depth: "Quanto è ampio il movimento.", feedback: "Quanto è marcato l'effetto." },
    care: "A velocità alte diventa un tremolio: per un movimento classico resta sotto 1 Hz.",
  },
  flanger: {
    what: "Un movimento metallico, simile a un aereo che passa.",
    where: "Dopo la distorsione, dove si sente di più.",
    steps: ["Parti con la Velocità a 0,3.", "Suona accordi distorti lunghi.", "Alza il Feedback per l'effetto \"jet\"."],
    controls: { rate: "Quanto è veloce il movimento. Più è lento, più è teatrale.", depth: "Quanto è ampio il movimento.", feedback: "Quanto è metallico.", mix: "A 50 l'effetto è al massimo; a 0 è assente." },
    care: "Usalo in pochi punti: stanca in fretta.",
  },
  trem: {
    what: "Fa salire e scendere il volume a ritmo.",
    where: "Dopo ampli e cassa, prima del riverbero.",
    steps: ["Suona un accordo lungo e pulito.", "Regola la Velocità sul tempo del brano.", "Alza la Profondità: a 100 il suono si interrompe del tutto a ogni battito."],
    controls: { rate: "Battiti al secondo. Per andare a tempo: BPM diviso 60 (a 120 BPM sono 2).", depth: "Quanto scende il volume a ogni battito." },
    care: "Non cambia l'intonazione, solo il volume: per quella c'è il Chorus con Mix a 100.",
  },
  nam: {
    what: "Suona come un ampli o un pedale vero, registrato in un file .nam (una \"cattura\"). È il cuore del suono.",
    where: "Dopo il gate e prima della cassa (IR), dell'eco e del riverbero.",
    steps: ["Premi Scegli un suono e apri un file .nam.", "Se il suono è aspro e ronzante, la cattura è senza cassa: aggiungi un pedale IR subito dopo.", "Regola l'Ingresso per avere più o meno distorsione, poi pareggia il volume con l'Uscita."],
    controls: { in: "Quanto forte spingi l'ampli: più è alto, più distorce.", out: "Il volume dopo l'ampli. Non cambia la distorsione." },
    care: "Senza un file il pedale lascia passare il segnale così com'è. Se compare un avviso sulla frequenza, imposta la scheda audio alla frequenza indicata.",
  },
  ir: {
    what: "Riproduce la cassa e il microfono, da un file .wav chiamato \"risposta all'impulso\" (IR). Toglie il suono aspro dell'ampli collegato direttamente.",
    where: "Subito dopo l'ampli (NAM).",
    steps: ["Premi Scegli un suono e apri un file IR.", "Prova più file: cambiare cassa cambia il suono più di molte manopole.", "Usa Low cut e High cut per togliere rimbombo e fruscio."],
    controls: { lowcut: "Toglie i bassi sotto questa frequenza. Alzalo se il suono rimbomba.", highcut: "Toglie gli acuti sopra questa frequenza. Abbassalo se il suono punge.", mix: "Quanta cassa si sente. Per un ampli lascialo al 100%." },
    care: "Se la cattura NAM comprende già la cassa, spegni l'IR: due casse di seguito suonano chiuse.",
  },
  eq: {
    what: "Alza o abbassa cinque zone del suono, dai bassi agli acuti.",
    where: "Dopo la cassa per rifinire il suono. Prima dell'ampli cambia invece il modo in cui distorce.",
    steps: ["Alza molto un cursore per capire quale zona controlla.", "Riportalo a zero e correggi di poco: 2 o 3 dB si sentono già.", "Prova ad abbassare ciò che disturba prima di alzare il resto."],
    controls: { b100: "Bassi e corpo. Troppi e il suono rimbomba.", b400: "Medio-bassi: calore, ma anche suono \"inscatolato\".", b800: "Medi: fanno uscire la chitarra in mezzo agli altri strumenti.", b1600: "Medio-alti: attacco e definizione.", b3200: "Acuti: brillantezza. Troppi e il suono punge.", level: "Volume generale del pedale, per pareggiarlo con quando è spento." },
    care: "Se alzi tutto, stai solo alzando il volume: usa il Livello.",
  },
  dly: {
    what: "Ripete quello che suoni, come un'eco.",
    where: "Dopo ampli e cassa, prima del riverbero. In Griglia puoi metterlo su un percorso a parte, con il Mix al 100%.",
    steps: ["Parti con il Mix al 25%.", "Scegli il Tempo: 80–140 ms ingrossa il suono, 350–500 ms è un'eco da assolo.", "Aumenta il Feedback se vuoi più ripetizioni."],
    controls: { time: "Quanto passa tra una ripetizione e l'altra. Per andare a tempo: 60000 diviso i BPM (a 120 BPM sono 500 ms).", feedback: "Quante ripetizioni senti. Oltre l'80% durano molto a lungo.", mix: "Quanto è forte l'eco rispetto al suono diretto. Al 100% resta solo l'eco." },
    care: "Se il suono diventa confuso, abbassa prima il Mix e poi il Feedback.",
  },
  rvb: {
    what: "Mette il suono in un ambiente, da una stanza piccola a uno spazio enorme. Rende il suono stereo.",
    where: "Di solito per ultimo.",
    steps: ["Parti con il Mix al 20%.", "Allunga la Durata per i brani lenti, accorciala per le ritmiche veloci.", "Spegnilo e riaccendilo: se ne senti la mancanza ma non lo noti, è giusto."],
    controls: { decay: "Quanto dura la coda. 1–2 s è una stanza, oltre 5 s è un effetto sospeso.", mix: "Quanto ambiente si sente rispetto al suono diretto." },
    care: "Un NAM messo dopo il riverbero riporta il suono in mono: l'app te lo segnala.",
  },
  vol: {
    what: "Alza o abbassa il volume nel punto in cui lo metti.",
    where: "Prima dell'ampli cambia la distorsione; dopo ampli e cassa cambia solo il volume.",
    steps: ["Mettilo dopo la cassa per pareggiare due catene.", "In Griglia usalo per dosare un percorso.", "Con l'automazione diventa un pedale volume."],
    controls: { level: "Il volume in dB: 0 non cambia niente, −40 è muto." },
    care: "Se non senti più niente, controlla che non sia a −40.",
  },
};

export const END_HELP = {
  in: { title: "Ingresso", what: "Da qui entra la chitarra.", steps: ["Suona forte e guarda la barra IN in alto.", "Alza o abbassa il volume finché la barra si muove bene senza arrivare in fondo."], care: "Se la barra IN resta ferma, controlla la scheda e il canale in Altro → Impostazioni audio." },
  out: { title: "Uscita", what: "Il volume finale, verso cuffie o casse.", steps: ["Tieni basso il volume delle cuffie quando provi un suono nuovo.", "Se la barra OUT arriva in fondo, abbassa l'uscita: il suono si sta rovinando."], care: "Per suonare più forte alza prima le casse o le cuffie, poi l'uscita." },
};

export const LINK_HELP = {
  title: "Linea", what: "Porta il segnale da un pedale all'altro. Il volume decide quanto segnale passa.",
  steps: ["Per dividere il suono, collega un pedale a due pedali più a destra.", "Per riunirlo, collega i due percorsi allo stesso pedale: i segnali si sommano.", "Se sommando il volume cresce troppo, porta le due linee a −6 dB."],
  care: "Il segnale va solo da sinistra a destra.",
};

// Giro guidato: "on" indica cosa illuminare; vale il primo che c'è sullo schermo.
export const TOUR = [
  { title: "Benvenuto in Pedal Lab", text: "In un minuto vedi come funziona. Il giro non cambia niente nella tua catena e puoi chiuderlo quando vuoi." },
  { on: "#stage", title: "La catena", text: "Il suono entra da IN, attraversa i pedali da sinistra a destra ed esce da OUT. L'ordine conta: spostare un pedale cambia il suono." },
  { on: ".pedal", title: "I pedali", text: "Clicca un pedale per regolarlo, premi il suo interruttore (o fai doppio clic) per accenderlo o spegnerlo. Per spostarlo trascinalo, oppure usa le frecce nel pannello." },
  { on: "#panel", title: "Le regolazioni", text: "Qui ci sono le manopole del pedale scelto: trascina su o giù, oppure scrivi il numero. Con doppio clic tornano al valore di partenza." },
  { on: "#panel .info", title: "Il tasto i", text: "Non sai a cosa serve un pedale? Premi i: trovi cosa fa, dove metterlo e come usare ogni manopola." },
  { on: ".row .add, .grid .cell i", title: "Aggiungere un pedale", text: "Premi un + (in Griglia, una casella libera) e scegli il pedale." },
  { on: ".switch", title: "Fila o Griglia", text: "La Fila mette i pedali uno dopo l'altro: è perfetta per iniziare. La Griglia permette percorsi affiancati, per esempio due ampli insieme." },
  { on: "#preset", title: "Catene pronte e i tuoi suoni", text: "Clicca il nome per scegliere fra le catene pronte e i tuoi 32 spazi. Per iniziare prova Blues caldo o Funk pulito: suonano senza file. Il tasto i spiega perché suonano così." },
  { on: "#btn-save", title: "Salva e Annulla", text: "Salva mette la catena in uno dei tuoi spazi. Se sbagli qualcosa, Annulla torna indietro fino a 20 modifiche." },
  { on: "#btn-guide", title: "Tutto qui", text: "Per suonare subito usa Ampli e Cassa; con i tuoi file, NAM e IR. Le istruzioni complete sono sempre qui, in Guida." },
];

// Istruzioni: ogni sezione è un elenco di passi o di coppie [domanda, risposta].
export const MANUAL = [
  { title: "Il primo suono", steps: ["Collega la chitarra alla scheda audio e apri Altro → Impostazioni audio: scegli la scheda, l'ingresso e un buffer di 128 campioni.", "Suona: la barra IN deve muoversi.", "Clicca il nome in alto e apri una catena pronta per genere, per esempio Blues caldo: suona subito, senza file.", "Hai un file .nam? Apri la catena Clean, clicca il pedale NAM, premi Scegli un suono e aprilo. Se la cattura è senza cassa, carica anche un file .wav nel pedale IR.", "Premi Salva e scegli uno spazio."] },
  { title: "Un ordine che funziona", steps: ["Gate e Compressore: rumore e dinamica.", "Wah, Octaver, Pitch Bend: lavorano meglio sul suono pulito.", "Booster, Overdrive, Distorsore o Fuzz.", "Ampli o NAM, poi Cassa o IR.", "EQ: le correzioni.", "Chorus, Phaser, Flanger, Tremolo.", "Delay: l'eco.", "Riverbero: l'ambiente.", "È solo un punto di partenza: sposta un pedale alla volta e ascolta cosa cambia."] },
  { title: "Fila", steps: ["Premi un + per aggiungere un pedale in quel punto.", "Trascina un pedale, o usa ← e → nel pannello, per spostarlo.", "In Fila ci stanno 12 pedali."] },
  { title: "Griglia", steps: ["Clicca il cerchio di una casella libera per aggiungere un pedale.", "Trascina il pallino a destra di un pedale fino al pedale da collegare. Con il dito usa Collega a… nel pannello.", "Clicca una linea per cambiarne il volume o scollegarla.", "Se non c'è posto, Fai spazio sposta tutto di una colonna a destra.", "Un pedale sbiadito non è collegato e non si sente.", "In Griglia ci stanno 24 pedali. In ogni catena puoi usare al massimo 2 NAM, 4 IR e 4 Ampli."] },
  { title: "Salvare i suoni", steps: ["Clicca il nome in alto: trovi le catene pronte e 32 spazi, divisi in 8 gruppi da A a D.", "Il tasto i di una catena pronta spiega perché suona così e cosa provare a cambiare.", "Il tasto ⋯ di uno spazio serve a rinominarlo, copiarlo o svuotarlo.", "In Altro puoi esportare una catena in un file e importarla su un altro PC. I file NAM e IR vanno copiati a parte."] },
  { title: "Tasti rapidi", pairs: [["Canc", "elimina il pedale scelto"], ["Alt + frecce", "sposta il pedale"], ["Frecce su una manopola", "cambiano il valore"], ["Maiusc mentre trascini", "regolazione fine"], ["Ctrl + Z", "annulla"], ["Ctrl + S", "salva"]] },
  { title: "Se qualcosa non va", pairs: [["Non sento niente", "Guarda le barre. IN ferma: controlla scheda e ingresso. IN si muove e OUT no: controlla che i pedali arrivino all'uscita e che il gate non sia troppo alto."], ["Il suono arriva in ritardo", "Abbassa il buffer in Altro → Impostazioni audio e, se la tua scheda ha il suo driver ASIO, usalo."], ["Sento scrocchi", "Alza il buffer, oppure spegni qualche pedale se la CPU è alta."], ["Il suono è aspro e ronzante", "Manca la cassa: aggiungi una Cassa, o carica un file nel pedale IR."], ["Un file non si trova", "È stato spostato o il disco è scollegato. Rimettilo al suo posto e riapri la catena, oppure sceglilo di nuovo."], ["Voglio la versione nuova", "Nell'app apri Altro → Aggiornamenti. Si aggiorna anche il plugin: prima chiudi la DAW."]] },
];
