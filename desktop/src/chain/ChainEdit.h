#pragma once
#include "ChainModel.h"

// Modifiche alla catena. Restituiscono il testo dell'errore; vuoto = riuscita. In caso di errore la catena non cambia.
namespace chainedit
{
juce::String add(Chain&, const juce::String& type, int row, int col, int* newSlot = nullptr); // in Fila col = posizione
juce::String remove(Chain&, int slot);
juce::String duplicate(Chain&, int slot, int* newSlot = nullptr);
juce::String move(Chain&, int slot, int row, int col);
juce::String makeRoom(Chain&, int col); // Griglia: sposta a destra tutto ciò che sta da col in poi
juce::String connect(Chain&, int from, int to);
juce::String disconnect(Chain&, int from, int to);
juce::String setLinkGain(Chain&, int from, int to, float db);
} // namespace chainedit
