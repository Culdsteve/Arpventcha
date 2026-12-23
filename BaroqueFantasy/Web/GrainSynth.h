// Aether: the granular synth of Baroque Fantasy.
// Every note is a cloud of short overlapping grains, each one slightly detuned, delayed and panned, some an
// octave or a twelfth up (shimmer). The grains read a single-cycle wave whose harmonics copy the instrument
// (a plucked string's comb of partials, an organ's ranks, a bowed saw, a bell's inharmonic partials), so every
// Arcana preset has an Aether twin with the same name: the same instrument heard as a granular cloud.
#pragma once
#include "ArcanaSynth.h"

namespace aether
{
/** The grain settings Aether derives from an Arcana preset (shown for reference; the render works them out). */
struct Cloud
{
    float grainMs = 80, density = 50, spray = 0.2f, shimmer = 0.1f, width = 0.6f;
};

Cloud cloudOf (const arcana::Params& p);

/** Renders note events into a stereo buffer of `total` samples, as Aether's version of the Arcana preset `p`. */
juce::AudioBuffer<float> render (const std::vector<arcana::Event>& events, const arcana::Params& p, double sampleRate, int total);
} // namespace aether
