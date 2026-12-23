#include "Bridge.h"
#include "dsp/Text.h"

namespace
{
juce::var obj(std::initializer_list<std::pair<const char*, juce::var>> props)
{
    auto* o = new juce::DynamicObject();
    for (const auto& [k, v] : props) o->setProperty(k, v);
    return juce::var(o);
}

// I percorsi possono arrivare dalla rete: juce::File accetta solo quelli assoluti.
bool validPath(const juce::var& v) { return juce::File::isAbsolutePath(v.toString()); }

juce::var fail(const juce::String& error) { return obj({ { "ok", false }, { "error", error } }); }

// Valori interi scritti come interi nel JSON ("dly_time": 500).
juce::var number(float v)
{
    const float r = std::round(v);
    return std::abs(v - r) < 1e-4f ? juce::var((int) r) : juce::var((double) v);
}

juce::var strings(const juce::StringArray& a)
{
    juce::Array<juce::var> out;
    for (const auto& s : a) out.add(s);
    return out;
}
} // namespace

Bridge::Bridge(PedalLabProcessor& p) : proc(p)
{
    for (const auto& s : paramSpecs())
    {
        dirty.push_back(std::make_unique<std::atomic<bool>>(false));
        proc.apvts.addParameterListener(s.id, this);
    }
}

Bridge::~Bridge()
{
    stopTimer();
    for (const auto& s : paramSpecs()) proc.apvts.removeParameterListener(s.id, this);
    cancelPendingUpdate();
}

juce::StringArray Bridge::functionNames() { return { "getState", "setParam", "loadFile", "loadPreset", "savePreset" }; }

juce::var Bridge::call(const juce::String& fn, const juce::Array<juce::var>& args)
{
    auto arg = [&](int i) { return i < args.size() ? args[i] : juce::var(); };
    if (fn == "getState") return getState();
    if (fn == "setParam") return setParam(arg(0).toString(), arg(1));
    if (fn == "loadFile")
    {
        const auto kind = arg(0).toString();
        if (!validPath(arg(1))) return fail(tr("percorso non valido: ") + arg(1).toString());
        const juce::File f(arg(1).toString());
        if (kind == "nam") return loadResultToJson(proc.loadNam(f));
        if (kind == "ir") return loadResultToJson(proc.loadIr(f));
        return fail(tr("tipo di file sconosciuto: ") + kind);
    }
    if (fn == "loadPreset" || fn == "savePreset")
        if (!validPath(arg(0))) return fail(tr("percorso non valido: ") + arg(0).toString());
    if (fn == "loadPreset") return reportToJson(proc.loadPreset(juce::File(arg(0).toString())));
    if (fn == "savePreset")
    {
        const juce::File f(arg(0).toString());
        const bool ok = proc.savePreset(f, arg(1).toString());
        return obj({ { "ok", ok }, { "path", f.getFullPathName() } });
    }
    return fail(tr("funzione sconosciuta: ") + fn);
}

juce::String Bridge::handleMessage(const juce::String& json)
{
    const auto msg = juce::JSON::parse(json);
    juce::Array<juce::var> args;
    if (const auto* a = msg["args"].getArray()) args = *a;
    const auto result = msg.isObject() ? call(msg["fn"].toString(), args) : fail(tr("messaggio non valido"));
    return juce::JSON::toString(obj({ { "id", msg["id"] }, { "result", result } }), true);
}

juce::var Bridge::getState() const
{
    auto* params = new juce::DynamicObject();
    for (const auto& s : paramSpecs())
        params->setProperty(s.id, number(proc.apvts.getRawParameterValue(s.id)->load()));

    const double rate = proc.getSampleRate() > 0 ? proc.getSampleRate() : 48000.0;
    const auto& ir = proc.irInfo();
    return obj({
        { "params", juce::var(params) },
        { "nam", obj({ { "path", proc.namPath() }, { "sampleRate", proc.namSampleRate() },
                       { "warning", proc.sampleRateWarning() } }) },
        { "ir", obj({ { "path", proc.irPath() }, { "length", ir.lengthSamples }, { "sampleRate", ir.fileSampleRate } }) },
        { "latencyMs", proc.getLatencySamples() * 1000.0 / rate },
        { "sampleRate", rate },
    });
}

juce::var Bridge::setParam(const juce::String& id, const juce::var& value)
{
    auto* prm = findSpec(id) != nullptr ? proc.apvts.getParameter(id) : nullptr;
    if (prm == nullptr) return fail(tr("parametro sconosciuto: ") + id);
    if (!(value.isInt() || value.isInt64() || value.isDouble() || value.isBool()))
        return fail(tr("valore non numerico per ") + id);
    // Passa per apvts: host e automazioni restano coerenti.
    prm->setValueNotifyingHost(prm->convertTo0to1((float) (double) value));
    return obj({ { "ok", true } });
}

void Bridge::parameterChanged(const juce::String& id, float)
{
    const auto& specs = paramSpecs();
    for (size_t i = 0; i < specs.size(); ++i)
        if (id == specs[i].id)
        {
            dirty[i]->store(true);
            triggerAsyncUpdate();
            return;
        }
}

void Bridge::handleAsyncUpdate()
{
    const auto& specs = paramSpecs();
    for (size_t i = 0; i < specs.size(); ++i)
        if (dirty[i]->exchange(false) && onEvent)
            onEvent("paramChanged", obj({ { "id", juce::String(specs[i].id) },
                                          { "value", number(proc.apvts.getRawParameterValue(specs[i].id)->load()) } }));
}

void Bridge::timerCallback()
{
    if (onEvent) onEvent("levels", obj({ { "in", proc.inputPeak() }, { "out", proc.outputPeak() } }));
}

juce::var Bridge::loadResultToJson(const LoadResult& r)
{
    return obj({ { "ok", r.ok }, { "message", r.message }, { "sampleRate", r.fileSampleRate }, { "length", r.lengthSamples } });
}

juce::var Bridge::reportToJson(const ImportReport& r)
{
    return obj({ { "ok", r.ok }, { "error", r.error }, { "name", r.preset.name },
                 { "unsupportedBlocks", strings(r.unsupportedBlocks) }, { "missingFiles", strings(r.missingFiles) } });
}
