#include <catch2/catch_test_macros.hpp>
#include <thread>
#include "TestSignals.h"
#include "dsp/IrBlock.h"

using namespace testsig;

namespace
{
juce::File testDir()
{
    auto d = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("pedallab_tests");
    d.createDirectory();
    return d;
}

// IR "impulso": 1 campione a 1.0 seguito da 511 zeri, 48 kHz mono.
juce::File makeImpulseWav()
{
    auto f = testDir().getChildFile("ir_impulse.wav");
    f.deleteFile();
    juce::AudioBuffer<float> b(1, 512);
    b.clear();
    b.setSample(0, 0, 1.0f);
    juce::WavAudioFormat wav;
    std::unique_ptr<juce::AudioFormatWriter> w(wav.createWriterFor(new juce::FileOutputStream(f), 48000.0, 1, 24, {}, 0));
    w->writeFromAudioSampleBuffer(b, 0, 512);
    return f;
}

juce::File makeNotAudio()
{
    auto f = testDir().getChildFile("not_audio.wav");
    f.replaceWithText("questo non è audio");
    return f;
}

// La convoluzione scambia l'IR in modo asincrono: elabora silenzio finché il cambio è avvenuto.
void settle(IrBlock& ir)
{
    std::vector<float> s(256, 0.0f);
    for (int i = 0; i < 100; ++i)
    {
        std::fill(s.begin(), s.end(), 0.0f);
        ir.process(s.data(), 256);
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
}

double correlation(const std::vector<float>& a, const std::vector<float>& b, int lag, int start, int n)
{
    double ab = 0, aa = 0, bb = 0;
    for (int i = start; i < start + n; ++i)
    {
        const double x = a[(size_t) i], y = b[(size_t) (i + lag)];
        ab += x * y; aa += x * x; bb += y * y;
    }
    return ab / std::sqrt(aa * bb + 1e-30);
}

std::vector<float> run(IrBlock& ir, const std::vector<float>& in)
{
    auto out = in;
    for (size_t off = 0; off < out.size(); off += 256)
        ir.process(out.data() + off, (int) std::min<size_t>(256, out.size() - off));
    return out;
}
} // namespace

TEST_CASE("ir: identity ir is transparent")
{
    IrBlock ir;
    ir.prepare(48000.0, 256);
    ir.setLowCutHz(20.0f);
    ir.setHighCutHz(20000.0f);
    ir.setMix(1.0f);
    REQUIRE(ir.load(makeImpulseWav()).ok);
    settle(ir);
    auto in = noise(-20.0, 48000);
    auto out = run(ir, in);
    REQUIRE(correlation(in, out, ir.latencySamples(), 1000, 40000) > 0.999);
}

TEST_CASE("ir: invalid file keeps previous ir")
{
    IrBlock ir;
    ir.prepare(48000.0, 256);
    REQUIRE(ir.load(makeImpulseWav()).ok);
    const auto r = ir.load(makeNotAudio());
    REQUIRE_FALSE(r.ok);
    REQUIRE(r.message.contains(juce::String::fromUTF8("non è un file audio valido")));
    REQUIRE(ir.hasIr());
}

TEST_CASE("ir: reports length and rate")
{
    IrBlock ir;
    ir.prepare(48000.0, 256);
    const auto r = ir.load(makeImpulseWav());
    REQUIRE(r.lengthSamples == 512);
    REQUIRE(r.fileSampleRate == 48000.0);
}

TEST_CASE("ir: no ir means passthrough")
{
    IrBlock ir;
    ir.prepare(48000.0, 256);
    REQUIRE_FALSE(ir.hasIr());
    auto in = noise(-20.0, 4800);
    auto out = run(ir, in);
    for (size_t i = 0; i < in.size(); ++i)
        REQUIRE(out[i] == in[i]);
}
