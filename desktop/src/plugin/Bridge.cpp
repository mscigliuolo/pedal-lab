#include "Bridge.h"
#include "chain/ChainEdit.h"
#include "dsp/Text.h"
#include "preset/FactoryPresets.h"

namespace
{
using Args = juce::Array<juce::var>;
constexpr int kNoBlock = -100;

juce::var obj(std::initializer_list<std::pair<const char*, juce::var>> props)
{
    auto* o = new juce::DynamicObject();
    for (const auto& [k, v] : props) o->setProperty(k, v);
    return juce::var(o);
}

// I percorsi possono arrivare dalla rete: juce::File accetta solo quelli assoluti.
bool validPath(const juce::var& v) { return juce::File::isAbsolutePath(v.toString()); }

juce::var fail(const juce::String& error) { return obj({ { "ok", false }, { "error", error } }); }

bool isNumber(const juce::var& v) { return v.isInt() || v.isInt64() || v.isDouble(); }

// Valori interi scritti come interi nel JSON ("time": 500).
juce::var number(float v)
{
    const float r = std::round(v);
    return std::abs(v - r) < 1e-4f ? juce::var((int) r) : juce::var(std::round((double) v * 1000.0) / 1000.0);
}

juce::var strings(const juce::StringArray& a)
{
    juce::Array<juce::var> out;
    for (const auto& s : a) out.add(s);
    return out;
}

int toInt(const juce::var& v, int fallback)
{
    return isNumber(v) && std::abs((double) v) < 1e6 ? (int) v : fallback;
}

// Id del pedale (1…24) → posto; con ends accetta anche "in" e "out".
int toSlot(const juce::var& v, bool ends = false)
{
    if (ends && v.toString() == "in") return kIn;
    if (ends && v.toString() == "out") return kOut;
    const int id = toInt(v, 0);
    return id >= 1 && id <= kMaxSlots ? id - 1 : kNoBlock;
}

juce::String cleanName(const juce::var& v)
{
    const auto s = v.toString().removeCharacters("\r\n\t").trim().substring(0, 60);
    return s.isNotEmpty() ? s : tr("Senza nome");
}
} // namespace

Bridge::Bridge(PedalLabProcessor& p) : proc(p), lastRevision(p.revision())
{
    ids = { "in_gain", "out_gain" };
    for (int s = 0; s < kMaxSlots; ++s)
    {
        ids.add(PedalLabProcessor::onId(s));
        for (int c = 0; c < kMaxControls; ++c) ids.add(PedalLabProcessor::controlId(s, c));
    }
    for (const auto& id : ids)
    {
        dirty.push_back(std::make_unique<std::atomic<bool>>(false));
        proc.apvts.addParameterListener(id, this);
    }
}

Bridge::~Bridge()
{
    stopTimer();
    for (const auto& id : ids) proc.apvts.removeParameterListener(id, this);
    cancelPendingUpdate();
}

juce::StringArray Bridge::functionNames()
{
    return { "getCatalog", "getState", "setParam", "setGain", "addBlock", "removeBlock", "duplicateBlock", "moveBlock", "makeRoom",
             "connect", "disconnect", "setLinkGain", "setMode", "undo", "newChain", "loadFile", "loadPreset", "savePreset",
             "listPresets", "loadFactory", "loadSlot", "saveSlot", "renameSlot", "copySlot", "clearSlot" };
}

