#include <catch2/catch_test_macros.hpp>
#include "chain/ChainEdit.h"
#include "preset/Preset.h"

namespace
{
juce::StringArray order(const Chain& c)
{
    juce::StringArray out;
    int at = kIn;
    for (size_t i = 0; i <= c.blocks.size(); ++i)
        for (const auto& l : c.links)
            if (l.from == at && l.to != kOut) { at = l.to; out.add(c.find(at)->type); break; }
    return out;
}

Chain twoAmps() // in → gate → (nam | nam) → rvb → out
{
    Chain c;
    c.grid = true;
    int g, a, b, r;
    REQUIRE(chainedit::add(c, "gate", 0, 0, &g).isEmpty());
    REQUIRE(chainedit::add(c, "nam", 0, 1, &a).isEmpty());
    REQUIRE(chainedit::add(c, "rvb", 0, 3, &r).isEmpty());
    REQUIRE(chainedit::add(c, "nam", 1, 1, &b).isEmpty());
    REQUIRE(chainedit::connect(c, g, b).isEmpty());
    REQUIRE(chainedit::connect(c, b, r).isEmpty());
    return c;
}
} // namespace

TEST_CASE("model: legacy preset becomes a row with the same values")
{
    Preset p;
    p.params = { { "dly_on", 1.0f }, { "dly_time", 500.0f }, { "ir_on", 0.0f }, { "out_gain", -3.0f } };
    p.namPath = "C:/a.nam";
    const auto c = chainFromLegacy(p);
    REQUIRE_FALSE(c.grid);
    REQUIRE(order(c) == juce::StringArray { "gate", "nam", "ir", "eq", "dly", "rvb" });
    REQUIRE(c.outGain == -3.0f);
    REQUIRE(c.blocks[1].file == "C:/a.nam");
    REQUIRE_FALSE(c.blocks[2].on);
    REQUIRE(c.blocks[4].on);
    REQUIRE(c.blocks[4].values[0] == 500.0f);
    REQUIRE(c.blocks[0].values[0] == -60.0f);
}

TEST_CASE("model: row insert, move and remove keep one path")
{
    Chain c;
    int rvb, gate, eq;
    REQUIRE(chainedit::add(c, "rvb", 0, 0, &rvb).isEmpty());
    REQUIRE(chainedit::add(c, "gate", 0, 0, &gate).isEmpty());
    REQUIRE(chainedit::add(c, "eq", 0, 1, &eq).isEmpty());
    REQUIRE(order(c) == juce::StringArray { "gate", "eq", "rvb" });
    REQUIRE(chainedit::move(c, gate, 0, 2).isEmpty());
    REQUIRE(order(c) == juce::StringArray { "eq", "rvb", "gate" });
    REQUIRE(chainedit::move(c, gate, 0, 0).isEmpty());
    REQUIRE(order(c) == juce::StringArray { "gate", "eq", "rvb" });
    REQUIRE(c.find(gate)->slot == gate); // il posto (e l'automazione) non cambia
    REQUIRE(chainedit::remove(c, eq).isEmpty());
    REQUIRE(order(c) == juce::StringArray { "gate", "rvb" });
    REQUIRE(isSinglePath(c));
    REQUIRE(chainedit::connect(c, kIn, rvb).isNotEmpty());
}

TEST_CASE("model: grid adds inside a line, links only forward")
{
    auto c = twoAmps();
    REQUIRE(connectedSlots(c).size() == 4);
    REQUIRE_FALSE(isSinglePath(c));
    const int gate = c.blocks[0].slot, a = c.blocks[1].slot, rvb = c.blocks[2].slot, b = c.blocks[3].slot;
    REQUIRE(c.findLink(gate, a) != nullptr);
    REQUIRE(chainedit::connect(c, rvb, gate).isNotEmpty());
    REQUIRE(chainedit::connect(c, a, b).isNotEmpty()); // stessa colonna
    REQUIRE(chainedit::add(c, "eq", 0, 0).isNotEmpty()); // occupata
    REQUIRE(chainedit::add(c, "eq", 9, 0).isNotEmpty());
    REQUIRE(chainedit::add(c, "nam", 3, 3).isNotEmpty()); // massimo 2

    // Tolto un ampli resta l'altro percorso, senza aggiungere segnale diretto.
    REQUIRE(chainedit::remove(c, a).isEmpty());
    REQUIRE(c.findLink(gate, rvb) == nullptr);
    REQUIRE(isSinglePath(c));
    // Tolto anche il secondo, i vicini si ricollegano.
    REQUIRE(chainedit::remove(c, b).isEmpty());
    REQUIRE(c.findLink(gate, rvb) != nullptr);
}

