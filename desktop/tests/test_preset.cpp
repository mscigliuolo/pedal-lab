#include <catch2/catch_test_macros.hpp>
#include "preset/Preset.h"

namespace
{
juce::var webPreset()
{
    return juce::JSON::parse(juce::File(PEDALLAB_TEST_DATA).getChildFile("pedallab_web_preset.json"));
}

juce::File emptyLibrary()
{
    auto d = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("pedallab_tests/empty_library");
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
    const auto& prm = r.preset.params;
    REQUIRE(prm.at("gate_on") == 1.0f);
    REQUIRE(prm.at("nam_on") == 1.0f);
    REQUIRE(prm.at("eq_on") == 1.0f);
    REQUIRE(prm.at("rvb_on") == 1.0f);
    REQUIRE(prm.at("dly_time") == 380.0f);
    REQUIRE(prm.at("nam_out") == -3.0f);
    REQUIRE(prm.at("eq_b100") == -6.0f);
    REQUIRE(prm.at("ir_on") == 0.0f);
    REQUIRE(r.unsupportedBlocks.contains(juce::String::fromUTF8("Comp · Studio Comp")));
    REQUIRE(r.unsupportedBlocks.contains(juce::String::fromUTF8("Mod · Chorus")));
}

TEST_CASE("preset: missing capture files are reported")
{
    const auto r = importPedalLabWeb(webPreset(), emptyLibrary());
    REQUIRE(r.missingFiles == juce::StringArray { "amp.nam" });
    REQUIRE(r.preset.namPath.isEmpty());
    REQUIRE(r.preset.params.at("dly_time") == 380.0f); // i parametri sono comunque applicati
}

TEST_CASE("preset: capture found in library")
{
    auto lib = emptyLibrary();
    lib.getChildFile("catture/nam").createDirectory();
    lib.getChildFile("catture/nam/amp.nam").replaceWithText("{}");
    const auto r = importPedalLabWeb(webPreset(), lib);
    REQUIRE(r.missingFiles.isEmpty());
    REQUIRE(r.preset.namPath == lib.getChildFile("catture/nam/amp.nam").getFullPathName());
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