juce::var Bridge::call(const juce::String& fn, const Args& args)
{
    auto arg = [&](int i) { return i < args.size() ? args[i] : juce::var(); };
    auto done = [&](const juce::String& error) { return error.isEmpty() ? obj({ { "ok", true } }) : fail(error); };
    auto report = [&](const ImportReport& r) {
        return obj({ { "ok", r.ok }, { "error", r.error }, { "name", r.name }, { "unsupportedBlocks", strings(r.unsupportedBlocks) },
                     { "missingFiles", strings(r.missingFiles) }, { "warnings", strings(r.warnings) } });
    };

    if (fn == "getCatalog") return getCatalog();
    if (fn == "getState") return getState();
    if (fn == "listPresets") return listPresets();
    if (fn == "undo") return done(proc.undo());
    if (fn == "newChain") { proc.newChain(); return done({}); }

    if (fn == "setParam")
    {
        const int slot = toSlot(arg(0));
        const auto c = proc.chain();
        const auto* b = c.find(slot);
        if (b == nullptr) return fail(tr("pedale non trovato"));
        if (!(isNumber(arg(2)) || arg(2).isBool())) return fail(tr("valore non numerico"));
        if (arg(1).toString() == "on") { proc.setOn(slot, (double) arg(2) > 0.5); return done({}); }
        const auto& controls = b->spec().controls;
        for (size_t i = 0; i < controls.size(); ++i)
            if (arg(1).toString() == controls[i].id) { proc.setValue(slot, (int) i, (float) (double) arg(2)); return done({}); }
        return fail(tr("controllo sconosciuto: ") + arg(1).toString());
    }
    if (fn == "setGain")
    {
        const auto which = arg(0).toString();
        if ((which != "in" && which != "out") || !isNumber(arg(1))) return fail(tr("volume non valido"));
        auto* p = proc.apvts.getParameter(which == "in" ? "in_gain" : "out_gain");
        p->setValueNotifyingHost(p->convertTo0to1((float) (double) arg(1)));
        return done({});
    }

    if (fn == "addBlock" || fn == "duplicateBlock")
    {
        int added = -1;
        const auto error = proc.edit([&](Chain& c) {
            return fn == "addBlock" ? chainedit::add(c, arg(0).toString(), toInt(arg(1), -1), toInt(arg(2), -1), &added)
                                    : chainedit::duplicate(c, toSlot(arg(0)), &added);
        });
        return error.isEmpty() ? obj({ { "ok", true }, { "id", added + 1 } }) : fail(error);
    }
    if (fn == "removeBlock") return done(proc.edit([&](Chain& c) { return chainedit::remove(c, toSlot(arg(0))); }));
    if (fn == "moveBlock") return done(proc.edit([&](Chain& c) { return chainedit::move(c, toSlot(arg(0)), toInt(arg(1), -1), toInt(arg(2), -1)); }));
    if (fn == "makeRoom") return done(proc.edit([&](Chain& c) { return chainedit::makeRoom(c, toInt(arg(0), -1)); }));
    if (fn == "connect") return done(proc.edit([&](Chain& c) { return chainedit::connect(c, toSlot(arg(0), true), toSlot(arg(1), true)); }));
    if (fn == "disconnect") return done(proc.edit([&](Chain& c) { return chainedit::disconnect(c, toSlot(arg(0), true), toSlot(arg(1), true)); }));
    if (fn == "setLinkGain")
        return isNumber(arg(2)) ? done(proc.setLinkGain(toSlot(arg(0), true), toSlot(arg(1), true), (float) (double) arg(2))) : fail(tr("valore non numerico"));
    if (fn == "setMode")
    {
        const auto mode = arg(0).toString();
        if (mode != "row" && mode != "grid") return fail(tr("vista sconosciuta: ") + mode);
        const auto error = proc.setGrid(mode == "grid", (bool) arg(1));
        if (error == "conferma") return obj({ { "ok", false }, { "confirm", true } });
        return done(error);
    }

    if (fn == "loadFile")
    {
        if (!validPath(arg(1))) return fail(tr("percorso non valido: ") + arg(1).toString());
        const auto r = proc.loadFile(toSlot(arg(0)), juce::File(arg(1).toString()));
        return r.ok ? obj({ { "ok", true }, { "message", r.message } }) : fail(r.message);
    }
    if (fn == "loadPreset" || fn == "savePreset")
    {
        if (!validPath(arg(0))) return fail(tr("percorso non valido: ") + arg(0).toString());
        const juce::File f(arg(0).toString());
        if (fn == "loadPreset") return report(proc.loadPreset(f));
        return done(proc.savePreset(f, cleanName(arg(1))) ? juce::String() : tr("non riesco a scrivere ") + f.getFullPathName());
    }

    if (fn == "loadFactory")
    {
        const int i = toInt(arg(0), 0);
        const auto& all = factoryPresets();
        if (i < 1 || i > (int) all.size()) return fail(tr("catena non trovata"));
        proc.open(all[(size_t) i - 1].chain, all[(size_t) i - 1].name, { "factory", i });
        return done({});
    }
    if (fn == "loadSlot" || fn == "saveSlot" || fn == "renameSlot" || fn == "copySlot" || fn == "clearSlot")
    {
        const int n = toInt(arg(0), 0);
        auto& lib = proc.library;
        if (!PresetLibrary::valid(n)) return fail(tr("spazio non valido"));
        if (fn == "loadSlot")
            return lib.fileFor(n).existsAsFile() ? report(proc.loadPreset(lib.fileFor(n), { "slot", n })) : fail(tr("questo spazio è vuoto"));
        if (fn == "saveSlot" || fn == "copySlot")
        {
            // Senza conferma esplicita non si sovrascrive niente, nemmeno un file rovinato.
            const int target = fn == "saveSlot" ? n : toInt(arg(1), 0);
            if (!PresetLibrary::valid(target)) return fail(tr("spazio non valido"));
            if (lib.fileFor(target).existsAsFile() && !(bool) arg(2) && target != (fn == "copySlot" ? n : 0))
                return obj({ { "ok", false }, { "confirm", true }, { "name", lib.entry(target).name } });
            return done(fn == "saveSlot" ? proc.saveSlot(n, cleanName(arg(1))) : lib.copy(n, target));
        }
        if (fn == "clearSlot") return done(lib.clear(n));
        const auto error = lib.rename(n, cleanName(arg(1)));
        if (error.isEmpty()) proc.renamed(n, cleanName(arg(1)));
        return done(error);
    }
    return fail(tr("funzione sconosciuta: ") + fn);
}

