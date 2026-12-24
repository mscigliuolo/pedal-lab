#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <complex>
#include "TestSignals.h"
#include "chain/BlockProcessor.h"
#include "chain/ChainModel.h"

using namespace testsig;
using Catch::Matchers::WithinAbs;
using Signal = std::vector<float>;

namespace
{
// I pedali costruiti da noi (gli altri hanno i loro test).
std::vector<const BlockTypeSpec*> newPedals()
{
    std::vector<const BlockTypeSpec*> out;
    for (const auto& t : blockTypes())
        if (t.legacyOn == nullptr) out.push_back(&t);
    return out;
}

struct Pedal
{
    std::shared_ptr<BlockProcessor> p;
    const BlockTypeSpec& spec;
    double rate;
    Signal R;
    explicit Pedal(const char* type, std::initializer_list<std::pair<const char*, float>> values = {}, double sr = 48000.0)
        : p(makeBlockProcessor(type)), spec(*findBlockType(type)), rate(sr)
    {
        p->prepare(sr, 512);
        for (size_t i = 0; i < spec.controls.size(); ++i) p->setControl((int) i, spec.controls[i].def);
        for (const auto& [id, v] : values) set(id, v);
        p->reset();
    }
    void set(const char* id, float v)
    {
        for (size_t i = 0; i < spec.controls.size(); ++i)
            if (juce::String(spec.controls[i].id) == id) return p->setControl((int) i, v);
        FAIL("controllo sconosciuto " << id);
    }
    Signal run(Signal x, bool stereo = false)
    {
        R = x;
        bool st = false;
        for (size_t off = 0; off < x.size(); off += 512)
            st = p->process(x.data() + off, R.data() + off, stereo, (int) std::min<size_t>(512, x.size() - off));
        if (!st) R = x;
        return x;
    }
};

// Ampiezza di una frequenza, in dB (0 = seno di ampiezza 1).
double tone(const Signal& x, double hz, int start, double rate = 48000.0)
{
    std::complex<double> acc = 0.0;
    double sum = 0.0;
    const int n = (int) x.size() - start;
    for (int i = 0; i < n; ++i)
    {
        const double w = 0.5 - 0.5 * std::cos(2 * pi * i / n);
        acc += w * x[(size_t) (start + i)] * std::polar(1.0, -2 * pi * hz * i / rate);
        sum += w;
    }
    return 20 * std::log10(2 * std::abs(acc) / sum + 1e-12);
}
double gainAt(const char* type, double hz, std::initializer_list<std::pair<const char*, float>> v = {}, double db = -30)
{
    const auto in = sine(hz, db, 48000, 24000);
    return tone(Pedal(type, v).run(in), hz, 12000) - tone(in, hz, 12000);
}
} // namespace

TEST_CASE("pedals: default settings keep the volume close to the input")
{
    const auto in = noise(-18.0, 48000);
    for (const auto* t : newPedals())
    {
        const juce::String key(t->key);
        const auto check = [&](Pedal& p, const char* name, double wide) {
            const double db = rmsDb(p.run(in), 9600, 38400) + 18.0;
            INFO(t->key << " " << name << ": " << db << " dB");
            CHECK(std::abs(db) < wide);
        };
        if (key == "boost") continue; // alza apposta
        if (key == "amp" || key == "cab")
            for (int m = 0; m < (int) t->controls[0].options.size(); ++m)
            {
                Pedal p(t->key, { { "model", (float) m } });
                check(p, t->controls[0].options[(size_t) m], key == "amp" ? 3.0 : 6.0); // la cassa toglie gli acuti del rumore
            }
        else { Pedal p(t->key); check(p, "", 4.0); }
    }
}

