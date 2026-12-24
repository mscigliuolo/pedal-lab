#include "ChainModel.h"
#include <algorithm>
#include <atomic>
#include <cmath>
#include "dsp/Text.h"

const std::vector<BlockTypeSpec>& blockTypes()
{
    // I sei pedali della 0.1 restano nel loro ordine: chainFromLegacy ci conta.
    static const std::vector<BlockTypeSpec> types {
        { "gate", "Gate", "Dinamica", "Toglie ronzio e fruscio quando non suoni. Di solito va all'inizio.", kMaxSlots, false, "gate_on",
          { { "thresh", "Soglia", -90, 0, -60, 1, "dB", "gate_thresh" }, { "release", "Rilascio", 5, 500, 80, 1, "ms", "gate_release" } } },
        { "comp", "Compressore", "Dinamica", "Avvicina le note forti a quelle deboli: il suono diventa più uniforme.", kMaxSlots, false, nullptr,
          { { "thresh", "Soglia", -60, 0, -20, 1, "dB" },
            { "ratio", "Ratio", 1, 20, 4, 0.5f, ":1" },
            { "attack", "Attacco", 1, 100, 10, 1, "ms" },
            { "level", "Livello", 0, 100, 50, 1, "%" } } },
        { "sust", "Sustainer", "Dinamica", "Fa durare le note più a lungo, con una manopola sola.", kMaxSlots, false, nullptr,
          { { "sustain", "Sustain", 0, 100, 60, 1, "%" },
            { "tone", "Tono", 0, 100, 50, 1, "%" },
            { "level", "Livello", 0, 100, 50, 1, "%" } } },
        { "wah", "Wah", "Filtri e pitch", "Il suono \"parla\": un filtro che si apre e si chiude, anche seguendo la tua mano.", kMaxSlots, false, nullptr,
          { { "pos", "Posizione", 0, 100, 50, 1, "%" },
            { "q", "Risonanza", 0, 100, 50, 1, "%" },
            { "auto", "Automatico", 0, 100, 50, 1, "%" },
            { "level", "Livello", 0, 100, 50, 1, "%" } } },
        { "harm", "Armonizzatore", "Filtri e pitch", "Aggiunge una seconda voce, più alta o più bassa di quanto scegli.", 4, false, nullptr,
          { { "shift", "Intervallo", -24, 24, 12, 1, "st" },
            { "mix", "Mix", 0, 100, 50, 1, "%" },
            { "level", "Livello", 0, 100, 50, 1, "%" } } },
        { "oct", "Octaver", "Filtri e pitch", "Aggiunge un'ottava sotto e una sopra alla nota che suoni.", 4, false, nullptr,
          { { "sub", "Ottava sotto", 0, 100, 50, 1, "%" },
            { "up", "Ottava sopra", 0, 100, 0, 1, "%" },
            { "dry", "Diretto", 0, 100, 100, 1, "%" } } },
        { "whammy", "Pitch Bend", "Filtri e pitch", "Fa scivolare l'intonazione, come una leva molto lunga.", 4, false, nullptr,
          { { "shift", "Intervallo", -24, 24, 12, 1, "st" },
            { "pos", "Pedale", 0, 100, 0, 1, "%" },
            { "mix", "Mix", 0, 100, 100, 1, "%" } } },
        { "boost", "Booster", "Distorsione", "Alza il volume senza cambiare il suono. Prima dell'ampli lo fa distorcere di più.", kMaxSlots, false, nullptr,
          { { "boost", "Boost", 0, 20, 6, 0.5f, "dB" } } },
        { "od", "Overdrive", "Distorsione", "Distorsione morbida, che segue la forza della mano.", kMaxSlots, false, nullptr,
          { { "gain", "Gain", 0, 100, 40, 1, "%" },
            { "tone", "Tono", 0, 100, 50, 1, "%" },
            { "level", "Livello", 0, 100, 50, 1, "%" } } },
        { "dist", "Distorsore", "Distorsione", "Distorsione piena e compatta, per rock e metal.", kMaxSlots, false, nullptr,
          { { "gain", "Gain", 0, 100, 65, 1, "%" },
            { "tone", "Tono", 0, 100, 50, 1, "%" },
            { "level", "Livello", 0, 100, 50, 1, "%" } } },
        { "fuzz", "Fuzz", "Distorsione", "Distorsione estrema e ronzante, dal sapore anni '60.", kMaxSlots, false, nullptr,
          { { "fuzz", "Fuzz", 0, 100, 70, 1, "%" },
            { "tone", "Tono", 0, 100, 50, 1, "%" },
            { "level", "Livello", 0, 100, 50, 1, "%" } } },
        { "amp", "Ampli", "Ampli e casse", "Un amplificatore già pronto, senza file. Dopo mettici una Cassa.", 4, false, nullptr,
          { { "model", "Modello", 0, 3, 0, 1, "", nullptr, { "Clean", "Crunch", "Lead", "High Gain" } },
            { "gain", "Gain", 0, 100, 40, 1, "%" },
            { "bass", "Bassi", 0, 100, 50, 1, "%" },
            { "mid", "Medi", 0, 100, 50, 1, "%" },
            { "treble", "Acuti", 0, 100, 50, 1, "%" },
            { "presence", "Presenza", 0, 100, 50, 1, "%" },
            { "master", "Master", 0, 100, 60, 1, "%" } } },
        { "nam", "NAM", "Ampli e casse", "La cattura di un ampli o di un pedale vero. Serve un file .nam.", 2, true, "nam_on",
          { { "in", "Ingresso", -24, 24, 0, 0.1f, "dB", "nam_in" }, { "out", "Uscita", -24, 24, 0, 0.1f, "dB", "nam_out" } } },
        { "cab", "Cassa", "Ampli e casse", "Una cassa con il microfono già pronta, senza file. Va dopo l'ampli.", kMaxSlots, false, nullptr,
          { { "model", "Modello", 0, 2, 1, 1, "", nullptr, { "1x12", "2x12", "4x12" } },
            { "lowcut", "Low cut", 20, 300, 80, 1, "Hz" },
            { "highcut", "High cut", 2000, 20000, 9000, 10, "Hz" },
            { "level", "Livello", -24, 12, 0, 0.1f, "dB" } } },
        { "ir", "IR", "Ampli e casse", "La cassa e il microfono. Va dopo l'ampli, se la cattura non ha già la cassa.", 4, true, "ir_on",
          { { "lowcut", "Low cut", 20, 300, 80, 1, "Hz", "ir_lowcut" }, { "highcut", "High cut", 2000, 20000, 8000, 10, "Hz", "ir_highcut" },
            { "mix", "Mix", 0, 100, 100, 1, "%", "ir_mix" } } },
        { "eq", "EQ", "Equalizzatore", "Alza o abbassa singole zone del suono.", kMaxSlots, false, "eq_on",
          { { "b100", "100 Hz", -12, 12, 0, 0.1f, "dB", "eq_b100" }, { "b400", "400 Hz", -12, 12, 0, 0.1f, "dB", "eq_b400" },
            { "b800", "800 Hz", -12, 12, 0, 0.1f, "dB", "eq_b800" }, { "b1600", "1,6 kHz", -12, 12, 0, 0.1f, "dB", "eq_b1600" },
            { "b3200", "3,2 kHz", -12, 12, 0, 0.1f, "dB", "eq_b3200" }, { "level", "Livello", -12, 12, 0, 0.1f, "dB", "eq_level" } } },
        { "chorus", "Chorus", "Modulazione", "Raddoppia la chitarra e la allarga in stereo, come se suonaste in due.", kMaxSlots, false, nullptr,
          { { "rate", "Velocità", 0.1f, 10, 1.2f, 0.1f, "Hz" },
            { "depth", "Profondità", 0, 100, 50, 1, "%" },
            { "mix", "Mix", 0, 100, 50, 1, "%" } } },
        { "phaser", "Phaser", "Modulazione", "Un movimento lento e vellutato che attraversa il suono.", kMaxSlots, false, nullptr,
          { { "rate", "Velocità", 0.1f, 10, 0.8f, 0.1f, "Hz" },
            { "depth", "Profondità", 0, 100, 50, 1, "%" },
            { "feedback", "Feedback", 0, 100, 30, 1, "%" } } },
        { "flanger", "Flanger", "Modulazione", "Un movimento metallico, come un aereo che passa.", kMaxSlots, false, nullptr,
          { { "rate", "Velocità", 0.1f, 10, 0.5f, 0.1f, "Hz" },
            { "depth", "Profondità", 0, 100, 50, 1, "%" },
            { "feedback", "Feedback", 0, 100, 40, 1, "%" },
            { "mix", "Mix", 0, 100, 50, 1, "%" } } },
        { "trem", "Tremolo", "Modulazione", "Il volume va su e giù a ritmo.", kMaxSlots, false, nullptr,
          { { "rate", "Velocità", 0.5f, 15, 5, 0.1f, "Hz" },
            { "depth", "Profondità", 0, 100, 60, 1, "%" } } },
        { "dly", "Delay", "Ambiente", "Ripete quello che suoni. Di solito va dopo ampli e cassa.", kMaxSlots, false, "dly_on",
          { { "time", "Tempo", 20, 2000, 380, 1, "ms", "dly_time" }, { "feedback", "Feedback", 0, 95, 30, 1, "%", "dly_feedback" },
            { "mix", "Mix", 0, 100, 25, 1, "%", "dly_mix" } } },
        { "rvb", "Riverbero", "Ambiente", "Mette il suono in una stanza. Di solito è l'ultimo pedale.", kMaxSlots, false, "rvb_on",
          { { "decay", "Durata", 0.1f, 10, 2, 0.1f, "s", "rvb_decay" }, { "mix", "Mix", 0, 100, 25, 1, "%", "rvb_mix" } } },
        { "vol", "Volume", "Volume", "Alza o abbassa il volume in quel punto della catena.", kMaxSlots, false, nullptr,
          { { "level", "Livello", -40, 12, 0, 0.1f, "dB" } } },
    };
    return types;
}

