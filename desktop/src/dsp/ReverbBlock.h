#pragma once
#include <juce_audio_basics/juce_audio_basics.h>

// Riverbero stereo basato su juce::Reverb. Con mix 0 il segnale passa intatto.
class ReverbBlock
{
public:
    void prepare(double sampleRate, int maxBlock);
    void setDecaySeconds(float seconds);
    void setMix(float mix);
    void process(float* L, float* R, int n) noexcept;
    void reset();

private:
    void apply();

    juce::Reverb reverb;
    float decay = 2.0f, mix = 0.25f;
};