TEST_CASE("pedals: extreme settings, rates and block sizes stay finite and bounded")
{
    const auto loud = noise(-3.0, 24000);
    for (const auto* t : newPedals())
        for (double rate : { 44100.0, 96000.0, 192000.0 })
            for (int corner = 0; corner < 3; ++corner)
            {
                Pedal p(t->key, {}, rate);
                for (size_t i = 0; i < t->controls.size(); ++i)
                    p.p->setControl((int) i, corner == 0 ? t->controls[i].min : corner == 1 || i % 2 ? t->controls[i].max : t->controls[i].min);
                auto x = loud, r = loud;
                const int sizes[] = { 1, 37, 512, 64 };
                for (size_t off = 0, k = 0; off < x.size(); ++k)
                {
                    const int n = (int) std::min<size_t>((size_t) sizes[k % 4], x.size() - off);
                    p.p->process(x.data() + off, r.data() + off, k % 200 < 100, n);
                    off += (size_t) n;
                }
                INFO(t->key << " " << rate << " " << corner);
                CHECK(allFinite(x.data(), (int) x.size()));
                CHECK(allFinite(r.data(), (int) r.size()));
                CHECK(rmsDb(x, 0, (int) x.size()) < 24.0);
            }
}

TEST_CASE("pedals: silence in, silence out")
{
    for (const auto* t : newPedals())
    {
        Pedal p(t->key);
        p.run(noise(-12.0, 4800));
        const auto out = p.run(Signal(96000, 0.0f));
        INFO(t->key);
        CHECK(rmsDb(out, 72000, 24000) < -100.0);
    }
}

TEST_CASE("pedals: turning the knobs while playing does not click")
{
    // Un salto di manopola non deve creare energia oltre a quella che c'è a manopole ferme.
    const auto in = sine(110.0, -24.0, 48000, 48000);
    auto roughness = [](const Signal& x) { // quanto si muove il segnale sopra i 10 kHz circa, picco
        float d = 0;
        for (size_t i = 9600 + 4; i < x.size(); ++i) d = std::max(d, std::abs(x[i] - 4 * x[i - 1] + 6 * x[i - 2] - 4 * x[i - 3] + x[i - 4]));
        return d;
    };
    for (const char* type : { "comp", "sust", "wah", "boost", "vol", "cab", "chorus", "phaser", "flanger", "trem", "harm", "oct" })
    {
        Pedal p(type);
        const auto& cs = p.spec.controls;
        Signal out;
        for (int i = 0; i < 48000; i += 480)
        {
            if (i >= 9600 && i % 4800 == 0)
                for (size_t c = 0; c < cs.size(); ++c)
                    if (juce::String(cs[c].id) != "shift") p.p->setControl((int) c, (i / 4800) % 2 ? cs[c].min + 0.75f * (cs[c].max - cs[c].min) : cs[c].def);
            Signal L(in.begin() + i, in.begin() + i + 480), R = L;
            p.p->process(L.data(), R.data(), false, 480);
            out.insert(out.end(), L.begin(), L.end());
        }
        INFO(type << " " << roughness(out));
        CHECK(roughness(out) < 0.05f); // un vero scatto del 10% darebbe 0,6
    }
}

TEST_CASE("compressor: reduces what goes over the threshold")
{
    // Quanto cambia l'uscita se l'ingresso sale di 12 dB, sopra e sotto la soglia di −30 dB.
    auto growth = [](float ratio, double db) {
        auto gain = [&](double x) { return gainAt("comp", 1000, { { "thresh", -30 }, { "ratio", ratio } }, x); };
        return 12.0 + gain(db + 12) - gain(db);
    };
    CHECK_THAT(growth(4, -25), WithinAbs(3.0, 0.5));
    CHECK_THAT(growth(1, -25), WithinAbs(12.0, 0.1));
    CHECK_THAT(growth(4, -60), WithinAbs(12.0, 0.1));
}

TEST_CASE("sustainer: brings quiet notes up")
{
    const double quiet = gainAt("sust", 220, { { "sustain", 80 } }, -45), loud = gainAt("sust", 220, { { "sustain", 80 } }, -12);
    CHECK(quiet - loud > 20.0);
}

