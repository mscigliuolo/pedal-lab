#include "FxBlock.h"

namespace
{
// Compressore: rilevatore di picco, ginocchio di 6 dB, stesso guadagno sui due canali.
struct CompressorCore
{
    float env = 0.0f, gr = 0.0f, decay = 0.0f, attack = 0.0f, release = 0.0f, thresh = -20.0f, slope = 0.75f;
    void set(double sr, float threshDb, float ratio, float attackMs, float releaseMs) noexcept
    {
        thresh = threshDb;
        slope = 1.0f - 1.0f / ratio;
        decay = (float) std::exp(-1.0 / (0.010 * sr));
        attack = 1.0f - (float) std::exp(-1.0 / (attackMs * 0.001 * sr));
        release = 1.0f - (float) std::exp(-1.0 / (releaseMs * 0.001 * sr));
    }
    void clear() noexcept { env = gr = 0.0f; }
    void process(float* L, float* R, int n) noexcept
    {
        for (int i = 0; i < n; ++i)
        {
            const float a = R != nullptr ? std::max(std::abs(L[i]), std::abs(R[i])) : std::abs(L[i]);
            env = std::max(a, env * decay);
            const float over = 20.0f * std::log10(env + 1e-9f) - thresh;
            const float want = over <= -3.0f ? 0.0f : over >= 3.0f ? slope * over : slope * (over + 3.0f) * (over + 3.0f) / 12.0f;
            gr += (want > gr ? attack : release) * (want - gr);
            const float g = dbToLin(-gr);
            L[i] *= g;
            if (R != nullptr) R[i] *= g;
        }
    }
};

struct Compressor : FxBlock // soglia, ratio, attacco, livello
{
    CompressorCore core;
    Ramp level;
    // Recupera circa metà del volume tolto alle note forti, così accenderlo non abbassa la chitarra.
    float gain() const noexcept { return dbToLin(-0.45f * cur[0] * (1.0f - 1.0f / std::max(cur[1], 1.0f))) * knobLevel(cur[3]); }
    void clear() noexcept override { core.clear(); level.last = gain(); }
    void update() noexcept override { core.set(sr, cur[0], std::max(cur[1], 1.0f), std::max(cur[2], 0.5f), 150.0f); }
    bool run(float* L, float* R, bool stereo, int n) noexcept override
    {
        core.process(L, stereo ? R : nullptr, n);
        level.apply(L, stereo ? R : nullptr, n, gain());
        return stereo;
    }
};

struct Sustainer : FxBlock // sustain, tono, livello
{
    CompressorCore core;
    std::array<Biquad, 2> tone;
    Ramp level;
    float gain() const noexcept
    {
        const float thresh = -20.0f - 0.35f * cur[0];
        return dbToLin((-15.0f - thresh) * 0.9f + 4.0f) * knobLevel(cur[2]); // il volume torna quello di una chitarra media
    }
    void clear() noexcept override { core.clear(); for (auto& t : tone) t.clear(); level.last = gain(); }
    void update() noexcept override
    {
        core.set(sr, -20.0f - 0.35f * cur[0], 10.0f, 5.0f, 250.0f);
        for (auto& t : tone) t.set(Biquad::Make::makeHighShelf(sr, 1500.0f, 0.6f, dbToLin((cur[1] - 50.0f) * 0.18f)));
    }
    bool run(float* L, float* R, bool stereo, int n) noexcept override
    {
        core.process(L, stereo ? R : nullptr, n);
        for (int i = 0; i < n; ++i) L[i] = tone[0](L[i]);
        if (stereo) for (int i = 0; i < n; ++i) R[i] = tone[1](R[i]);
        level.apply(L, stereo ? R : nullptr, n, gain());
        return stereo;
    }
};

struct Gain : FxBlock // un solo controllo in dB: Booster e Volume
{
    bool mutes;
    Ramp ramp;
    explicit Gain(bool volume) : mutes(volume) {}
    float gain() const noexcept { return mutes && cur[0] <= -40.0f ? 0.0f : dbToLin(cur[0]); }
    void clear() noexcept override { ramp.last = gain(); }
    bool run(float* L, float* R, bool stereo, int n) noexcept override
    {
        ramp.apply(L, stereo ? R : nullptr, n, gain());
        return stereo;
    }
};
} // namespace

std::shared_ptr<BlockProcessor> makeDynamicsFx(const juce::String& type)
{
    if (type == "comp") return std::make_shared<Compressor>();
    if (type == "sust") return std::make_shared<Sustainer>();
    if (type == "boost") return std::make_shared<Gain>(false);
    if (type == "vol") return std::make_shared<Gain>(true);
    return nullptr;
}
