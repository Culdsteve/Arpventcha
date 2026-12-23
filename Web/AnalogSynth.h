// The analog synth of Arpventcha Web: a virtual analog modelled on 1970s and 80s hardware.
// Oscillators that drift a little out of tune (each voice, each unison copy), PolyBLEP saw, square and pulse
// waves with slow pulse-width movement, a square sub an octave down, a ring modulator for bells, a decaying
// "pluck" oscillator, a string-machine vox through formants, gentle saturation, and a resonant four-pole
// ladder filter with exponential (RC-style) envelopes. It plays the same presets as the hybrid synth.
#pragma once
#include "Engine/HybridSynth.h"
#include "Engine/Clip.h"

namespace arp
{
namespace AnalogSynth
{
    /** Dry render of an already-baked clip through the analog synth (like OfflineRenderer::renderDry). */
    juce::AudioBuffer<float> renderDry (const Clip& baked, const SynthParams&, double sampleRate, double tailSeconds);
}
} // namespace arp
