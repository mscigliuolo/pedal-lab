#include <catch2/catch_test_macros.hpp>
#include "preset/FactoryPresets.h"
#include "TestDir.h"
#include "TestSignals.h"
#include "plugin/Bridge.h"

namespace
{
struct App
{
    juce::ScopedJuceInitialiser_GUI gui;
    PedalLabProcessor p;
    Bridge b { p };
    App()
    {
        p.setLibraryRoot(testdir::root());
        p.library.discard = [](const juce::File& f) { return f.deleteFile(); }; // nei test niente Cestino
    }
    template <typename... A>
    juce::var call(const char* fn, A... args) { return b.call(fn, { juce::var(args)... }); }
    juce::var state() { return b.call("getState", {}); }
};

bool ok(const juce::var& r) { return (bool) r["ok"]; }
juce::var blockOf(const juce::var& state, int id)
{
    for (const auto& b : *state["blocks"].getArray())
        if ((int) b["id"] == id) return b;
    return {};
}
juce::File model() { return juce::File(PEDALLAB_NAM_MODELS).getChildFile("wavenet.nam"); }
} // namespace

TEST_CASE("bridge: starts with the six pedals of version 0.1")
{
    App a;
    const auto s = a.state();
    REQUIRE(s["mode"].toString() == "row");
    REQUIRE(s["blocks"].size() == 6);
    REQUIRE_FALSE((bool) s["modified"]);
    REQUIRE_FALSE((bool) s["canUndo"]);
    REQUIRE((bool) s["sounding"]);
    REQUIRE((int) blockOf(s, 5)["values"]["time"] == 380);
    REQUIRE_FALSE((bool) blockOf(s, 5)["on"]);
}

TEST_CASE("bridge: setParam and setGain change values and mark the chain as modified")
{
    App a;
    REQUIRE(ok(a.call("setParam", 5, "time", 500)));
    REQUIRE(ok(a.call("setParam", 5, "on", true)));
    REQUIRE(ok(a.call("setGain", "out", -6)));
    auto s = a.state();
    REQUIRE((int) blockOf(s, 5)["values"]["time"] == 500);
    REQUIRE((bool) blockOf(s, 5)["on"]);
    REQUIRE((double) s["out_gain"] == -6.0);
    REQUIRE((bool) s["modified"]);
    REQUIRE(ok(a.call("setParam", 5, "time", 99999))); // limitato al massimo
    REQUIRE((int) blockOf(a.state(), 5)["values"]["time"] == 2000);
}

TEST_CASE("bridge: wrong arguments are refused without side effects")
{
    App a;
    const auto before = juce::JSON::toString(a.state());
    for (const auto& r : { a.call("setParam", 99, "time", 1), a.call("setParam", 5, "xyz", 1), a.call("setParam", 5, "time", "ciao"),
                           a.call("setGain", "su", 1), a.call("setGain", "in", "x"), a.call("nonEsiste"), a.call("addBlock", "laser", 0, 0),
                           a.call("addBlock"), a.call("removeBlock", 24), a.call("removeBlock", "in"), a.call("moveBlock", 0, 0, 0),
                           a.call("connect", "in", "out"), a.call("setMode", "cerchio"), a.call("setLinkGain", "in", 1, "x"),
                           a.call("loadFactory", 0), a.call("loadFactory", (int) factoryPresets().size() + 1), a.call("loadSlot", 0), a.call("loadSlot", 33),
                           a.call("saveSlot", 33, "x"), a.call("copySlot", 1, 40), a.call("clearSlot", -1), a.call("undo"),
                           a.call("loadFile", 1, model().getFullPathName()) })
    {
        REQUIRE_FALSE(ok(r));
        REQUIRE(r["error"].toString().isNotEmpty());
    }
    REQUIRE(juce::JSON::toString(a.state()) == before);
}

