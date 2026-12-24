#include "FxBlock.h"

namespace
{
// Curve di saturazione: dolce, dura, e la dura senza pow (chiamata milioni di volte al secondo).
inline float soft(float x) noexcept { return std::tanh(x); }
inline float hard(float x) noexcept { const float q = x * x; return x / std::sqrt(std::sqrt(1.0f + q * q)); }

// Lavora a 4 o 8 volte la frequenza: le armoniche nuove sopra la banda udibile si tolgono invece di tornare come rumore.
struct Oversampler
{
    size_t factor = 4;
    juce::dsp::Oversampling<float> os;
    explicit Oversampler(int doublings = 2) : factor((size_t) 1 << doublings), os(1, (size_t) doublings, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, true) {}
    void init() { os.initProcessing((size_t) FxBlock::kChunk); }
    void clear() noexcept { os.reset(); }
    int latency() const { return (int) std::lround(os.getLatencyInSamples()); }
    template <typename F>
    void run(float* x, int n, F&& f) noexcept
    {
        juce::dsp::AudioBlock<float> block(&x, 1, (size_t) n);
        auto up = os.processSamplesUp(block);
        auto* d = up.getChannelPointer(0);
        for (int i = 0; i < (int) factor * n; ++i) d[i] = f(d[i]);
        os.processSamplesDown(block);
    }
};

enum class DriveKind { overdrive, distortion, fuzz };

struct Drive : FxBlock // gain, tono, livello
{
    struct Channel
    {
        Oversampler os { 3 }; // le curve dure creano armoniche altissime: 8 volte
        OnePole pre, tone, tone2;
        Biquad dc;
    };
    DriveKind kind;
    std::array<Channel, 2> ch;
    Ramp level;
    float g = 1.0f, t = 0.5f;

    explicit Drive(DriveKind k) : kind(k) {}
    int latencySamples() const override { return ch[0].os.latency(); }
    void init() override { for (auto& c : ch) c.os.init(); }
    float out() const noexcept
    {
        // Compensa il volume che cresce con il gain, misurato con una chitarra media.
        const float k = kind == DriveKind::overdrive ? 0.98f - 0.0034f * cur[0] : kind == DriveKind::distortion ? 0.92f - 0.0020f * cur[0] : 0.46f;
        return k * knobLevel(cur[2]);
    }
    void clear() noexcept override
    {
        for (auto& c : ch) { c.os.clear(); c.pre.z = c.tone.z = c.tone2.z = 0.0f; c.dc.clear(); }
        level.last = out();
    }
    void update() noexcept override
    {
        const float x = cur[0] / 100.0f;
        t = cur[1] / 100.0f;
        for (auto& c : ch)
        {
            c.dc.set(Biquad::Make::makeHighPass(sr, 25.0f));
            if (kind == DriveKind::overdrive) { c.pre.set(600.0, sr * 8); c.tone.set(expo(900.0f, 9000.0f, t), sr); }
            if (kind == DriveKind::distortion) { c.pre.set(110.0, sr * 8); c.tone.set(expo(700.0f, 9000.0f, t), sr); c.tone2.set(9000.0, sr); }
            if (kind == DriveKind::fuzz) { c.pre.set(55.0, sr * 8); c.tone.set(450.0, sr); c.tone2.set(1100.0, sr); }
        }
        g = dbToLin(kind == DriveKind::overdrive ? 6.0f + 36.0f * x : kind == DriveKind::distortion ? 14.0f + 42.0f * x : 22.0f + 42.0f * x);
    }
    void channel(Channel& c, float* x, int n) noexcept
    {
        // Uscita della curva a riposo: tolta, così col silenzio esce silenzio.
        const float rest = kind == DriveKind::overdrive ? soft(0.15f) : 0.40f * hard(3.0f * hard(0.35f) - 0.6f);
        switch (kind)
        {
            case DriveKind::overdrive: // si satura solo la parte sopra i bassi, sommata al suono pulito
                c.os.run(x, n, [&](float v) { return v + 0.30f * (soft(g * c.pre.high(v) + 0.15f) - rest); });
                for (int i = 0; i < n; ++i) x[i] = c.tone.low(c.dc(x[i]));
                break;
            case DriveKind::distortion:
                c.os.run(x, n, [&](float v) { return 0.45f * hard(g * c.pre.high(v)); });
                for (int i = 0; i < n; ++i) x[i] = c.tone2.low(c.tone.low(c.dc(x[i])));
                break;
            case DriveKind::fuzz: // due stadi, il primo asimmetrico
                c.os.run(x, n, [&](float v) { const float a = hard(g * c.pre.high(v) + 0.35f); return 0.40f * hard(3.0f * (a > 0.0f ? a : 0.7f * a) - 0.6f) - rest; });
                for (int i = 0; i < n; ++i) { const float v = c.dc(x[i]); x[i] = 1.6f * ((1.0f - t) * c.tone.low(v) + t * c.tone2.high(v)); }
                break;
        }
    }
    bool run(float* L, float* R, bool stereo, int n) noexcept override
    {
        channel(ch[0], L, n);
        if (stereo) channel(ch[1], R, n);
        level.apply(L, stereo ? R : nullptr, n, out());
        return stereo;
    }
};

struct AmpModel
{
    float minDb, maxDb; // guadagno totale degli stadi con Gain a 0 e a 100
    int stages;
    float lowCut, midDb, out; // bassi tolti prima di distorcere, medi di base, volume di compensazione
};
const std::array<AmpModel, 4> kAmps { {
    { -4.0f, 20.0f, 1, 60.0f, -4.0f, 1.0f },  // Clean
    { 8.0f, 38.0f, 2, 110.0f, 0.0f, 0.36f },   // Crunch
    { 18.0f, 52.0f, 3, 150.0f, 2.0f, 0.245f },  // Lead
    { 26.0f, 64.0f, 3, 210.0f, -2.0f, 0.24f }, // High Gain
} };

struct Amp : FxBlock // modello, gain, bassi, medi, acuti, presenza, master
{
    struct Channel
    {
        Oversampler os;
        std::array<OnePole, 3> cut, smooth;
        Biquad bass, mid, treble, presence, dc;
    };
    std::array<Channel, 2> ch;
    Ramp level;
    float g = 1.0f, drive = 1.0f;

