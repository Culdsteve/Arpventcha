// The granular synth of Arpventcha Web.
// Every note is a cloud of short overlapping grains, each slightly detuned, delayed and panned, some an octave
// or a twelfth up (shimmer). It plays the same presets as the hybrid synth: each grain reads the preset's own
// sources (the two oscillators' waves, the sub, the FM bell's partials, the plucked string and the formant
// choir), through the same filter, envelopes and LFO, so switching synths keeps the sound's character and
// shows the difference.
#pragma once
#include "Engine/HybridSynth.h"
#include "Engine/Clip.h"

namespace arp
{
namespace GrainSynth
{
    /** Dry render of an already-baked clip through the granular synth (like OfflineRenderer::renderDry). */
    juce::AudioBuffer<float> renderDry (const Clip& baked, const SynthParams&, double sampleRate, double tailSeconds);
}
} // namespace arp
