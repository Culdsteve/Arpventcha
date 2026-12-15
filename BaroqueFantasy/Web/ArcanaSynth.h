// Arcana: the synth of Baroque Fantasy, made for baroque instruments and magical sounds.
// Each voice mixes four sound models (plucked string, organ pipe, bow / reed, FM bell) and a "magic"
// layer (a shimmer of high partials that blooms over the note, fairy-dust sparkles, ensemble, tremolo),
// then an amplitude envelope and a filter with its own envelope.
#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <vector>

namespace arcana
{
struct Params
{
    // how much of each model
    float pluck = 0, pipe = 0, bow = 0, bell = 0;

    // plucked string (Karplus-Strong)
    float plDecay = 4.0f;    // seconds to -60 dB at middle C (shorter above, longer below)
    float plBright = 0.7f;   // 0..1: excitation and string brightness
    float plPos = 0.13f;     // pluck position along the string (0.05..0.5)
    float plClick = 0.25f;   // the quill's click and the damper's thump
    float plOct = 0.0f;      // a second string an octave up (a harpsichord's 4' choir)
    float plDamp = 0.08f;    // seconds to -60 dB once the key is released
    float plBody = 0.0f;     // wooden body resonance (lutes, theorbo)

    // organ pipe (additive ranks: sub, 8', 4', 2 2/3', 2', 1 3/5', 1')
    float rSub = 0, r8 = 1, r4 = 0, r223 = 0, r2 = 0, r135 = 0, r1 = 0;
    float chiff = 0.2f;      // the breathy spit of a pipe speaking
    float wind = 0.0f;       // steady breath noise
    float reed = 0.0f;       // a buzzing reed rank (regal)

    // bow / reed (band-limited saw and pulse through two formants)
    float bwPulse = 0.0f;    // 0 saw .. 1 pulse
    float bwWidth = 0.5f;    // pulse width
    float bwF1 = 900, bwF2 = 2800, bwFormant = 0.5f, bwQ = 4;
    float bwNoise = 0.03f;   // bow hair / breath

    // bell (two-operator FM)
    float blRatio = 3.5f, blIndex = 2.0f, blDecay = 2.0f, blIdxDecay = 0.4f, blInharm = 0.0f;

    // magic
    float shimmer = 0, shimmerTime = 1.0f, sparkle = 0, ensemble = 0, tremolo = 0, tremRate = 4.5f;

    // envelope, filter, vibrato, level
    float attack = 0.005f, decay = 0.3f, sustain = 1.0f, release = 0.2f;
    float cutoff = 9000, reso = 0.1f, fEnv = 0.0f, fDecay = 0.3f, keyTrack = 0.5f;
    float vibDepth = 0, vibRate = 5.2f, vibDelay = 0.35f;   // cents
    float velSens = 0.6f, level = 0.0f, spread = 0.4f;      // level in dB

    int gm = 6;              // General MIDI program for MIDI exports
};

struct Event { int sample; bool on; int pitch; float velocity; };

/** A preset: its family (category), the instrument it is a variant of (group), and its settings. */
struct Preset { juce::String name, category; Params p; juce::String group; };

const std::vector<Preset>& presets();
const Preset& find (const juce::String& name);
juce::StringArray categories();

/** Renders note events (sample positions from 0) into a stereo buffer of `total` samples. */
juce::AudioBuffer<float> render (const std::vector<Event>& events, const Params& p, double sampleRate, int total);
} // namespace arcana
