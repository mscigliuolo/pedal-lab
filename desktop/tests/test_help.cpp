#include <catch2/catch_test_macros.hpp>
#include "chain/ChainModel.h"

// Ogni pedale del catalogo deve avere la spiegazione del tasto "i", con tutte le sue regolazioni.
TEST_CASE("help: every pedal and control is explained")
{
    const auto text = juce::File(PEDALLAB_UI_DIR).getChildFile("help.js").loadFileAsString();
    const auto pedals = text.fromFirstOccurrenceOf("PEDAL_HELP = {", false, false).upToFirstOccurrenceOf("\n};", false, false);
    REQUIRE(pedals.isNotEmpty());
    for (const auto& t : blockTypes())
    {
        INFO(t.key);
        const auto entry = pedals.fromFirstOccurrenceOf("\n  " + juce::String(t.key) + ": {", false, false).upToFirstOccurrenceOf("\n  },", false, false);
        REQUIRE(entry.isNotEmpty());
        for (const char* part : { "what: \"", "where: \"", "steps: [", "care: \"" })
            REQUIRE(entry.contains(part));
        const auto controls = entry.fromFirstOccurrenceOf("controls: {", false, false).upToFirstOccurrenceOf("}", false, false);
        for (const auto& c : t.controls)
        {
            INFO(c.id);
            REQUIRE(controls.contains(" " + juce::String(c.id) + ": \""));
        }
    }
}
