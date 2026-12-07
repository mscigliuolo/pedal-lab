#include "PluginEditor.h"

PedalLabEditor::PedalLabEditor(PedalLabProcessor& p) : AudioProcessorEditor(p)
{
    setSize(900, 560);
}

void PedalLabEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xff0d0d0f));
    g.setColour(juce::Colour(0xffffb547));
    g.setFont(22.0f);
    g.drawFittedText("PEDAL LAB", getLocalBounds(), juce::Justification::centred, 1);
}
