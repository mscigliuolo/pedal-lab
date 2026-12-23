#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "dsp/SignalChain.h"
#include "preset/Preset.h"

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

    // Stato = parametri + percorsi NAM/IR: riaperta l'app, il suono è lo stesso.
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;

    // Thread dei messaggi.
    LoadResult loadNam(const juce::File&);
    LoadResult loadIr(const juce::File&);
    ImportReport loadPreset(const juce::File&);
    bool savePreset(const juce::File&, const juce::String& name);

    bool hasModel() const { return chain.nam().hasModel(); }
    bool hasIr() const { return chain.ir().hasIr(); }
    juce::String namPath() const { return namFile; }
    juce::String irPath() const { return irFile; }
    double namSampleRate() const { return chain.nam().modelSampleRate(); }
    const LoadResult& irInfo() const { return irResult; }
    juce::String sampleRateWarning() const { return chain.nam().sampleRateWarning(currentRate); }
    float inputPeak() const { return chain.inputPeak(); }
    float outputPeak() const { return chain.outputPeak(); }

    // Cartella dove si cercano le catture dei preset importati da Pedal Lab web (catture/nam, catture/ir).
    juce::File libraryRoot = juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getChildFile("Pedal Lab");

    juce::AudioProcessorValueTreeState apvts;

private:
    void setParamValue(const juce::String& id, float value);
    // Carica le due catture; quella senza percorso, mancante o non valida viene tolta.
    juce::StringArray applyCaptures(const juce::String& namPath, const juce::String& irPath);

    SignalChain chain;
    // ID (String già costruite) e valori grezzi: nessuna allocazione in processBlock.
    std::vector<std::pair<juce::String, std::atomic<float>*>> rawParams;
    juce::String namFile, irFile;
    LoadResult irResult;
    double currentRate = 48000.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PedalLabProcessor)
};
