#pragma once
#include <vector>
#include "chain/ChainModel.h"

// Catene pronte, in sola lettura: da provare, studiare e salvare in uno spazio libero.
struct FactoryPreset
{
    juce::String name, about;
    Chain chain;
    juce::String group;    // titolo sotto cui compare nell'elenco
    juce::StringArray why; // perché suona così, un pedale alla volta
    juce::String tip;      // cosa provare a cambiare
};

const std::vector<FactoryPreset>& factoryPresets();
