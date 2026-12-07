#include <catch2/catch_test_macros.hpp>
#include "TestSignals.h"
#include "dsp/NoiseGate.h"

using namespace testsig;
constexpr double sr = 48000.0;
static int ms(double m) { return (int) (m * sr / 1000.0); }

TEST_CASE("noise gate: gate closes below threshold")
{
    NoiseGate gate;
    gate.prepare(sr);
    gate.setThresholdDb(-60.0f);
    gate.setReleaseMs(80.0f);
    auto x = sine(1000.0, -70.0, sr, ms(400));
    gate.process(x.data(), (int) x.size());
    REQUIRE(rmsDb(x, ms(200), ms(200)) < -120.0);
}

TEST_CASE("noise gate: gate passes above threshold")
{
    NoiseGate gate;
    gate.prepare(sr);
    gate.setThresholdDb(-60.0f);
    auto in = sine(1000.0, -20.0, sr, ms(200));
    auto out = in;
    gate.process(out.data(), (int) out.size());
    const double diff = rmsDb(out, ms(50), ms(150)) - rmsDb(in, ms(50), ms(150));
    REQUIRE(std::abs(diff) < 0.1);
}

TEST_CASE("noise gate: release time is respected")
{
    // Segnale forte per 100 ms, poi una "sonda" a -70 dBFS (sotto soglia: non riapre il gate).
    // Il rapporto uscita/ingresso della sonda misura il guadagno del gate nel tempo.
    NoiseGate gate;
    gate.prepare(sr);
    gate.setThresholdDb(-60.0f);
    gate.setReleaseMs(100.0f);
    auto loud = sine(1000.0, -20.0, sr, ms(100));
    gate.process(loud.data(), (int) loud.size());

    auto probe = sine(1000.0, -70.0, sr, ms(400));
    auto out = probe;
    gate.process(out.data(), (int) out.size());

    const int win = ms(4);
    const double gainAt50 = rmsDb(out, ms(50), win) - rmsDb(probe, ms(50), win);
    const double gainAt300 = rmsDb(out, ms(300), win) - rmsDb(probe, ms(300), win);
    REQUIRE(gainAt50 > -40.0);
    REQUIRE(gainAt300 <= -79.0);
}
