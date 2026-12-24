#include "PluginProcessor.h"
#include "chain/ChainEdit.h"
#include "dsp/Text.h"

namespace
{
constexpr size_t kMaxUndo = 20;

juce::AudioProcessorValueTreeState::ParameterLayout createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    const auto db = juce::AudioParameterFloatAttributes().withLabel("dB");
    layout.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID { "in_gain", 1 }, "Volume ingresso",
                                                           juce::NormalisableRange<float>(-24, 24), 0.0f, db));
    layout.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID { "out_gain", 1 }, "Volume uscita",
                                                           juce::NormalisableRange<float>(-40, 12), 0.0f, db));
    for (int s = 0; s < kMaxSlots; ++s)
    {
        const auto label = "Pedale " + juce::String(s + 1);
        layout.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID { PedalLabProcessor::onId(s), 1 }, label + " acceso", true));
        for (int c = 0; c < kMaxControls; ++c)
            layout.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID { PedalLabProcessor::controlId(s, c), 1 },
                                                                   label + " controllo " + juce::String(c + 1),
                                                                   juce::NormalisableRange<float>(0, 1), 0.0f));
    }
    return layout;
}

void setNormal(juce::RangedAudioParameter* p, float v)
{
    if (std::abs(p->getValue() - v) > 1e-7f) p->setValueNotifyingHost(v);
}

// Toglie il rumore di arrotondamento del giro 0…1: 499,99997 → 500.
float tidy(float v) { return std::round(v * 1000.0f) / 1000.0f; }
} // namespace

juce::String PedalLabProcessor::onId(int slot) { return "s" + juce::String(slot + 1).paddedLeft('0', 2) + "_on"; }
juce::String PedalLabProcessor::controlId(int slot, int control)
{
    return "s" + juce::String(slot + 1).paddedLeft('0', 2) + "_p" + juce::String(control + 1);
}

PedalLabProcessor::PedalLabProcessor()
    : AudioProcessor(BusesProperties()
                         .withInput("Input", juce::AudioChannelSet::mono(), true)
                         .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "PedalLab", createLayout())
{
    inParam = apvts.getParameter("in_gain");
    outParam = apvts.getParameter("out_gain");
    inRaw = apvts.getRawParameterValue("in_gain");
    outRaw = apvts.getRawParameterValue("out_gain");
    for (int s = 0; s < kMaxSlots; ++s)
    {
        auto& p = params[(size_t) s];
        std::array<const std::atomic<float>*, kMaxControls> raw {};
        for (int c = 0; c < kMaxControls; ++c)
        {
            p[(size_t) c] = apvts.getParameter(controlId(s, c));
            raw[(size_t) c] = apvts.getRawParameterValue(controlId(s, c));
        }
        p[kMaxControls] = apvts.getParameter(onId(s));
        engine.bindSlot(s, apvts.getRawParameterValue(onId(s)), raw);
    }
    setLibraryRoot(juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getChildFile("Pedal Lab"));
    newChain();
    undoStack.clear();
}

void PedalLabProcessor::setLibraryRoot(const juce::File& root)
{
    libraryRoot = root;
    library.folder = root.getChildFile("preset");
}

// La stessa catena di partenza della versione 0.1.
Chain PedalLabProcessor::defaultChain() { return chainFromLegacy({}); }

void PedalLabProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    const juce::ScopedLock sl(lock);
    engine.prepare(sampleRate, samplesPerBlock);
    load.reset(sampleRate, samplesPerBlock);
    setLatencySamples(engine.latencySamples());
    ++rev; // gli avvisi sulla frequenza dei NAM possono cambiare
}

bool PedalLabProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    return layouts.getMainInputChannelSet() == juce::AudioChannelSet::mono()
        && layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void PedalLabProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    if (buffer.getNumChannels() < 2 || n == 0)
    {
        buffer.clear();
        return;
    }
    const juce::AudioProcessLoadMeasurer::ScopedTimer timer(load, n);

    engine.setGains(inRaw->load(), outRaw->load());
    // Ingresso mono sul canale 0; il motore lo copia prima di scrivere le uscite.
    engine.process(buffer.getReadPointer(0), buffer.getWritePointer(0), buffer.getWritePointer(1), n);
    for (int c = 2; c < buffer.getNumChannels(); ++c) buffer.clear(c, 0, n);
}

// ---- Catena ----