TEST_CASE("bridge: rejects empty and relative paths")
{
    App a;
    for (const char* path : { "", "relativo.json" })
        for (const auto& r : { a.call("loadFile", 2, path), a.call("loadPreset", path), a.call("savePreset", path, "x") })
        {
            REQUIRE_FALSE(ok(r));
            REQUIRE(r["error"].toString().startsWith("percorso non valido"));
        }
    REQUIRE_FALSE(juce::File::getCurrentWorkingDirectory().getChildFile("relativo.json").exists());
}

TEST_CASE("bridge: JSON messages are transport independent")
{
    App a;
    const auto v = juce::JSON::parse(a.b.handleMessage(R"({"id":7,"fn":"setParam","args":[6,"mix",40]})"));
    REQUIRE((int) v["id"] == 7);
    REQUIRE((bool) v["result"]["ok"]);
    REQUIRE((int) blockOf(a.state(), 6)["values"]["mix"] == 40);
    REQUIRE_FALSE((bool) juce::JSON::parse(a.b.handleMessage("rotto"))["result"]["ok"]);
}

TEST_CASE("bridge: host automation and structure changes become events")
{
    App a;
    std::vector<std::pair<juce::String, juce::var>> events;
    a.b.onEvent = [&](const juce::String& name, const juce::var& data) { events.emplace_back(name, data); };
    auto* prm = a.p.apvts.getParameter("s04_p2"); // EQ, 400 Hz
    prm->setValueNotifyingHost(0.375f);
    a.p.apvts.getParameter("s20_p1")->setValueNotifyingHost(0.5f); // posto vuoto: nessun evento
    a.b.handleUpdateNowIfNeeded();
    REQUIRE(events.size() == 1);
    REQUIRE(events[0].first == "paramChanged");
    REQUIRE((int) events[0].second["block"] == 4);
    REQUIRE(events[0].second["control"].toString() == "b400");
    REQUIRE((double) events[0].second["value"] == -3.0);

    events.clear();
    REQUIRE(ok(a.call("removeBlock", 1)));
    a.b.checkRevision();
    REQUIRE(events.size() == 1);
    REQUIRE(events[0].first == "stateChanged");
}

TEST_CASE("bridge: a grid can be built, and going back to a row asks first")
{
    App a;
    REQUIRE(ok(a.call("setMode", "grid", false)));
    const auto added = a.call("addBlock", "nam", 1, 1);
    REQUIRE(ok(added));
    const int id = (int) added["id"];
    REQUIRE((bool) blockOf(a.state(), id)["connected"] == false);
    REQUIRE(ok(a.call("connect", 1, id)));
    REQUIRE(ok(a.call("connect", id, 3)));
    REQUIRE(ok(a.call("setLinkGain", id, 3, -6)));
    REQUIRE((bool) blockOf(a.state(), id)["connected"]);

    const auto ask = a.call("setMode", "row", false);
    REQUIRE_FALSE(ok(ask));
    REQUIRE((bool) ask["confirm"]);
    REQUIRE(ok(a.call("setMode", "row", true)));
    auto s = a.state();
    REQUIRE(s["blocks"].size() == 6);
    REQUIRE(s["name"].toString() == "Nuova catena (Fila)");
    REQUIRE((bool) s["modified"]);
    REQUIRE(ok(a.call("undo")));
    s = a.state();
    REQUIRE(s["mode"].toString() == "grid");
    REQUIRE(s["blocks"].size() == 7);
    REQUIRE(s["name"].toString() == "Nuova catena");
}

TEST_CASE("bridge: undo goes back 20 steps and keeps knobs moved in the meantime")
{
    App a;
    for (int i = 0; i < 25; ++i)
        REQUIRE(ok(a.call("moveBlock", 1, 0, i % 2 == 0 ? 1 : 0)));
    REQUIRE(ok(a.call("setParam", 4, "b800", 5)));
    int steps = 0;
    while (ok(a.call("undo"))) ++steps;
    REQUIRE(steps == 20);
    REQUIRE((int) blockOf(a.state(), 4)["values"]["b800"] == 5);

    // Un pedale tolto torna com'era.
    REQUIRE(ok(a.call("setParam", 5, "time", 700)));
    REQUIRE(ok(a.call("removeBlock", 5)));
    REQUIRE(ok(a.call("undo")));
    REQUIRE((int) blockOf(a.state(), 5)["values"]["time"] == 700);
}

