#pragma once
#include <JuceHeader.h>

enum class OscMode
{
    OP24 = 0,
    Count = 1, // カウント用
};

static juce::String getModeName(OscMode mode) {
    switch (mode) {
    case OscMode::OP24:  return "OP24";
    default: return "Unknown";
    }
}

static OscMode getModeFromString(const juce::String& name) {
    if (name == "OP24")  return OscMode::OP24;
    return OscMode::OP24; // Default
}
