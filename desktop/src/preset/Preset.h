#pragma once
#include <map>
#include <optional>
#include <juce_core/juce_core.h>

// Preset nel formato proprio ("pedal-lab-desktop-preset"): parametri per ID (Task 6) e percorsi delle catture.
struct Preset
{
    juce::String name;
    std::map<juce::String, float> params;
    juce::String namPath, irPath;
};

juce::var toJson(const Preset&);
// Valori fuori range vengono limitati, ID sconosciuti ignorati.
std::optional<Preset> fromJson(const juce::var&, juce::String& error);

struct ImportReport
{
    bool ok = true;
    juce::String error;
    Preset preset;
    juce::StringArray unsupportedBlocks; // "{label} · {modello}"
    juce::StringArray missingFiles;      // nomi dei file di cattura non trovati
};

// Preset esportato da Pedal Lab web: le catture si cercano per nome in libraryRoot/catture/{nam,ir}.
ImportReport importPedalLabWeb(const juce::var& json, const juce::File& libraryRoot);
// Riconosce il formato dal campo "format".
ImportReport loadPresetFile(const juce::File&, const juce::File& libraryRoot);
