#include "ReverbBlock.h"
#include <algorithm>

void ReverbBlock::prepare(double sampleRate, int)
{
    reverb.setSampleRate(sampleRate);
    apply();
    reset();
}

void ReverbBlock::setDecaySeconds(float s) { decay = std::clamp(s, 0.1f, 10.0f); apply(); }
void ReverbBlock::setMix(float m) { mix = std::clamp(m, 0.0f, 1.0f); apply(); }
void ReverbBlock::reset() { reverb.reset(); }

void ReverbBlock::apply()
{
    juce::Reverb::Parameters p;
    p.roomSize = std::clamp(0.3f + 0.07f * decay, 0.0f, 0.98f);
    p.damping = 0.5f;
    // juce::Reverb moltiplica internamente dry ×2 e wet ×3: compensiamo per avere guadagno unitario.
    p.dryLevel = (1.0f - mix) * 0.5f;
    p.wetLevel = mix / 3.0f;
    p.width = 1.0f;
    reverb.setParameters(p);
}

void ReverbBlock::process(float* L, float* R, int n) noexcept
{
    if (mix <= 0.0f)
        return; // completamente dry: nessuna elaborazione
    reverb.processStereo(L, R, n);
}