Chain PedalLabProcessor::chain() const
{
    const juce::ScopedLock sl(lock);
    auto c = model;
    c.inGain = tidy(inRaw->load());
    c.outGain = tidy(outRaw->load());
    for (auto& b : c.blocks)
    {
        const auto& p = params[(size_t) b.slot];
        const auto& controls = b.spec().controls;
        for (size_t i = 0; i < controls.size(); ++i)
            b.values[i] = clampControl(controls[i], tidy(controls[i].min + p[i]->getValue() * (controls[i].max - controls[i].min)));
        b.on = p[kMaxControls]->getValue() > 0.5f;
    }
    return c;
}

void PedalLabProcessor::apply(const Chain& c)
{
    engine.beginEdit();
    setNormal(inParam, inParam->convertTo0to1(c.inGain));
    setNormal(outParam, outParam->convertTo0to1(c.outGain));
    for (const auto& b : c.blocks)
    {
        const auto& p = params[(size_t) b.slot];
        const auto& controls = b.spec().controls;
        for (size_t i = 0; i < controls.size(); ++i)
            setNormal(p[i], (b.values[i] - controls[i].min) / (controls[i].max - controls[i].min));
        setNormal(p[kMaxControls], b.on ? 1.0f : 0.0f);
    }
    model = c;
    issues.clear();
    for (const auto& i : engine.setChain(c)) issues[i.slot] = i;
    setLatencySamples(engine.latencySamples());
    ++rev;
}

void PedalLabProcessor::pushUndo()
{
    undoStack.push_back({ chain(), title, origin, clean });
    if (undoStack.size() > kMaxUndo) undoStack.pop_front();
}

PedalLabProcessor::Status PedalLabProcessor::status(int slot) const
{
    const juce::ScopedLock sl(lock);
    Status s;
    s.info = engine.info(slot);
    s.loaded = s.info.loaded;
    if (const auto it = issues.find(slot); it != issues.end())
    {
        s.missing = it->second.missing;
        s.message = it->second.message;
    }
    return s;
}

juce::String PedalLabProcessor::edit(const std::function<juce::String(Chain&)>& change)
{
    const juce::ScopedLock sl(lock);
    auto c = chain();
    if (const auto error = change(c); error.isNotEmpty()) return error;
    pushUndo();
    apply(c);
    return {};
}

juce::String PedalLabProcessor::setLinkGain(int from, int to, float db)
{
    const juce::ScopedLock sl(lock);
    if (const auto error = chainedit::setLinkGain(model, from, to, db); error.isNotEmpty()) return error;
    engine.setLinkGain(from, to, model.findLink(from, to)->gainDb);
    return {};
}

juce::String PedalLabProcessor::setGrid(bool grid, bool force)
{
    const juce::ScopedLock sl(lock);
    if (grid == model.grid) return {};
    auto c = chain();
    if (grid)
    {
        c.grid = true;
        pushUndo();
        apply(c);
        return {};
    }
    const bool lossless = isSinglePath(c);
    if (!lossless && !force) return "conferma";
    pushUndo();
    apply(mainPath(c));
    if (!lossless) // una copia: il preset di partenza resta com'è
    {
        title = title + " (Fila)";
        origin = {};
        clean.clear();
    }
    return {};
}

juce::String PedalLabProcessor::undo()
{
    const juce::ScopedLock sl(lock);
    if (undoStack.empty()) return tr("niente da annullare");
    auto old = undoStack.back();
    undoStack.pop_back();
    // Si annulla la modifica alla catena, non le manopole mosse dopo: i pedali rimasti tengono i valori attuali.
    const auto now = chain();
    bool same = false;
    for (auto& b : old.chain.blocks)
        if (const auto* cur = now.find(b.slot); cur != nullptr && cur->uid == b.uid)
        {
            b.values = cur->values;
            b.on = cur->on;
            same = true;
        }
    if (same)
    {
        old.chain.inGain = now.inGain;
        old.chain.outGain = now.outGain;
        for (auto& l : old.chain.links)
            if (const auto* cur = now.findLink(l.from, l.to)) l.gainDb = cur->gainDb;
    }
    title = old.title;
    origin = old.origin;
    clean = old.clean;
    apply(old.chain);
    return {};
}

LoadResult PedalLabProcessor::loadFile(int slot, const juce::File& f)
{
    const juce::ScopedLock sl(lock);
    LoadResult r;
    auto* b = model.find(slot);
    if (b == nullptr || !b->spec().usesFile)
    {
        r.message = tr("questo pedale non usa file");
        return r;
    }
    const auto before = chain();
    r = engine.loadInto(slot, f);
    if (!r.ok) return r; // resta il suono di prima
    undoStack.push_back({ before, title, origin, clean });
    if (undoStack.size() > kMaxUndo) undoStack.pop_front();
    b->file = f.getFullPathName();
    issues.erase(slot);
    setLatencySamples(engine.latencySamples());
    ++rev;
    return r;
}

