#pragma once
#include <vector>
#include "chain/ChainModel.h"

// Catene pronte, in sola lettura: da provare, studiare e salvare in uno spazio libero.
struct FactoryPreset
{
    juce::String name, about;
    Chain chain;
};

const std::vector<FactoryPreset>& factoryPresets();
