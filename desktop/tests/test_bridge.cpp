#include <catch2/catch_test_macros.hpp>
#include "plugin/Bridge.h"

namespace
{
float apvtsValue(PedalLabProcessor& p, const char* id) { return p.apvts.getRawParameterValue(id)->load(); }
} // namespace

TEST_CASE("bridge: setParam updates apvts")
{
    juce::ScopedJuceInitialiser_GUI gui;
    PedalLabProcessor p;
    Bridge bridge(p);
    const auto r = bridge.call("setParam", { juce::var("dly_time"), 500 });
    REQUIRE((bool) r["ok"]);
    REQUIRE(std::abs(apvtsValue(p, "dly_time") - 500.0f) < 0.01f);

    const auto state = bridge.call("getState", {});
    REQUIRE(std::abs((float) state["params"]["dly_time"] - 500.0f) < 0.01f);
    REQUIRE(juce::JSON::toString(state, true).contains("\"dly_time\": 500"));
}

TEST_CASE("bridge: rejects unknown id")
{
    juce::ScopedJuceInitialiser_GUI gui;
    PedalLabProcessor p;
    Bridge bridge(p);
    REQUIRE_FALSE((bool) bridge.call("setParam", { juce::var("xyz"), 1 })["ok"]);
    REQUIRE_FALSE((bool) bridge.call("nonEsiste", {})["ok"]);
}

TEST_CASE("bridge: JSON messages are transport independent")
{
    juce::ScopedJuceInitialiser_GUI gui;
    PedalLabProcessor p;
    Bridge bridge(p);
    const auto reply = bridge.handleMessage(R"({"id":7,"fn":"setParam","args":["rvb_mix",40]})");
    const auto v = juce::JSON::parse(reply);
    REQUIRE((int) v["id"] == 7);
    REQUIRE((bool) v["result"]["ok"]);
    REQUIRE(std::abs(apvtsValue(p, "rvb_mix") - 40.0f) < 0.01f);
}

TEST_CASE("bridge: host parameter changes become paramChanged events")
{
    juce::ScopedJuceInitialiser_GUI gui;
    PedalLabProcessor p;
    Bridge bridge(p);
    std::vector<std::pair<juce::String, juce::var>> events;
    bridge.onEvent = [&](const juce::String& name, const juce::var& data) { events.emplace_back(name, data); };

    auto* prm = p.apvts.getParameter("eq_b400");
    prm->setValueNotifyingHost(prm->convertTo0to1(-3.0f));
    bridge.handleUpdateNowIfNeeded();

    REQUIRE(events.size() == 1);
    REQUIRE(events[0].first == "paramChanged");
    REQUIRE(events[0].second["id"].toString() == "eq_b400");
    REQUIRE(std::abs((float) events[0].second["value"] + 3.0f) < 0.01f);
}

TEST_CASE("bridge: rejects empty and relative paths")
{
    juce::ScopedJuceInitialiser_GUI gui;
    PedalLabProcessor p;
    Bridge bridge(p);
    const auto cwdFile = juce::File::getCurrentWorkingDirectory().getChildFile("relativo.json");
    cwdFile.deleteFile();

    for (const char* path : { "", "relativo.json" })
        for (const auto& r : { bridge.call("loadFile", { juce::var("nam"), juce::var(path) }),
                               bridge.call("loadFile", { juce::var("ir"), juce::var(path) }),
                               bridge.call("loadPreset", { juce::var(path) }),
                               bridge.call("savePreset", { juce::var(path), juce::var("x") }) })
        {
            REQUIRE_FALSE((bool) r["ok"]);
            REQUIRE(r["error"].toString().startsWith("percorso non valido"));
        }
    REQUIRE_FALSE(cwdFile.exists());
}
