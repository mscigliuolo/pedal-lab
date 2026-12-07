#pragma once
#include "PluginProcessor.h"

class PedalLabEditor : public juce::AudioProcessorEditor
{
public:
    explicit PedalLabEditor(PedalLabProcessor&);
    void paint(juce::Graphics&) override;

private:
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PedalLabEditor)
};
