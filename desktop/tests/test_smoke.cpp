#include <catch2/catch_test_macros.hpp>
#include <juce_dsp/juce_dsp.h>

TEST_CASE("smoke: core links")
{
    juce::dsp::Gain<float> gain;
    gain.setGainDecibels(-6.0f);
    REQUIRE(gain.getGainDecibels() == -6.0f);
}
