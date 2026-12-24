#include "FxBlock.h"

namespace
{
constexpr float kTau = juce::MathConstants<float>::twoPi;

struct Lfo
{
    float phase = 0.0f;
    float step(float hz, double sr) noexcept // fase in giri
    {
        phase += hz / (float) sr;
        if (phase >= 1.0f) phase -= 1.0f;
        return phase;
    }
};
inline float wave(float turns) noexcept { return std::sin(kTau * turns); }

struct Wah : FxBlock // posizione, risonanza, automatico, livello
{
    struct Channel { float s1 = 0, s2 = 0; };
    std::array<Channel, 2> ch;
    float env = 0.0f;
    Ramp level;
    void clear() noexcept override { ch = {}; env = 0.0f; level.last = knobLevel(cur[3]); }
    bool run(float* L, float* R, bool stereo, int n) noexcept override
    {
        const float up = 1.0f - (float) std::exp(-1.0 / (0.004 * sr)), down = 1.0f - (float) std::exp(-1.0 / (0.120 * sr));
        const float k = 1.0f / (1.5f + cur[1] * 0.075f); // Q da 1,5 a 9
        const float peak = 4.4f * k;                      // la cima resta alla stessa altezza con ogni risonanza
        float a1 = 0, a2 = 0, a3 = 0;
        for (int i = 0; i < n; ++i)
        {
            const float a = stereo ? std::max(std::abs(L[i]), std::abs(R[i])) : std::abs(L[i]);
            env += (a > env ? up : down) * (a - env);
            if (i % 8 == 0)
            {
                const float hand = std::clamp((20.0f * std::log10(env + 1e-6f) + 40.0f) / 30.0f, 0.0f, 1.0f);
                const float pos = std::clamp((cur[0] + cur[2] * (hand - 0.5f) * 1.6f) / 100.0f, 0.0f, 1.0f);
                const float g = std::tan(juce::MathConstants<float>::pi * expo(350.0f, 2300.0f, pos) / (float) sr);
                a1 = 1.0f / (1.0f + g * (g + k));
                a2 = g * a1;
                a3 = g * a2;
            }
            auto filter = [&](Channel& c, float x) {
                const float v3 = x - c.s2, v1 = a1 * c.s1 + a2 * v3, v2 = c.s2 + a2 * c.s1 + a3 * v3;
                c.s1 = 2.0f * v1 - c.s1;
                c.s2 = 2.0f * v2 - c.s2;
                return peak * v1 + 0.12f * x;
            };
            L[i] = filter(ch[0], L[i]);
            if (stereo) R[i] = filter(ch[1], R[i]);
        }
        level.apply(L, stereo ? R : nullptr, n, knobLevel(cur[3]));
        return stereo;
    }
};

// Chorus (frequenza, profondità, mix) e Flanger (frequenza, profondità, feedback, mix): un ritardo breve che oscilla.
struct Sweep : FxBlock
{
    bool chorus;
    std::array<DelayLine, 2> line;
    Lfo lfo;
    float centre = 0, width = 0, lastCentre = 0, lastWidth = 0;
    explicit Sweep(bool isChorus) : chorus(isChorus) {}
    bool hasTail() const override { return true; }
    void init() override { for (auto& l : line) l.resize((int) (0.030 * sr)); }
    void clear() noexcept override
    {
        for (auto& l : line) l.clear();
        lfo = {};
        update();
        lastCentre = centre;
        lastWidth = width;
    }
    void update() noexcept override
    {
        const float depth = cur[1] / 100.0f, ms = (float) (0.001 * sr);
        if (chorus) // l'intonazione oscilla al massimo del 2,5%, anche alle velocità alte
        {
            width = depth * std::min(5.0f, 1000.0f * 0.025f / (kTau * std::max(cur[0], 0.05f))) * ms;
            centre = 12.0f * ms;
        }
        else
        {
            width = depth * 3.0f * ms;
            centre = 0.6f * ms + width;
        }
    }
    bool run(float* L, float* R, bool stereo, int n) noexcept override
    {
        if (chorus && !stereo) std::copy(L, L + n, R);
        const bool two = chorus || stereo;
        const float mix = cur[chorus ? 2 : 3] / 100.0f, fb = chorus ? 0.0f : cur[2] * 0.009f;
        for (int i = 0; i < n; ++i)
        {
            const float t = (float) (i + 1) / (float) n;
            const float c = lastCentre + t * (centre - lastCentre), w = lastWidth + t * (width - lastWidth);
            const float p = lfo.step(cur[0], sr);
            auto one = [&](DelayLine& l, float x, float turns) {
                // Il campione appena entrato è a distanza 0: con feedback si legge prima di scrivere.
                const float wet = l.read(std::max(1.0f, c + w * wave(turns)));
                l.push(x + fb * wet);
                return x * (1.0f - mix) + wet * mix;
            };
            L[i] = one(line[0], L[i], p);
            if (two) R[i] = one(line[1], R[i], chorus ? p + 0.25f : p); // nel chorus i due lati oscillano sfasati
        }
        lastCentre = centre;
        lastWidth = width;
        return two;
    }
};

struct Phaser : FxBlock // frequenza, profondità, feedback
{
    struct Channel { std::array<float, 6> z {}; float last = 0.0f; };
    std::array<Channel, 2> ch;
    Lfo lfo;
    void clear() noexcept override { ch = {}; lfo = {}; }
    bool run(float* L, float* R, bool stereo, int n) noexcept override
    {
        const float fb = cur[2] * 0.0085f;
        float a = 0.0f;
        for (int i = 0; i < n; ++i)
        {
            const float p = lfo.step(cur[0], sr);
            if (i % 8 == 0)
            {
                const float g = std::tan(juce::MathConstants<float>::pi * 700.0f * std::pow(2.0f, 1.8f * cur[1] / 100.0f * wave(p)) / (float) sr);
                a = (g - 1.0f) / (g + 1.0f);
            }
            auto one = [&](Channel& c, float x) {
                float v = x + fb * c.last;
                for (auto& z : c.z) { const float y = a * v + z; z = v - a * y; v = y; }
                c.last = v;
                return 0.6f * (x + v);
            };
            L[i] = one(ch[0], L[i]);
            if (stereo) R[i] = one(ch[1], R[i]);
        }
        return stereo;
    }
};

struct Tremolo : FxBlock // frequenza, profondità
{
    Lfo lfo;
    float last = 0.0f;
    void clear() noexcept override { lfo = {}; last = cur[1] / 100.0f; }
    bool run(float* L, float* R, bool stereo, int n) noexcept override
    {
        const float depth = cur[1] / 100.0f;
        for (int i = 0; i < n; ++i)
        {
            const float d = last + (depth - last) * (float) (i + 1) / (float) n;
            const float g = 1.0f - d * (0.5f - 0.5f * wave(lfo.step(cur[0], sr) + 0.25f));
            L[i] *= g;
            if (stereo) R[i] *= g;
        }
        last = depth;
        return stereo;
    }
};
} // namespace

std::shared_ptr<BlockProcessor> makeModFx(const juce::String& type)
{
    if (type == "wah") return std::make_shared<Wah>();
    if (type == "chorus") return std::make_shared<Sweep>(true);
    if (type == "flanger") return std::make_shared<Sweep>(false);
    if (type == "phaser") return std::make_shared<Phaser>();
    if (type == "trem") return std::make_shared<Tremolo>();
    return nullptr;
}
