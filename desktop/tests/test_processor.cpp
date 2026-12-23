#include <catch2/catch_test_macros.hpp>
#include "plugin/PluginProcessor.h"
#include "TestSignals.h"

namespace
{
juce::File model(const char* name) { return juce::File(PEDALLAB_NAM_MODELS).getChildFile(name); }

void setParam(PedalLabProcessor& p, const char* id, float value)
{
    auto* prm = p.apvts.getParameter(id);
    REQUIRE(prm != nullptr);
    prm->setValueNotifyingHost(prm->convertTo0to1(value));
}

float getParam(PedalLabProcessor& p, const char* id) { return p.apvts.getRawParameterValue(id)->load(); }
} // namespace

TEST_CASE("processor: state round trip")
{
    juce::ScopedJuceInitialiser_GUI gui;
    PedalLabProcessor a;
    setParam(a, "dly_on", 1.0f);
    setParam(a, "dly_time", 500.0f);
    setParam(a, "eq_b800", 4.0f);
    REQUIRE(a.loadNam(model("wavenet.nam")).ok);

    juce::MemoryBlock state;
    a.getStateInformation(state);

    PedalLabProcessor b;
    b.setStateInformation(state.getData(), (int) state.getSize());
    REQUIRE(getParam(b, "dly_on") == 1.0f);
    REQUIRE(std::abs(getParam(b, "dly_time") - 500.0f) < 0.01f);
    REQUIRE(std::abs(getParam(b, "eq_b800") - 4.0f) < 0.01f);
    REQUIRE(b.hasModel());
    REQUIRE(b.namPath() == model("wavenet.nam").getFullPathName());
}

TEST_CASE("processor: processBlock handles mono in stereo out")
{
    juce::ScopedJuceInitialiser_GUI gui;
    PedalLabProcessor p;
    for (const char* id : { "gate_on", "nam_on", "ir_on", "eq_on", "dly_on", "rvb_on" })
        setParam(p, id, 0.0f);
    p.prepareToPlay(48000.0, 256);

    const auto in = testsig::sine(440.0, -12.0, 48000.0, 256);
    juce::AudioBuffer<float> buffer(2, 256);
    buffer.clear();
    buffer.copyFrom(0, 0, in.data(), 256, 1.0f);
    juce::MidiBuffer midi;
    p.processBlock(buffer, midi);

    for (int i = 0; i < 256; ++i)
    {
        REQUIRE(std::abs(buffer.getSample(0, i) - in[(size_t) i]) < 1e-5f);
        REQUIRE(std::abs(buffer.getSample(1, i) - in[(size_t) i]) < 1e-5f);
    }
}

TEST_CASE("processor: save and load preset")
{
    juce::ScopedJuceInitialiser_GUI gui;
    auto dir = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("pedallab_tests/processor");
    dir.deleteRecursively();
    dir.createDirectory();

    PedalLabProcessor a;
    setParam(a, "rvb_on", 1.0f);
    setParam(a, "rvb_mix", 40.0f);
    REQUIRE(a.savePreset(dir.getChildFile("p.json"), "Prova"));

    PedalLabProcessor b;
    const auto r = b.loadPreset(dir.getChildFile("p.json"));
    REQUIRE(r.ok);
    REQUIRE(getParam(b, "rvb_on") == 1.0f);
    REQUIRE(std::abs(getParam(b, "rvb_mix") - 40.0f) < 0.01f);
}

namespace
{
juce::File tempDir(const char* name)
{
    auto dir = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("pedallab_tests").getChildFile(name);
    dir.deleteRecursively();
    dir.createDirectory();
    return dir;
}

juce::File writeIr(const juce::File& dir)
{
    const auto f = dir.getChildFile("ir.wav");
    juce::AudioBuffer<float> b(1, 64);
    b.clear();
    b.setSample(0, 0, 1.0f);
    juce::WavAudioFormat wav;
    std::unique_ptr<juce::AudioFormatWriter> w(wav.createWriterFor(new juce::FileOutputStream(f), 48000.0, 1, 24, {}, 0));
    REQUIRE(w != nullptr);
    REQUIRE(w->writeFromAudioSampleBuffer(b, 0, 64));
    return f;
}

void requireNoCaptures(PedalLabProcessor& p)
{
    REQUIRE_FALSE(p.hasModel());
    REQUIRE_FALSE(p.hasIr());
    REQUIRE(p.namPath().isEmpty());
    REQUIRE(p.irPath().isEmpty());
    REQUIRE(p.namSampleRate() == 0.0);
    REQUIRE(p.irInfo().lengthSamples == 0);
    REQUIRE(p.sampleRateWarning().isEmpty());
}
} // namespace

TEST_CASE("processor: preset without NAM and IR unloads the previous ones")
{
    juce::ScopedJuceInitialiser_GUI gui;
    const auto dir = tempDir("unload");
    PedalLabProcessor empty;
    REQUIRE(empty.savePreset(dir.getChildFile("vuoto.json"), "Vuoto"));

    PedalLabProcessor p;
    REQUIRE(p.loadNam(model("wavenet.nam")).ok);
    REQUIRE(p.loadIr(writeIr(dir)).ok);
    REQUIRE(p.loadPreset(dir.getChildFile("vuoto.json")).ok);
    requireNoCaptures(p);
}

TEST_CASE("processor: preset with missing files unloads the previous ones and reports them")
{
    juce::ScopedJuceInitialiser_GUI gui;
    const auto dir = tempDir("unload_missing");
    dir.getChildFile("p.json").replaceWithText(
        R"({"format":"pedal-lab-desktop-preset","version":1,"name":"x","params":{},"nam":{"path":"C:/non/esiste.nam"},"ir":{"path":"C:/non/esiste.wav"}})");

    PedalLabProcessor p;
    REQUIRE(p.loadNam(model("wavenet.nam")).ok);
    REQUIRE(p.loadIr(writeIr(dir)).ok);
    const auto r = p.loadPreset(dir.getChildFile("p.json"));
    REQUIRE(r.ok);
    REQUIRE(r.missingFiles.size() == 2);
    requireNoCaptures(p);
}

TEST_CASE("processor: an unreadable preset keeps the current sound")
{
    juce::ScopedJuceInitialiser_GUI gui;
    PedalLabProcessor p;
    REQUIRE(p.loadNam(model("wavenet.nam")).ok);
    REQUIRE_FALSE(p.loadPreset(juce::File("C:/non/esiste.json")).ok);
    REQUIRE(p.hasModel());
}

TEST_CASE("processor: host state without NAM and IR unloads the previous ones")
{
    juce::ScopedJuceInitialiser_GUI gui;
    juce::MemoryBlock state;
    PedalLabProcessor empty;
    empty.getStateInformation(state);

    PedalLabProcessor p;
    REQUIRE(p.loadNam(model("wavenet.nam")).ok);
    REQUIRE(p.loadIr(writeIr(tempDir("unload_state"))).ok);
    p.setStateInformation(state.getData(), (int) state.getSize());
    requireNoCaptures(p);
}
