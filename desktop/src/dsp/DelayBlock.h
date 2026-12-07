#pragma once
#include <vector>
#include <juce_audio_basics/juce_audio_basics.h>

// Delay digitale mono (fino a 2000 ms) con uscita duplicata su L/R.
// Il tempo cambia con uno smoothing di 50 ms per evitare click.
class DelayBlock
{
public:
    void prepare(double sampleRate, int maxBlock);
    void setTimeMs(float ms);
    void setFeedback(float fb);   // 0 … 0.95
    void setMix(float mix);       // 0 … 1
    void process(const float* in, float* outL, float* outR, int n) noexcept;
    void reset();

private:
    float read(float delaySamples) const noexcept;

    double sampleRate = 48000.0;
    std::vector<float> buffer;
    int writePos = 0;
    juce::SmoothedValue<float> delaySamples;
    float feedback = 0.3f, mix = 0.25f;
};
