#include "NoiseGate.h"
#include <algorithm>
#include <cmath>

void NoiseGate::prepare(double sr)
{
    sampleRate = sr;
    updateCoefficients();
    reset();
}

void NoiseGate::setThresholdDb(float db)
{
    thresholdDb = db;
    updateCoefficients();
}

void NoiseGate::setReleaseMs(float ms)
{
    releaseMs = std::max(ms, 1.0f);
    updateCoefficients();
}

void NoiseGate::reset()
{
    envelope = 0.0f;
    gainDb = floorDb;
    holdCounter = 0;
}

void NoiseGate::updateCoefficients()
{
    thresholdLin = std::pow(10.0f, thresholdDb / 20.0f);
    detectorDecay = (float) std::exp(-1.0 / (0.005 * sampleRate)); // 5 ms: il picco tiene tra un ciclo e l'altro
    attackStepDb = -floorDb / (float) (0.001 * sampleRate);          // da chiuso ad aperto in 1 ms
    releaseStepDb = -floorDb / (float) (releaseMs * 0.001 * sampleRate);
    holdSamples = (int) (0.010 * sampleRate);
}

void NoiseGate::process(float* x, float* r, int n) noexcept
{
    for (int i = 0; i < n; ++i)
    {
        const float a = r != nullptr ? std::max(std::abs(x[i]), std::abs(r[i])) : std::abs(x[i]);
        envelope = std::max(a, envelope * detectorDecay);

        if (envelope >= thresholdLin)
        {
            holdCounter = holdSamples;
            gainDb = std::min(0.0f, gainDb + attackStepDb);
        }
        else if (holdCounter > 0)
            --holdCounter;
        else
            gainDb = std::max(floorDb, gainDb - releaseStepDb);

        const float g = std::pow(10.0f, gainDb * 0.05f);
        x[i] *= g;
        if (r != nullptr) r[i] *= g;
    }
}
