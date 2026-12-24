#pragma once
#include <map>
#include <optional>
#include <juce_core/juce_core.h>
#include "chain/ChainModel.h"

// Preset v1 (catena fissa di sei pedali): parametri per ID (Task 6) e percorsi delle catture.
struct Preset
{
    juce::String name;
    std::map<juce::String, float> params;
    juce::String namPath, irPath;
};

juce::var toJson(const Preset&);
// Valori fuori range vengono limitati, ID sconosciuti ignorati.
std::optional<Preset> fromJson(const juce::var&, juce::String& error);

// Preset v2: la catena libera.
juce::var presetToJson(const Chain&, const juce::String& name);
Chain chainFromLegacy(const Preset&);

struct ImportReport
{
    bool ok = true;
    juce::String error;
    Preset preset;                       // solo per v1
    Chain chain;                         // sempre pronta all'uso se ok
    juce::String name;
    juce::StringArray warnings;          // parti scartate perché non valide
    juce::StringArray unsupportedBlocks; // "{label} · {modello}"
    juce::StringArray missingFiles;      // nomi dei file di cattura non trovati
};

// Preset esportato da Pedal Lab web: stesso ordine, doppioni e pedali spenti compresi. Le catture si cercano per nome in libraryRoot/catture/{nam,ir}.
ImportReport importPedalLabWeb(const juce::var& json, const juce::File& libraryRoot);
// Riconosce il formato dal campo "format".
ImportReport loadPresetFile(const juce::File&, const juce::File& libraryRoot);
