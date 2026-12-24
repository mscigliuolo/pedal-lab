#include <catch2/catch_test_macros.hpp>
#include "TestDir.h"
#include <atomic>
#include <thread>
#include <juce_core/juce_core.h>
#include "TestSignals.h"
#include "dsp/NamBlock.h"

using namespace testsig;

namespace
{
juce::File model(const char* name) { return juce::File(PEDALLAB_NAM_MODELS).getChildFile(name); }

juce::File corruptModel()
{
    auto d = testdir::root();
    d.createDirectory();
    auto f = d.getChildFile("troncato.nam");
    f.replaceWithText(model("wavenet.nam").loadFileAsString().substring(0, 200));
    return f;
}

std::vector<float> run(NamBlock& nam, std::vector<float> x)
{
    for (size_t off = 0; off < x.size(); off += 256)
        nam.process(x.data() + off, (int) std::min<size_t>(256, x.size() - off));
    return x;
}
} // namespace

TEST_CASE("nam: loads example wavenet model")
{
    NamBlock nam;
    nam.prepare(48000.0, 256);
    const auto r = nam.load(model("wavenet.nam"));
    INFO(r.message.toStdString());
    REQUIRE(r.ok);
    REQUIRE(nam.hasModel());
    auto out = run(nam, noise(-20.0, 4800));
    REQUIRE(allFinite(out.data(), (int) out.size()));
    REQUIRE(rmsDb(out, 0, (int) out.size()) > -200.0);
}

TEST_CASE("nam: corrupt file keeps previous model")
{
    const auto in = noise(-20.0, 4800);

    NamBlock reference;
    reference.prepare(48000.0, 256);
    REQUIRE(reference.load(model("wavenet.nam")).ok);
    const auto expected = run(reference, in);

    NamBlock nam;
    nam.prepare(48000.0, 256);
    REQUIRE(nam.load(model("wavenet.nam")).ok);
    const auto r = nam.load(corruptModel());
    REQUIRE_FALSE(r.ok);
    REQUIRE(r.message.contains("file .nam non valido"));
    REQUIRE(nam.hasModel());
    REQUIRE(run(nam, in) == expected);
}

TEST_CASE("nam: sample rate warning text")
{
    NamBlock nam;
    nam.prepare(44100.0, 256);
    REQUIRE(nam.load(model("wavenet.nam")).ok);
    REQUIRE(nam.modelSampleRate() == 48000.0);
    REQUIRE(nam.sampleRateWarning(44100.0).toStdString() == "Il modello è a 48000 Hz, la scheda a 44100 Hz: imposta la scheda a 48000 Hz");
    REQUIRE(nam.sampleRateWarning(48000.0).isEmpty());
}

TEST_CASE("nam: swap while processing")
{
    NamBlock nam;
    nam.prepare(48000.0, 256);
    REQUIRE(nam.load(model("wavenet.nam")).ok);

    std::atomic<bool> stop { false }, bad { false };
    std::thread audio([&] {
        auto buf = noise(-20.0, 256);
        while (! stop)
        {
            auto x = buf;
            nam.process(x.data(), 256);
            if (! allFinite(x.data(), 256)) bad = true;
        }
    });
    for (int i = 0; i < 20; ++i)
    {
        REQUIRE(nam.load(model(i % 2 ? "wavenet.nam" : "lstm.nam")).ok);
        nam.collectGarbage();
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
    stop = true;
    audio.join();
    nam.collectGarbage();
    REQUIRE_FALSE(bad);
}

TEST_CASE("nam: in/out gain")
{
    const auto in = noise(-30.0, 9600);
    NamBlock a, b;
    a.prepare(48000.0, 256);
    b.prepare(48000.0, 256);
    REQUIRE(a.load(model("wavenet.nam")).ok);
    REQUIRE(b.load(model("wavenet.nam")).ok);
    b.setOutputDb(6.0f);
    const auto ya = run(a, in), yb = run(b, in);
    const double diff = rmsDb(yb, 4800, 4800) - rmsDb(ya, 4800, 4800);
    REQUIRE(std::abs(diff - 6.0) < 0.1);
}

TEST_CASE("nam: file names outside the system code page")
{
    const auto dir = testdir::root().getChildFile(juce::String::fromUTF8("プリンス ñ è"));
    dir.createDirectory();
    const auto good = dir.getChildFile(juce::String::fromUTF8("アンプ.nam")), bad = dir.getChildFile(juce::String::fromUTF8("壊れた.nam"));
    REQUIRE(model("wavenet.nam").copyFileTo(good));
    bad.replaceWithText("{");
    NamBlock nam;
    nam.prepare(48000.0, 256);
    const auto r = nam.load(good);
    INFO(r.message.toStdString());
    REQUIRE(r.ok);
    REQUIRE_FALSE(nam.load(bad).ok);
    REQUIRE_FALSE(nam.load(dir.getChildFile("manca.nam")).ok);
    REQUIRE(nam.hasModel());
}
