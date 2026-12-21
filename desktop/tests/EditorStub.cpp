// Nei test l'editor vero (WebView2) non serve: il processor usa l'editor generico di JUCE.
#include "plugin/PluginProcessor.h"

juce::AudioProcessorEditor* PedalLabProcessor::createEditor() { return new juce::GenericAudioProcessorEditor(*this); }
