#include "ChainParams.h"
#include <algorithm>

namespace
{
// Associa a ogni ID il campo corrispondente di ChainParams.
template <typename P, typename F>
bool visit(P& p, const juce::String& id, F&& f)
{
    static const char* bands[] = { "eq_b100", "eq_b400", "eq_b800", "eq_b1600", "eq_b3200" };
    for (int b = 0; b < 5; ++b)
        if (id == bands[b]) { f(p.eqBands[(size_t) b]); return true; }

    if (id == "in_gain") f(p.inGain);
    else if (id == "gate_on") f(p.gateOn);
    else if (id == "gate_thresh") f(p.gateThresh);
    else if (id == "gate_release") f(p.gateRelease);
    else if (id == "nam_on") f(p.namOn);
    else if (id == "nam_in") f(p.namIn);
    else if (id == "nam_out") f(p.namOut);
    else if (id == "ir_on") f(p.irOn);
    else if (id == "ir_lowcut") f(p.irLowCut);
    else if (id == "ir_highcut") f(p.irHighCut);
    else if (id == "ir_mix") f(p.irMix);
    else if (id == "eq_on") f(p.eqOn);
    else if (id == "eq_level") f(p.eqLevel);
    else if (id == "dly_on") f(p.dlyOn);
    else if (id == "dly_time") f(p.dlyTime);
    else if (id == "dly_feedback") f(p.dlyFeedback);
    else if (id == "dly_mix") f(p.dlyMix);
    else if (id == "rvb_on") f(p.rvbOn);
    else if (id == "rvb_decay") f(p.rvbDecay);
    else if (id == "rvb_mix") f(p.rvbMix);
    else if (id == "out_gain") f(p.outGain);
    else return false;
    return true;
}
} // namespace

bool ChainParams::set(const juce::String& id, float value)
{
    const auto* s = findSpec(id);
    if (s == nullptr) return false;
    const float v = s->isBool ? (value > 0.5f ? 1.0f : 0.0f) : std::clamp(value, s->min, s->max);
    return visit(*this, id, [v](auto& field) { field = (std::remove_reference_t<decltype(field)>) v; });
}

float ChainParams::get(const juce::String& id) const
{
    float out = 0;
    visit(*this, id, [&out](const auto& field) { out = (float) field; });
    return out;
}

ChainParams ChainParams::defaults()
{
    ChainParams p;
    for (const auto& s : paramSpecs())
        p.set(s.id, s.def);
    return p;
}
