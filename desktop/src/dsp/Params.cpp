#include "Params.h"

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
