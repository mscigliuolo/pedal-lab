#pragma once
#include <array>
#include "dsp/Params.h"

// Valori della catena v1.
struct ChainParams
{
    float inGain = 0;
    bool gateOn = true;   float gateThresh = -60, gateRelease = 80;
    bool namOn = true;    float namIn = 0, namOut = 0;
    bool irOn = true;     float irLowCut = 80, irHighCut = 8000, irMix = 100;
    bool eqOn = false;    std::array<float, 5> eqBands {}; float eqLevel = 0;
    bool dlyOn = false;   float dlyTime = 380, dlyFeedback = 30, dlyMix = 25;
    bool rvbOn = false;   float rvbDecay = 2, rvbMix = 25;
    float outGain = 0;

    // Imposta un parametro per ID (valore limitato al range); restituisce false se l'ID non esiste.
    bool set(const juce::String& id, float value);
    float get(const juce::String& id) const;

    static ChainParams defaults();
    bool operator==(const ChainParams&) const = default;
};
