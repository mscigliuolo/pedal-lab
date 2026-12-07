#include "Params.h"
#include <algorithm>

const std::vector<ParamSpec>& paramSpecs()
{
    static const std::vector<ParamSpec> specs {
        { "in_gain", -24, 24, 0, false, "dB" },
        { "gate_on", 0, 1, 1, true, "" },
        { "gate_thresh", -90, 0, -60, false, "dB" },
        { "gate_release", 5, 500, 80, false, "ms" },
        { "nam_on", 0, 1, 1, true, "" },
        { "nam_in", -24, 24, 0, false, "dB" },
        { "nam_out", -24, 24, 0, false, "dB" },
        { "ir_on", 0, 1, 1, true, "" },
        { "ir_lowcut", 20, 300, 80, false, "Hz" },
        { "ir_highcut", 2000, 20000, 8000, false, "Hz" },
        { "ir_mix", 0, 100, 100, false, "%" },
        { "eq_on", 0, 1, 0, true, "" },
        { "eq_b100", -12, 12, 0, false, "dB" },
        { "eq_b400", -12, 12, 0, false, "dB" },
        { "eq_b800", -12, 12, 0, false, "dB" },
        { "eq_b1600", -12, 12, 0, false, "dB" },
        { "eq_b3200", -12, 12, 0, false, "dB" },
        { "eq_level", -12, 12, 0, false, "dB" },
        { "dly_on", 0, 1, 0, true, "" },
        { "dly_time", 20, 2000, 380, false, "ms" },
        { "dly_feedback", 0, 95, 30, false, "%" },
        { "dly_mix", 0, 100, 25, false, "%" },
        { "rvb_on", 0, 1, 0, true, "" },
        { "rvb_decay", 0.1f, 10, 2, false, "s" },
        { "rvb_mix", 0, 100, 25, false, "%" },
        { "out_gain", -40, 12, 0, false, "dB" },
    };
    return specs;
}

const ParamSpec* findSpec(const juce::String& id)
{
    for (const auto& s : paramSpecs())
        if (id == s.id) return &s;
    return nullptr;
}

juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    for (const auto& s : paramSpecs())
    {
        const juce::ParameterID pid { s.id, 1 };
        if (s.isBool)
            layout.add(std::make_unique<juce::AudioParameterBool>(pid, s.id, s.def > 0.5f));
        else
            layout.add(std::make_unique<juce::AudioParameterFloat>(
                pid, s.id, juce::NormalisableRange<float>(s.min, s.max), s.def,
                juce::AudioParameterFloatAttributes().withLabel(s.unit)));
    }
    return layout;
}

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

ChainParams ChainParams::fromApvts(const juce::AudioProcessorValueTreeState& apvts)
{
    ChainParams p;
    for (const auto& s : paramSpecs())
        if (auto* raw = apvts.getRawParameterValue(s.id))
            p.set(s.id, raw->load());
    return p;
}