TEST_CASE("drives: harmonics grow with gain, aliases stay low")
{
    auto harmonics = [](const char* type, const char* knob, float v) {
        const auto o = Pedal(type, { { knob, v } }).run(sine(400, -24, 48000, 48000));
        return tone(o, 1200, 9600) - tone(o, 400, 9600);
    };
    for (auto [type, knob] : { std::pair { "od", "gain" }, { "dist", "gain" }, { "fuzz", "fuzz" } })
    {
        INFO(type);
        CHECK(harmonics(type, knob, 90) > -25.0);
        CHECK(harmonics(type, knob, 0) < harmonics(type, knob, 90));
        // 5 kHz: senza sovracampionamento la settima armonica (35 kHz) tornerebbe a 13 kHz, solo 17 dB sotto.
        // A 8 volte ci torna solo la 79ª, che in un'onda quadra è 38 dB sotto.
        const auto o = Pedal(type, { { knob, 60 }, { "tone", 100 } }).run(sine(5000, -18, 48000, 48000));
        CHECK(tone(o, 13000, 9600) < tone(o, 5000, 9600) - 35.0);
    }
}

TEST_CASE("amp: models go from clean to high gain, tone knobs work")
{
    auto dirt = [](float model) {
        const auto o = Pedal("amp", { { "model", model } }).run(sine(300, -24, 48000, 48000));
        double h = -200;
        for (int k = 2; k < 8; ++k) h = std::max(h, tone(o, 300.0 * k, 9600));
        return h - tone(o, 300, 9600);
    };
    CHECK(dirt(0) < -20.0);
    CHECK(dirt(1) > dirt(0) + 6.0);
    CHECK(dirt(3) > dirt(0) + 10.0);
    for (auto [knob, hz] : { std::pair { "bass", 80.0 }, { "mid", 600.0 }, { "treble", 5000.0 }, { "presence", 8000.0 } })
    {
        INFO(knob);
        CHECK(gainAt("amp", hz, { { "gain", 0 }, { knob, 100 } }, -45) - gainAt("amp", hz, { { "gain", 0 }, { knob, 0 } }, -45) > 8.0);
    }
    CHECK(gainAt("amp", 300, { { "master", 0 } }) < -80.0);
}

TEST_CASE("cab: rolls off like a guitar speaker")
{
    for (float m : { 0.0f, 1.0f, 2.0f })
    {
        const double mid = gainAt("cab", 1000, { { "model", m } });
        CHECK(gainAt("cab", 10000, { { "model", m } }) < mid - 20.0);
        CHECK(gainAt("cab", 30, { { "model", m } }) < mid - 10.0);
    }
}

TEST_CASE("wah: the peak follows the position, and the hand when automatic")
{
    auto closed = [](double hz) { return gainAt("wah", hz, { { "pos", 0 }, { "auto", 0 } }); };
    auto open = [](double hz) { return gainAt("wah", hz, { { "pos", 100 }, { "auto", 0 } }); };
    CHECK(closed(350) > closed(2300) + 10.0);
    CHECK(open(2300) > open(350) + 10.0);
    auto automatic = [](double db) { return gainAt("wah", 2000, { { "pos", 50 }, { "auto", 100 } }, db); };
    CHECK(automatic(-10) > automatic(-45) + 6.0);
}

TEST_CASE("chorus: widens a mono guitar")
{
    Pedal p("chorus");
    const auto L = p.run(sine(440, -18, 48000, 48000));
    double diff = 0;
    for (size_t i = 24000; i < L.size(); ++i) diff = std::max(diff, (double) std::abs(L[i] - p.R[i]));
    CHECK(diff > 0.02);
}

