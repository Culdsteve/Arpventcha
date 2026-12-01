#pragma once
#include "ParamDesc.h"
#include <juce_dsp/juce_dsp.h>

namespace arp
{
struct FxParams
{
    // EQ
    float eqOn = 1, eqLowCut = 40, eqLowGain = 0, eqMidFreq = 1000, eqMidGain = 0, eqMidQ = 0.8f, eqHighGain = 0, eqHighCut = 18000;
    // Unison / ensemble
    float uniOn = 0, uniVoices = 3, uniDetune = 0.4f, uniWidth = 0.8f, uniMix = 0.4f;
    // Chorus
    float chOn = 1, chRate = 0.35f, chDepth = 0.35f, chMix = 0.3f;
    // Delay
    float dlOn = 1, dlSync = 1, dlTime = 3, dlMs = 450, dlFeedback = 0.4f, dlPingPong = 1, dlTone = 0.6f, dlMix = 0.25f;
    // Reverb
    float rvOn = 1, rvSize = 0.85f, rvDamp = 0.45f, rvWidth = 1, rvPreDelay = 30, rvMix = 0.35f;
    // master
    float masterGain = 0;

    static const std::vector<ParamDesc<FxParams>>& descriptors();
    static juce::StringArray delaySyncNames();
    static double delaySyncBeats (int index);
};

struct EqPreset { juce::String name; float lowCut, lowGain, midFreq, midGain, midQ, highGain, highCut; };

class FxChain
{
public:
    void prepare (double sampleRate, int blockSize);
    void reset();
    /** Process the stereo buffer in place. `bpm` drives tempo-synced delay. */
    void process (juce::AudioBuffer<float>&, const FxParams&, double bpm, bool fxEnabled);

    static const std::vector<EqPreset>& eqPresets();   // one per instrument category + utility
    static int eqPresetForCategory (const juce::String& category);

private:
    double sr = 44100;
    using Filter = juce::dsp::IIR::Filter<float>;
    std::array<Filter, 2> lowCut, lowShelf, mid, highShelf, highCut;
    FxParams lastEq {};
    bool eqDirty = true;
    void updateEq (const FxParams&);

    // ensemble
    juce::AudioBuffer<float> ensBuf;
    int ensWrite = 0;
    std::array<float, 6> ensPhase {};

    juce::dsp::Chorus<float> chorus;

    juce::AudioBuffer<float> dlBuf;
    int dlWrite = 0;
    float dlLpL = 0, dlLpR = 0;
    juce::SmoothedValue<float> dlTimeSmooth;

    juce::AudioBuffer<float> preBuf;
    int preWrite = 0;
    juce::Reverb reverb;
    juce::AudioBuffer<float> wet;
};
} // namespace arp
