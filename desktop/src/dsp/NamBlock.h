#pragma once
#include <atomic>
#include <memory>
#include <mutex>
#include <vector>
#include <juce_core/juce_core.h>
#include "LoadResult.h"

namespace nam { class DSP; }

// Cattura NAM nativa (NeuralAmpModelerCore).
// Il caricamento avviene fuori dal thread audio; il modello nuovo viene pubblicato con uno scambio
// atomico e il vecchio è liberato da collectGarbage() sul thread dei messaggi, mai dal thread audio.
class NamBlock
{
public:
    NamBlock();
    ~NamBlock();

    void prepare(double sampleRate, int maxBlock);
    LoadResult load(const juce::File& file);
    void unload(); // senza modello il blocco lascia passare il segnale
    void setInputDb(float db);
    void setOutputDb(float db);
    void process(float* mono, int n) noexcept;

    bool hasModel() const;
    double modelSampleRate() const { return modelRate.load(); }
    juce::String sampleRateWarning(double deviceRate) const;
    void collectGarbage(); // thread dei messaggi: libera i modelli che l'audio non usa più

private:
    std::atomic<std::shared_ptr<nam::DSP>> active;
    std::vector<std::shared_ptr<nam::DSP>> garbage;
    std::mutex garbageMutex;

    std::vector<float> scratch;
    double sampleRate = 48000.0;
    int maxBlock = 512;
    std::atomic<double> modelRate { 0.0 };
    std::atomic<bool> arbitraryRate { false };
    std::atomic<float> inGain { 1.0f }, outGain { 1.0f };
};
