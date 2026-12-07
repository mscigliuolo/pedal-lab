#pragma once
#include <array>
#include <juce_dsp/juce_dsp.h>

// EQ grafico a 5 bande (peaking, Q 1.0) + livello, come il blocco "EQ 5 bande" di Pedal Lab web.
class Eq5Band
{
public:
    static constexpr std::array<double, 5> frequencies { 100.0, 400.0, 800.0, 1600.0, 3200.0 };

    void prepare(double sampleRate);
    void setBandDb(int band, float db);
    void setLevelDb(float db);
    void process(float* mono, int n) noexcept;
    void reset();

private:
    void updateBand(int band);

    double sampleRate = 48000.0;
    std::array<float, 5> bandDb {};
    std::array<juce::dsp::IIR::Filter<float>, 5> filters;
    float levelGain = 1.0f;
};
