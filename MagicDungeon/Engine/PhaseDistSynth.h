// Magic Dungeon's phase distortion synth. A cosine read with a bent phase: the more the phase is bent, the
// brighter the wave (sine -> saw, square, pulse), and the filter envelope bends it over time instead of
// filtering. Resonant presets use the resonant phase-distortion waves (a windowed cosine at a moving ratio),
// the FM layer becomes a ringing resonant wave, plucks a bend that relaxes as the note rings, and the choir
// three windowed cosines on the vowel's formants.
#pragma once
#include "Engine/HybridSynth.h"
#include "Engine/Clip.h"

namespace arp::PhaseDistSynth
{
juce::AudioBuffer<float> renderDry (const Clip& baked, const SynthParams&, double sampleRate, double tailSeconds);
}