    Amp() : FxBlock(0) {}
    int latencySamples() const override { return ch[0].os.latency(); }
    void init() override { for (auto& c : ch) c.os.init(); }
    const AmpModel& m() const noexcept { return kAmps[(size_t) model]; }
    float out() const noexcept { return m().out * std::min(cur[6] / 10.0f, 1.0f); } // sotto 10 il master chiude del tutto
    void clear() noexcept override
    {
        for (auto& c : ch)
        {
            c.os.clear();
            for (auto* p : { &c.cut, &c.smooth }) for (auto& f : *p) f.z = 0.0f;
            for (auto* b : { &c.bass, &c.mid, &c.treble, &c.presence, &c.dc }) b->clear();
        }
        level.last = out();
    }
    void update() noexcept override
    {
        const double hi = sr * 4;
        auto tilt = [&](int i, float range) { return dbToLin((cur[(size_t) i] / 50.0f - 1.0f) * range); };
        g = dbToLin((m().minDb + (m().maxDb - m().minDb) * cur[1] / 100.0f) / (float) m().stages);
        drive = expo(0.15f, 3.0f, cur[6] / 100.0f);
        for (auto& c : ch)
        {
            for (int s = 0; s < 3; ++s) { c.cut[(size_t) s].set(s == 0 ? m().lowCut : 40.0, hi); c.smooth[(size_t) s].set(9000.0, hi); }
            c.bass.set(Biquad::Make::makeLowShelf(hi, 130.0f, 0.7f, tilt(2, 12.0f)));
            c.mid.set(Biquad::Make::makePeakFilter(hi, 600.0f, 0.7f, tilt(3, 10.0f) * dbToLin(m().midDb)));
            c.treble.set(Biquad::Make::makeHighShelf(hi, 2200.0f, 0.7f, tilt(4, 12.0f)));
            c.presence.set(Biquad::Make::makeHighShelf(sr, 4000.0f, 0.7f, tilt(5, 8.0f)));
            c.dc.set(Biquad::Make::makeHighPass(sr, 25.0f));
        }
    }
    void channel(Channel& c, float* x, int n) noexcept
    {
        const int stages = m().stages;
        c.os.run(x, n, [&](float v) {
            for (int s = 0; s < stages; ++s)
            {
                const auto i = (size_t) s;
                const float bias = s % 2 == 0 ? 0.18f : -0.12f; // un po' di asimmetria, come le valvole
                v = c.smooth[i].low(soft(g * c.cut[i].high(v) + bias) - soft(bias));
            }
            v = c.treble(c.mid(c.bass(v)));
            return soft(drive * v); // finale
        });
        for (int i = 0; i < n; ++i) x[i] = c.presence(c.dc(x[i]));
    }
    bool run(float* L, float* R, bool stereo, int n) noexcept override
    {
        channel(ch[0], L, n);
        if (stereo) channel(ch[1], R, n);
        level.apply(L, stereo ? R : nullptr, n, out());
        return stereo;
    }
};

struct CabModel { float low, bump, bumpDb, dip, dipDb, bite, biteDb, top, out; };
const std::array<CabModel, 3> kCabs { {
    { 95.0f, 160.0f, 2.0f, 450.0f, -2.0f, 2700.0f, 4.0f, 5200.0f, 1.6f },  // 1x12 aperta
    { 80.0f, 125.0f, 3.0f, 420.0f, -3.0f, 2900.0f, 4.0f, 4900.0f, 1.6f },  // 2x12
    { 65.0f, 105.0f, 5.0f, 380.0f, -4.0f, 3100.0f, 5.0f, 4600.0f, 1.55f },  // 4x12 chiusa
} };

struct Cab : FxBlock // modello, low cut, high cut, livello
{
    using Filters = std::array<Biquad, 8>;
    std::array<Filters, 2> ch;
    Ramp level;
    Cab() : FxBlock(0) {}
    float out() const noexcept { return kCabs[(size_t) model].out * dbToLin(cur[3]); }
    void clear() noexcept override { for (auto& f : ch) for (auto& b : f) b.clear(); level.last = out(); }
    void update() noexcept override
    {
        const auto& m = kCabs[(size_t) model];
        const float top = (float) (sr * 0.45);
        for (auto& f : ch)
        {
            f[0].set(Biquad::Make::makeHighPass(sr, m.low, 0.8f));
            f[1].set(Biquad::Make::makePeakFilter(sr, m.bump, 1.0f, dbToLin(m.bumpDb)));
            f[2].set(Biquad::Make::makePeakFilter(sr, m.dip, 0.9f, dbToLin(m.dipDb)));
            f[3].set(Biquad::Make::makePeakFilter(sr, m.bite, 1.2f, dbToLin(m.biteDb)));
            f[4].set(Biquad::Make::makeLowPass(sr, m.top, 0.54f));
            f[5].set(Biquad::Make::makeLowPass(sr, m.top, 1.31f));
            f[6].set(Biquad::Make::makeHighPass(sr, cur[1], 0.707f));
            f[7].set(Biquad::Make::makeLowPass(sr, std::min(cur[2], top), 0.707f));
        }
    }
    bool run(float* L, float* R, bool stereo, int n) noexcept override
    {
        for (auto& b : ch[0]) for (int i = 0; i < n; ++i) L[i] = b(L[i]);
        if (stereo) for (auto& b : ch[1]) for (int i = 0; i < n; ++i) R[i] = b(R[i]);
        level.apply(L, stereo ? R : nullptr, n, out());
        return stereo;
    }
};
} // namespace

std::shared_ptr<BlockProcessor> makeDriveFx(const juce::String& type)
{
    if (type == "od") return std::make_shared<Drive>(DriveKind::overdrive);
    if (type == "dist") return std::make_shared<Drive>(DriveKind::distortion);
    if (type == "fuzz") return std::make_shared<Drive>(DriveKind::fuzz);
    if (type == "amp") return std::make_shared<Amp>();
    if (type == "cab") return std::make_shared<Cab>();
    return nullptr;
}
