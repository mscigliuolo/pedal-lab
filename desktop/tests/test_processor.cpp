#include <catch2/catch_test_macros.hpp>
#include <juce_audio_formats/juce_audio_formats.h>
#include "TestDir.h"
#include "TestSignals.h"
#include "chain/ChainEdit.h"
#include "plugin/PluginProcessor.h"

namespace
{
juce::File model(const char* name) { return juce::File(PEDALLAB_NAM_MODELS).getChildFile(name); }

juce::File writeIr()
{
    const auto f = testdir::root().getChildFile("ir.wav");
    f.deleteFile();
    juce::AudioBuffer<float> b(1, 64);
    b.clear();
    b.setSample(0, 0, 1.0f);
    juce::WavAudioFormat wav;
    std::unique_ptr<juce::AudioFormatWriter> w(wav.createWriterFor(new juce::FileOutputStream(f), 48000.0, 1, 24, {}, 0));
    REQUIRE(w->writeFromAudioSampleBuffer(b, 0, 64));
    return f;
}

juce::String json(const PedalLabProcessor& p) { return juce::JSON::toString(chainToJson(p.chain())); }

void buildGrid(PedalLabProcessor& p)
{
    REQUIRE(p.setGrid(true, false).isEmpty());
    int b = -1;
    REQUIRE(p.edit([&](Chain& c) { return chainedit::add(c, "ir", 2, 5, &b); }).isEmpty());
    REQUIRE(p.edit([&](Chain& c) { return chainedit::connect(c, 1, b); }).isEmpty());
    REQUIRE(p.edit([&](Chain& c) { return chainedit::connect(c, b, kOut); }).isEmpty());
    REQUIRE(p.setLinkGain(b, kOut, -4.5f).isEmpty());
    REQUIRE(p.loadFile(1, model("wavenet.nam")).ok);
    REQUIRE(p.loadFile(b, writeIr()).ok);
    p.setValue(4, 0, 500.0f);
    p.setOn(4, true);
}
} // namespace

TEST_CASE("processor: fixed parameters for 24 pedals")
{
    juce::ScopedJuceInitialiser_GUI gui;
    PedalLabProcessor p;
    REQUIRE(p.getParameters().size() == 2 + 24 * 9);
    for (const char* id : { "in_gain", "out_gain", "s01_on", "s01_p1", "s24_p8" }) REQUIRE(p.apvts.getParameter(id) != nullptr);
}

TEST_CASE("processor: grid state round trip")
{
    juce::ScopedJuceInitialiser_GUI gui;
    PedalLabProcessor a;
    buildGrid(a);
    juce::MemoryBlock state;
    a.getStateInformation(state);

    PedalLabProcessor b;
    b.setStateInformation(state.getData(), (int) state.getSize());
    REQUIRE(json(b) == json(a));
    REQUIRE(b.status(1).loaded);
    REQUIRE(b.modified());
    REQUIRE_FALSE(b.canUndo());

    const auto before = json(b);
    b.setStateInformation("rotto", 5);
    REQUIRE(json(b) == before);
}

TEST_CASE("processor: state saved by version 0.1 opens as a row")
{
    juce::ScopedJuceInitialiser_GUI gui;
    juce::XmlElement xml("PedalLab");
    xml.setAttribute("namPath", model("wavenet.nam").getFullPathName());
    xml.setAttribute("irPath", "");
    for (const auto& [id, v] : std::map<juce::String, double> { { "dly_on", 1 }, { "dly_time", 500 }, { "out_gain", -3 } })
    {
        auto* e = xml.createNewChildElement("PARAM");
        e->setAttribute("id", id);
        e->setAttribute("value", v);
    }
    juce::MemoryBlock state;
    juce::AudioProcessor::copyXmlToBinary(xml, state);
    PedalLabProcessor p;
    p.setStateInformation(state.getData(), (int) state.getSize());
    const auto c = p.chain();
    REQUIRE_FALSE(c.grid);
    REQUIRE(c.blocks.size() == 6);
    REQUIRE(c.blocks[4].on);
    REQUIRE(c.blocks[4].values[0] == 500.0f);
    REQUIRE(c.outGain == -3.0f);
    REQUIRE(p.status(1).loaded);
}

