// Magic Dungeon's dungeon atmospheres and sound effects: dripping caves, wind, torches, rumbles, rivers,
// whispers, chains, sparkles, chimes, a dragon's breath, footsteps. All synthesised (no samples), and every
// atmosphere is rendered as a seamless loop of the clip's exact length.
#pragma once
#include <juce_audio_basics/juce_audio_basics.h>

namespace arp::dungeon::Atmosphere
{
juce::StringArray names();   // index 0 = none
/** A seamless stereo loop of `seconds` (about -20 dB peak; the caller sets the level). */
juce::AudioBuffer<float> render (int type, double seconds, double sampleRate, juce::int64 seed);
}
