#include "FxBlock.h"

namespace
{
// Cambia l'intonazione leggendo il suono recente più in fretta o più piano. Quando la lettura arriva al bordo
// salta di qualche millisecondo nel punto dove l'onda si somiglia di più, così il passaggio non si sente.
struct Shifter
{
    DelayLine line;
    Biquad alias;
    double d = 0.0, old = 0.0; // distanza della lettura dall'ultimo campione scritto
    int fade = 0, fadeLen = 240, minJump = 240, maxJump = 1056, window = 576, stride = 3;
    float ratio = 1.0f, cutoff = 0.0f;
    double sr = 48000.0;

    void init(double rate)
    {
        sr = rate;
        fadeLen = (int) (0.005 * sr);
        minJump = (int) (0.005 * sr);
        maxJump = (int) (0.022 * sr); // contiene un'onda intera fino a circa 45 Hz
        window = (int) (0.012 * sr);
        stride = std::max(1, (int) (sr / 16000.0));
        line.resize((int) (0.1 * sr));
    }
    void clear() noexcept { line.clear(); alias.clear(); d = old = 2.0; fade = 0; }
    void setSemitones(float s) noexcept
    {
        ratio = std::pow(2.0f, s / 12.0f);
        // Salendo, ciò che supererebbe la banda udibile va tolto prima.
        const float fc = (float) (sr * 0.45) / std::max(ratio, 1.0f);
        if (fc != cutoff) alias.set(Biquad::Make::makeLowPass(sr, cutoff = fc, 0.707f));
    }
    void jump(int sign) noexcept
    {
        const int from = std::max(2, (int) d);
        auto score = [&](int j) {
            float ab = 0.0f, bb = 1e-9f;
            const int to = from + sign * j;
            for (int k = 0; k < window; k += stride)
            {
                const float a = line.at(from + k), b = line.at(to + k);
                ab += a * b;
                bb += b * b;
            }
            return ab / std::sqrt(bb);
        };
        // Salendo, il salto deve bastare anche per la strada fatta durante la dissolvenza.
        const int least = sign > 0 ? std::max(minJump, (int) ((ratio - 1.0f) * (float) fadeLen) + 32) : minJump;
        const int limit = sign > 0 ? least + maxJump - minJump : std::min(maxJump, from - 2);
        int best = std::min(least, limit);
        float top = -1e30f;
        for (int j = best; j <= limit; j += stride + 1)
            if (const float s = score(j); s > top) { top = s; best = j; }
        const int centre = best;
        for (int j = std::max(1, centre - stride); j <= std::min(limit, centre + stride); ++j)
            if (const float s = score(j); s > top) { top = s; best = j; }
        old = d;
        d += sign * best;
        fade = fadeLen;
    }
    float operator()(float x) noexcept
    {
        line.push(ratio > 1.0f ? alias(x) : x);
        const double drift = 1.0 - ratio;
        if (fade == 0)
        {
            if (ratio > 1.0f && d < 2.0 - drift * fadeLen) jump(1);
            else if (ratio < 1.0f && d > maxJump + 4.0) jump(-1);
        }
        const double most = (double) line.mask - window - 8;
        float y = line.read((float) std::clamp(d, 1.0, most));
        if (fade > 0)
        {
            const float a = (float) fade / (float) fadeLen;
            y += a * (line.read((float) std::clamp(old, 1.0, most)) - y);
            old += drift;
            --fade;
        }
        d += drift;
        return y;
    }
};

enum class PitchKind { harmonizer, octaver, whammy };

struct Pitch : FxBlock
{
    PitchKind kind;
    std::array<Shifter, 2> a, b; // b: ottava sopra dell'octaver
    float dry = 1, wetA = 0, wetB = 0, lastDry = 1, lastA = 0, lastB = 0;

    explicit Pitch(PitchKind k) : kind(k) {}
    bool hasTail() const override { return true; }
    void init() override { for (auto* s : { &a, &b }) for (auto& x : *s) x.init(sr); }
    void clear() noexcept override
    {
        for (auto* s : { &a, &b }) for (auto& x : *s) x.clear();
        update();
        lastDry = dry; lastA = wetA; lastB = wetB;
    }
    void update() noexcept override
    {
        float semitones = -12.0f;
        if (kind == PitchKind::octaver) { wetA = cur[0] / 100.0f; wetB = cur[1] / 100.0f; dry = cur[2] / 100.0f; }
        else
        {
            const bool whammy = kind == PitchKind::whammy;
            semitones = whammy ? cur[0] * cur[1] / 100.0f : cur[0];
            const float level = whammy ? 1.0f : knobLevel(cur[2]);
            // Vicino a zero semitoni si passa al suono diretto, che non ha ritardo.
            const float mix = (whammy ? cur[2] : cur[1]) / 100.0f * std::min(1.0f, std::abs(semitones) * 5.0f);
            // A metà corsa le due voci sono entrambe piene; agli estremi ne resta una.
            wetA = std::min(1.0f, 2.0f * mix) * level;
            dry = std::min(1.0f, 2.0f * (1.0f - mix)) * level;
        }
        for (auto& s : a) s.setSemitones(semitones);
        for (auto& s : b) s.setSemitones(12.0f);
    }
    bool run(float* L, float* R, bool stereo, int n) noexcept override
    {
        for (int c = 0; c < (stereo ? 2 : 1); ++c)
        {
            float* x = c == 0 ? L : R;
            for (int i = 0; i < n; ++i)
            {
                const float t = (float) (i + 1) / (float) n, in = x[i];
                float y = in * (lastDry + t * (dry - lastDry)) + a[(size_t) c](in) * (lastA + t * (wetA - lastA));
                if (kind == PitchKind::octaver) y += b[(size_t) c](in) * (lastB + t * (wetB - lastB));
                x[i] = y;
            }
        }
        lastDry = dry; lastA = wetA; lastB = wetB;
        return stereo;
    }
};
} // namespace

std::shared_ptr<BlockProcessor> makePitchFx(const juce::String& type)
{
    if (type == "harm") return std::make_shared<Pitch>(PitchKind::harmonizer);
    if (type == "oct") return std::make_shared<Pitch>(PitchKind::octaver);
    if (type == "whammy") return std::make_shared<Pitch>(PitchKind::whammy);
    return nullptr;
}
