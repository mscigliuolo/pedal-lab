#pragma once
#include <juce_gui_extra/juce_gui_extra.h>
#include "Bridge.h"
#include "PluginProcessor.h"

// Finestra dell'app: una pagina web (WebView2) servita da BinaryData che parla con il processor tramite Bridge.
class PedalLabEditor : public juce::AudioProcessorEditor
{
public:
    explicit PedalLabEditor(PedalLabProcessor&);
    void resized() override;

private:
    using Completion = juce::WebBrowserComponent::NativeFunctionCompletion;
    juce::WebBrowserComponent::Options makeOptions();
    void choose(const juce::String& title, const juce::String& patterns, bool save,
                std::function<void(const juce::File&)> onChosen, Completion done);

    PedalLabProcessor& proc;
    Bridge bridge;
    std::unique_ptr<juce::FileChooser> chooser;
    juce::WebBrowserComponent web;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PedalLabEditor)
};