juce::String Bridge::handleMessage(const juce::String& json)
{
    const auto msg = juce::JSON::parse(json);
    Args args;
    if (const auto* a = msg["args"].getArray()) args = *a;
    const auto result = msg.isObject() ? call(msg["fn"].toString(), args) : fail(tr("messaggio non valido"));
    return juce::JSON::toString(obj({ { "id", msg["id"] }, { "result", result } }), true);
}

juce::var Bridge::getCatalog() const
{
    juce::Array<juce::var> types;
    for (const auto& t : blockTypes())
    {
        juce::Array<juce::var> controls;
        for (const auto& c : t.controls)
        {
            juce::StringArray options;
            for (const auto* o : c.options) options.add(tr(o));
            controls.add(obj({ { "id", c.id }, { "label", tr(c.label) }, { "min", number(c.min) }, { "max", number(c.max) },
                               { "def", number(c.def) }, { "step", number(c.step) }, { "unit", c.unit }, { "options", strings(options) } }));
        }
        types.add(obj({ { "key", t.key }, { "name", tr(t.name) }, { "family", t.family }, { "hint", tr(t.hint) },
                        { "max", t.maxCount }, { "file", t.usesFile }, { "controls", controls } }));
    }
    return obj({ { "types", types }, { "rows", kRows }, { "cols", kCols }, { "maxBlocks", kMaxSlots } });
}

