#include <catch2/catch_test_macros.hpp>
#include <atomic>
#include <random>
#include <thread>
#include "TestDir.h"
#include "TestSignals.h"
#include "chain/ChainEdit.h"
#include "chain/ChainEngine.h"
#include "legacy/SignalChain.h"
#include "preset/Preset.h"

using namespace testsig;

namespace
{
using Signal = std::vector<float>;
struct Stereo { Signal L, R; };

juce::File model() { return juce::File(PEDALLAB_NAM_MODELS).getChildFile("wavenet.nam"); }

juce::File writeIr(const char* name = "cassa.wav", int length = 400)
{
    const auto f = testdir::root().getChildFile(name);
    juce::AudioBuffer<float> b(1, length);
    std::mt19937 rng(7);
    std::normal_distribution<float> d(0.0f, 0.3f);
    for (int i = 0; i < length; ++i) b.setSample(0, i, i == 0 ? 0.9f : d(rng) * std::exp(-(float) i / 60.0f));
    juce::WavAudioFormat wav;
    std::unique_ptr<juce::AudioFormatWriter> w(wav.createWriterFor(new juce::FileOutputStream(f), 48000.0, 1, 24, {}, 0));
    REQUIRE(w->writeFromAudioSampleBuffer(b, 0, length));
    return f;
}

struct Rig
{
    ChainEngine e;
    explicit Rig(const Chain& c, double rate = 48000.0, int block = 512)
    {
        apply(c);
        e.prepare(rate, block);
    }
    std::vector<ChainEngine::Issue> apply(const Chain& c)
    {
        e.beginEdit();
        e.setSlotValues(c);
        e.setGains(c.inGain, c.outGain);
        return e.setChain(c);
    }
    Stereo run(const Signal& in, const std::vector<int>& blocks = { 512 })
    {
        Stereo o { Signal(in.size()), Signal(in.size()) };
        size_t off = 0, k = 0;
        while (off < in.size())
        {
            const int n = (int) std::min<size_t>((size_t) blocks[k++ % blocks.size()], in.size() - off);
            e.process(in.data() + off, o.L.data() + off, o.R.data() + off, n);
            off += (size_t) n;
        }
        return o;
    }
};

float maxDiff(const Signal& a, const Signal& b)
{
    REQUIRE(a.size() == b.size());
    float d = 0;
    for (size_t i = 0; i < a.size(); ++i) d = std::max(d, std::abs(a[i] - b[i]));
    return d;
}

int add(Chain& c, const char* type, int row, int col)
{
    int slot = -1;
    REQUIRE(chainedit::add(c, type, row, col, &slot).isEmpty());
    return slot;
}

Chain grid()
{
    Chain c;
    c.grid = true;
    return c;
}

// Pedale finto con un ritardo dichiarato.
struct Late : BlockProcessor
{
    std::array<float, 32> buf {};
    size_t pos = 0;
    void prepare(double, int) override {}
    void reset() override { buf.fill(0.0f); }
    void setControl(int, float) noexcept override {}
    int latencySamples() const override { return (int) buf.size(); }
    bool process(float* L, float*, bool, int n) noexcept override
    {
        for (int i = 0; i < n; ++i)
        {
            std::swap(L[i], buf[pos]);
            pos = (pos + 1) % buf.size();
        }
        return false;
    }
};
} // namespace

