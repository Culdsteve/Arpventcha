#pragma once
#include "Clip.h"

namespace arp
{
/** Song sections: the generated MIDI is shaped to fit the part of the song. */
enum class Section { Free = 0, Intro, Verse, PreChorus, Chorus, Bridge, Breakdown, BuildUp, Interlude, Outro, Ending };

struct GenParams
{
    GenMode mode = GenMode::Arp;
    int style = 0;
    float density = 0.6f;   // 0..1
    float range = 0.4f;     // 0..1  -> 1..4 octaves
    int lengthBars = 4;     // 1..16
    juce::int64 seed = 1;
    int section = 0;        // Section (0 = Free: no shaping)
};

namespace Generator
{
    juce::StringArray arpStyles();
    juce::StringArray motifStyles();
    /** Arp: arpeggio patterns; Motif: motif shapes; Theme: moods; Groove: riffs; Phrase: phrase forms. */
    juce::StringArray stylesFor (GenMode m);
    /** "Arpeggio", "Motif", "Theme", "Groove", "Phrase" (index = GenMode). */
    juce::StringArray modeNames();
    /** The dice's pick among the five modes. */
    GenMode randomMode (juce::Random&);
    /** "Arp", "Motif", "Theme", "Groove", "Phrase". */
    juce::String modeShortName (GenMode m);

    /** Deterministic for a given seed: raising density adds notes rather than reshuffling. */
    Clip generate (const Clip& context, const GenParams& p);

    /** Random variation that keeps the identity of the clip (in-scale mutations). */
    Clip variation (const Clip& source, juce::Random& rng);

    int rangeOctaves (float range);

    /** "Free", "Intro", "Verse", ... (index = Section). */
    juce::StringArray sectionNames();

    /** A bass line that matches the clip: the chord root on every bar's downbeat, plus root / fifth / octave
        on the beats where the melody has an onset. Kept under the melody. Deterministic. */
    std::vector<Note> makeBass (const Clip&);

    /** Remove notes at random (0..1). Seeded: a higher amount removes a superset of the notes. */
    void applyRests (Clip&, float amount, juce::int64 seed);
    /** Delete notes that start in the last `beats` of the clip so FX tails can ring out. */
    void applyLoopEnd (Clip&, double beats);
}
} // namespace arp
