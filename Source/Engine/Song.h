#pragma once
#include "Generator.h"

namespace arp
{
/** Song mode: a whole song (intro, verses, repeated chorus, bridge, ending) built around one main theme,
    with an arrangement that hands the melody, bass and counter parts in and out. */
namespace Song
{
    /** "Ballad", "Hero's Journey", ... The song's style is a Theme mood; the form comes from the seed. */
    juce::StringArray formNames();
    int formFor (juce::int64 seed);
    /** "Intro - Verse - Chorus - ..." */
    juce::String describe (int form);
    /** The sections of a form (Section values). */
    std::vector<Section> formSections (int form);
    /** Bars per section for a progression of `progressionLength` chords: whole chord cycles, at least 4 bars. */
    int sectionBars (int progressionLength);
    /** The parts a section plays (PartBits) for its `occurrence`-th appearance (0 = first). */
    int sectionParts (Section, int occurrence);

    /** Writes the song. Melody notes are already removed from bars where the melody rests;
        the caller builds bass / counter and filters them with Clip::applyArrangement. */
    Clip generate (const Clip& context, const GenParams& p);
}
} // namespace arp