const BlockTypeSpec* findBlockType(const juce::String& key)
{
    for (const auto& t : blockTypes())
        if (key == t.key) return &t;
    return nullptr;
}

template <typename C>
static auto* findBlockIn(C& c, int slot)
{
    const auto it = std::find_if(c.blocks.begin(), c.blocks.end(), [slot](const Block& b) { return b.slot == slot; });
    return it != c.blocks.end() ? &*it : nullptr;
}
Block* Chain::find(int slot) { return findBlockIn(*this, slot); }
const Block* Chain::find(int slot) const { return findBlockIn(*this, slot); }

template <typename C>
static auto* findLinkIn(C& c, int from, int to)
{
    const auto it = std::find_if(c.links.begin(), c.links.end(), [=](const Link& l) { return l.from == from && l.to == to; });
    return it != c.links.end() ? &*it : nullptr;
}
Link* Chain::findLink(int from, int to) { return findLinkIn(*this, from, to); }
const Link* Chain::findLink(int from, int to) const { return findLinkIn(*this, from, to); }

int Chain::count(const juce::String& type) const
{
    return (int) std::count_if(blocks.begin(), blocks.end(), [&](const Block& b) { return b.type == type; });
}

int newUid()
{
    static std::atomic<int> next { 1 };
    return next++;
}

