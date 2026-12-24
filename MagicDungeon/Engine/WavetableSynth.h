// Magic Dungeon's wavetable synth. Every oscillator reads a morphing wavetable (eight band-limited frames,
// a mip-map per octave): each preset's waves pick a table family (sine to glass, organ, saw to hollow vowel,
// square to bell, pulse sweep), and the filter envelope and LFO scan through the frames, followed by a
// resonant low-pass. The FM layer becomes a bell table whose bright frames fade, plucks a table that dulls
// as the note rings, and the choir a table of sung vowels.
#pragma once
#include "Engine/HybridSynth.h"
#include "Engine/Clip.h"

namespace arp::WavetableSynth
{
juce::AudioBuffer<float> renderDry (const Clip& baked, const SynthParams&, double sampleRate, double tailSeconds);
}
