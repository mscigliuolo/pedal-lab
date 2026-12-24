#pragma once
#include <vector>
#include <juce_core/juce_core.h>

// Parametri della catena fissa v1: servono ad aprire i preset v1 e quelli di Pedal Lab web.
// Per i pedali della catena libera vedi chain/ChainModel.h.
struct ParamSpec
{
    const char* id;
    float min, max, def;
    bool isBool;
    const char* unit;
};

const std::vector<ParamSpec>& paramSpecs();
const ParamSpec* findSpec(const juce::String& id);