TEST_CASE("bridge: captures load per pedal and errors keep the previous one")
{
    App a;
    REQUIRE(ok(a.call("loadFile", 2, model().getFullPathName())));
    REQUIRE((bool) blockOf(a.state(), 2)["loaded"]);
    const auto bad = testdir::root().getChildFile("rotto.nam");
    bad.replaceWithText("{");
    REQUIRE_FALSE(ok(a.call("loadFile", 2, bad.getFullPathName())));
    REQUIRE(blockOf(a.state(), 2)["fileName"].toString() == "wavenet.nam");
    REQUIRE(ok(a.call("undo")));
    REQUIRE_FALSE((bool) blockOf(a.state(), 2)["loaded"]);
}

TEST_CASE("bridge: a missing file is named whatever the slashes")
{
    App a;
    for (const char* path : { "Z:/x/sparito.nam", "Z:\\x\\sparito.nam" })
    {
        auto c = a.p.chain();
        c.blocks[1].file = path;
        a.p.open(c, "x", {});
        REQUIRE(blockOf(a.state(), 2)["fileName"].toString() == "sparito.nam");
        REQUIRE((bool) blockOf(a.state(), 2)["missing"]);
    }
}

TEST_CASE("bridge: slots save, reopen, rename, copy and clear")
{
    App a;
    auto slot = [&](int n) { return a.b.call("listPresets", {})["slots"][n - 1]; };
    REQUIRE(a.b.call("listPresets", {})["slots"].size() == 32);
    REQUIRE(slot(3)["state"].toString() == "empty");
    REQUIRE_FALSE(ok(a.call("loadSlot", 3)));

    REQUIRE(ok(a.call("loadFactory", 5))); // Due ampli
    REQUIRE(ok(a.call("setParam", 1, "thresh", -42)));
    REQUIRE((bool) a.state()["modified"]);
    REQUIRE(ok(a.call("saveSlot", 3, "Il <b>mio</b> suono")));
    auto saved = a.state();
    REQUIRE_FALSE((bool) saved["modified"]);
    REQUIRE((int) saved["source"]["index"] == 3);
    REQUIRE(slot(3)["name"].toString() == "Il <b>mio</b> suono");
    REQUIRE(slot(3)["mode"].toString() == "grid");

    REQUIRE(ok(a.call("newChain")));
    REQUIRE(ok(a.call("loadSlot", 3)));
    const auto again = a.state();
    REQUIRE(juce::JSON::toString(again["blocks"]) == juce::JSON::toString(saved["blocks"]));
    REQUIRE(juce::JSON::toString(again["links"]) == juce::JSON::toString(saved["links"]));
    REQUIRE_FALSE((bool) again["modified"]);

    const auto ask = a.call("saveSlot", 3, "altro"); // non sovrascrive da solo
    REQUIRE((bool) ask["confirm"]);
    REQUIRE(slot(3)["name"].toString() == "Il <b>mio</b> suono");
    REQUIRE(ok(a.call("renameSlot", 3, "Assolo")));
    REQUIRE(a.state()["name"].toString() == "Assolo");
    REQUIRE(ok(a.call("copySlot", 3, 32, false)));
    REQUIRE((bool) a.call("copySlot", 3, 32, false)["confirm"]);
    REQUIRE_FALSE(ok(a.call("copySlot", 3, 3, true)));
    REQUIRE(slot(32)["name"].toString() == "Assolo");
    REQUIRE(ok(a.call("clearSlot", 3)));
    REQUIRE(slot(3)["state"].toString() == "empty");
}