TEST_CASE("engine: v1 presets sound the same as the old chain")
{
    const auto ir = writeIr();
    Preset p;
    p.namPath = model().getFullPathName();
    p.irPath = ir.getFullPathName();
    p.params = { { "in_gain", 3.5f }, { "gate_thresh", -45.0f }, { "nam_in", 2.0f }, { "nam_out", -3.0f }, { "ir_mix", 70.0f },
                 { "ir_lowcut", 110.0f }, { "ir_highcut", 6000.0f }, { "eq_on", 1.0f }, { "eq_b100", -4.0f }, { "eq_b800", 3.3f },
                 { "eq_level", 1.5f }, { "dly_on", 1.0f }, { "dly_time", 200.0f }, { "dly_feedback", 45.0f }, { "dly_mix", 35.0f },
                 { "rvb_on", 1.0f }, { "rvb_decay", 3.0f }, { "rvb_mix", 30.0f }, { "out_gain", -6.0f } };

    // Gli stessi valori normalizzati che arrivano dal plugin.
    auto params = ChainParams::defaults();
    for (const auto& [id, v] : p.params) params.set(id, v);
    SignalChain old;
    old.setParams(params);
    old.ir().load(ir);
    old.prepare(48000.0, 512);
    REQUIRE(old.nam().load(model()).ok);

    auto in = noise(-25.0, 48000);
    std::fill(in.begin() + 20000, in.begin() + 30000, 0.0f); // il gate chiude
    Stereo before { Signal(in.size()), Signal(in.size()) };
    for (size_t off = 0; off < in.size(); off += 512)
        old.process(in.data() + off, before.L.data() + off, before.R.data() + off, (int) std::min<size_t>(512, in.size() - off));
    REQUIRE(rmsDb(before.L.data(), 20000) > -60.0);

    auto c = chainFromLegacy(p);
    Rig now(c);
    REQUIRE(now.e.info(1).loaded);
    REQUIRE(now.e.info(2).length == 400);
    const auto after = now.run(in);
    REQUIRE(maxDiff(before.L, after.L) < 2e-5f);
    REQUIRE(maxDiff(before.R, after.R) < 2e-5f);

    c.grid = true; // la stessa catena vista come Griglia
    Rig asGrid(c);
    const auto g = asGrid.run(in);
    REQUIRE(maxDiff(after.L, g.L) == 0.0f);
    REQUIRE(maxDiff(after.R, g.R) == 0.0f);
}

TEST_CASE("engine: empty and switched off chains are transparent")
{
    const auto in = noise(-20.0, 4800);
    Chain c;
    Rig empty(c);
    REQUIRE(maxDiff(empty.run(in).L, in) == 0.0f);
    for (const char* type : { "gate", "nam", "ir", "eq", "dly", "rvb", "comp", "wah", "harm", "chorus", "trem", "vol" }) add(c, type, 0, 99);
    for (auto& b : c.blocks) b.on = false;
    Rig off(c);
    const auto o = off.run(in);
    REQUIRE(maxDiff(o.L, in) == 0.0f);
    REQUIRE(maxDiff(o.R, in) == 0.0f);
}

TEST_CASE("engine: two equal paths at -6 dB equal one path")
{
    const auto in = noise(-20.0, 9600);
    auto one = grid();
    const int a = add(one, "eq", 0, 2);
    one.find(a)->values[2] = 6.0f;
    auto two = one;
    int b = -1;
    REQUIRE(chainedit::duplicate(two, a, &b).isEmpty());
    REQUIRE(chainedit::move(two, b, 1, 2).isEmpty());
    two.links = { { kIn, a, 0 }, { kIn, b, 0 }, { a, kOut, -6.0206f }, { b, kOut, -6.0206f } };
    Rig x(one), y(two);
    REQUIRE(maxDiff(x.run(in).L, y.run(in).L) < 1e-5f);

    chainedit::setLinkGain(two, b, kOut, -60.0f); // minimo = muto
    chainedit::setLinkGain(two, a, kOut, 0.0f);
    y.e.setLinkGain(b, kOut, -60.0f);
    y.e.setLinkGain(a, kOut, 0.0f);
    y.run(in);
    x.run(in);
    REQUIRE(maxDiff(x.run(in).L, y.run(in).L) < 1e-5f);
}

TEST_CASE("engine: parallel paths are aligned to the sample")
{
    auto c = grid();
    const int late = add(c, "gate", 0, 2), eq = add(c, "eq", 1, 2);
    c.links = { { kIn, late, 0 }, { late, kOut, 0 }, { kIn, eq, 0 }, { eq, kOut, 0 } };
    ChainEngine e;
    e.factory = [](const juce::String& t) { return t == "gate" ? std::make_shared<Late>() : makeBlockProcessor(t); };
    e.setSlotValues(c);
    e.setChain(c);
    e.prepare(48000.0, 64);
    REQUIRE(e.latencySamples() == 32);
    Signal in(256, 0.0f), L(256), R(256);
    in[10] = 1.0f;
    for (int off = 0; off < 256; off += 64) e.process(in.data() + off, L.data() + off, R.data() + off, 64);
    for (int i = 0; i < 256; ++i)
    {
        REQUIRE(L[(size_t) i] == (i == 42 ? 2.0f : 0.0f));
        REQUIRE(R[(size_t) i] == L[(size_t) i]);
    }
}

