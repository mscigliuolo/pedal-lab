#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <memory>
#include <vector>
#include <juce_dsp/juce_dsp.h>
#include "BlockProcessor.h"

// Base dei pedali costruiti da noi. Il suono si calcola a pezzi di al massimo 32 campioni:
// fra un pezzo e l'altro le manopole si avvicinano al valore scelto, così non ci sono scatti.
class FxBlock : public BlockProcessor
{
public:
    static constexpr int kChunk = 32;

    // modelIndex: controllo che sceglie il modello (−1 = nessuno). Il cambio passa per una breve dissolvenza.
    explicit FxBlock(int modelIndex = -1) : modelControl(modelIndex) {}

    void prepare(double sampleRate, int) final { sr = sampleRate; init(); reset(); }
    void setControl(int i, float v) noexcept final { target[(size_t) i] = v; }
    void reset() final
    {
        cur = target;
        model = wantedModel();
        duck = 1.0f;
        clear();
        update();
    }
    bool process(float* L, float* R, bool stereo, int n) noexcept final
    {
        bool out = stereo;
        for (int off = 0; off < n; off += kChunk)
        {
            const int len = std::min(kChunk, n - off);
            move(len);
            out = run(L + off, R + off, stereo, len);
            if (modelControl >= 0) fadeModel(L + off, out ? R + off : nullptr, len);
        }
        return out;
    }

protected:
    virtual void init() {}                 // memoria e valori che dipendono da sr
    virtual void clear() noexcept {}       // svuota filtri e ritardi
    virtual void update() noexcept {}      // ricalcola i coefficienti da cur
    virtual bool run(float* L, float* R, bool stereo, int n) noexcept = 0;

    double sr = 48000.0;
    std::array<float, 8> cur {};           // valori ammorbiditi, nelle unità della tabella
    int model = 0;

private:
    int wantedModel() const noexcept { return modelControl < 0 ? 0 : (int) std::lround(target[(size_t) modelControl]); }
    void move(int len) noexcept
    {
        const float k = 1.0f - std::exp(-(float) len / (float) (0.015 * sr));
        bool moved = false;
        for (size_t i = 0; i < cur.size(); ++i)
        {
            const float d = target[i] - cur[i];
            if (d == 0.0f) continue;
            cur[i] = std::abs(d) < 1e-3f ? target[i] : cur[i] + k * d;
            moved = true;
        }
        if (moved) update();
    }
    void fadeModel(float* L, float* R, int len) noexcept
    {
        const bool leaving = wantedModel() != model;
        if (!leaving && duck == 1.0f) return;
        const float step = (leaving ? -1.0f : 1.0f) / (float) (0.005 * sr);
        for (int i = 0; i < len; ++i)
        {
            duck = std::clamp(duck + step, 0.0f, 1.0f);
            L[i] *= duck;
            if (R != nullptr) R[i] *= duck;
        }
        if (leaving && duck == 0.0f)
        {
            model = wantedModel();
            clear();
            update();
        }
    }

    int modelControl;
    float duck = 1.0f;
    std::array<float, 8> target {};
};

// ---- Attrezzi ----

inline float dbToLin(float db) noexcept { return std::pow(10.0f, db * 0.05f); }
// Manopola del livello 0…100: 50 lascia il volume com'è, 0 muto, 100 = +12 dB.
inline float knobLevel(float v) noexcept { return (v / 50.0f) * (v / 50.0f); }
inline float expo(float lo, float hi, float t) noexcept { return lo * std::pow(hi / lo, t); }

// Guadagno che raggiunge il valore nuovo lungo il pezzo, senza gradini.
struct Ramp
{
    float last = 1.0f;
    void apply(float* x, float* y, int n, float to) noexcept // y può mancare
    {
        const float step = (to - last) / (float) n;
        for (int i = 0; i < n; ++i)
        {
            const float g = last + step * (float) (i + 1);
            x[i] *= g;
            if (y != nullptr) y[i] *= g;
        }
        last = to;
    }
};

struct OnePole // passa basso a 6 dB per ottava
{
    float a = 1.0f, z = 0.0f;
    void set(double hz, double rate) noexcept { a = 1.0f - (float) std::exp(-juce::MathConstants<double>::twoPi * std::min(hz, rate * 0.45) / rate); }
    float low(float x) noexcept { return z += a * (x - z); }
    float high(float x) noexcept { return x - low(x); }
};

struct Biquad
{
    using Make = juce::dsp::IIR::ArrayCoefficients<float>; // non alloca
    float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
    void set(const std::array<float, 6>& c) noexcept
    {
        const float g = 1.0f / c[3];
        b0 = c[0] * g; b1 = c[1] * g; b2 = c[2] * g; a1 = c[4] * g; a2 = c[5] * g;
    }
    void clear() noexcept { z1 = z2 = 0.0f; }
    float operator()(float x) noexcept
    {
        const float y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return y;
    }
};

// Linea di ritardo con lettura fra un campione e l'altro (cubica).
struct DelayLine
{
    std::vector<float> buf;
    int mask = 0, w = 0;
    void resize(int samples)
    {
        buf.assign((size_t) juce::nextPowerOfTwo(samples + 8), 0.0f);
        mask = (int) buf.size() - 1;
    }
    void clear() noexcept { std::fill(buf.begin(), buf.end(), 0.0f); w = 0; }
    void push(float x) noexcept { buf[(size_t) (w = (w + 1) & mask)] = x; }
    float at(int d) const noexcept { return buf[(size_t) ((w - d) & mask)]; } // d campioni prima dell'ultimo
    float read(float d) const noexcept // d ≥ 1
    {
        const int i = (int) d;
        const float f = d - (float) i, a = at(i - 1), b = at(i), c = at(i + 1), e = at(i + 2);
        const float c1 = 0.5f * (c - a), c2 = a - 2.5f * b + 2.0f * c - 0.5f * e, c3 = 0.5f * (e - a) + 1.5f * (b - c);
        return ((c3 * f + c2) * f + c1) * f + b;
    }
};

std::shared_ptr<BlockProcessor> makeDynamicsFx(const juce::String& type); // comp, sust, boost, vol
std::shared_ptr<BlockProcessor> makeDriveFx(const juce::String& type);    // od, dist, fuzz, amp, cab
std::shared_ptr<BlockProcessor> makeModFx(const juce::String& type);      // wah, chorus, flanger, phaser, trem
std::shared_ptr<BlockProcessor> makePitchFx(const juce::String& type);    // harm, oct, whammy