TEST_CASE("bridge: a damaged slot is shown as such and never overwritten silently")
{
    App a;
    a.p.library.folder.createDirectory();
    a.p.library.fileFor(8).replaceWithText("{ rotto");
    const auto before = juce::JSON::toString(a.state());
    REQUIRE(a.b.call("listPresets", {})["slots"][7]["state"].toString() == "broken");
    REQUIRE_FALSE(ok(a.call("loadSlot", 8)));
    REQUIRE(juce::JSON::toString(a.state()) == before);
    REQUIRE((bool) a.call("saveSlot", 8, "x")["confirm"]);
    REQUIRE(a.p.library.fileFor(8).loadFileAsString() == "{ rotto");
}

TEST_CASE("bridge: every factory chain opens clean and makes sound")
{
    App a;
    const auto list = a.b.call("listPresets", {})["factory"];
    REQUIRE(list.size() == 23);
    a.p.prepareToPlay(48000.0, 512);
    juce::MidiBuffer midi;
    for (int i = 1; i <= list.size(); ++i)
    {
        INFO(list[i - 1]["name"].toString().toStdString());
        REQUIRE(list[i - 1]["mode"].toString() == (i <= 4 || i > 8 ? "row" : "grid"));
        REQUIRE(list[i - 1]["why"].size() >= 2);
        REQUIRE(list[i - 1]["tip"].toString().isNotEmpty());
        REQUIRE(ok(a.call("loadFactory", i)));
        const auto s = a.state();
        REQUIRE_FALSE((bool) s["modified"]);
        REQUIRE((bool) s["sounding"]);
        for (const auto& b : *s["blocks"].getArray()) REQUIRE((bool) b["connected"]);
        // Rumore filtrato: una nota fissa sommata ai suoi echi può cancellarsi e falsare la misura.
        auto in = testsig::noise(0.0, 48000);
        for (size_t k = 1; k < in.size(); ++k) in[k] = in[k - 1] + 0.12f * (in[k] - in[k - 1]);
        const float level = testsig::dbToGain(-18.0 - testsig::rmsDb(in, 0, 48000));
        for (auto& x : in) x *= level;
        juce::AudioBuffer<float> out(2, 512);
        double sum = 0, peak = 0;
        for (int off = 0; off + 512 <= 48000; off += 512)
        {
            out.clear();
            out.copyFrom(0, 0, in.data() + off, 512);
            a.p.processBlock(out, midi);
            sum += out.getRMSLevel(0, 0, 512);
            peak = std::max(peak, (double) out.getMagnitude(0, 512));
        }
        const double rms = juce::Decibels::gainToDecibels(sum / 93.0);
        INFO("volume " << rms << " picco " << peak);
        CHECK(rms > -21.5); // volumi simili fra loro: si passa da una all'altra senza salti
        CHECK(rms < -18.5);
        CHECK(peak < 1.0);
    }
}

TEST_CASE("bridge: genre chains play without files and explain their pedals")
{
    int genres = 0;
    for (const auto& f : factoryPresets())
    {
        if (f.group != "Per genere, senza file") continue;
        ++genres;
        INFO(f.name);
        juce::StringArray types;
        for (const auto& b : f.chain.blocks)
        {
            types.add(b.type);
            CHECK_FALSE(b.spec().usesFile);
            for (size_t i = 0; i < b.spec().controls.size(); ++i)
                CHECK(b.values[i] == clampControl(b.spec().controls[i], b.values[i]));
        }
        CHECK(types.indexOf("amp") >= 0);
        CHECK(types.indexOf("cab") > types.indexOf("amp"));
        for (const auto& b : f.chain.blocks) // un pedale spento va spiegato, altrimenti sembra un errore
            if (!b.on) CHECK(f.why.joinIntoString("\n").contains(juce::String(b.spec().name) + juce::String::fromUTF8(": è spento")));
    }
    CHECK(genres == 15);
}
