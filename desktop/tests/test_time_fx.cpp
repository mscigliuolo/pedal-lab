#include <catch2/catch_test_macros.hpp>
#include <algorithm>
#include "TestSignals.h"
#include "dsp/DelayBlock.h"
#include "dsp/ReverbBlock.h"

using namespace testsig;

static std::vector<float> impulse(int n) { std::vector<float> v((size_t) n, 0.0f); v[0] = 1.0f; return v; }

static int peakIndex(const std::vector<float>& v, int from, int to)
{
    int best = from;
    for (int i = from; i < to; ++i)
        if (std::abs(v[(size_t) i]) > std::abs(v[(size_t) best])) best = i;
    return best;
}

static void renderDelay(DelayBlock& d, const std::vector<float>& in, std::vector<float>& L, std::vector<float>& R)
{
    L.assign(in.size(), 0.0f);
    R.assign(in.size(), 0.0f);
    for (size_t off = 0; off < in.size(); off += 512)
    {
        const int n = (int) std::min<size_t>(512, in.size() - off);
        d.process(in.data() + off, L.data() + off, R.data() + off, n);
    }
}

TEST_CASE("delay: echo lands at the set time")
{
    DelayBlock d;
    d.prepare(48000.0, 512);
    d.setTimeMs(250.0f);
    d.setFeedback(0.0f);
    d.setMix(1.0f);
    d.reset();
    std::vector<float> L, R;
    renderDelay(d, impulse(24000), L, R);
    REQUIRE(std::abs(peakIndex(L, 1, 24000) - 12000) <= 1);
    REQUIRE(L == R);
}

TEST_CASE("delay: feedback decays")
{
    DelayBlock d;
    d.prepare(48000.0, 512);
    d.setTimeMs(250.0f);
    d.setFeedback(0.95f);
    d.setMix(1.0f);
    d.reset();
    std::vector<float> L, R;
    const int n = 48000 * 30;
    renderDelay(d, impulse(n), L, R);
    REQUIRE(allFinite(L.data(), n));
    const float firstEcho = std::abs(L[(size_t) peakIndex(L, 1, 24000)]);
    const float lastSecond = std::abs(L[(size_t) peakIndex(L, n - 48000, n)]);
    REQUIRE(lastSecond < firstEcho);
}

TEST_CASE("delay: delay time is in ms at any sample rate")
{
    DelayBlock d;
    d.prepare(44100.0, 512);
    d.setTimeMs(250.0f);
    d.setFeedback(0.0f);
    d.setMix(1.0f);
    d.reset();
    std::vector<float> L, R;
    renderDelay(d, impulse(22050), L, R);
    REQUIRE(std::abs(peakIndex(L, 1, 22050) - 11025) <= 1);
}

TEST_CASE("reverb: reverb mix 0 is dry")
{
    ReverbBlock r;
    r.prepare(48000.0, 512);
    r.setDecaySeconds(4.0f);
    r.setMix(0.0f);
    auto L = noise(-20.0, 4800, 1), R = noise(-20.0, 4800, 2);
    auto inL = L, inR = R;
    r.process(L.data(), R.data(), (int) L.size());
    for (size_t i = 0; i < L.size(); ++i)
    {
        REQUIRE(std::abs(L[i] - inL[i]) < 1e-5f);
        REQUIRE(std::abs(R[i] - inR[i]) < 1e-5f);
    }
}

static double tailEnergy(float decay)
{
    ReverbBlock r;
    r.prepare(48000.0, 512);
    r.setDecaySeconds(decay);
    r.setMix(1.0f);
    auto L = impulse(48000 * 2), R = impulse(48000 * 2);
    for (int off = 0; off < 96000; off += 512)
        r.process(L.data() + off, R.data() + off, std::min(512, 96000 - off));
    return rmsDb(L, 24000, 48000);
}

TEST_CASE("reverb: reverb tail grows with decay")
{
    REQUIRE(tailEnergy(8.0f) > tailEnergy(0.5f));
}
