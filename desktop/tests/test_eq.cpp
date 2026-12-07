#include <catch2/catch_test_macros.hpp>
#include "TestSignals.h"
#include "dsp/Eq5Band.h"

using namespace testsig;
constexpr double sr = 48000.0;

// Guadagno misurato (dB) dell'EQ su una sinusoide, dopo l'assestamento dei filtri.
static double gainAt(Eq5Band& eq, double freq)
{
    eq.reset();
    auto in = sine(freq, -20.0, sr, 48000);
    auto out = in;
    eq.process(out.data(), (int) out.size());
    return rmsDb(out, 24000, 24000) - rmsDb(in, 24000, 24000);
}

TEST_CASE("eq: flat eq is transparent")
{
    Eq5Band eq;
    eq.prepare(sr);
    auto in = noise(-20.0, 48000);
    auto out = in;
    eq.process(out.data(), (int) out.size());
    for (size_t i = 0; i < in.size(); ++i)
        REQUIRE(std::abs(out[i] - in[i]) < 1e-4f);
}

TEST_CASE("eq: band boost hits its frequency")
{
    Eq5Band eq;
    eq.prepare(sr);
    eq.setBandDb(2, 12.0f); // 800 Hz
    const double at800 = gainAt(eq, 800.0);
    REQUIRE(at800 > 11.5);
    REQUIRE(at800 < 12.5);
    REQUIRE(gainAt(eq, 100.0) < 1.5);
}

TEST_CASE("eq: level applies broadband")
{
    Eq5Band eq;
    eq.prepare(sr);
    eq.setLevelDb(-6.0f);
    const double g = gainAt(eq, 1000.0);
    REQUIRE(std::abs(g + 6.0) < 0.1);
}