TEST_CASE("phaser and flanger: the notches move")
{
    for (const char* type : { "phaser", "flanger" })
    {
        const auto out = Pedal(type, { { "rate", 1.0f }, { "depth", 100 } }).run(noise(-18, 96000));
        const auto in = noise(-18, 96000);
        // In una banda stretta il volume sale e scende nel tempo molto più che all'ingresso.
        auto swing = [](const Signal& x) {
            double lo = 1e9, hi = -1e9;
            for (int s = 24000; s + 4800 <= 96000; s += 4800)
            {
                double p = 0;
                const Signal part(x.begin() + s, x.begin() + s + 4800);
                for (double f = 600; f < 800; f += 10) p += std::pow(10.0, tone(part, f, 0) / 10);
                lo = std::min(lo, p); hi = std::max(hi, p);
            }
            return 10 * std::log10(hi / lo);
        };
        INFO(type << " " << swing(out) << " / " << swing(in));
        CHECK(swing(out) > swing(in) + 2.0);
    }
}

TEST_CASE("tremolo: moves the volume by the chosen depth")
{
    const auto out = Pedal("trem", { { "rate", 4 }, { "depth", 50 } }).run(Signal(48000, 0.5f));
    const auto [lo, hi] = std::minmax_element(out.begin() + 4800, out.end());
    CHECK_THAT(*hi, WithinAbs(0.5, 0.001));
    CHECK_THAT(*lo, WithinAbs(0.25, 0.001));
}

TEST_CASE("pitch: notes land on the chosen interval")
{
    for (double hz : { 82.4, 220.0, 659.3 })
        for (float st : { -24.0f, -12.0f, -5.0f, 3.0f, 7.0f, 12.0f, 24.0f })
        {
            const auto out = Pedal("harm", { { "shift", st }, { "mix", 100 } }).run(sine(hz, -18, 48000, 96000));
            const double want = hz * std::pow(2.0, st / 12.0);
            INFO(hz << " Hz, " << st << " semitoni");
            CHECK(tone(out, want, 24000) > -19.0);                            // la nota giusta, quasi a volume pieno (−15 dB)
            CHECK(tone(out, hz, 24000) < tone(out, want, 24000) - 25.0);      // e niente nota originale
            CHECK_THAT(rmsDb(out, 24000, 72000), WithinAbs(-18.0, 2.0));      // senza buchi di volume
        }
}

TEST_CASE("pitch: a chord keeps its notes")
{
    Signal in(96000, 0.0f);
    for (double hz : { 110.0, 164.8, 220.0, 277.2 })
    {
        const auto s = sine(hz, -30, 48000, 96000);
        for (size_t i = 0; i < in.size(); ++i) in[i] += s[i];
    }
    const auto out = Pedal("harm", { { "shift", 12 }, { "mix", 100 } }).run(in);
    for (double hz : { 220.0, 329.6, 440.0, 554.4 })
    {
        INFO(hz);
        // I salti cambiano la fase delle note, quindi si misura l'energia a pezzi di 100 ms.
        double p = 0;
        for (int s = 24000; s + 4800 <= 96000; s += 4800) p += std::pow(10.0, tone(Signal(out.begin() + s, out.begin() + s + 4800), hz, 0) / 10) / 15;
        CHECK(10 * std::log10(p) > -36.0); // ogni nota perde meno di 9 dB (parte da −27)
    }
}

TEST_CASE("octaver and whammy")
{
    const auto in = sine(220, -18, 48000, 96000);
    const auto o = Pedal("oct", { { "sub", 100 }, { "up", 100 }, { "dry", 0 } }).run(in);
    CHECK(tone(o, 110, 24000) > -19.0);
    CHECK(tone(o, 440, 24000) > -19.0);
    CHECK(tone(o, 220, 24000) < -40.0);
    Pedal w("whammy");
    CHECK(rmsDb(w.run(in), 0, 96000) > -18.1);
    w.set("pos", 100);
    CHECK(tone(w.run(in), 440, 24000) > -19.0);
    w.set("pos", 0); // tornato a riposo il suono è identico all'ingresso, senza ritardo
    w.run(in);
    const auto back = w.run(in);
    float d = 0;
    for (size_t i = 0; i < in.size(); ++i) d = std::max(d, std::abs(back[i] - in[i]));
    CHECK(d < 1e-4f);
}