TEST_CASE("model: main path is the top one")
{
    const auto r = mainPath(twoAmps());
    REQUIRE_FALSE(r.grid);
    REQUIRE(order(r) == juce::StringArray { "gate", "nam", "rvb" });
    REQUIRE(isSinglePath(r));
}

TEST_CASE("model: moving in the grid drops backward links only")
{
    auto c = twoAmps();
    const int gate = c.blocks[0].slot, a = c.blocks[1].slot, rvb = c.blocks[2].slot;
    REQUIRE(chainedit::move(c, a, 2, 5).isEmpty());
    REQUIRE(c.findLink(gate, a) != nullptr);
    REQUIRE(c.findLink(a, rvb) == nullptr);
    REQUIRE(connectedSlots(c).count(a) == 0);
}

TEST_CASE("model: v2 preset round trip")
{
    auto c = twoAmps();
    c.inGain = 2.5f;
    c.blocks[1].file = "C:/amp.nam";
    c.blocks[2].values[0] = 4.5f;
    c.blocks[3].on = false;
    c.links[0].gainDb = -6.0f;
    const auto json = presetToJson(c, "Due <ampli>");
    const auto f = juce::File::createTempFile("json");
    f.replaceWithText(juce::JSON::toString(json));
    const auto r = loadPresetFile(f, f.getParentDirectory());
    f.deleteFile();
    REQUIRE(r.ok);
    REQUIRE(r.name == "Due <ampli>");
    REQUIRE(r.warnings.isEmpty());
    REQUIRE(r.missingFiles == juce::StringArray { "amp.nam" });
    REQUIRE(juce::JSON::toString(presetToJson(r.chain, r.name)) == juce::JSON::toString(json));
}

TEST_CASE("model: damaged data is dropped and reported")
{
    juce::StringArray w;
    const auto c = chainFromJson(juce::JSON::parse(R"({"mode":"grid","in_gain":"x","out_gain":900,"blocks":[
        {"id":1,"type":"gate","row":0,"col":0,"values":{"thresh":"ciao","release":99999}},
        {"id":2,"type":"laser","row":0,"col":1},
        {"id":3,"type":"eq","row":0,"col":0},
        {"id":1,"type":"eq","row":1,"col":1},
        {"id":99,"type":"eq","row":1,"col":2},
        {"id":4,"type":"nam","row":1,"col":3},{"id":5,"type":"nam","row":2,"col":3},{"id":6,"type":"nam","row":3,"col":3}, 7],
        "links":[{"from":"in","to":1},{"from":1,"to":"out","gain":-500},{"from":4,"to":1},{"from":"in","to":1},{"from":1,"to":77},{}]})"), w);
    REQUIRE(c.blocks.size() == 3);
    REQUIRE(c.blocks[0].values[0] == -60.0f);
    REQUIRE(c.blocks[0].values[1] == 500.0f);
    REQUIRE(c.count("nam") == 2);
    REQUIRE(c.links.size() == 2);
    REQUIRE(c.links[1].gainDb == -60.0f);
    REQUIRE(c.outGain == 12.0f);
    REQUIRE(w.size() == 7);
    REQUIRE(connectedSlots(c) == std::set<int> { 0 });
}

TEST_CASE("model: broken or newer files are refused")
{
    const auto f = juce::File::createTempFile("json");
    for (const char* text : { R"({"format":"pedal-lab-desktop-preset","version":2})", R"({"format":"pedal-lab-desktop-preset","version":3,"blocks":[]})", "{ rotto", "" })
    {
        f.replaceWithText(text);
        const auto r = loadPresetFile(f, f.getParentDirectory());
        REQUIRE_FALSE(r.ok);
        REQUIRE(r.error.isNotEmpty());
    }
    f.deleteFile();
}

TEST_CASE("model: limits")
{
    Chain c;
    for (int i = 0; i < kCols; ++i) REQUIRE(chainedit::add(c, "eq", 0, i).isEmpty());
    REQUIRE(chainedit::add(c, "eq", 0, 0).isNotEmpty()); // la Fila sta in 12 colonne
    c.grid = true;
    for (int i = 0; i < 12; ++i) REQUIRE(chainedit::add(c, "eq", 1, i).isEmpty());
    REQUIRE(chainedit::add(c, "eq", 2, 0).contains("24"));
    int copy = -1;
    REQUIRE(chainedit::duplicate(c, 0, &copy).isNotEmpty());
}
