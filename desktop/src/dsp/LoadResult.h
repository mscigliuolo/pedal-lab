#pragma once
#include <juce_core/juce_core.h>

// Esito del caricamento di un file (IR o NAM), mostrato così com'è nell'interfaccia.
struct LoadResult
{
    bool ok = false;
    juce::String message;
    double fileSampleRate = 0;
    int lengthSamples = 0;
};
