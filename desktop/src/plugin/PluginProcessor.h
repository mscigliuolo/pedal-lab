#pragma once
#include <deque>
#include <juce_audio_processors/juce_audio_processors.h>
#include "chain/ChainEngine.h"
#include "preset/Preset.h"
#include "preset/PresetLibrary.h"

// Struttura della catena nel modello, valori nei parametri del plugin: ogni pedale occupa un posto fisso
// (s01 … s24) con acceso + 8 controlli da 0 a 1, così l'automazione segue il pedale quando si sposta.
class PedalLabProcessor : public juce::AudioProcessor
{
public:
    PedalLabProcessor();

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Pedal Lab"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 10.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}

    // Stato = catena completa di valori e file: riaperta l'app, il suono è lo stesso.
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;

    // ---- Catena (thread dei messaggi) ----
    struct Source { juce::String kind { "none" }; int index = 0; }; // none, factory, slot, file
    struct Status { bool loaded = false, missing = false; juce::String message; ChainEngine::Info info; };

    Chain chain() const;                 // con i valori attuali dei parametri
    juce::String name() const { return title; }
    Source source() const { return origin; }
    bool modified() const { return snapshot() != clean; }
    bool canUndo() const { return !undoStack.empty(); }
    int revision() const { return rev.load(); } // cambia a ogni modifica della struttura o dei file
    Status status(int slot) const;

    // Esegue una modifica di chainedit; restituisce il testo dell'errore.
    juce::String edit(const std::function<juce::String(Chain&)>&);
    juce::String setLinkGain(int from, int to, float db); // non passa da Annulla, come le manopole
    juce::String setGrid(bool grid, bool force);          // "conferma" se in Fila si perderebbe qualcosa
    juce::String undo();
    LoadResult loadFile(int slot, const juce::File&);
    void setValue(int slot, int control, float value);    // unità della tabella
    void setOn(int slot, bool on);

    void open(const Chain&, const juce::String& name, Source); // annullabile
    void newChain();
    ImportReport loadPreset(const juce::File&, Source from = { "file", 0 });
    bool savePreset(const juce::File&, const juce::String& name);
    juce::String saveSlot(int n, const juce::String& name);
    void renamed(int n, const juce::String& name);        // lo spazio aperto ha cambiato nome

    float inputPeak() const { return engine.inputPeak(); }
    float outputPeak() const { return engine.outputPeak(); }
    float cpuLoad() const { return (float) load.getLoadAsProportion(); }

    static juce::String onId(int slot);
    static juce::String controlId(int slot, int control);

    juce::AudioProcessorValueTreeState apvts;
    PresetLibrary library;
    void setLibraryRoot(const juce::File&);
    juce::File libraryRoot; // Documenti/Pedal Lab: preset e catture

private:
    struct Snapshot { Chain chain; juce::String title; Source origin; juce::String clean; };

    void apply(const Chain&);  // parametri + motore
    void pushUndo();
    juce::String snapshot() const { return juce::JSON::toString(chainToJson(chain()), true); }
    static Chain defaultChain();

    mutable juce::CriticalSection lock; // alcuni host salvano e ripristinano lo stato da un altro thread
    Chain model;
    ChainEngine engine;
    std::map<int, ChainEngine::Issue> issues;
    juce::String title, clean;
    Source origin;
    std::deque<Snapshot> undoStack;
    std::atomic<int> rev { 0 };

    std::array<std::array<juce::RangedAudioParameter*, kMaxControls + 1>, kMaxSlots> params {}; // ultimo = acceso
    juce::RangedAudioParameter *inParam = nullptr, *outParam = nullptr;
    std::atomic<float>*inRaw = nullptr, *outRaw = nullptr;
    juce::AudioProcessLoadMeasurer load;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PedalLabProcessor)
};