TEST_CASE("processor: processBlock handles mono in stereo out")
{
    juce::ScopedJuceInitialiser_GUI gui;
    PedalLabProcessor p;
    for (int s = 0; s < 6; ++s) p.setOn(s, false);
    p.prepareToPlay(48000.0, 256);
    const auto in = testsig::sine(440.0, -12.0, 48000.0, 256);
    juce::AudioBuffer<float> buffer(2, 256);
    juce::MidiBuffer midi;
    for (int k = 0; k < 4; ++k) // i pedali finiscono di spegnersi
    {
        buffer.clear();
        buffer.copyFrom(0, 0, in.data(), 256);
        p.processBlock(buffer, midi);
    }
    for (int i = 0; i < 256; ++i)
    {
        REQUIRE(std::abs(buffer.getSample(0, i) - in[(size_t) i]) < 1e-5f);
        REQUIRE(std::abs(buffer.getSample(1, i) - in[(size_t) i]) < 1e-5f);
    }
}

TEST_CASE("processor: save and load preset")
{
    juce::ScopedJuceInitialiser_GUI gui;
    const auto f = testdir::root().getChildFile("p.json");
    PedalLabProcessor a;
    buildGrid(a);
    REQUIRE(a.savePreset(f, "Prova"));
    REQUIRE_FALSE(a.modified());
    PedalLabProcessor b;
    REQUIRE(b.loadPreset(f).ok);
    REQUIRE(b.name() == "Prova");
    REQUIRE(json(b) == json(a));
}

TEST_CASE("processor: opening a preset replaces the previous captures")
{
    juce::ScopedJuceInitialiser_GUI gui;
    const auto f = testdir::root().getChildFile("v1.json");
    f.replaceWithText(R"({"format":"pedal-lab-desktop-preset","version":1,"name":"x","params":{},"nam":{"path":"C:/non/esiste.nam"},"ir":{"path":""}})");
    PedalLabProcessor p;
    REQUIRE(p.loadFile(1, model("wavenet.nam")).ok);
    REQUIRE(p.loadFile(2, writeIr()).ok);
    const auto r = p.loadPreset(f);
    REQUIRE(r.ok);
    REQUIRE(r.missingFiles == juce::StringArray { "esiste.nam" });
    REQUIRE_FALSE(p.status(1).loaded);
    REQUIRE(p.status(1).missing);
    REQUIRE_FALSE(p.status(2).loaded);
    REQUIRE(p.chain().blocks[1].file == "C:/non/esiste.nam"); // il percorso resta: il disco può tornare

    REQUIRE(p.undo().isEmpty());
    REQUIRE(p.status(1).loaded);
    REQUIRE(p.status(2).loaded);
}

TEST_CASE("processor: an unreadable preset keeps the current sound")
{
    juce::ScopedJuceInitialiser_GUI gui;
    PedalLabProcessor p;
    REQUIRE(p.loadFile(1, model("wavenet.nam")).ok);
    REQUIRE_FALSE(p.loadPreset(juce::File("C:/non/esiste.json")).ok);
    REQUIRE(p.status(1).loaded);
}

TEST_CASE("processor: a pedal keeps its automation slot when it moves")
{
    juce::ScopedJuceInitialiser_GUI gui;
    PedalLabProcessor p;
    REQUIRE(p.edit([](Chain& c) { return chainedit::move(c, 4, 0, 0); }).isEmpty());
    p.apvts.getParameter("s05_p1")->setValueNotifyingHost(1.0f);
    REQUIRE(p.chain().blocks[0].type == "dly");
    REQUIRE(p.chain().blocks[0].values[0] == 2000.0f);
}
