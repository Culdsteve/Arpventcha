// The additive-subtractive synth of Arpventcha Web.
// Each note is built from up to a hundred sine partials (the preset's oscillator waves, sub, FM sidebands,
// plucked-string and choir harmonics), each with its own pan, detune and decay. The "subtractive" part works
// on the partials themselves: the resonant filter, a slowly moving phaser comb and the brightness decay set
// every partial's level, so sweeps are perfectly clean.
#pragma once
#include "Engine/HybridSynth.h"
#include "Engine/Clip.h"

namespace arp
{
namespace AdditiveSynth
{
    juce::AudioBuffer<float> renderDry (const Clip& baked, const SynthParams&, double sampleRate, double tailSeconds);
}
} // namespace arp
