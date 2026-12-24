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
  { on: ".pedal", title: "I pedali", text: "Clicca un pedale per regolarlo, fai doppio clic per accenderlo o spegnerlo. Per spostarlo trascinalo, oppure usa le frecce nel pannello." },
  { on: "#panel", title: "Le regolazioni", text: "Qui ci sono le manopole del pedale scelto: trascina su o giù, oppure scrivi il numero. Con doppio clic tornano al valore di partenza." },
  { on: "#panel .info", title: "Il tasto i", text: "Non sai a cosa serve un pedale? Premi i: trovi cosa fa, dove metterlo e come usare ogni manopola." },
  { on: ".row .add, .grid .cell i", title: "Aggiungere un pedale", text: "Premi un + (in Griglia, una casella libera) e scegli il pedale." },
  { on: ".switch", title: "Fila o Griglia", text: "La Fila mette i pedali uno dopo l'altro: è perfetta per iniziare. La Griglia permette percorsi affiancati, per esempio due ampli insieme." },
  { on: "#preset", title: "Catene pronte e i tuoi suoni", text: "Clicca il nome per scegliere fra 8 catene pronte e i tuoi 32 spazi. Per iniziare prova Clean o Crunch." },
  { on: "#btn-save", title: "Salva e Annulla", text: "Salva mette la catena in uno dei tuoi spazi. Se sbagli qualcosa, Annulla torna indietro fino a 20 modifiche." },
  { on: "#btn-guide", title: "Tutto qui", text: "Per suonare con un ampli servono un file .nam nel pedale NAM e, di solito, una cassa nel pedale IR. Le istruzioni complete sono sempre qui, in Guida." },
];

// Istruzioni: ogni sezione è un elenco di passi o di coppie [domanda, risposta].
export const MANUAL = [
  { title: "Il primo suono", steps: ["Collega la chitarra alla scheda audio e apri Altro → Impostazioni audio: scegli la scheda, l'ingresso e un buffer di 128 campioni.", "Suona: la barra IN deve muoversi.", "Clicca il nome in alto e apri la catena pronta Clean.", "Clicca il pedale NAM, premi Scegli un suono e apri un file .nam.", "Se la cattura è senza cassa, fai lo stesso nel pedale IR con un file .wav.", "Premi Salva e scegli uno spazio."] },
  { title: "Un ordine che funziona", steps: ["Gate: toglie il rumore.", "NAM: l'ampli.", "IR: la cassa.", "EQ: le correzioni.", "Delay: l'eco.", "Riverbero: l'ambiente.", "È solo un punto di partenza: sposta un pedale alla volta e ascolta cosa cambia."] },
  { title: "Fila", steps: ["Premi un + per aggiungere un pedale in quel punto.", "Trascina un pedale, o usa ← e → nel pannello, per spostarlo.", "In Fila ci stanno 12 pedali."] },
  { title: "Griglia", steps: ["Clicca il cerchio di una casella libera per aggiungere un pedale.", "Trascina il pallino a destra di un pedale fino al pedale da collegare. Con il dito usa Collega a… nel pannello.", "Clicca una linea per cambiarne il volume o scollegarla.", "Se non c'è posto, Fai spazio sposta tutto di una colonna a destra.", "Un pedale sbiadito non è collegato e non si sente.", "In Griglia ci stanno 24 pedali. In ogni catena puoi usare al massimo 2 NAM e 4 IR."] },
  { title: "Salvare i suoni", steps: ["Clicca il nome in alto: trovi 8 catene pronte e 32 spazi, divisi in 8 gruppi da A a D.", "Il tasto ⋯ di uno spazio serve a rinominarlo, copiarlo o svuotarlo.", "In Altro puoi esportare una catena in un file e importarla su un altro PC. I file NAM e IR vanno copiati a parte."] },
  { title: "Tasti rapidi", pairs: [["Canc", "elimina il pedale scelto"], ["Alt + frecce", "sposta il pedale"], ["Frecce su una manopola", "cambiano il valore"], ["Maiusc mentre trascini", "regolazione fine"], ["Ctrl + Z", "annulla"], ["Ctrl + S", "salva"]] },
  { title: "Se qualcosa non va", pairs: [["Non sento niente", "Guarda le barre. IN ferma: controlla scheda e ingresso. IN si muove e OUT no: controlla che i pedali arrivino all'uscita e che il gate non sia troppo alto."], ["Il suono arriva in ritardo", "Abbassa il buffer in Altro → Impostazioni audio e, se la tua scheda ha il suo driver ASIO, usalo."], ["Sento scrocchi", "Alza il buffer, oppure spegni qualche pedale se la CPU è alta."], ["Il suono è aspro e ronzante", "Manca la cassa: carica un file nel pedale IR."], ["Un file non si trova", "È stato spostato o il disco è scollegato. Rimettilo al suo posto e riapri la catena, oppure sceglilo di nuovo."]] },
];