float clampControl(const ControlSpec& c, double v)
{
    if (!std::isfinite(v)) return c.def;
    v = std::clamp(v, (double) c.min, (double) c.max);
    return (float) (c.options.empty() ? v : std::round(v));
}

void relinkRow(Chain& c)
{
    std::stable_sort(c.blocks.begin(), c.blocks.end(), [](const Block& a, const Block& b) { return a.col < b.col; });
    std::vector<Link> links;
    int prev = kIn, col = 0;
    auto add = [&](int to) {
        const auto* old = c.findLink(prev, to);
        links.push_back({ prev, to, old != nullptr ? old->gainDb : 0.0f });
        prev = to;
    };
    for (auto& b : c.blocks)
    {
        b.row = 0;
        b.col = col++;
        add(b.slot);
    }
    add(kOut);
    c.links = std::move(links);
}

juce::StringArray sanitize(Chain& c)
{
    juce::StringArray warnings;
    std::vector<Block> kept;
    std::set<int> slots;
    std::set<std::pair<int, int>> cells;
    std::map<juce::String, int> counts;

    for (auto& b : c.blocks)
    {
        const auto* t = findBlockType(b.type);
        if (t == nullptr) { warnings.add(tr("pedale sconosciuto, saltato: ") + b.type); continue; }
        const bool badPlace = b.slot < 0 || b.slot >= kMaxSlots || slots.count(b.slot) > 0
            || (c.grid && (b.row < 0 || b.row >= kRows || b.col < 0 || b.col >= kCols || cells.count({ b.row, b.col }) > 0))
            || (!c.grid && (int) kept.size() >= kCols);
        if (badPlace) { warnings.add(tr("posizione non valida, saltato: ") + t->name); continue; }
        if (counts[b.type] >= t->maxCount) { warnings.add(tr("troppi pedali dello stesso tipo, saltato: ") + t->name); continue; }
        ++counts[b.type];
        slots.insert(b.slot);
        cells.insert({ b.row, b.col });
        for (size_t i = 0; i < t->controls.size(); ++i) b.values[i] = clampControl(t->controls[i], b.values[i]);
        if (!t->usesFile) b.file.clear();
        if (b.uid == 0) b.uid = newUid();
        kept.push_back(b);
    }
    c.blocks = std::move(kept);
    c.inGain = std::isfinite(c.inGain) ? std::clamp(c.inGain, -24.0f, 24.0f) : 0.0f;
    c.outGain = std::isfinite(c.outGain) ? std::clamp(c.outGain, -40.0f, 12.0f) : 0.0f;

    std::vector<Link> links;
    std::set<std::pair<int, int>> seen;
    int dropped = 0;
    for (auto l : c.links)
    {
        const auto *a = c.find(l.from), *b = c.find(l.to);
        const bool ok = (l.from == kIn || a != nullptr) && (l.to == kOut || b != nullptr)
            && (a == nullptr || b == nullptr || a->col < b->col) && seen.insert({ l.from, l.to }).second;
        if (!ok) { ++dropped; continue; }
        l.gainDb = std::isfinite(l.gainDb) ? std::clamp(l.gainDb, -60.0f, 12.0f) : 0.0f;
        links.push_back(l);
    }
    c.links = std::move(links);
    if (!c.grid) relinkRow(c);
    else if (dropped > 0) warnings.add(tr("collegamenti non validi scartati: ") + juce::String(dropped));
    return warnings;
}

