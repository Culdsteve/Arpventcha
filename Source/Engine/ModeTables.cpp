#include "ExtraModes.h"

// Arpventcha's moods (Theme), grooves and phrase styles.
namespace arp::ExtraModes
{
using V = std::vector<std::vector<double>>;

const std::vector<Feel>& moods()
{
    static const std::vector<Feel> m {
        //  name, description,
        //  light cells, busy cells,
        //  contour, step, leap, chromatic, tritone, register, vel, spread, accent, crescendo, length, swing, breath, sequence, accomp,
        //  scales, bpm, progressions
        { "Relaxing", "Slow, legato and stepwise in the middle register, soft dynamics over a warm pad",
          V { { 2, 2 }, { 3, 1 }, { 4 } }, V { { 1, 1, 2 }, { 2, 1, 1 }, { 1.5, 0.5, 2 } },
          Wave, 0.88f, 3, 0.0f, 0.0f, 0, 0.52f, 0.06f, 0.05f, 0.0f, 1.0f, 0.0f, 0.4f, 1, Pad,
          { "Major Pentatonic", "Lydian", "Major (Ionian)", "Yo" }, 64, 84, { "I vi ii V", "I ii I ii", "I iii vi V" } },
        { "Mysterious", "Zig-zagging fourths, a hint of chromatic colour and long open fifths underneath",
          V { { 3, 1 }, { 1.5, 2.5 }, { 2, 1, 1 } }, V { { 1, 0.5, 0.5, 2 }, { 0.5, 1, 0.5, 2 }, { 1.5, 0.5, 1, 1 } },
          Zigzag, 0.55f, 4, 0.15f, 0.06f, 0, 0.6f, 0.12f, 0.06f, 0.0f, 0.85f, 0.0f, 0.45f, 2, OpenFifth,
          { "Dorian", "Hirajoshi", "Whole Tone", "Egyptian (Suspended)", "Phrygian" }, 70, 96, { "i VII i VII", "i IV i VII", "i VI i VII" } },
        { "Spooky", "High plucked notes that fall, tritone leaps and chromatic slips over a ghostly drone",
          V { { 1, 1, 2 }, { 0.5, 0.5, 1, 2 }, { 1, 1, 1, 1 } }, V { { 0.5, 0.5, 0.5, 0.5, 1, 1 }, { 0.25, 0.25, 0.5, 1, 2 }, { 0.5, 0.5, 1, 0.5, 0.5, 1 } },
          Fall, 0.5f, 5, 0.3f, 0.18f, 12, 0.6f, 0.12f, 0.08f, 0.0f, 0.45f, 0.15f, 0.3f, -1, TritoneDrone,
          { "Hungarian Minor", "Harmonic Minor", "Whole Tone", "Double Harmonic" }, 84, 112, { "i iv i V", "i VI iv V", "i II i II" } },
        { "Suspense", "A pulsing ostinato with semitone neighbours that climbs a step every statement and grows louder",
          V { { 1, 1, 1, 1 } }, V { { 0.5, 0.5, 0.5, 0.5, 0.5, 0.5, 0.5, 0.5 }, { 0.25, 0.25, 0.5, 0.25, 0.25, 0.5, 0.5, 0.5, 0.5, 0.5 } },
          Pulse, 0.9f, 1, 0.35f, 0.0f, 0, 0.45f, 0.05f, 0.1f, 0.4f, 0.6f, 0.0f, 0.0f, 1, Pulse8,
          { "Phrygian", "Natural Minor", "Harmonic Minor" }, 96, 124, { "i i VI VII", "i II i II", "i iv i v" } },
        { "Whimsical", "Bouncy staccato with dotted skips, big leaps, chromatic grace notes and an oom-pah underneath",
          V { { 1, 0.5, 0.5, 2 }, { 0.75, 0.25, 1, 2 }, { 1, 1, 2 } }, V { { 0.75, 0.25, 0.75, 0.25, 1, 1 }, { 0.5, 0.5, 0.75, 0.25, 2 }, { 0.25, 0.25, 0.5, 1, 0.5, 1.5 } },
          Zigzag, 0.45f, 5, 0.22f, 0.0f, 12, 0.7f, 0.15f, 0.08f, 0.0f, 0.4f, 0.25f, 0.3f, 1, OomPah,
          { "Lydian", "Major (Ionian)", "Mixolydian", "Lydian Augmented" }, 104, 132, { "I ii V I", "I vi ii V", "I iii ii V" } },
        { "Nostalgic", "Sighing figures: a leap up, then a gentle fall onto the chord, over a soft broken chord",
          V { { 3, 1 }, { 2, 2 }, { 1.5, 0.5, 2 } }, V { { 1, 1, 1.5, 0.5 }, { 1.5, 0.5, 1, 1 }, { 0.5, 0.5, 1, 2 } },
          Sigh, 0.7f, 5, 0.05f, 0.0f, 0, 0.6f, 0.1f, 0.05f, 0.0f, 0.95f, 0.0f, 0.4f, -1, Broken,
          { "Mixolydian", "Major (Ionian)", "Dorian", "Major Pentatonic" }, 72, 92, { "I iii IV iv", "I V vi IV", "vi IV I V" } },
        { "Scary", "Low and dark: sudden loud accents, semitone clusters, tritones and long silences",
          V { { 4 }, { 3, 1 }, { 2, 2 } }, V { { 0.5, 0.5, 3 }, { 0.25, 0.25, 0.5, 3 }, { 1, 0.5, 0.5, 2 } },
          Fall, 0.4f, 6, 0.4f, 0.28f, -12, 0.66f, 0.25f, 0.2f, 0.1f, 0.9f, 0.0f, 0.55f, -1, LowCluster,
          { "Aeolian b5 (Locrian #2)", "Phrygian Dominant", "Hungarian Minor", "Dragon (Neapolitan Minor)" }, 60, 88, { "i II i II", "i i II i", "i iv II i" } },
        { "Happy", "Bright and high, climbing through the chord with a light swing and a bouncy bass",
          V { { 1, 1, 2 }, { 1, 1, 1, 1 }, { 2, 1, 1 } }, V { { 0.5, 0.5, 1, 0.5, 0.5, 1 }, { 0.5, 0.5, 0.5, 0.5, 1, 1 }, { 1, 0.5, 0.5, 1, 1 } },
          Rise, 0.5f, 4, 0.05f, 0.0f, 12, 0.78f, 0.1f, 0.08f, 0.05f, 0.7f, 0.2f, 0.2f, 1, OomPah,
          { "Major (Ionian)", "Major Pentatonic", "Mixolydian", "Lydian" }, 112, 138, { "I V vi ii", "I ii V I", "I vi ii V" } },
        { "Sad", "Slow falling lines and sighs in a low-middle register, quiet, over a sustained minor pad",
          V { { 4 }, { 3, 1 }, { 2, 2 } }, V { { 2, 1, 1 }, { 1.5, 0.5, 2 }, { 1, 1, 2 } },
          Fall, 0.82f, 3, 0.08f, 0.0f, 0, 0.5f, 0.08f, 0.04f, -0.05f, 1.0f, 0.0f, 0.4f, -1, Pad,
          { "Natural Minor", "Harmonic Minor", "Dorian", "Melodic Minor" }, 58, 78, { "i VI III VII", "i iv i v", "i VI iv v" } },
    };
    return m;
}

const std::vector<Groove>& grooves()
{
    static const std::vector<Groove> g {
        { "Four on the Floor", "Root on every beat with octave and fifth answers in between",  "R.r.8.r.R.r.5.r.", 0.0f,  0.6f, 0, true },
        { "Offbeat Skank",     "Chord stabs on every off-beat over a root on the one",        "R.*...*.r.*...*.", 0.0f,  0.5f, 0, true },
        { "Syncopated Funk",   "Sixteenth syncopation, ghost notes and a seventh at the end", "R..rg.8-.r5.g.7.", 0.0f,  0.7f, 0, true },
        { "Broken Beat",       "Off-kilter accents that never land where you expect",         "R..5..r...8..r3.", 0.0f,  0.8f, 0, true },
        { "Shuffle",           "Swung eighths walking root - fifth - octave - fifth",         "R.5.8.5.R.5.8.7.", 0.32f, 0.85f, 0, false },
        { "Tresillo",          "The 3 + 3 + 2 rhythm on root and octave",                     "R..r..8.R..r..5.", 0.0f,  0.8f, 0, true },
        { "Half-Time",         "One big hit, space, then a pickup into the next bar",         "R-------5---8.7.", 0.0f,  0.9f, 0, false },
        { "Pulse Ostinato",    "Driving sixteenths alternating the root with fifth and octave", "R5r8r5r8R5r8r5r7", 0.0f, 0.55f, 0, true },
    };
    return g;
}

const std::vector<PhraseStyle>& phraseStyles()
{
    static const std::vector<PhraseStyle> p {
        { QuestionReply, { "Question & Reply", "Two-bar question ending open on the fifth, answered by a reply that starts the same and comes home",
          V { { 2, 2 }, { 1.5, 0.5, 2 }, { 3, 1 } }, V { { 1, 1, 2 }, { 1, 0.5, 0.5, 2 }, { 0.5, 0.5, 1, 2 } },
          Arch, 0.75f, 3, 0.04f, 0.0f, 0, 0.7f, 0.1f, 0.08f, 0.0f, 0.9f, 0.0f, 0.6f, 0, OpenFifth, {}, 0, 0, {} } },
        { Sentence, { "Sentence", "Idea, the idea a step higher, then a busier continuation that runs to a cadence (1 + 1 + 2 bars)",
          V { { 2, 2 }, { 1, 1, 2 }, { 3, 1 } }, V { { 1, 1, 1, 1 }, { 0.5, 0.5, 1, 2 }, { 1, 0.5, 0.5, 1, 1 } },
          Arch, 0.75f, 3, 0.04f, 0.0f, 0, 0.7f, 0.1f, 0.08f, 0.05f, 0.85f, 0.0f, 0.6f, 0, NoAccomp, {}, 0, 0, {} } },
        { RisingLine, { "Rising Line", "Every two bars a line climbs to the fifth; the last one reaches the octave",
          V { { 1, 1, 2 }, { 2, 1, 1 } }, V { { 0.5, 0.5, 1, 2 }, { 1, 0.5, 0.5, 2 } },
          Rise, 0.85f, 2, 0.03f, 0.0f, 0, 0.66f, 0.08f, 0.06f, 0.15f, 0.9f, 0.0f, 0.5f, 0, NoAccomp, {}, 0, 0, {} } },
        { FallingLine, { "Falling Line", "Lines that descend from the top to settle on the tonic",
          V { { 2, 2 }, { 1, 1, 2 } }, V { { 1, 1, 1, 1 }, { 0.5, 0.5, 1, 2 } },
          Fall, 0.85f, 2, 0.03f, 0.0f, 0, 0.66f, 0.08f, 0.06f, -0.1f, 0.95f, 0.0f, 0.5f, 0, NoAccomp, {}, 0, 0, {} } },
        { LongBreath, { "Long Breath", "One long legato four-bar phrase that rises and falls in a single breath",
          V { { 4 }, { 3, 1 }, { 2, 2 } }, V { { 2, 2 }, { 1.5, 0.5, 2 }, { 2, 1, 1 } },
          Wave, 0.85f, 3, 0.02f, 0.0f, 0, 0.6f, 0.06f, 0.04f, 0.0f, 1.0f, 0.0f, 0.9f, 0, Pad, {}, 0, 0, {} } },
        { Sequence, { "Sequence", "A one-bar figure repeated a step lower every bar, then a cadence",
          V { { 1, 1, 2 }, { 1.5, 0.5, 2 } }, V { { 0.5, 0.5, 0.5, 0.5, 2 }, { 1, 0.5, 0.5, 2 } },
          Arch, 0.8f, 3, 0.05f, 0.0f, 0, 0.7f, 0.08f, 0.08f, 0.0f, 0.85f, 0.0f, 0.3f, 0, NoAccomp, {}, 0, 0, {} } },
        { Echo, { "Echo Phrase", "A two-bar call, then its echo an octave up and softer",
          V { { 2, 2 }, { 1, 1, 2 } }, V { { 1, 0.5, 0.5, 2 }, { 0.5, 0.5, 1, 2 } },
          Arch, 0.7f, 4, 0.05f, 0.0f, 0, 0.72f, 0.08f, 0.08f, 0.0f, 0.8f, 0.0f, 0.6f, 0, NoAccomp, {}, 0, 0, {} } },
        { BalladPeriod, { "Ballad Period", "A four-bar question on the fifth and a four-bar answer home, slow and singing",
          V { { 4 }, { 3, 1 }, { 2, 2 } }, V { { 2, 1, 1 }, { 1.5, 0.5, 2 }, { 1, 1, 2 } },
          Arch, 0.8f, 3, 0.03f, 0.0f, 0, 0.62f, 0.08f, 0.05f, 0.0f, 1.0f, 0.0f, 0.6f, 0, Broken, {}, 0, 0, {} } },
    };
    return p;
}
} // namespace arp::ExtraModes
