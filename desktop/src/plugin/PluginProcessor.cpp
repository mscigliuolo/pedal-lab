#include "PluginProcessor.h"
#include "PluginEditor.h"

PedalLabProcessor::PedalLabProcessor()
    : AudioProcessor(BusesProperties()
                         .withInput("Input", juce::AudioChannelSet::mono(), true)
                         .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "PedalLab", createParameterLayout())
{
    for (const auto& s : paramSpecs())
        rawParams.emplace_back(juce::String(s.id), apvts.getRawParameterValue(s.id));
}

void PedalLabProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    currentRate = sampleRate;
    chain.prepare(sampleRate, samplesPerBlock);
    setLatencySamples(chain.latencySamples());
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

    ChainParams p;
    for (const auto& [id, raw] : rawParams) p.set(id, raw->load());
    chain.setParams(p);

    // Ingresso mono sul canale 0; la catena copia l'ingresso prima di scrivere le uscite.
    chain.process(buffer.getReadPointer(0), buffer.getWritePointer(0), buffer.getWritePointer(1), n);
    for (int c = 2; c < buffer.getNumChannels(); ++c) buffer.clear(c, 0, n);
}

juce::AudioProcessorEditor* PedalLabProcessor::createEditor() { return new PedalLabEditor(*this); }

void PedalLabProcessor::setParamValue(const juce::String& id, float value)
{
    if (auto* prm = apvts.getParameter(id))
        prm->setValueNotifyingHost(prm->convertTo0to1(value));
}

LoadResult PedalLabProcessor::loadNam(const juce::File& f)
{
    chain.nam().collectGarbage();
    auto r = chain.nam().load(f);
    if (r.ok) namFile = f.getFullPathName();
    return r;
}

LoadResult PedalLabProcessor::loadIr(const juce::File& f)
{
    auto r = chain.ir().load(f);
    if (r.ok)
    {
        irFile = f.getFullPathName();
        setLatencySamples(chain.latencySamples());
    }
    return r;
}

ImportReport PedalLabProcessor::loadPreset(const juce::File& f)
{
    auto report = loadPresetFile(f, libraryRoot);
    if (!report.ok) return report;

    // Un preset descrive tutto il suono: ciò che non contiene torna al default.
    for (const auto& s : paramSpecs())
    {
        const auto it = report.preset.params.find(s.id);
        setParamValue(s.id, it != report.preset.params.end() ? it->second : s.def);
    }
    const auto& pr = report.preset;
    if (pr.namPath.isNotEmpty() && juce::File(pr.namPath).existsAsFile())
        if (auto r = loadNam(juce::File(pr.namPath)); !r.ok) report.missingFiles.add(r.message);
    if (pr.irPath.isNotEmpty() && juce::File(pr.irPath).existsAsFile())
        if (auto r = loadIr(juce::File(pr.irPath)); !r.ok) report.missingFiles.add(r.message);
    return report;
}

bool PedalLabProcessor::savePreset(const juce::File& f, const juce::String& name)
{
    Preset p;
    p.name = name;
    for (const auto& [id, raw] : rawParams) p.params[id] = raw->load();
    p.namPath = namFile;
    p.irPath = irFile;
    return f.replaceWithText(juce::JSON::toString(toJson(p)));
}

void PedalLabProcessor::getStateInformation(juce::MemoryBlock& dest)
{
    auto state = apvts.copyState();
    state.setProperty("namPath", namFile, nullptr);
    state.setProperty("irPath", irFile, nullptr);
    if (auto xml = state.createXml()) copyXmlToBinary(*xml, dest);
}

void PedalLabProcessor::setStateInformation(const void* data, int size)
{
    auto xml = getXmlFromBinary(data, size);
    if (xml == nullptr || !xml->hasTagName(apvts.state.getType())) return;
    auto state = juce::ValueTree::fromXml(*xml);
    const juce::File nam(state["namPath"].toString()), ir(state["irPath"].toString());
    apvts.replaceState(state);
    if (nam.existsAsFile()) loadNam(nam);
    if (ir.existsAsFile()) loadIr(ir);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new PedalLabProcessor(); }