static std::set<int> reach(const Chain& c, int start, bool forward)
{
    std::set<int> seen { start };
    std::vector<int> todo { start };
    while (!todo.empty())
    {
        const int at = todo.back();
        todo.pop_back();
        for (const auto& l : c.links)
        {
            const int a = forward ? l.from : l.to, b = forward ? l.to : l.from;
            if (a == at && seen.insert(b).second) todo.push_back(b);
        }
    }
    return seen;
}

std::set<int> connectedSlots(const Chain& c)
{
    const auto fwd = reach(c, kIn, true), back = reach(c, kOut, false);
    std::set<int> out;
    for (const auto& b : c.blocks)
        if (fwd.count(b.slot) && back.count(b.slot)) out.insert(b.slot);
    return out;
}

bool reachesOutput(const Chain& c) { return reach(c, kIn, true).count(kOut) > 0; }

std::set<int> monoSummed(const Chain& c)
{
    auto order = c.blocks;
    std::stable_sort(order.begin(), order.end(), [](const Block& a, const Block& b) { return a.col < b.col; });
    std::set<int> stereo, summed;
    for (const auto& b : order)
    {
        const bool in = std::any_of(c.links.begin(), c.links.end(), [&](const Link& l) { return l.to == b.slot && stereo.count(l.from); });
        if (b.type == "nam" && in) summed.insert(b.slot);
        else if (in || b.type == "rvb" || b.type == "chorus") stereo.insert(b.slot);
    }
    return summed;
}

bool isSinglePath(const Chain& c)
{
    std::map<int, int> outs, ins;
    for (const auto& l : c.links)
        if (++outs[l.from] > 1 || ++ins[l.to] > 1) return false;
    return reachesOutput(c) && connectedSlots(c).size() == c.blocks.size();
}

