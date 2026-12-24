// Magic Dungeon's sounds: its own fantasy-dungeon presets (pads, washes, cascading arps, choirs, drones, retro
// 90s synth sounds...) followed by Arpventcha's whole factory library. Every preset plays on all seven synths.
#pragma once
#include "Engine/SynthPresets.h"

namespace arp::dungeon
{
const std::vector<SynthPreset>& presets();
/** The preset's parameters (`user` presets are searched first); the defaults when the name is unknown. */
SynthParams presetParams (const juce::String& name, const std::vector<SynthPreset>& user = {});
bool hasPreset (const juce::String& name, const std::vector<SynthPreset>& user = {});
}
