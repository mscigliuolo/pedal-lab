#include "FactoryPresets.h"
#include "chain/ChainEdit.h"
#include "dsp/Text.h"

namespace
{
struct Item
{
    const char* type;
    int row, col;
    std::vector<float> values; // vuoto = valori di partenza
    bool on = true;
};
struct Wire { int from, to; float db; }; // indici in Item; kIn e kOut agli estremi

FactoryPreset make(const char* name, const char* about, bool grid, const std::vector<Item>& items, const std::vector<Wire>& wires, float outGain,
                   const char* group, const std::vector<const char*>& why, const char* tip)
{
    FactoryPreset p { tr(name), tr(about), {}, tr(group), {}, tr(tip) };
    for (const auto* w : why) p.why.add(tr(w));
    auto& c = p.chain;
    c.grid = grid;
    c.outGain = outGain; // volumi simili fra le catene pronte
    for (const auto& i : items)
    {
        int slot = -1;
        const auto error = chainedit::add(c, i.type, i.row, i.col, &slot);
        jassertquiet(error.isEmpty());
        for (size_t k = 0; k < i.values.size(); ++k) c.find(slot)->values[k] = i.values[k];
        c.find(slot)->on = i.on;
    }
    if (grid)
    {
        c.links.clear();
        for (const auto& w : wires) c.links.push_back({ w.from, w.to, w.db }); // gli slot seguono l'ordine degli Item
    }
    const auto warnings = sanitize(c);
    jassertquiet(warnings.isEmpty());
    return p;
}

constexpr const char* withFiles = "Con i tuoi file NAM e IR";

// Catena di un genere: in Fila, con Ampli e Cassa interni, quindi suona senza file.
FactoryPreset genre(const char* name, const char* about, float outGain, const std::vector<Item>& items, const std::vector<const char*>& why, const char* tip)
{
    return make(name, about, false, items, {}, outGain, "Per genere, senza file", why, tip);
}
} // namespace