juce::var Bridge::getState() const
{
    const auto c = proc.chain();
    auto json = chainToJson(c);
    const auto used = connectedSlots(c), summed = monoSummed(c);
    if (auto* blocks = json["blocks"].getArray())
        for (auto& b : *blocks)
        {
            auto* o = b.getDynamicObject();
            const int slot = (int) b["id"] - 1;
            o->setProperty("connected", used.count(slot) > 0);
            o->setProperty("summed", summed.count(slot) > 0);
            if (!c.find(slot)->spec().usesFile) continue;
            const auto s = proc.status(slot);
            o->setProperty("fileName", fileNameOf(b["file"].toString()));
            o->setProperty("loaded", s.loaded);
            o->setProperty("missing", s.missing);
            o->setProperty("message", s.message);
            o->setProperty("warning", s.info.warning);
            o->setProperty("sampleRate", s.info.sampleRate);
            o->setProperty("length", s.info.length);
        }

    const double rate = proc.getSampleRate() > 0 ? proc.getSampleRate() : 48000.0;
    auto* o = json.getDynamicObject();
    o->setProperty("revision", proc.revision());
    o->setProperty("name", proc.name());
    o->setProperty("source", obj({ { "kind", proc.source().kind }, { "index", proc.source().index } }));
    o->setProperty("modified", proc.modified());
    o->setProperty("canUndo", proc.canUndo());
    o->setProperty("sounding", reachesOutput(c));
    o->setProperty("latencyMs", proc.getLatencySamples() * 1000.0 / rate);
    o->setProperty("sampleRate", rate);
    return json;
}

juce::var Bridge::listPresets() const
{
    juce::Array<juce::var> factory, slots;
    int i = 0;
    for (const auto& f : factoryPresets())
        factory.add(obj({ { "index", ++i }, { "name", f.name }, { "about", f.about }, { "group", f.group }, { "why", strings(f.why) }, { "tip", f.tip }, { "mode", f.chain.grid ? "grid" : "row" } }));
    for (int n = 1; n <= PresetLibrary::count; ++n)
    {
        const auto e = proc.library.entry(n);
        const char* state = e.state == PresetLibrary::State::empty ? "empty" : e.state == PresetLibrary::State::ok ? "ok" : "broken";
        slots.add(obj({ { "index", n }, { "state", state }, { "name", e.name }, { "mode", e.grid ? "grid" : "row" } }));
    }
    return obj({ { "factory", factory }, { "slots", slots }, { "perBank", PresetLibrary::perBank }, { "folder", proc.library.folder.getFullPathName() } });
}

void Bridge::parameterChanged(const juce::String& id, float)
{
    if (const int i = ids.indexOf(id); i >= 0)
    {
        dirty[(size_t) i]->store(true);
        triggerAsyncUpdate();
    }
}

void Bridge::handleAsyncUpdate()
{
    checkRevision();
    const auto c = proc.chain();
    for (int i = 0; i < ids.size(); ++i)
    {
        if (!dirty[(size_t) i]->exchange(false) || !onEvent) continue;
        if (i < 2)
        {
            onEvent("paramChanged", obj({ { "block", i == 0 ? "in" : "out" }, { "control", "gain" }, { "value", number(i == 0 ? c.inGain : c.outGain) } }));
            continue;
        }
        const int slot = (i - 2) / (kMaxControls + 1), k = (i - 2) % (kMaxControls + 1) - 1;
        const auto* b = c.find(slot);
        if (b == nullptr || k >= (int) b->spec().controls.size()) continue; // posto non usato
        onEvent("paramChanged", obj({ { "block", slot + 1 }, { "control", k < 0 ? "on" : b->spec().controls[(size_t) k].id },
                                      { "value", k < 0 ? juce::var(b->on) : number(b->values[(size_t) k]) } }));
    }
}

void Bridge::checkRevision()
{
    const int now = proc.revision();
    if (now == lastRevision) return;
    lastRevision = now;
    if (onEvent) onEvent("stateChanged", obj({ { "revision", now } }));
}

void Bridge::timerCallback()
{
    checkRevision();
    if (onEvent) onEvent("levels", obj({ { "in", proc.inputPeak() }, { "out", proc.outputPeak() }, { "cpu", proc.cpuLoad() } }));
}
