#include <catch2/catch_test_macros.hpp>
#include <random>
#include <juce_audio_processors/juce_audio_processors.h>
#include "TestSignals.h"
#include "dsp/Params.h"
#include "dsp/SignalChain.h"

using namespace testsig;

namespace
{
// Processor minimo per ospitare un AudioProcessorValueTreeState nei test.
struct HostProc : juce::AudioProcessor
{
    const juce::String getName() const override { return "test"; }
    void prepareToPlay(double, int) override {}
    void releaseResources() override {}
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override {}
    double getTailLengthSeconds() const override { return 0; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    juce::AudioProcessorEditor* createEditor() override { return nullptr; }
    bool hasEditor() const override { return false; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override {}
    void setStateInformation(const void*, int) override {}
};

ChainParams allOff()
{
    ChainParams p = ChainParams::defaults();
    p.gateOn = p.namOn = p.irOn = p.eqOn = p.dlyOn = p.rvbOn = false;
    p.inGain = p.outGain = 0.0f;
    return p;
}

void render(SignalChain& c, const std::vector<float>& in, std::vector<float>& L, std::vector<float>& R,
            const std::vector<int>& blockSizes)
{
    L.assign(in.size(), 0.0f);
    R.assign(in.size(), 0.0f);
    size_t off = 0, k = 0;
    while (off < in.size())
    {
        const int n = (int) std::min<size_t>((size_t) blockSizes[k++ % blockSizes.size()], in.size() - off);
        c.process(in.data() + off, L.data() + off, R.data() + off, n);
        off += (size_t) n;
    }
}
} // namespace

TEST_CASE("chain: all blocks off is unity")
{
    SignalChain c;
    c.prepare(48000.0, 512);
    c.setParams(allOff());
    auto in = noise(-20.0, 4800);
    std::vector<float> L, R;
    render(c, in, L, R, { 512 });
    for (size_t i = 0; i < in.size(); ++i)
    {
        REQUIRE(std::abs(L[i] - in[i]) < 1e-6f);
        REQUIRE(std::abs(R[i] - in[i]) < 1e-6f);
    }
}

TEST_CASE("chain: chain is NaN-free at extremes")
{
    SignalChain c;
    c.prepare(48000.0, 512);
    std::mt19937 rng(1234);
    auto in = noise(0.0, 2048);
    std::vector<float> L, R;
    for (int t = 0; t < 200; ++t)
    {
        ChainParams p;
        for (const auto& s : paramSpecs())
        {
            std::uniform_real_distribution<float> d(s.min, s.max);
            p.set(s.id, s.isBool ? (float) (rng() % 2) : d(rng));
        }
        c.setParams(p);
        render(c, in, L, R, { 512 });
        REQUIRE(allFinite(L.data(), (int) L.size()));
        REQUIRE(allFinite(R.data(), (int) R.size()));
    }
}

TEST_CASE("chain: variable block sizes")
{
    auto p = allOff();
    p.eqOn = p.dlyOn = p.rvbOn = p.gateOn = true;
    p.eqBands[2] = 6.0f;
    auto in = noise(-20.0, 48000);
    std::vector<float> L1, R1, L2, R2;

    SignalChain a, b;
    a.prepare(48000.0, 512);
    b.prepare(48000.0, 512);
    a.setParams(p);
    b.setParams(p);
    render(a, in, L1, R1, { 512 });
    render(b, in, L2, R2, { 1, 37, 512 });
    for (size_t i = 0; i < in.size(); ++i)
    {
        REQUIRE(std::abs(L1[i] - L2[i]) < 1e-5f);
        REQUIRE(std::abs(R1[i] - R2[i]) < 1e-5f);
    }
}

TEST_CASE("chain: sample rates")
{
    for (double sr : { 44100.0, 48000.0, 96000.0 })
    {
        auto p = allOff();
        p.dlyOn = true;
        p.dlyTime = 380.0f;
        p.dlyFeedback = 0.0f;
        p.dlyMix = 100.0f;
        SignalChain c;
        c.prepare(sr, 512);
        c.setParams(p);
        const int n = (int) (sr * 0.5);
        std::vector<float> in((size_t) n, 0.0f), L, R;
        in[0] = 1.0f;
        render(c, in, L, R, { 512 });
        int best = 1;
        for (int i = 1; i < n; ++i)
            if (std::abs(L[(size_t) i]) > std::abs(L[(size_t) best])) best = i;
        REQUIRE(std::abs(best - (int) std::lround(0.38 * sr)) <= 1);
    }
}

TEST_CASE("chain: layout matches spec")
{
    HostProc proc;
    juce::AudioProcessorValueTreeState apvts(proc, nullptr, "state", createParameterLayout());
    struct Expect { const char* id; float min, max, def; };
    const Expect expected[] = {
        { "in_gain", -24, 24, 0 }, { "gate_on", 0, 1, 1 }, { "gate_thresh", -90, 0, -60 }, { "gate_release", 5, 500, 80 },
        { "nam_on", 0, 1, 1 }, { "nam_in", -24, 24, 0 }, { "nam_out", -24, 24, 0 },
        { "ir_on", 0, 1, 1 }, { "ir_lowcut", 20, 300, 80 }, { "ir_highcut", 2000, 20000, 8000 }, { "ir_mix", 0, 100, 100 },
        { "eq_on", 0, 1, 0 }, { "eq_b100", -12, 12, 0 }, { "eq_b400", -12, 12, 0 }, { "eq_b800", -12, 12, 0 },
        { "eq_b1600", -12, 12, 0 }, { "eq_b3200", -12, 12, 0 }, { "eq_level", -12, 12, 0 },
        { "dly_on", 0, 1, 0 }, { "dly_time", 20, 2000, 380 }, { "dly_feedback", 0, 95, 30 }, { "dly_mix", 0, 100, 25 },
        { "rvb_on", 0, 1, 0 }, { "rvb_decay", 0.1f, 10, 2 }, { "rvb_mix", 0, 100, 25 }, { "out_gain", -40, 12, 0 },
    };
    for (const auto& e : expected)
    {
        INFO(e.id);
        auto* param = dynamic_cast<juce::RangedAudioParameter*>(apvts.getParameter(e.id));
        REQUIRE(param != nullptr);
        const auto& r = param->getNormalisableRange();
        REQUIRE(r.start == e.min);
        REQUIRE(r.end == e.max);
        REQUIRE(std::abs(param->convertFrom0to1(param->getDefaultValue()) - e.def) < 1e-4f);
    }
    REQUIRE(paramSpecs().size() == std::size(expected));
}
