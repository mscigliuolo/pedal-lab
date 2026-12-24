#include <catch2/catch_test_macros.hpp>
#include <array>
#include "TestDir.h"
#include "preset/Preset.h"

namespace
{
juce::var webPreset()
{
    return juce::JSON::parse(juce::File(PEDALLAB_TEST_DATA).getChildFile("pedallab_web_preset.json"));
}

juce::File emptyLibrary()
{
    auto d = testdir::root().getChildFile("empty_library");
    d.deleteRecursively();
    d.createDirectory();
    return d;
}
} // namespace

TEST_CASE("preset: round trip")
{
    Preset p;
    p.name = "Clean prova";
    p.params = { { "dly_time", 420.0f }, { "rvb_on", 1.0f }, { "eq_b800", 3.5f } };
    p.namPath = "C:/catture/nam/amp.nam";
    p.irPath = "C:/catture/ir/cab.wav";
    juce::String err;
    const auto back = fromJson(toJson(p), err);
    REQUIRE(back.has_value());
    REQUIRE(back->name == p.name);
    REQUIRE(back->params == p.params);
    REQUIRE(back->namPath == p.namPath);
    REQUIRE(back->irPath == p.irPath);
}

TEST_CASE("preset: imports pedal lab web preset")
{
    const auto r = importPedalLabWeb(webPreset(), emptyLibrary());
    juce::StringArray types;
    for (const auto& b : r.chain.blocks) types.add(b.type);
    REQUIRE(types.joinIntoString(" ") == "gate comp nam eq chorus dly rvb");
    REQUIRE(r.chain.blocks[1].values[1] == 4.0f);
    REQUIRE(r.chain.blocks[2].values[1] == -3.0f);
    REQUIRE(r.chain.blocks[3].values[0] == -6.0f);
    REQUIRE(r.chain.blocks[4].values[0] == 1.2f);
    REQUIRE(r.chain.blocks[5].values[0] == 380.0f);
    REQUIRE(r.unsupportedBlocks.isEmpty());
    REQUIRE(isSinglePath(r.chain));
    REQUIRE(r.missingFiles == juce::StringArray { "amp.nam" });
    REQUIRE(r.chain.blocks[2].file.isEmpty());
}

TEST_CASE("preset: every web model finds its pedal")
{
    // Gli stessi blocchi e modelli del catalogo di index-v2.html.
    const std::vector<std::array<const char*, 3>> models {
        { "NR", "Noise Gate", "gate" }, { "WAH", "Wah", "wah" }, { "PITCH", "Harmonizer", "harm" }, { "PITCH", "Octaver", "oct" }, { "PITCH", "Whammy", "whammy" },
        { "COMP", "Studio Comp", "comp" }, { "COMP", "Sustainer", "sust" }, { "DRV", "Overdrive", "od" }, { "DRV", "Distortion", "dist" }, { "DRV", "Fuzz", "fuzz" },
        { "DRV", "Clean Boost", "boost" }, { "AMP", "Clean", "amp" }, { "AMP", "Crunch", "amp" }, { "AMP", "Lead", "amp" }, { "AMP", "High Gain", "amp" },
        { "NAM", "NAM Capture", "nam" }, { "CAB", "1x12 Open", "cab" }, { "CAB", "2x12", "cab" }, { "CAB", "4x12 Closed", "cab" }, { "IR", "IR Loader", "ir" },
        { "EQ", "EQ 5 bande", "eq" }, { "MOD", "Chorus", "chorus" }, { "MOD", "Phaser", "phaser" }, { "MOD", "Flanger", "flanger" }, { "MOD", "Tremolo", "trem" },
        { "DLY", "Tape", "dly" }, { "RVB", "Spring", "rvb" }, { "VOL", "Volume", "vol" } };
    for (const auto& [type, model, key] : models)
    {
        INFO(type << " " << model);
        const auto r = importPedalLabWeb(juce::JSON::parse(juce::String(R"({"format":"pedal-lab-preset","preset":{"name":"x","chain":[{"type":"T","model":"M","enabled":false,"params":{"gain":77,"level":"rotto"}}]}})")
                                                               .replace("\"T\"", juce::String(type).quoted()).replace("\"M\"", juce::String(model).quoted())), emptyLibrary());
        REQUIRE(r.ok);
        REQUIRE(r.chain.blocks.size() == 1);
        REQUIRE(r.chain.blocks[0].type == key);
        REQUIRE_FALSE(r.chain.blocks[0].on);
        if (juce::String(model) == "High Gain") { REQUIRE(r.chain.blocks[0].values[0] == 3.0f); REQUIRE(r.chain.blocks[0].values[1] == 77.0f); }
        if (juce::String(model) == "Wah") REQUIRE(r.chain.blocks[0].values[2] == 0.0f);
    }
    const auto odd = importPedalLabWeb(juce::JSON::parse(R"({"format":"pedal-lab-preset","preset":{"chain":[{"type":"MOD","model":"Rotary","enabled":true}]}})"), emptyLibrary());
    REQUIRE(odd.ok);
    REQUIRE(odd.unsupportedBlocks == juce::StringArray { juce::String::fromUTF8("MOD · Rotary") });
}

TEST_CASE("preset: capture found in library")
{
    auto lib = emptyLibrary();
    lib.getChildFile("catture/nam").createDirectory();
    lib.getChildFile("catture/nam/amp.nam").replaceWithText("{}");
    const auto r = importPedalLabWeb(webPreset(), lib);
    REQUIRE(r.missingFiles.isEmpty());
    REQUIRE(r.chain.blocks[2].file == lib.getChildFile("catture/nam/amp.nam").getFullPathName());
}

TEST_CASE("preset: unknown format is rejected")
{
    juce::String err;
    REQUIRE_FALSE(fromJson(juce::JSON::parse(R"({"format":"altro"})"), err).has_value());
    REQUIRE(err.contains("formato non riconosciuto"));

    auto lib = emptyLibrary();
    auto f = lib.getChildFile("altro.json");
    f.replaceWithText(R"({"format":"altro"})");
    const auto r = loadPresetFile(f, lib);
    REQUIRE_FALSE(r.ok);
    REQUIRE(r.error.contains("formato non riconosciuto"));
}

TEST_CASE("preset: out of range values are clamped")
{
    juce::String err;
    const auto p = fromJson(juce::JSON::parse(
        R"({"format":"pedal-lab-desktop-preset","version":1,"name":"x","params":{"dly_feedback":400,"nonesiste":3}})"), err);
    REQUIRE(p.has_value());
    REQUIRE(p->params.at("dly_feedback") == 95.0f);
    REQUIRE(p->params.count("nonesiste") == 0);
}

TEST_CASE("preset: own format reports missing files on load")
{
    auto lib = emptyLibrary();
    Preset p;
    p.name = "x";
    p.namPath = lib.getChildFile("sparito.nam").getFullPathName();
    auto f = lib.getChildFile("p.json");
    f.replaceWithText(juce::JSON::toString(toJson(p)));
    const auto r = loadPresetFile(f, lib);
    REQUIRE(r.ok);
    REQUIRE(r.missingFiles == juce::StringArray { "sparito.nam" });
}
