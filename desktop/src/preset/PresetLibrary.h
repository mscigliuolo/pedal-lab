#pragma once
#include <functional>
#include "Preset.h"

// I 32 spazi liberi: un file JSON per spazio (01.json … 32.json). Numeri da 1 a 32.
class PresetLibrary
{
public:
    static constexpr int count = 32, perBank = 4;
    enum class State { empty, ok, broken };
    struct Entry { State state = State::empty; juce::String name; bool grid = false; };

    juce::File folder;
    // Dove finisce ciò che si svuota: il Cestino, così si può recuperare.
    std::function<bool(const juce::File&)> discard = [](const juce::File& f) { return f.moveToTrash(); };

    static bool valid(int n) { return n >= 1 && n <= count; }
    juce::File fileFor(int n) const { return folder.getChildFile(juce::String(n).paddedLeft('0', 2) + ".json"); }
    Entry entry(int n) const;

    // Restituiscono il testo dell'errore; vuoto = riuscita.
    juce::String write(int n, const Chain&, const juce::String& name);
    juce::String rename(int n, const juce::String& name);
    juce::String copy(int from, int to);
    juce::String clear(int n);
};