TEST_CASE("engine: no path to the output is silence")
{
    auto c = grid();
    add(c, "dly", 0, 1);
    c.links = { { kIn, c.blocks[0].slot, 0 } };
    Rig r(c);
    const auto o = r.run(noise(-10.0, 4800));
    REQUIRE(maxDiff(o.L, Signal(4800, 0.0f)) == 0.0f);
    REQUIRE(maxDiff(o.R, Signal(4800, 0.0f)) == 0.0f);
}

TEST_CASE("engine: stereo survives EQ, IR, gate and delay; NAM sums it to mono")
{
    const auto in = noise(-20.0, 24000);
    for (const char* type : { "eq", "ir", "gate", "dly", "nam" })
    {
        INFO(type);
        Chain c;
        add(c, "rvb", 0, 0);
        const int s = add(c, type, 0, 1);
        if (juce::String(type) == "ir") c.find(s)->file = writeIr().getFullPathName();
        if (juce::String(type) == "nam") c.find(s)->file = model().getFullPathName();
        Rig r(c);
        const auto o = r.run(in);
        REQUIRE((maxDiff(o.L, o.R) > 1e-3f) == (juce::String(type) != "nam"));
    }
}

TEST_CASE("engine: a delay keeps its tail when the chain changes around it")
{
    Chain c;
    const int d = add(c, "dly", 0, 0);
    c.find(d)->values = { 500.0f, 0.0f, 100.0f };
    Rig r(c);
    Signal pulse(12000, 0.0f);
    pulse[100] = 1.0f;
    r.run(pulse);
    add(c, "eq", 0, 0); // il delay passa in seconda posizione
    add(c, "rvb", 0, 2);
    c.blocks.back().on = false;
    r.apply(c);
    const auto o = r.run(Signal(24000, 0.0f));
    // L'eco cade a 100 + 24000 campioni dall'inizio.
    REQUIRE(std::abs(o.L[24100 - 12000]) > 0.9f);
}

TEST_CASE("engine: changing the chain while playing gives no clicks")
{
    const auto file = writeIr();
    const auto in = sine(110.0, -15.0, 48000.0, 512 * 1200);
    Chain c;
    add(c, "eq", 0, 0);
    Rig r(c);
    // Il massimo salto fra due campioni del solo segnale, con margine per i guadagni usati qui sotto.
    float natural = 0;
    for (size_t i = 1; i < 2000; ++i) natural = std::max(natural, std::abs(in[i] - in[i - 1]));

    std::mt19937 rng(3);
    float last = 0.0f, worst = 0.0f;
    Signal L(512), R(512);
    int changes = 0;
    for (size_t off = 0; off < in.size(); off += 512)
    {
        if (off / 512 % 6 == 5) // un cambio ogni 64 ms
        {
            const int pick = (int) (rng() % 4);
            if (pick == 0 && c.blocks.size() < 6) add(c, rng() % 2 ? "eq" : "dly", 0, (int) (rng() % 4));
            else if (pick == 1 && c.blocks.size() > 1) chainedit::remove(c, c.blocks[rng() % c.blocks.size()].slot);
            else if (pick == 2) chainedit::move(c, c.blocks[0].slot, 0, (int) (rng() % c.blocks.size()));
            else c.blocks[0].on = !c.blocks[0].on;
            for (auto& b : c.blocks)
                if (b.type == "dly") b.values = { 100.0f, 0.0f, 50.0f };
            r.apply(c);
            ++changes;
        }
        r.e.process(in.data() + off, L.data(), R.data(), 512);
        REQUIRE(allFinite(L.data(), 512));
        for (float x : L)
        {
            worst = std::max(worst, std::abs(x - last));
            last = x;
        }
    }
    REQUIRE(changes == 200);
    INFO("salto naturale " << natural << ", peggiore " << worst);
    REQUIRE(worst < natural * 3.0f);
}