const std::vector<FactoryPreset>& factoryPresets()
{
    static const std::vector<FactoryPreset> all {
        make("Clean", "Pulito e largo: poco effetto, il suono resta davanti.", false,
             { { "gate", 0, 0, { -70, 120 } }, { "nam", 0, 1, {} }, { "ir", 0, 2, { 80, 9000, 100 } },
               { "eq", 0, 3, { -1.5f, -1, 0, 1, 1.5f, 0 } }, { "rvb", 0, 4, { 1.8f, 20 } } }, {}, 0, withFiles,
             { "IR: è la cassa, e lascia passare più acuti delle altre catene.",
               "EQ: meno bassi e un po' più di acuti, così gli accordi restano chiari.",
               "Riverbero: poco, dà spazio senza allontanare la chitarra." },
             "Alza il Mix del riverbero fino a 35 per gli arpeggi."),
        make("Crunch", "Ritmica: medi in evidenza e un'eco corta che ingrossa.", false,
             { { "gate", 0, 0, { -60, 80 } }, { "nam", 0, 1, { 3, 0 } }, { "ir", 0, 2, { 90, 7500, 100 } },
               { "eq", 0, 3, { -2, 0, 2, 1.5f, 0, 0 } }, { "dly", 0, 4, { 110, 5, 14 } }, { "rvb", 0, 5, { 1.2f, 14 } } }, {}, 0, withFiles,
             { "NAM: riceve 3 dB in più, quindi un ampli al limite si sporca.",
               "EQ: i medi in evidenza fanno uscire la ritmica in mezzo agli altri strumenti.",
               "Delay: un'eco di 110 ms non si sente come ripetizione, ingrossa il suono." },
             "Porta il Mix del delay a 0 e riascolta: capisci quanto ingrossava."),
        make("Lead", "Assolo: più spinta nell'ampli, medi avanti, eco lunga.", false,
             { { "gate", 0, 0, { -55, 100 } }, { "nam", 0, 1, { 6, -2 } }, { "ir", 0, 2, { 100, 7000, 100 } },
               { "eq", 0, 3, { -3, 0, 3, 2, 0, 1 } }, { "dly", 0, 4, { 420, 32, 26 } }, { "rvb", 0, 5, { 2.5f, 22 } } }, {}, 0, withFiles,
             { "NAM: 6 dB in più in ingresso danno note più lunghe.",
               "EQ: meno bassi e più medi portano l'assolo davanti.",
               "Delay: 420 ms riempiono le pause fra una frase e l'altra." },
             "Regola il Tempo del delay sul tuo brano."),
        make("Ambient", "Suoni sospesi: due echi e un riverbero molto lungo.", false,
             { { "nam", 0, 0, { -3, 0 } }, { "ir", 0, 1, { 80, 9000, 100 } }, { "dly", 0, 2, { 380, 40, 35 } },
               { "dly", 0, 3, { 760, 45, 35 } }, { "rvb", 0, 4, { 8, 50 } } }, {}, 8, withFiles,
             { "NAM: riceve meno segnale, così l'ampli resta pulito.",
               "Due delay: il secondo dura il doppio del primo e le ripetizioni si intrecciano.",
               "Riverbero: 8 secondi trasformano le note in un tappeto." },
             "Suona poche note e lasciale finire."),
        make("Due ampli", "Il segnale si divide in due ampli, ognuno con la sua cassa, e poi si riunisce.", true,
             { { "gate", 0, 0, { -60, 80 } }, { "nam", 0, 2, {} }, { "nam", 2, 2, { 4, 0 } }, { "ir", 0, 4, { 80, 9000, 100 } },
               { "ir", 2, 4, { 110, 6500, 100 } }, { "rvb", 0, 6, { 1.8f, 18 } } },
             { { kIn, 0, 0 }, { 0, 1, 0 }, { 0, 2, 0 }, { 1, 3, 0 }, { 2, 4, 0 }, { 3, 5, -6 }, { 4, 5, -6 }, { 5, kOut, 0 } }, 0, withFiles,
             { "Le due linee dopo il gate mandano lo stesso suono a due ampli diversi.",
               "Il secondo ampli è più spinto e ha una cassa più scura.",
               "Le linee finali sono a −6 dB, così insieme non raddoppiano il volume." },
             "Carica un ampli pulito sopra e uno distorto sotto."),
        make("Due casse", "Un ampli e due casse: cambia i volumi delle linee per dosarle.", true,
             { { "gate", 0, 0, { -60, 80 } }, { "nam", 0, 2, {} }, { "ir", 0, 4, { 80, 9000, 100 } }, { "ir", 2, 4, { 120, 5500, 100 } },
               { "rvb", 0, 6, { 1.6f, 18 } } },
             { { kIn, 0, 0 }, { 0, 1, 0 }, { 1, 2, 0 }, { 1, 3, 0 }, { 2, 4, -6 }, { 3, 4, -6 }, { 4, kOut, 0 } }, 0, withFiles,
             { "Il suono dell'ampli va a due casse affiancate, come con due microfoni.",
               "La seconda cassa è più scura e aggiunge corpo." },
             "Clicca le linee verso il riverbero e cambia il volume di una sola."),
        make("Asciutto + effetti", "Il suono asciutto resta intero; eco e riverbero viaggiano accanto.", true,
             { { "gate", 0, 0, { -60, 80 } }, { "nam", 0, 2, {} }, { "ir", 0, 4, {} }, { "dly", 1, 6, { 400, 35, 100 } },
               { "rvb", 1, 8, { 3.5f, 60 } } },
             { { kIn, 0, 0 }, { 0, 1, 0 }, { 1, 2, 0 }, { 2, kOut, 0 }, { 2, 3, 0 }, { 3, 4, 0 }, { 4, kOut, -10 } }, -1.5f, withFiles,
             { "Il suono asciutto va dritto all'uscita e resta sempre chiaro.",
               "Delay e riverbero hanno un percorso loro, dosato dalla linea finale." },
             "Clicca la linea dal riverbero all'uscita per dosare tutti gli effetti insieme."),
        make("Doppio delay", "Due echi con tempi diversi, uno accanto all'altro, che si rincorrono.", true,
             { { "gate", 0, 0, { -60, 80 } }, { "nam", 0, 2, {} }, { "ir", 0, 4, {} }, { "dly", 1, 6, { 330, 35, 100 } },
               { "dly", 2, 6, { 495, 35, 100 } }, { "rvb", 0, 8, { 2, 18 } } },
             { { kIn, 0, 0 }, { 0, 1, 0 }, { 1, 2, 0 }, { 2, 5, 0 }, { 2, 3, 0 }, { 2, 4, 0 }, { 3, 5, -11 }, { 4, 5, -12 }, { 5, kOut, 0 } }, 0, withFiles,
             { "Il secondo tempo è una volta e mezza il primo: le ripetizioni cadono in punti diversi.",
               "I due delay sono affiancati, quindi uno non ripete l'altro.",
               "Le linee dei delay sono basse: il suono diretto resta davanti." },
             "Cambia il Tempo di un solo delay e ascolta il nuovo ritmo."),
        genre("Blues caldo", "Appena sporco e morbido: più forte suoni, più si scalda.", -10,
              { { "od", 0, 0, { 25, 45, 60 } },
                { "amp", 0, 1, { 1, 35, 50, 60, 50, 45, 65 } },
                { "cab", 0, 2, { 1, 80, 6500, 0 } },
                { "boost", 0, 3, { 4 }, false },
                { "rvb", 0, 4, { 1.6f, 18 } } },
              { "Overdrive: Gain basso e Livello alto. Non distorce da solo, spinge l'ampli.",
                "Ampli Crunch: segue la mano, pulito se suoni piano e sporco se suoni forte.",
                "Cassa 2x12: calda, con gli acuti addolciti.",
                "Booster: è spento. Accendilo per l'assolo: dopo la cassa alza solo il volume." },
              "Abbassa il volume della chitarra invece di spegnere l'overdrive."),
        genre("Rock classico", "Ritmica piena e aperta, con i medi in evidenza.", -10.5f,
              { { "gate", 0, 0, { -65, 120 } },
                { "amp", 0, 1, { 1, 65, 50, 65, 58, 55, 65 } },
                { "cab", 0, 2, { 2, 85, 7500, 0 } },
                { "dly", 0, 3, { 100, 5, 10 } },
                { "rvb", 0, 4, { 1, 10 } } },
              { "Ampli Crunch: Gain a metà strada, così le corde degli accordi restano distinte.",
                "Medi alti: è la zona in cui la chitarra si fa sentire nel gruppo.",
                "Cassa 4x12: dà peso alle corde basse.",
                "Delay: un'eco cortissima che allarga il suono." },
              "Togli Gain prima di aggiungerlo: spesso il suono diventa più grosso."),
        genre("Punk", "Diretto e ruvido: poche cose e tanta energia.", -11,
              { { "gate", 0, 0, { -58, 60 } },
                { "amp", 0, 1, { 2, 55, 45, 65, 62, 60, 75 } },
                { "cab", 0, 2, { 2, 100, 8500, 0 } } },
              { "Ampli Lead: già bello sporco, non servono pedali di distorsione.",
                "Master alto: comprime e rende le pennate tutte forti uguali.",
                "Low cut a 100: toglie rimbombo quando suoni veloce.",
                "Niente riverbero: il suono resta in faccia." },
              "Suona solo pennate verso il basso e senti come cambia l'attacco."),
        genre("Grunge", "Distorsione spessa su un ampli pulito, cupa e sporca.", -13.5f,
              { { "gate", 0, 0, { -60, 90 } },
                { "dist", 0, 1, { 65, 42, 50 } },
                { "amp", 0, 2, { 0, 45, 58, 45, 50, 45, 60 } },
                { "cab", 0, 3, { 2, 80, 6500, 0 } },
                { "chorus", 0, 4, { 0.8f, 45, 35 }, false } },
              { "Distorsore: qui la distorsione viene dal pedale, non dall'ampli.",
                "Ampli Clean: spegnendo il pedale passi subito alla strofa pulita.",
                "Tono basso: il suono resta scuro e pesante.",
                "Chorus: è spento. Accendilo nelle parti pulite per un suono acquoso." },
              "Alterna strofa pulita e ritornello spegnendo e accendendo il distorsore."),
        genre("Metal anni '80", "Ritmica serrata e tagliente, con i medi scavati.", -9.5f,
              { { "gate", 0, 0, { -50, 50 } },
                { "od", 0, 1, { 10, 60, 70 } },
                { "amp", 0, 2, { 3, 55, 58, 32, 65, 62, 60 } },
                { "cab", 0, 3, { 2, 95, 8500, 0 } },
                { "eq", 0, 4, { 1, -3, -2, 1, 2, 0 } } },
              { "Gate: chiude in fretta, così le pause fra i colpi sono silenzio vero.",
                "Overdrive: Gain quasi a zero e Livello alto. Stringe i bassi e rende il palm mute più secco.",
                "Ampli High Gain: tanta distorsione, ma non al massimo.",
                "EQ: meno medi e più acuti danno il taglio tipico di quegli anni." },
              "Se con il gruppo la chitarra sparisce, rialza i Medi."),
        genre("Metal moderno", "Bassi controllati e attacco preciso, adatto alle accordature basse.", -9.5f,
              { { "gate", 0, 0, { -48, 40 } },
                { "od", 0, 1, { 5, 65, 75 } },
                { "amp", 0, 2, { 3, 48, 42, 55, 58, 60, 55 } },
                { "cab", 0, 3, { 2, 110, 7500, 0 } },
                { "eq", 0, 4, { -1.5f, -3, 1, 1.5f, 1, 0 } } },
              { "Gate: Soglia alta, per ritmiche con stacchi netti.",
                "Overdrive: serve a togliere i bassi molli prima dell'ampli.",
                "Gain sotto la metà: le note basse restano leggibili.",
                "Low cut a 110: lascia posto al basso e alla cassa della batteria." },
              "Registra due volte la stessa parte, una a sinistra e una a destra: diventa enorme."),
        genre("Assolo rock", "Note lunghe e cantabili, con eco e spazio.", -4,
              { { "gate", 0, 0, { -60, 150 } },
                { "od", 0, 1, { 30, 50, 60 } },
                { "amp", 0, 2, { 2, 60, 45, 68, 52, 50, 60 } },
                { "cab", 0, 3, { 2, 110, 6500, 0 } },
                { "chorus", 0, 4, { 0.6f, 30, 20 } },
                { "dly", 0, 5, { 420, 30, 24 } },
                { "rvb", 0, 6, { 2.4f, 20 } } },
              { "Overdrive più ampli Lead: le due distorsioni leggere sommate allungano le note.",
                "Medi alti e High cut basso: il suono canta e non punge.",
                "Chorus: pochissimo, solo per allargare.",
                "Delay: riempie le pause fra le frasi." },
              "Regola il Tempo del delay sul brano: a 120 BPM una nota da un quarto dura 500 ms."),
        genre("Funk pulito", "Secco, brillante e con le pennate tutte uguali.", -0.5f,
              { { "comp", 0, 0, { -26, 5, 8, 50 } },
                { "wah", 0, 1, { 50, 55, 65, 50 }, false },
                { "amp", 0, 2, { 0, 25, 42, 48, 64, 62, 55 } },
                { "cab", 0, 3, { 0, 120, 10000, 0 } },
                { "rvb", 0, 4, { 0.8f, 8 } } },
              { "Compressore: pareggia le pennate, così anche le note mute si sentono.",
                "Wah: è spento. Accendilo: è automatico e si apre quando suoni più forte.",
                "Ampli Clean con Gain basso: nessuna distorsione, solo attacco.",
                "Cassa 1x12 e Low cut a 120: suono magro, che lascia spazio al basso." },
              "Usa il pickup al ponte insieme a quello centrale, se la chitarra lo permette."),
        genre("Country", "Pulito e scattante, con un'eco cortissima.", -2.5f,
              { { "comp", 0, 0, { -28, 6, 20, 50 } },
                { "amp", 0, 1, { 0, 38, 45, 50, 66, 60, 60 } },
                { "cab", 0, 2, { 0, 100, 10000, 0 } },
                { "dly", 0, 3, { 120, 8, 22 } },
                { "rvb", 0, 4, { 1.4f, 12 } } },
              { "Compressore: l'Attacco a 20 ms lascia passare lo schiocco e poi tiene la nota.",
                "Ampli Clean: acuti e presenza alti per un suono brillante.",
                "Delay: una sola ripetizione a 120 ms, il rimbalzo tipico di questo genere." },
              "Pizzica le corde anche con le dita, non solo con il plettro."),
        genre("Jazz morbido", "Rotondo e scuro, senza effetti in vista.", -1,
              { { "amp", 0, 0, { 0, 28, 55, 55, 30, 25, 50 } },
                { "cab", 0, 1, { 0, 70, 4500, 0 } },
                { "rvb", 0, 2, { 1.2f, 10 } } },
              { "Ampli Clean: Acuti e Presenza bassi, l'attacco diventa rotondo.",
                "High cut a 4500: toglie il rumore delle dita e del plettro.",
                "Riverbero: appena, come una stanza piccola." },
              "Usa il pickup al manico e abbassa un po' il tono della chitarra."),
        genre("Reggae", "Accordi corti e asciutti, con l'eco che rimbalza.", 2,
              { { "comp", 0, 0, { -22, 4, 5, 50 } },
                { "amp", 0, 1, { 0, 25, 45, 58, 50, 40, 55 } },
                { "cab", 0, 2, { 1, 130, 6500, 0 } },
                { "phaser", 0, 3, { 0.4f, 45, 25 }, false },
                { "dly", 0, 4, { 375, 40, 20 } },
                { "rvb", 0, 5, { 1.8f, 16 } } },
              { "Compressore: rende uguali tutti gli accordi in levare.",
                "Low cut a 130: i bassi li fa il basso, qui restano solo gli accordi.",
                "Phaser: è spento. Accendilo per un suono che si muove piano.",
                "Delay: a 80 BPM, 375 ms sono metà di un quarto." },
              "Alza il Feedback del delay su un accordo solo, poi riabbassalo."),
        genre("Surf", "Pulito, bagnato e tremolante.", -3,
              { { "amp", 0, 0, { 0, 35, 45, 52, 66, 58, 60 } },
                { "cab", 0, 1, { 1, 100, 9000, 0 } },
                { "trem", 0, 2, { 6, 45 } },
                { "rvb", 0, 3, { 3, 40 } } },
              { "Ampli Clean: brillante, perché il riverbero ammorbidisce gli acuti.",
                "Tremolo: il volume pulsa 6 volte al secondo.",
                "Riverbero: molto più del solito. Qui è il protagonista." },
              "Regola la Velocità del tremolo sul ritmo del brano."),
        genre("Pop arioso", "Arpeggi puliti, larghi e luccicanti.", 4,
              { { "comp", 0, 0, { -24, 3, 12, 50 } },
                { "amp", 0, 1, { 0, 30, 42, 48, 60, 60, 55 } },
                { "cab", 0, 2, { 1, 110, 11000, 0 } },
                { "chorus", 0, 3, { 0.9f, 40, 35 } },
                { "dly", 0, 4, { 375, 35, 25 } },
                { "rvb", 0, 5, { 2.8f, 25 } } },
              { "Compressore leggero: tutte le note dell'arpeggio restano presenti.",
                "High cut a 11000: lascia passare l'aria.",
                "Chorus: allarga la chitarra in stereo.",
                "Delay: a 120 BPM, 375 ms sono tre quarti di battito e creano un ritmo che si incastra con il tuo." },
              "Suona note tutte uguali a tempo e lascia che il delay completi il disegno."),
        genre("Psichedelia", "Fuzz che ondeggia, con echi lunghi.", -0.5f,
              { { "fuzz", 0, 0, { 60, 45, 50 } },
                { "phaser", 0, 1, { 0.4f, 65, 45 } },
                { "amp", 0, 2, { 0, 40, 48, 55, 50, 45, 60 } },
                { "cab", 0, 3, { 2, 85, 6500, 0 } },
                { "dly", 0, 4, { 480, 45, 28 } },
                { "rvb", 0, 5, { 3, 24 } } },
              { "Fuzz: per primo, così riceve la chitarra diretta.",
                "Phaser: dopo il fuzz il movimento si sente molto di più.",
                "Ampli Clean: la distorsione la fa già il fuzz.",
                "Delay: un Feedback alto lascia una scia lunga." },
              "Suona note singole: gli accordi pieni con il fuzz si confondono."),
        genre("Muro di suono", "Accordi distorti immersi in eco e riverbero.", -5,
              { { "gate", 0, 0, { -68, 250 } },
                { "dist", 0, 1, { 50, 48, 50 } },
                { "amp", 0, 2, { 0, 45, 48, 55, 52, 48, 60 } },
                { "cab", 0, 3, { 2, 95, 7500, 0 } },
                { "chorus", 0, 4, { 0.5f, 65, 50 } },
                { "dly", 0, 5, { 330, 50, 38 } },
                { "rvb", 0, 6, { 6, 45 } } },
              { "Distorsore: Gain medio, perché gli effetti dopo impastano già molto.",
                "Chorus: lento e profondo, fa ondeggiare gli accordi.",
                "Delay e riverbero: Mix alti, le note si fondono in un tappeto unico.",
                "Gate: Rilascio lungo, per non tagliare la coda delle note." },
              "Suona accordi aperti e lasciali suonare uno sull'altro."),
    };
    return all;
}
