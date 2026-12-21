#pragma once
#include "PluginProcessor.h"

// Ponte fra l'interfaccia e il processor, indipendente dal trasporto.
// Funzioni: call(fn, args) → risultato JSON. Lo stesso messaggio arriva dalla WebView (funzioni native)
// o dalla rete (Piano 5, WebSocket) come testo {"id":…,"fn":…,"args":[…]} → handleMessage → {"id":…,"result":…}.
// Eventi verso l'interfaccia: onEvent(nome, dati) — "levels" {in,out} a 30 Hz, "paramChanged" {id,value}.
class Bridge : private juce::AudioProcessorValueTreeState::Listener,
               public juce::AsyncUpdater,
               private juce::Timer
{
public:
    explicit Bridge(PedalLabProcessor&);
    ~Bridge() override;

    // Funzioni: getState, setParam(id, value), loadFile(kind, path), loadPreset(path), savePreset(path, name).
    juce::var call(const juce::String& fn, const juce::Array<juce::var>& args);
    juce::String handleMessage(const juce::String& json);

    std::function<void(const juce::String& event, const juce::var& data)> onEvent;
    void startLevels() { startTimerHz(30); }

    static juce::StringArray functionNames();
    static juce::var loadResultToJson(const LoadResult&);
    static juce::var reportToJson(const ImportReport&);

private:
    juce::var getState() const;
    juce::var setParam(const juce::String& id, const juce::var& value);
    void parameterChanged(const juce::String& id, float value) override; // qualunque thread
    void handleAsyncUpdate() override;                                  // thread dei messaggi
    void timerCallback() override;

    PedalLabProcessor& proc;
    std::vector<std::unique_ptr<std::atomic<bool>>> dirty; // un flag per parametro, nello stesso ordine di paramSpecs()
};