Chain mainPath(const Chain& c)
{
    Chain r;
    r.inGain = c.inGain;
    r.outGain = c.outGain;
    const auto useful = reach(c, kOut, false);
    int at = kIn;
    std::vector<Link> path;
    while (at != kOut)
    {
        const Link* best = nullptr;
        auto key = [&](const Link& l) {
            const auto* b = c.find(l.to);
            return b != nullptr ? b->row * kCols + b->col : kRows * kCols; // l'uscita diretta per ultima
        };
        for (const auto& l : c.links)
            if (l.from == at && useful.count(l.to) && (best == nullptr || key(l) < key(*best))) best = &l;
        if (best == nullptr) break; // nessun percorso
        path.push_back(*best);
        at = best->to;
        if (const auto* b = c.find(at))
        {
            r.blocks.push_back(*b);
            r.blocks.back().col = (int) r.blocks.size() - 1;
        }
    }
    r.links = std::move(path);
    relinkRow(r);
    return r;
}

static juce::var endpointToJson(int e)
{
    return e == kIn ? juce::var("in") : e == kOut ? juce::var("out") : juce::var(e + 1);
}

static int endpointFromJson(const juce::var& v)
{
    if (v.toString() == "in") return kIn;
    if (v.toString() == "out") return kOut;
    return v.isInt() || v.isDouble() || v.isInt64() ? (int) v - 1 : kMaxSlots; // kMaxSlots = non valido
}

static double numberOr(const juce::var& v, double fallback)
{
    return v.isInt() || v.isInt64() || v.isDouble() ? (double) v : fallback;
}

juce::var chainToJson(const Chain& c)
{
    auto* o = new juce::DynamicObject();
    o->setProperty("mode", c.grid ? "grid" : "row");
    o->setProperty("in_gain", c.inGain);
    o->setProperty("out_gain", c.outGain);
    juce::Array<juce::var> blocks, links;
    for (const auto& b : c.blocks)
    {
        auto* j = new juce::DynamicObject();
        j->setProperty("id", b.slot + 1);
        j->setProperty("type", b.type);
        j->setProperty("model", b.spec().name);
        j->setProperty("row", b.row);
        j->setProperty("col", b.col);
        j->setProperty("on", b.on);
        auto* values = new juce::DynamicObject();
        for (size_t i = 0; i < b.spec().controls.size(); ++i) values->setProperty(b.spec().controls[i].id, b.values[i]);
        j->setProperty("values", juce::var(values));
        if (b.spec().usesFile) j->setProperty("file", b.file);
        blocks.add(juce::var(j));
    }
    for (const auto& l : c.links)
    {
        auto* j = new juce::DynamicObject();
        j->setProperty("from", endpointToJson(l.from));
        j->setProperty("to", endpointToJson(l.to));
        j->setProperty("gain", l.gainDb);
        links.add(juce::var(j));
    }
    o->setProperty("blocks", blocks);
    o->setProperty("links", links);
    return juce::var(o);
}

Chain chainFromJson(const juce::var& json, juce::StringArray& warnings)
{
    Chain c;
    c.grid = json["mode"].toString() == "grid";
    c.inGain = (float) numberOr(json["in_gain"], 0);
    c.outGain = (float) numberOr(json["out_gain"], 0);
    c.links.clear();
    if (const auto* blocks = json["blocks"].getArray())
        for (const auto& j : *blocks)
        {
            Block b;
            b.slot = (int) numberOr(j["id"], 0) - 1;
            b.type = j["type"].toString();
            b.row = (int) numberOr(j["row"], 0);
            b.col = (int) numberOr(j["col"], -1);
            b.on = j["on"].isVoid() || (bool) j["on"];
            b.file = j["file"].toString();
            if (const auto* t = findBlockType(b.type))
                for (size_t i = 0; i < t->controls.size(); ++i)
                    b.values[i] = clampControl(t->controls[i], numberOr(j["values"][t->controls[i].id], t->controls[i].def));
            c.blocks.push_back(b);
        }
    if (const auto* links = json["links"].getArray())
        for (const auto& j : *links)
            c.links.push_back({ endpointFromJson(j["from"]), endpointFromJson(j["to"]), (float) numberOr(j["gain"], 0) });
    warnings.addArray(sanitize(c));
    return c;
}
