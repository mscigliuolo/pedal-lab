#include "DelayBlock.h"
#include <algorithm>
#include <cmath>

void DelayBlock::prepare(double sr, int)
{
    sampleRate = sr;
    buffer.assign((size_t) std::ceil(sr * 2.0) + 4, 0.0f);
    delaySamples.reset(sr, 0.05);
    reset();
}

void DelayBlock::setTimeMs(float ms)
{
    const float d = (float) (std::clamp(ms, 1.0f, 2000.0f) * 0.001 * sampleRate);
    delaySamples.setTargetValue(d);
}

void DelayBlock::setFeedback(float fb) { feedback = std::clamp(fb, 0.0f, 0.95f); }
void DelayBlock::setMix(float m) { mix = std::clamp(m, 0.0f, 1.0f); }

void DelayBlock::reset()
{
    std::fill(buffer.begin(), buffer.end(), 0.0f);
    writePos = 0;
    delaySamples.setCurrentAndTargetValue(delaySamples.getTargetValue());
}

float DelayBlock::read(float d) const noexcept
{
    const int size = (int) buffer.size();
    float pos = (float) writePos - d;
    while (pos < 0.0f) pos += (float) size;
    const int i0 = (int) pos;
    const float frac = pos - (float) i0;
    const float a = buffer[(size_t) (i0 % size)], b = buffer[(size_t) ((i0 + 1) % size)];
    return a + frac * (b - a);
}

void DelayBlock::process(const float* in, float* outL, float* outR, int n) noexcept
{
    const int size = (int) buffer.size();
    for (int i = 0; i < n; ++i)
    {
        const float x = in[i];
        const float wet = read(delaySamples.getNextValue());
        buffer[(size_t) writePos] = x + feedback * wet;
        writePos = (writePos + 1) % size;
        const float y = x * (1.0f - mix) + wet * mix;
        outL[i] = y;
        outR[i] = y;
    }
}
