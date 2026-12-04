#pragma once
#include "Clip.h"

namespace arp
{
struct GenParams
{
    GenMode mode = GenMode::Arp;
    int style = 0;
    float density = 0.6f;   // 0..1
    float range = 0.4f;     // 0..1  -> 1..4 octaves
    int lengthBars = 4;     // 1..16
    juce::int64 seed = 1;
};

namespace Generator
{
    juce::StringArray arpStyles();
    juce::StringArray motifStyles();
    juce::StringArray stylesFor (GenMode m);

    /** Deterministic for a given seed: raising density adds notes rather than reshuffling. */
    Clip generate (const Clip& context, const GenParams& p);

    /** Random variation that keeps the identity of the clip (in-scale mutations). */
    Clip variation (const Clip& source, juce::Random& rng);

    int rangeOctaves (float range);

    /** Left hand that matches a right-hand clip: same key, scale, signature, bpm, progression and
        length, generated `octavesBelow` octaves lower with the left hand's own mode/style/density. */
    Clip generateLeftHand (const Clip& rightHand, const GenParams& p, int octavesBelow = 2);

    /** Remove notes at random (0..1). Seeded: a higher amount removes a superset of the notes. */
    void applyRests (Clip&, float amount, juce::int64 seed);
    /** Delete notes that start in the last `beats` of the clip so FX tails can ring out. */
    void applyLoopEnd (Clip&, double beats);
}
} // namespace arp