TEST_CASE("engine: the last of many quick changes wins, with or without audio")
{
    Chain c;
    const int s = add(c, "eq", 0, 0);
    Rig r(c);
    for (int i = 1; i <= 50; ++i)
    {
        c.find(s)->values[5] = (float) (i % 12);
        c.find(s)->uid = newUid(); // come aprire un altro preset
        r.apply(c);
        if (i % 3 == 0) r.run(Signal(64, 0.1f), { 64 });
    }
    r.run(Signal(4800, 0.0f));
    const auto o = r.run(Signal(4800, 0.1f));
    REQUIRE(std::abs(o.L[4799] - 0.1f * dbToGain(2.0)) < 1e-5f);
}

TEST_CASE("engine: values set for the next chain do not touch the one still playing")
{
    Chain c;
    add(c, "eq", 0, 0);
    Rig r(c);
    r.run(Signal(512, 0.1f));
    auto next = c;
    next.blocks[0].uid = newUid();
    next.blocks[0].values[5] = 12.0f;
    r.e.beginEdit();
    r.e.setSlotValues(next); // il grafo nuovo non è ancora pronto
    const auto o = r.run(Signal(512, 0.1f));
    REQUIRE(maxDiff(o.L, Signal(512, 0.1f)) == 0.0f);
}

TEST_CASE("engine: missing and broken files let the signal through and are reported")
{
    const auto bad = testdir::root().getChildFile("rotto.nam");
    bad.replaceWithText("{");
    Chain c;
    add(c, "nam", 0, 0);
    add(c, "ir", 0, 1);
    c.blocks[0].file = bad.getFullPathName();
    c.blocks[1].file = "Z:/disco staccato/cassa.wav";
    Rig r({});
    const auto issues = r.apply(c);
    REQUIRE(issues.size() == 2);
    REQUIRE_FALSE(issues[0].missing);
    REQUIRE(issues[0].message.contains("rotto.nam"));
    REQUIRE(issues[1].missing);
    REQUIRE(issues[1].message == "cassa.wav");
    r.run(Signal(4800, 0.0f));
    const auto in = noise(-20.0, 4800);
    REQUIRE(maxDiff(r.run(in).L, in) == 0.0f);

    // Un file sbagliato caricato a mano lascia il suono di prima.
    REQUIRE(r.e.loadInto(c.blocks[1].slot, writeIr()).ok);
    REQUIRE_FALSE(r.e.loadInto(c.blocks[1].slot, bad).ok);
    REQUIRE(r.e.info(c.blocks[1].slot).loaded);
}

TEST_CASE("engine: random grids stay finite at any block size and rate")
{
    std::mt19937 rng(99);
    const auto in = noise(0.0, 4096);
    for (int t = 0; t < 60; ++t)
    {
        auto c = grid();
        for (int i = 0; i < 14; ++i) chainedit::add(c, blockTypes()[rng() % blockTypes().size()].key, (int) (rng() % kRows), (int) (rng() % kCols));
        c.links.clear();
        for (int i = 0; i < 40; ++i)
        {
            const int from = (int) (rng() % (c.blocks.size() + 1)) - 1, to = (int) (rng() % (c.blocks.size() + 1)) - 1;
            chainedit::connect(c, from < 0 ? kIn : c.blocks[(size_t) from].slot, to < 0 ? kOut : c.blocks[(size_t) to].slot);
        }
        for (auto& b : c.blocks)
            for (size_t i = 0; i < b.spec().controls.size(); ++i)
                b.values[i] = b.spec().controls[i].min + (float) (rng() % 1001) / 1000.0f * (b.spec().controls[i].max - b.spec().controls[i].min);
        const double rates[] = { 44100.0, 48000.0, 96000.0 };
        Rig r(c, rates[t % 3], 512);
        const auto o = r.run(in, { 1, 37, 512, 1300 }); // anche più grande del massimo annunciato
        REQUIRE(allFinite(o.L.data(), (int) o.L.size()));
        REQUIRE(allFinite(o.R.data(), (int) o.R.size()));
    }
}

