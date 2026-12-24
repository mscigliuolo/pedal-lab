#pragma once
#include "PluginProcessor.h"

// Ponte fra l'interfaccia e il processor, indipendente dal trasporto.
// Funzioni: call(fn, args) → risultato JSON. Lo stesso messaggio arriva dalla WebView (funzioni native)
// o dalla rete (Piano 5, WebSocket) come testo {"id":…,"fn":…,"args":[…]} → handleMessage → {"id":…,"result":…}.
// Eventi verso l'interfaccia, onEvent(nome, dati):
//   "levels"       {in, out, cpu} a 30 Hz
//   "paramChanged" {block, control, value}; block "in"/"out" per i due volumi; control "on" per l'interruttore
//   "stateChanged" {revision}: la struttura è cambiata, richiedere getState
// I pedali si indicano con l'id 1…24, gli estremi dei collegamenti con "in", "out" o l'id.
class Bridge : private juce::AudioProcessorValueTreeState::Listener,
               public juce::AsyncUpdater,
               private juce::Timer
{
public:
    explicit Bridge(PedalLabProcessor&);
    ~Bridge() override;

    juce::var call(const juce::String& fn, const juce::Array<juce::var>& args);
    juce::String handleMessage(const juce::String& json);

    std::function<void(const juce::String& event, const juce::var& data)> onEvent;
    void startLevels() { startTimerHz(30); }
    void checkRevision(); // manda stateChanged se serve

    static juce::StringArray functionNames();

private:
    juce::var getState() const;
    juce::var getCatalog() const;
    juce::var listPresets() const;
    void parameterChanged(const juce::String& id, float value) override; // qualunque thread
    void handleAsyncUpdate() override;                                  // thread dei messaggi
    void timerCallback() override;

    PedalLabProcessor& proc;
    int lastRevision = 0;
    juce::StringArray ids;                                 // in_gain, out_gain, poi 9 per posto
    std::vector<std::unique_ptr<std::atomic<bool>>> dirty; // stesso ordine
};