void PedalLabProcessor::setValue(int slot, int control, float value)
{
    const juce::ScopedLock sl(lock);
    const auto& c = model.find(slot)->spec().controls[(size_t) control];
    params[(size_t) slot][(size_t) control]->setValueNotifyingHost((clampControl(c, value) - c.min) / (c.max - c.min));
}

void PedalLabProcessor::setOn(int slot, bool on)
{
    params[(size_t) slot][kMaxControls]->setValueNotifyingHost(on ? 1.0f : 0.0f);
}

// ---- Preset ----

void PedalLabProcessor::open(const Chain& c, const juce::String& newName, Source from)
{
    const juce::ScopedLock sl(lock);
    pushUndo();
    auto fresh = c;
    for (auto& b : fresh.blocks) b.uid = newUid(); // pedali nuovi: niente code del suono precedente
    title = newName;
    origin = from;
    apply(fresh);
    clean = snapshot();
}

void PedalLabProcessor::newChain() { open(defaultChain(), "Nuova catena", {}); }

ImportReport PedalLabProcessor::loadPreset(const juce::File& f, Source from)
{
    const juce::ScopedLock sl(lock);
    auto report = loadPresetFile(f, libraryRoot);
    if (!report.ok) return report; // resta il suono di prima
    open(report.chain, report.name.isNotEmpty() ? report.name : f.getFileNameWithoutExtension(), from);
    for (const auto& [slot, issue] : issues)
        if (!issue.missing) report.warnings.add(issue.message); // i mancanti sono già in missingFiles
    return report;
}

bool PedalLabProcessor::savePreset(const juce::File& f, const juce::String& newName)
{
    const juce::ScopedLock sl(lock);
    if (!f.replaceWithText(juce::JSON::toString(presetToJson(chain(), newName)))) return false;
    title = newName;
    origin = { "file", 0 };
    clean = snapshot();
    ++rev;
    return true;
}

juce::String PedalLabProcessor::saveSlot(int n, const juce::String& newName)
{
    const juce::ScopedLock sl(lock);
    if (const auto error = library.write(n, chain(), newName); error.isNotEmpty()) return error;
    title = newName;
    origin = { "slot", n };
    clean = snapshot();
    ++rev;
    return {};
}

void PedalLabProcessor::renamed(int n, const juce::String& newName)
{
    if (origin.kind != "slot" || origin.index != n) return;
    title = newName;
    ++rev;
}

// ---- Stato dell'host ----

void PedalLabProcessor::getStateInformation(juce::MemoryBlock& dest)
{
    const juce::ScopedLock sl(lock);
    juce::XmlElement xml("PedalLab");
    xml.setAttribute("version", 2);
    xml.setAttribute("source", origin.kind);
    xml.setAttribute("index", origin.index);
    xml.setAttribute("modified", modified());
    xml.setAttribute("preset", juce::JSON::toString(presetToJson(chain(), title), true));
    copyXmlToBinary(xml, dest);
}

void PedalLabProcessor::setStateInformation(const void* data, int size)
{
    const auto xml = getXmlFromBinary(data, size);
    if (xml == nullptr || !xml->hasTagName("PedalLab")) return;

    const juce::ScopedLock sl(lock);
    if (xml->getIntAttribute("version") >= 2)
    {
        const auto json = juce::JSON::parse(xml->getStringAttribute("preset"));
        if (!json["blocks"].isArray()) return;
        juce::StringArray ignored;
        open(chainFromJson(json, ignored), json["name"].toString(), { xml->getStringAttribute("source", "none"), xml->getIntAttribute("index") });
        if (xml->getBoolAttribute("modified")) clean.clear();
    }
    else // stato della versione 0.1: un parametro per controllo e due percorsi
    {
        Preset p;
        for (const auto* e : xml->getChildWithTagNameIterator("PARAM"))
            p.params[e->getStringAttribute("id")] = (float) e->getDoubleAttribute("value");
        p.namPath = xml->getStringAttribute("namPath");
        p.irPath = xml->getStringAttribute("irPath");
        auto c = chainFromLegacy(p);
        sanitize(c);
        open(c, "Nuova catena", {});
    }
    undoStack.clear();
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new PedalLabProcessor(); }
