#pragma once
#include <atomic>
#include <vector>
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_dsp/juce_dsp.h>
#include "LoadResult.h"

// Cassa/ambiente tramite risposta all'impulso. Low/high cut Butterworth del 2° ordine dopo la convoluzione;
// a 20 Hz e 20 kHz i filtri sono disattivati.
class IrBlock
{
public:
    void prepare(double sampleRate, int maxBlock);
    LoadResult load(const juce::File& file); // da chiamare fuori dal thread audio
    void unload() { loaded = false; }        // senza IR il blocco lascia passare il segnale
    void settle(); // non durante l'audio: rende l'IR appena caricata subito attiva
    void setLowCutHz(float hz);
    void setHighCutHz(float hz);
    void setMix(float mix);
    void process(float* mono, int n) noexcept;
    void reset();
    bool hasIr() const { return loaded.load(); }
    int latencySamples() const { return convolution.getLatency(); }

private:
    void updateFilters();

    juce::dsp::Convolution convolution;
    juce::dsp::IIR::Filter<float> lowCut, highCut;
    std::vector<float> dry;
    double sampleRate = 48000.0;
    int maxBlock = 512;
    float lowCutHz = 80.0f, highCutHz = 8000.0f, mix = 1.0f;
    std::atomic<bool> loaded { false };
};
