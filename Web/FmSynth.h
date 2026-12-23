// The FM synth of Arpventcha Web: six-operator-style frequency modulation in pairs (a carrier and its
// modulator, some with feedback). It plays the same presets: each oscillator becomes an FM pair whose ratio,
// index and feedback give its wave (feedback saws, 2:1 squares), the FM layer is a full pair with its own
// decaying index, plucks become tine pairs (electric-piano style), the choir becomes FM formants (carriers on
// the harmonics nearest the vowel's formants), and the filter's envelope drives the modulation index.
#pragma once
#include "Engine/HybridSynth.h"
#include "Engine/Clip.h"

namespace arp
{
namespace FmSynth
{
    juce::AudioBuffer<float> renderDry (const Clip& baked, const SynthParams&, double sampleRate, double tailSeconds);
}
} // namespace arp
