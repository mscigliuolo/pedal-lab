#pragma once
#include <memory>
#include <juce_core/juce_core.h>
#include "dsp/LoadResult.h"

// Un pedale nel motore. Lavora su due canali: se stereo è false conta solo L e R va ignorato.
class BlockProcessor
{
public:
    virtual ~BlockProcessor() = default;
    virtual void prepare(double sampleRate, int maxBlock) = 0;
    virtual void reset() = 0;
    virtual void setControl(int index, float value) noexcept = 0; // unità della tabella
    // Restituisce true se l'uscita è stereo. n non supera maxBlock.
    virtual bool process(float* L, float* R, bool stereo, int n) noexcept = 0;
    virtual int latencySamples() const { return 0; }
    // True se ciò che entra si risente a lungo: durante un cambio di catena anche il suo ingresso va sfumato.
    virtual bool hasTail() const { return false; }

    // Solo per i pedali con una cattura; mai dal thread audio.
    virtual LoadResult load(const juce::File&) { return {}; }
    virtual void unload() {}
    virtual juce::String warning() const { return {}; }
    virtual void settle() {} // prima di entrare nel grafo: completa i caricamenti asincroni
};

std::shared_ptr<BlockProcessor> makeBlockProcessor(const juce::String& type);
