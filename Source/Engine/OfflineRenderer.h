#pragma once
#include "ArpPlayer.h"
#include "HybridSynth.h"
#include "FxChain.h"

namespace arp
{
struct RenderOptions
{
    double sampleRate = 44100.0;
    int passes = 1;               // how many times the clip is played
    double tailSeconds = 4.0;     // reverb / release tail
    double speed = 1.0;
    bool fxEnabled = true;
    int chordType = -1;           // >= 0 renders the clip through chord-play mode with this chord
};

namespace OfflineRenderer
{
    /** Renders the clip through the built-in hybrid synth + FX chain. */
    juce::AudioBuffer<float> render (const Clip&, const SynthParams&, const FxParams&, const RenderOptions&);

    /** Writes .mp3 (embedded encoder) or .wav depending on the extension. */
    bool writeAudioFile (const juce::AudioBuffer<float>&, double sampleRate, const juce::File&);

    void normalise (juce::AudioBuffer<float>&, float peakDb = -1.0f);
}
} // namespace arp
