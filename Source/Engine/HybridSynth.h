#pragma once
#include "ParamDesc.h"
#include <juce_audio_basics/juce_audio_basics.h>
#include <array>

namespace arp
{
/** Flat parameter block for the hybrid subtractive / FM / physical-model / formant synth. */
struct SynthParams
{
    // subtractive
    float osc1Wave = 2, osc1Level = 0.7f, osc2Wave = 2, osc2Level = 0.4f, osc2Semi = 0, osc2Detune = 7;
    float subLevel = 0.0f, noiseLevel = 0.0f;
    float unisonVoices = 3, unisonDetune = 12, unisonSpread = 0.7f;
    // fm
    float fmLevel = 0, fmRatio = 2, fmIndex = 0.3f, fmDecay = 1.0f, fmFeedback = 0;
    // physical model (Karplus-Strong / struck bar)
    float pluckLevel = 0, pluckBright = 0.6f, pluckDecay = 0.9f, pluckBody = 0;
    // formant choir
    float choirLevel = 0, choirVowel = 0.2f, choirBreath = 0.2f;
    // filter
    float cutoff = 3000, resonance = 0.2f, filterEnv = 0.3f, keyTrack = 0.5f;
    float fAttack = 0.5f, fDecay = 1.5f, fSustain = 0.4f, fRelease = 2.0f;
    // amp
    float aAttack = 0.8f, aDecay = 1.0f, aSustain = 0.8f, aRelease = 3.0f;
    // modulation
    float lfoRate = 0.3f, lfoPitch = 3, lfoFilter = 0.15f, lfoAmp = 0.0f;
    float velSens = 0.6f, level = -6;

    static const std::vector<ParamDesc<SynthParams>>& descriptors();
};

class HybridVoice;

/** Polyphonic hybrid synthesiser (24 voices). Call setParams() once per block. */
class HybridSynth : public juce::Synthesiser
{
public:
    HybridSynth();
    void setParams (const SynthParams& p) { params = p; }
    const SynthParams& getParams() const { return params; }
    void prepare (double sampleRate, int blockSize);
    void panic();
private:
    SynthParams params;
};
} // namespace arp
