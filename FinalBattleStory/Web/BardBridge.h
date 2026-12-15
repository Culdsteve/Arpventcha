#pragma once
// Final Battle Story: Bardbarian's orchestral synth and battle-drum kit, reached through plain types.
// BardBridge.cpp is compiled with -Darp=bbarp, so Bardbarian's engine (namespace arp, like Arpventcha's)
// lives beside Arpventcha's in the same program.
#include <juce_audio_basics/juce_audio_basics.h>
#include <map>
#include <vector>

namespace fbs::bard
{
struct Event { int sample; bool on; int pitch; float velocity; };   // sorted by sample

struct PresetInfo { juce::String name, category; std::map<juce::String, float> values; };
/** Bardbarian's factory presets (orchestral sections, choirs, timpani ...). */
const std::vector<PresetInfo>& presets();

/** Plays the events through Bardbarian's orchestral synth set up by `values` (s_* parameters). */
juce::AudioBuffer<float> renderSynth (const std::vector<Event>&, const std::map<juce::String, float>& values,
                                      double sampleRate, int totalSamples);
/** Plays drum events (General MIDI keys, already mapped to the kit) through the battle-drum kit. */
juce::AudioBuffer<float> renderDrums (const std::vector<Event>&, double sampleRate, int totalSamples);
}
