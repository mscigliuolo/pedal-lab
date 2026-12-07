#pragma once
#include <juce_core/juce_core.h>

// I testi dell'interfaccia sono in italiano (accenti): i sorgenti sono UTF-8 e si compilano con /utf-8.
inline juce::String tr(const char* utf8) { return juce::String::fromUTF8(utf8); }
