#pragma once

// Noise gate mono: rilevatore di picco, attacco fisso 1 ms, hold fisso 10 ms,
// rilascio regolabile. Da chiuso il guadagno scende a -80 dB (non a zero).
class NoiseGate
{
public:
    void prepare(double sampleRate);
    void setThresholdDb(float db);
    void setReleaseMs(float ms);
    void process(float* mono, int numSamples) noexcept { process(mono, nullptr, numSamples); }
    void process(float* L, float* R, int numSamples) noexcept; // R può mancare; stesso guadagno sui due canali
    void reset();

private:
    void updateCoefficients();

    double sampleRate = 48000.0;
    float thresholdDb = -60.0f, releaseMs = 80.0f;
    float thresholdLin = 0.001f;
    float detectorDecay = 0.0f;   // coefficiente di discesa del rilevatore di picco
    float attackStepDb = 0.0f;    // dB per campione in apertura
    float releaseStepDb = 0.0f;   // dB per campione in chiusura
    int holdSamples = 0;

    float envelope = 0.0f;
    float gainDb = floorDb;
    int holdCounter = 0;

    static constexpr float floorDb = -80.0f;
};