TEST_CASE("engine: result does not depend on block size, delay time is right at any rate")
{
    Chain c;
    for (const char* t : { "gate", "eq", "dly", "rvb" }) add(c, t, 0, 99);
    c.blocks[1].values[2] = 6.0f;
    const auto in = noise(-20.0, 48000);
    Rig a(c), b(c);
    const auto x = a.run(in), y = b.run(in, { 1, 37, 512 });
    REQUIRE(maxDiff(x.L, y.L) < 1e-5f);
    REQUIRE(maxDiff(x.R, y.R) < 1e-5f);

    for (double rate : { 44100.0, 48000.0, 96000.0 })
    {
        Chain d;
        add(d, "dly", 0, 0);
        d.blocks[0].values = { 380.0f, 0.0f, 100.0f };
        Rig r(d, rate);
        Signal pulse((size_t) (rate / 2), 0.0f);
        pulse[0] = 1.0f;
        const auto o = r.run(pulse);
        const auto peak = std::max_element(o.L.begin() + 1, o.L.end()) - o.L.begin();
        REQUIRE(std::abs((int) peak - (int) std::lround(0.38 * rate)) <= 1);
    }
}

TEST_CASE("engine: audio and edits on two threads at once")
{
    const auto ir = writeIr("contemporanei.wav");
    Chain c;
    add(c, "nam", 0, 0);
    add(c, "ir", 0, 1);
    add(c, "dly", 0, 2);
    c.blocks[0].file = model().getFullPathName();
    c.blocks[1].file = ir.getFullPathName();
    Rig r(c);
    std::atomic<bool> stop { false }, finite { true };
    std::atomic<int> blocks { 0 };
    std::thread audio([&] {
        const auto in = noise(-20.0, 128);
        Signal L(128), R(128);
        while (!stop.load())
        {
            r.e.process(in.data(), L.data(), R.data(), 128);
            if (!allFinite(L.data(), 128) || !allFinite(R.data(), 128)) finite = false;
            ++blocks;
        }
    });
    std::mt19937 rng(5);
    for (int i = 0; i < 300; ++i)
    {
        switch (rng() % 6)
        {
            case 0: chainedit::add(c, blockTypes()[rng() % blockTypes().size()].key, 0, (int) (rng() % 6)); break;
            case 1: if (c.blocks.size() > 2) chainedit::remove(c, c.blocks[rng() % c.blocks.size()].slot); break;
            case 2: chainedit::move(c, c.blocks[0].slot, 0, (int) (rng() % c.blocks.size())); break;
            case 3: for (auto& b : c.blocks) b.uid = newUid(); break; // altro preset
            case 4: for (auto& b : c.blocks) if (b.type == "ir") { b.file = ir.getFullPathName(); r.e.loadInto(b.slot, ir); } break;
            default: c.blocks[rng() % c.blocks.size()].on ^= true;
        }
        r.e.beginEdit();
        r.e.setSlotValues(c);
        r.e.setChain(c);
        std::this_thread::sleep_for(std::chrono::milliseconds(rng() % 4));
    }
    stop = true;
    audio.join();
    REQUIRE(finite.load());
    REQUIRE(blocks.load() > 300);
}

TEST_CASE("engine: a pedal with latency stays aligned when it is off")
{
    // Distorsore spento su un percorso, niente sull'altro: la somma deve essere il suono intero, solo in ritardo.
    auto c = grid();
    const int d = add(c, "dist", 0, 0), v = add(c, "vol", 1, 0);
    c.links = { { kIn, d, 0 }, { kIn, v, 0 }, { d, kOut, -6.0206f }, { v, kOut, -6.0206f } };
    c.find(d)->on = false;
    Rig r(c);
    const int late = r.e.latencySamples();
    REQUIRE(late > 0);
    REQUIRE(late < 48);
    const auto in = noise(-20.0, 9600);
    const auto out = r.run(in).L;
    float diff = 0;
    for (size_t i = (size_t) late + 4800; i < in.size(); ++i) diff = std::max(diff, std::abs(out[i] - in[i - (size_t) late]));
    REQUIRE(diff < 1e-5f);
}
