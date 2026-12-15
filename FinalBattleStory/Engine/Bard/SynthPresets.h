#pragma once
// Bardbarian's factory synth presets (the factory list only), used by Final Battle Story.
#include "HybridSynth.h"

namespace arp
{
struct SynthPreset
{
    juce::String name, category;
    ParamValues values;          // full set of s_* values
    bool factory = true;
};

namespace SynthPresets
{
    juce::StringArray categories();
    const std::vector<SynthPreset>& factory();
}
} // namespace arp
