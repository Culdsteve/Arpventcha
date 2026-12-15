#include "BaroqueComposer.h"
#include "Engine/Theory.h"
#include <map>
#include <cmath>

namespace bq
{
juce::String trackName (int t)
{
    static const char* n[] = { "Melody", "Magic Arpeggios", "Continuo", "Bass" };
    return n[juce::jlimit (0, NumTracks - 1, t)];
}
juce::String trackId (int t)
{
    static const char* n[] = { "melody", "magic", "continuo", "bass" };
    return n[juce::jlimit (0, NumTracks - 1, t)];
}

enum FormId { Prelude, Invention, Minuet, Gavotte, Bourree, Sarabande, Gigue, Chaconne, Air, Toccata, Concerto, Courante };

const std::vector<FormDef>& forms()
{
    static const std::vector<FormDef> f {
        { "Prelude", "Broken chords flowing over slow harmonies: an opening, a sequence round the circle of fifths that moves to a new key, a return, a long dominant pedal and a close over the tonic.",
          4, 4, 72, 0, "Glass Flute", "Starlight Harp", "Chamber Organ", "Organ Pedal 16'" },
        { "Invention", "Two voices in imitation: the melody states a subject and the bass answers it a bar later; episodes in sequence; the subject in the new key, led by the bass; the subject home again.",
          4, 4, 84, 7, "Grand Harpsichord", "Wizard's Celesta", "Lute Stop Harpsichord", "Single Manual Harpsichord" },
        { "Minuet", "A courtly dance in 3/4, in two halves played twice each (A A B B): the first half moves to the dominant (or the relative major), the second comes home.",
          3, 4, 132, 3, "Baroque Violin", "Wizard's Celesta", "Grand Harpsichord", "Continuo Cello" },
        { "Gavotte", "A graceful dance in 4/4 with even steps and a chord change every half bar, in two repeated halves.",
          4, 4, 112, 1, "Sylvan Recorder", "Fairy Dust Arp", "Grand Harpsichord", "Viola da Gamba" },
        { "Bourrée", "A quick, bright dance with running quavers and a busy bass, in two repeated halves.",
          4, 4, 138, 0, "Baroque Oboe", "Pixie Plucks", "Single Manual Harpsichord", "Bassoon" },
        { "Sarabande", "A slow and noble dance in 3/4 with the weight on the second beat, in two repeated halves.",
          3, 4, 60, 5, "Viola da Gamba", "Arcane Glass", "Theorbo", "Violone" },
        { "Gigue", "A leaping dance in 6/8, in two repeated halves.",
          6, 8, 150, 6, "Traverso Flute", "Starlight Harp", "Grand Harpsichord", "Continuo Cello" },
        { "Chaconne", "Variations over a ground bass that repeats all the way through (a lament, La Folia or a stepping line), growing richer with each variation.",
          3, 4, 76, 4, "Violin Consort", "Sylph Bells", "Grand Harpsichord", "Continuo Cello" },
        { "Air", "A slow, singing melody over a steady bass, in two repeated halves.",
          4, 4, 66, 2, "Baroque Violin", "Moonbeam Bells", "Chamber Organ", "Continuo Cello" },
        { "Toccata", "A virtuoso organ piece: flourishes over a pedal, a fugal passage, sequences, a dominant pedal and a grand close.",
          4, 4, 100, 4, "Full Plenum", "Crystal Bells", "Chamber Organ", "Organ Pedal 16'" },
        { "Concerto", "Ritornello form: the band's theme returns between solo episodes, where the magic arpeggios take the lead.",
          4, 4, 116, 0, "Violin Consort", "Fairy Dust Arp", "Grand Harpsichord", "Violone" },
        { "Courante", "A running dance in 3/4, in two repeated halves.",
          3, 4, 120, 1, "Traverso Flute", "Enchanted Harp", "Grand Harpsichord", "Viola da Gamba" },
    };
    return f;
}

const std::vector<MagicDef>& magicStyles()
{
    // figure, step (beats), span (octaves), colour, gate, register shift, velocity shape, note length (0: auto)
    struct D { const char* name; int fig; double step; int span; int colour; int gate; int reg; int vel; double len; };
    static const D d[] = {
        // the first eight keep their places (saved ideas refer to them by number)
        { "Starlight Ripples",        FRipple,   0.25,   2, ColTriad, GateDensity, 0, VelSwell, 0 },
        { "Fairy Cascade",            FCascade,  0.125,  2, ColTriad, GateEveryOther, 0, VelDecay, 0 },
        { "Crystal Spiral",           FSpiral,   1.0/6,  2, ColNinth, GateDensity, 0, VelSwell, 0 },
        { "Moonlit Broken Chords",    FAlberti,  0.25,   1, ColTriad, GateDensity, 0, VelAccent, 0 },
        { "Wizard Sweeps",            FSweep,    1.0/12, 3, ColTriad, GateChord, 0, VelSwell, 0 },
        { "Glimmer Tremolo",          FTremolo,  0.125,  1, ColTriad, GateDensity, 0, VelSwell, 0.2 },
        { "Harp of the Fae",          FRipple,   1.0/3,  2, ColTriad, GateDensity, 0, VelSwell, 0.6 },
        { "Celestial Echo",           FEcho,     0.5,    2, ColTriad, GateAlways, 24, VelSwell, 0.45 },
        // ripples
        { "Moonwater Ripples",        FRipple,   1.0/3,  1, ColSixth, GateAlways, -5, VelSwell, 0 },
        { "Comet Ripples",            FRipple,   0.125,  2, ColTriad, GateEveryOther, 0, VelAccent, 0 },
        { "Aurora Ripples",           FRipple,   1.0/6,  2, ColNinth, GateDensity, 0, VelSwell, 0 },
        { "Dewdrop Ripples",          FRipple,   0.5,    1, ColNinth, GateAlways, 7, VelSoft, 0.7 },
        // rising
        { "Rising Embers",            FAscend,   0.25,   2, ColTriad, GateDensity, 0, VelSwell, 0 },
        { "Skyward Steps",            FAscend,   0.5,    1, ColNinth, GateAlways, 0, VelSoft, 0.8 },
        { "Lantern Climb",            FAscend,   1.0/3,  2, ColSixth, GateDensity, 0, VelAccent, 0 },
        { "Phoenix Ascent",           FAscend,   0.125,  3, ColTriad, GateEveryOther, 0, VelSwell, 0 },
        { "Dawn Stair",               FAscend,   1.0/6,  1, ColSeventh, GateDensity, 5, VelSwell, 0 },
        // falling
        { "Falling Stars",            FDescend,  0.25,   2, ColTriad, GateDensity, 0, VelDecay, 0 },
        { "Willow Rain",              FDescend,  1.0/3,  2, ColSixth, GateAlways, 0, VelSwell, 0 },
        { "Snowfall",                 FDescend,  0.5,    1, ColNinth, GateAlways, 12, VelSoft, 0.9 },
        { "Meteor Shower",            FDescend,  0.125,  3, ColTriad, GateEveryOther, 0, VelDecay, 0 },
        { "Feather Drift",            FDescend,  1.0/6,  1, ColSeventh, GateDensity, 0, VelSoft, 0 },
        // cascades
        { "Waterfall of Light",       FCascade,  1.0/6,  2, ColNinth, GateDensity, 0, VelDecay, 0 },
        { "Silver Rainfall",          FCascade,  0.25,   2, ColTriad, GateHalfBar, 0, VelDecay, 0 },
        { "Crystal Torrent",          FCascade,  1.0/12, 3, ColTriad, GateEveryOther, 0, VelAccent, 0 },
        { "Petal Cascade",            FCascade,  1.0/3,  2, ColSixth, GateHalfBar, 5, VelSoft, 0 },
        // spirals
        { "Galaxy Spiral",            FSpiral,   0.25,   2, ColTriad, GateDensity, 0, VelSwell, 0 },
        { "Whirlwind Spiral",         FSpiral,   0.125,  2, ColTriad, GateEveryOther, 0, VelAccent, 0 },
        { "Seashell Spiral",          FSpiral,   1.0/3,  2, ColSixth, GateAlways, -5, VelSwell, 0 },
        { "Rune Spiral",              FSpiral,   1.0/6,  2, ColSeventh, GateDensity, 0, VelSwell, 0 },
        // broken chords
        { "Clockwork Alberti",        FAlberti,  0.125,  1, ColTriad, GateEveryOther, 0, VelAccent, 0 },
        { "Lullaby Alberti",          FAlberti,  0.5,    1, ColSixth, GateAlways, 0, VelSoft, 0.8 },
        { "Courtly Broken Chords",    FAlberti,  1.0/3,  1, ColTriad, GateAlways, -5, VelAccent, 0 },
        { "Music-Box Alberti",        FAlberti,  0.25,   1, ColNinth, GateDensity, 12, VelSoft, 0 },
        // sweeps
        { "Dragonwing Sweeps",        FSweep,    1.0/16, 2, ColTriad, GateChord, 0, VelAccent, 0 },
        { "Comet Trails",             FSweep,    1.0/12, 2, ColNinth, GateHalfBar, 0, VelSwell, 0 },
        { "Portal Sweeps",            FSweep,    1.0/12, 3, ColSeventh, GateChord, 0, VelSwell, 0 },
        { "Thunderbird Sweeps",       FSweep,    1.0/16, 3, ColTriad, GateBar, -5, VelAccent, 0 },
        // shimmers
        { "Firefly Shimmer",          FTremolo,  1.0/12, 1, ColTriad, GateDensity, 7, VelSoft, 0.15 },
        { "Candle Flicker",           FTremolo,  1.0/6,  1, ColSixth, GateAlways, 0, VelSwell, 0.25 },
        { "Frost Shimmer",            FTremolo,  0.125,  1, ColNinth, GateHalfBar, 12, VelSwell, 0.2 },
        { "Heartbeat Trill",          FTremolo,  0.25,   1, ColTriad, GateEveryOther, 0, VelAccent, 0.3 },
        // pendulums (a held note alternating with a moving line)
        { "Bariolage Bells",          FPendulum, 0.25,   2, ColTriad, GateDensity, 0, VelAccent, 0 },
        { "Pendulum of Ages",         FPendulum, 1.0/3,  2, ColSixth, GateAlways, 0, VelSwell, 0 },
        { "Fountain Pendulum",        FPendulum, 0.125,  2, ColTriad, GateEveryOther, 0, VelSwell, 0 },
        { "Starlight Bariolage",      FPendulum, 1.0/6,  2, ColNinth, GateDensity, 0, VelSwell, 0 },
        { "Clocktower Pendulum",      FPendulum, 0.5,    1, ColTriad, GateAlways, -5, VelSoft, 0.8 },
        // echoes of the melody
        { "Canyon Echo",              FEcho,     0.75,   2, ColTriad, GateAlways, 12, VelSwell, 0.5 },
        { "Mirror Echo",              FEcho,     0.25,   2, ColTriad, GateAlways, 12, VelAccent, 0.3 },
        { "Spirit Echo",              FEcho,     1.0/3,  2, ColNinth, GateAlways, 19, VelSoft, 0.5 },
        { "Distant Choir Echo",       FEcho,     1.0,    2, ColSixth, GateAlways, 24, VelSoft, 0.9 },
        // octave leaps
        { "Leaping Sprites",          FLeap,     0.25,   2, ColTriad, GateDensity, 0, VelAccent, 0 },
        { "Gemstone Leaps",           FLeap,     1.0/3,  2, ColNinth, GateAlways, 0, VelSwell, 0 },
        { "Moonbounce",               FLeap,     0.5,    2, ColTriad, GateAlways, -5, VelSoft, 0.7 },
        { "Pixie Hops",               FLeap,     0.125,  2, ColTriad, GateEveryOther, 5, VelAccent, 0 },
        { "Starhopper",               FLeap,     1.0/6,  2, ColSeventh, GateDensity, 0, VelSwell, 0 },
        // zigzags (two up, one back)
        { "Zigzag Lightning",         FZigzag,   0.125,  2, ColTriad, GateEveryOther, 0, VelAccent, 0 },
        { "Will-o'-the-Wisp",         FZigzag,   0.25,   2, ColNinth, GateDensity, 0, VelSwell, 0 },
        { "Fox-Trail Zigzag",         FZigzag,   1.0/3,  2, ColTriad, GateAlways, 0, VelSwell, 0 },
        { "Bramble Zigzag",           FZigzag,   1.0/6,  2, ColSixth, GateDensity, -5, VelAccent, 0 },
        { "Kite Zigzag",              FZigzag,   0.5,    2, ColNinth, GateAlways, 7, VelSoft, 0.7 },
        // sparkles (scattered notes of the chord)
        { "Fairy Dust",               FSparkle,  0.25,   2, ColNinth, GateAlways, 7, VelSoft, 0.5 },
        { "Stardust Scatter",         FSparkle,  0.125,  2, ColTriad, GateAlways, 7, VelSoft, 0.35 },
        { "Glowworm Sparks",          FSparkle,  0.5,    2, ColSixth, GateAlways, 0, VelSwell, 0.8 },
        { "Ember Sparks",             FSparkle,  1.0/6,  2, ColSeventh, GateDensity, 0, VelAccent, 0.3 },
        { "Snowglobe Sparkle",        FSparkle,  1.0/3,  3, ColNinth, GateAlways, 12, VelSoft, 0.6 },
        // chimes (a ringing bell pattern)
        { "Tower Chimes",             FChime,    0.5,    2, ColTriad, GateAlways, 0, VelAccent, 1.0 },
        { "Elven Chimes",             FChime,    0.25,   2, ColNinth, GateDensity, 7, VelSwell, 0.6 },
        { "Temple Chimes",            FChime,    1.0,    2, ColSixth, GateAlways, -5, VelSoft, 1.8 },
        { "Windchime Drift",          FChime,    1.0/3,  2, ColNinth, GateDensity, 12, VelSoft, 0.8 },
        { "Silver Bell Peals",        FChime,    0.125,  2, ColTriad, GateHalfBar, 0, VelDecay, 0.4 },
        // rolled chords
        { "Rolled Starlight",         FRoll,     1.0/16, 2, ColNinth, GateBar, 0, VelSwell, 0 },
        { "Harp Strums",              FRoll,     0.05,   2, ColTriad, GateAlways, -5, VelAccent, 0 },
        { "Lute Strums",              FRoll,     0.04,   1, ColTriad, GateEveryOther, -7, VelAccent, 0 },
        { "Grand Arpeggiando",        FRoll,     0.08,   3, ColTriad, GateBar, -5, VelSwell, 0 },
        { "Crystal Rolls",            FRoll,     1.0/12, 2, ColNinth, GateHalfBar, 5, VelSoft, 0 },
        // pedal points (a ringing top note over a falling line)
        { "Lighthouse Pedal",         FPedal,    0.25,   2, ColTriad, GateDensity, 0, VelSwell, 0 },
        { "Bell-Tower Pedal",         FPedal,    1.0/3,  2, ColSixth, GateAlways, 0, VelAccent, 0 },
        { "Spinning Wheel",           FPedal,    0.125,  2, ColTriad, GateEveryOther, 0, VelSwell, 0 },
        { "Moonbeam Pedal",           FPedal,    0.5,    2, ColNinth, GateAlways, 7, VelSoft, 0.8 },
        { "Lark Pedal",               FPedal,    1.0/6,  2, ColSeventh, GateDensity, 5, VelSwell, 0 },
    };
    static const std::vector<MagicDef> list = []
    {
        static const char* groups[] = { "Ripples", "Rising", "Falling", "Cascades", "Spirals", "Broken Chords", "Sweeps", "Shimmers",
                                        "Pendulums", "Echoes", "Octave Leaps", "Zigzags", "Sparkles", "Chimes", "Rolled Chords", "Pedal Points" };
        static const char* figure[] = {
            "Notes rippling up and down the chord",
            "Notes climbing up the chord, starting again from the bottom",
            "Notes falling down the chord, starting again from the top",
            "Quick runs tumbling down from the top of the chord, then a breath",
            "Notes spiralling upward through the chord (one up, two up, one back)",
            "Broken chords (low, high, middle, high)",
            "A fast sweep up to a ringing top note, then scattered sparks",
            "Two notes of the chord shimmering in a fast tremolo",
            "A held note alternating with a line moving through the chord",
            "The melody's notes echoed high above",
            "Each note of the chord answered an octave up",
            "A zigzag through the chord: two steps up, one back",
            "Notes of the chord scattered like sparks",
            "A ringing bell pattern from the top of the chord",
            "The chord rolled quickly from bottom to top and left ringing",
            "A ringing top note over a line falling through the chord",
        };
        auto rhythm = [] (double s)
        {
            if (s < 0.07) return "very fast";
            if (s < 0.1) return "fast triplet 32nd-note";
            if (s < 0.14) return "32nd-note";
            if (s < 0.18) return "triplet 16th-note";
            if (s < 0.3) return "16th-note";
            if (s < 0.4) return "triplet 8th-note";
            if (s < 0.6) return "8th-note";
            if (s < 0.8) return "dotted 8th-note";
            return "quarter-note";
        };
        static const char* colours[] = { "", ", with an added ninth", ", with an added sixth", ", with the seventh" };
        static const char* gates[] = { " (more often with more density)", " on every beat", " on every other beat", " at the start and the middle of each bar",
                                       " at each new chord", " once a bar" };
        std::vector<MagicDef> v;
        for (auto& x : d)
        {
            MagicDef m;
            m.name = x.name;
            m.group = groups[x.fig];
            m.fig = x.fig; m.step = x.step; m.span = x.span; m.colour = x.colour; m.gate = x.gate; m.reg = x.reg; m.vel = x.vel; m.len = x.len;
            juce::String s = figure[x.fig];
            if (x.fig == FEcho) s << " (" << (x.reg == 24 ? "two octaves" : x.reg == 19 ? "an octave and a fifth" : "an octave") << " up)";
            else if (x.fig == FRoll) s << ", " << (x.step < 0.06 ? "strummed" : "rolled") << gates[x.gate];
            else s << ", in " << rhythm (x.step) << "s" << gates[x.gate];
            if (x.fig != FEcho) s << ", over " << (x.span == 1 ? "one octave" : x.span == 2 ? "two octaves" : "three octaves") << colours[x.colour];
            if (x.reg > 0 && x.fig != FEcho) s << ", up high";
            if (x.reg < 0) s << ", lower down";
            m.description = s + ".";
            v.push_back (m);
        }
        return v;
    }();
    return list;
}

const std::vector<int>& scaleChoices()
{
    static const std::vector<int> c = []
    {
        std::vector<int> v;
        const auto& s = arp::Theory::scales();
        for (int i = 0; i < (int) s.size(); ++i) if (s[(size_t) i].steps.size() == 7) v.push_back (i);
        return v;
    }();
    return c;
}

namespace
{
// ============================================================================ plans
enum Role { Open, Sequence, Return, Pivot, Ground, PedalV, PedalI };
enum Cad { NoCad, PAC, HC, DC, Final };
enum Texture { TexNormal = 0, TexSubjectMel = 1, TexSubjectBass = 2, TexSolo = 4, TexFlourish = 8 };

struct PhrasePlan { int bars = 4; bool modKey = false; Role role = Open; Cad cad = PAC; };
struct SectionPlan { juce::String label; std::vector<PhrasePlan> phrases; float intensity = 0.7f; int texture = TexNormal; int variation = 0; };

int chordsPerBar (int form)
{
    switch (form)
    {
        case Gavotte: case Bourree: case Invention: case Air: case Concerto: return 2;
        default: return 1;
    }
}

bool minorish (int scale)
{
    const auto& s = arp::Theory::scales()[(size_t) scale].steps;
    return s.size() > 2 && s[2] == 3;
}

int groundBars (int choice) { static const int b[] = { 4, 8, 8, 4 }; return b[choice % 4]; }

std::vector<SectionPlan> planOf (int form, juce::Random& r, int groundChoice)
{
    std::vector<SectionPlan> v;
    auto binary = [&] (int bars)
    {
        SectionPlan a { "A", { { bars, false, Open, HC }, { bars, true, Pivot, PAC } }, 0.65f };
        SectionPlan b { "B", { { bars, true, Sequence, r.nextFloat() < 0.5f ? HC : DC }, { bars, false, Return, PAC } }, 0.85f };
        v = { a, a, b, b };
        v[2].label = v[3].label = "B";
    };
    switch (form)
    {
        case Prelude:
            v = { { "Opening", { { 4, false, Open, NoCad } }, 0.55f },
                  { "Sequence", { { 4, false, Sequence, NoCad }, { 4, true, Pivot, PAC } }, 0.75f },
                  { "Return", { { 4, false, Return, HC } }, 0.7f },
                  { "Pedal", { { 4, false, PedalV, HC } }, 0.9f },
                  { "Close", { { 4, false, PedalI, Final } }, 0.6f } };
            break;
        case Invention:
            v = { { "Subject", { { 4, false, Open, NoCad } }, 0.65f, TexSubjectMel },
                  { "Episode", { { 4, true, Pivot, PAC } }, 0.75f },
                  { "Answer", { { 4, true, Open, HC } }, 0.75f, TexSubjectBass },
                  { "Episode 2", { { 4, false, Sequence, HC } }, 0.85f },
                  { "Subject home", { { 4, false, Open, Final } }, 0.8f, TexSubjectMel } };
            break;
        case Chaconne:
        {
            const int n = groundBars (groundChoice) == 8 ? 6 : 8;
            for (int k = 0; k < n; ++k)
                v.push_back ({ "Var " + juce::String (k + 1), { { 0, false, Ground, k == n - 1 ? Final : NoCad } },
                               0.45f + 0.55f * (float) k / (float) (n - 1), TexNormal, k * 8 / n });
            break;
        }
        case Toccata:
            v = { { "Flourish", { { 2, false, PedalI, NoCad } }, 0.9f, TexFlourish },
                  { "Fugato", { { 4, false, Open, NoCad } }, 0.7f, TexSubjectMel },
                  { "Episode", { { 4, false, Sequence, HC } }, 0.8f },
                  { "Pedal", { { 4, false, PedalV, HC } }, 0.9f, TexFlourish },
                  { "Close", { { 4, false, Return, Final } }, 1.0f, TexFlourish } };
            break;
        case Concerto:
            v = { { "Ritornello", { { 4, false, Open, PAC } }, 0.85f },
                  { "Solo 1", { { 4, true, Pivot, PAC } }, 0.7f, TexSolo },
                  { "Ritornello (V)", { { 4, true, Open, PAC } }, 0.85f },
                  { "Solo 2", { { 4, false, Sequence, HC } }, 0.75f, TexSolo },
                  { "Ritornello", { { 4, false, Open, PAC } }, 0.85f } };
            break;
        case Sarabande: case Air: binary (4); break;
        default: binary (4); break;
    }
    juce::ignoreUnused (r);
    return v;
}

// ============================================================================ harmony
struct Token { int degree = 0; bool applied = false; int inversion = 0; };

std::vector<Token> parse (const juce::String& text)
{
    std::vector<Token> v;
    for (auto& w : juce::StringArray::fromTokens (text, " ", ""))
    {
        Token t;
        auto s = w;
        if (s.startsWith ("A")) { t.applied = true; s = s.substring (1); }
        t.degree = s.upToFirstOccurrenceOf ("/", false, false).getIntValue();
        if (s.contains ("/")) t.inversion = s.fromFirstOccurrenceOf ("/", false, false).getIntValue();
        v.push_back (t);
    }
    return v;
}

juce::String pick (juce::Random& r, std::initializer_list<const char*> options)
{
    std::vector<const char*> o (options);
    return o[(size_t) r.nextInt ((int) o.size())];
}

/** The chord slots of a phrase: its role's schema, then its cadence. */
std::vector<Token> phraseTokens (const PhrasePlan& ph, int slots, int pivotDegree, bool minor, juce::Random& r, int groundChoice)
{
    juce::String body, cad;
    const bool two = slots >= ph.bars * 2;
    switch (ph.cad)
    {
        case PAC: case Final: cad = two ? pick (r, { "1/1 4 0 0", "0/2 4 0 0", "3 4 0 0" }) : "4 0"; break;
        case HC:  cad = two ? (minor && r.nextFloat() < 0.4f ? juce::String ("0 3/1 4 4") : pick (r, { "0 1/1 4 4", "3 A4 4 4" })) : "4"; break;
        case DC:  cad = two ? juce::String ("1/1 4 5 5") : "4 5"; break;
        case NoCad: break;
    }
    switch (ph.role)
    {
        case Open:     body = pick (r, { "0 4 0 3", "0 3 4 0", "0 0 3 4", "0 5 3 4", "0 4 5 2 3 0 3 4", "0 1/1 4 0" }); break;
        case Sequence: body = pick (r, { "0 3 6 2 5 1 4 0", "A3 3 A4 4", "A1 1 4 0", "0 5 3 1 4 0", "5 1 4 0 3 6 2 5" }); break;
        case Return:   body = pick (r, { "4 0 3 4", "4 0 1/1 4", "4 5 1 4", "4 0 3 0" }); break;
        case Pivot:    body = juce::String (pivotDegree) + " " + pick (r, { "1 4 0", "3 4 0", "A4 4 0", "5 1 4" }); break;
        case PedalV:   body = "4 0/2 4 1/1 4 0/2 4 4"; break;
        case PedalI:   body = pick (r, { "0 3 4 0", "0 1 4 0", "0 5 3 4 0" }); break;
        case Ground:
        {
            static const char* grounds[] = { "0 4/1 3/1 4", "0 4 0 6 2 6 0 4", "0 4 5 2 3 0 3 4", "0 5 3 4" };
            body = grounds[groundChoice % 4];
            break;
        }
    }
    auto b = parse (body), c = parse (cad);
    if (ph.role == Ground) return b;
    std::vector<Token> out;
    const int need = juce::jmax (0, slots - (int) c.size());
    for (int k = 0; k < need; ++k) out.push_back (b[(size_t) k % b.size()]);
    if ((int) c.size() > slots) c.erase (c.begin(), c.begin() + ((int) c.size() - slots));
    for (auto& t : c) out.push_back (t);
    return out;
}

struct Local { int key = 0, scale = 0; };

std::array<int, 7> scalePcs (const Local& l)
{
    std::array<int, 7> a {};
    const auto& s = arp::Theory::scales()[(size_t) l.scale].steps;
    for (int d = 0; d < 7; ++d) a[(size_t) d] = (l.key + s[(size_t) d % s.size()]) % 12;
    return a;
}

juce::String chordName (int root, const std::vector<int>& tones, int bass)
{
    const auto names = arp::Theory::keyNames();
    juce::String n = names[root % 12];
    const int third = (tones[1] - root + 12) % 12, fifth = (tones[2] - root + 12) % 12;
    if (third == 3 && fifth == 6) n << "dim";
    else if (third == 3) n << "m";
    else if (fifth == 8) n << "+";
    if (tones.size() > 3) n << "7";
    if (bass != root) n << "/" << names[bass % 12];
    return n;
}

Harmony makeChord (const Token& t, const Local& l, bool seventh)
{
    Harmony h;
    h.localKey = l.key;
    h.degree = t.degree;
    auto sc = scalePcs (l);
    if (t.applied)
    {
        h.root = (sc[(size_t) (t.degree % 7)] + 7) % 12;
        h.tones = { h.root, (h.root + 4) % 12, (h.root + 7) % 12, (h.root + 10) % 12 };
    }
    else
    {
        const int d = ((t.degree % 7) + 7) % 7;
        h.root = sc[(size_t) d];
        h.tones = { h.root, sc[(size_t) (d + 2) % 7], sc[(size_t) (d + 4) % 7] };
        if (d == 4)   // the dominant is always major, with a perfect fifth (the raised leading tone of minor keys)
        {
            if ((h.tones[1] - h.root + 12) % 12 == 3) h.tones[1] = (h.tones[1] + 1) % 12;
            if ((h.tones[2] - h.root + 12) % 12 == 6) h.tones[2] = (h.tones[2] + 1) % 12;
            if (seventh) h.tones.push_back ((h.root + 10) % 12);
        }
    }
    h.bass = h.tones[(size_t) juce::jlimit (0, (int) h.tones.size() - 1, t.inversion)];
    // the chord's own notes replace their neighbours in the scale (raised leading tones, applied dominants)
    for (auto pc : h.tones)
        if (std::find (sc.begin(), sc.end(), pc) == sc.end())
            for (auto& s : sc)
                if ((s + 1) % 12 == pc || (pc + 1) % 12 == s) { s = pc; break; }
    h.scale = sc;
    h.name = chordName (h.root, h.tones, h.bass);
    return h;
}

// ============================================================================ pitch tools
struct Pitches
{
    static std::vector<int> inRange (const std::vector<int>& pcs, int lo, int hi)
    {
        std::vector<int> v;
        for (int p = lo; p <= hi; ++p)
            if (std::find (pcs.begin(), pcs.end(), ((p % 12) + 12) % 12) != pcs.end()) v.push_back (p);
        return v;
    }
    static int nearest (const std::vector<int>& pcs, int target, int lo, int hi)
    {
        int best = target, dist = 1000;
        for (int p = lo; p <= hi; ++p)
            if (std::find (pcs.begin(), pcs.end(), ((p % 12) + 12) % 12) != pcs.end() && std::abs (p - target) < dist)
            { dist = std::abs (p - target); best = p; }
        return best;
    }
};

std::vector<int> scaleVec (const Harmony& h) { return std::vector<int> (h.scale.begin(), h.scale.end()); }

/** Moves `steps` scale steps from `pitch` in the chord's scale. */
int stepFrom (const Harmony& h, int pitch, int steps)
{
    const auto sc = scaleVec (h);
    int p = Pitches::nearest (sc, pitch, pitch - 2, pitch + 2);
    const int dir = steps > 0 ? 1 : -1;
    for (int k = 0; k < std::abs (steps); ++k)
    {
        do p += dir; while (std::find (sc.begin(), sc.end(), ((p % 12) + 12) % 12) == sc.end());
    }
    return p;
}

int scaleDegreeOf (const Harmony& h, int pc)
{
    for (int d = 0; d < 7; ++d) if (h.scale[(size_t) d] == pc) return d;
    return 0;
}

// ============================================================================ composing one section
struct PhraseSpan { double start = 0, end = 0; int firstBar = 0, bars = 0; Cad cad = NoCad; };

struct Ctx
{
    const Params& p;
    int form;
    double barBeats, beat;   // a bar and a counting beat, in quarter notes
    std::vector<Bar> bars;   // this section's bars (absolute)
    std::vector<Harmony> chords;
    std::vector<PhraseSpan> phrases;
    SectionPlan plan;
    bool lastSection = false;
};

const Harmony& chordAt (const Ctx& c, double t)
{
    const Harmony* h = &c.chords.front();
    for (auto& x : c.chords) if (x.start <= t + 1.0e-6) h = &x; else break;
    return *h;
}

void addNote (std::vector<Note>& v, int pitch, double start, double length, float vel)
{
    Note n;
    n.pitch = juce::jlimit (0, 127, pitch);
    n.start = start;
    n.length = juce::jmax (0.03, length);
    n.velocity = juce::jlimit (0.05f, 1.0f, vel);
    v.push_back (n);
}

// ---------------------------------------------------------------- melody
std::vector<std::vector<double>> rhythmsOf (int form)
{
    switch (form)
    {
        case Prelude:   return { { 4 }, { 2, 2 }, { 3, 1 }, { 1.5, 0.5, 2 }, { 1, 1, 2 } };
        case Invention: return { { 1, 1, 1, 1 }, { 0.5, 0.5, 0.5, 0.5, 1, 1 }, { 0.25, 0.25, 0.25, 0.25, 0.5, 0.5, 1, 1 }, { 0.5, 0.5, 0.5, 0.5, 0.5, 0.5, 0.5, 0.5 },
                                 { 0.25, 0.25, 0.25, 0.25, 0.25, 0.25, 0.25, 0.25, 0.5, 0.5, 0.5, 0.5 } };
        case Minuet:    return { { 2, 1 }, { 1, 1, 1 }, { 1.5, 0.5, 1 }, { 1, 0.5, 0.5, 1 }, { 0.5, 0.5, 1, 1 }, { 0.5, 0.5, 0.5, 0.5, 1 } };
        case Gavotte:   return { { 2, 2 }, { 1, 1, 2 }, { 1, 1, 1, 1 }, { 1, 0.5, 0.5, 1, 1 }, { 0.5, 0.5, 1, 0.5, 0.5, 1 } };
        case Bourree:   return { { 1, 1, 2 }, { 1, 1, 1, 1 }, { 0.5, 0.5, 1, 1, 1 }, { 0.5, 0.5, 0.5, 0.5, 1, 1 }, { 0.5, 0.5, 0.5, 0.5, 0.5, 0.5, 1 } };
        case Sarabande: return { { 1, 2 }, { 2, 1 }, { 1, 1.5, 0.5 }, { 1.5, 0.5, 1 }, { 1, 0.75, 0.25, 1 } };
        case Gigue:     return { { 1.5, 1.5 }, { 1, 0.5, 1.5 }, { 1, 0.5, 1, 0.5 }, { 0.75, 0.25, 0.5, 1, 0.5 }, { 0.5, 0.5, 0.5, 0.5, 0.5, 0.5 } };
        case Chaconne:  return { { 2, 1 }, { 1, 1, 1 }, { 1, 0.5, 0.5, 1 }, { 0.5, 0.5, 0.5, 0.5, 1 }, { 0.5, 0.5, 0.5, 0.5, 0.5, 0.5 },
                                 { 0.25, 0.25, 0.25, 0.25, 0.5, 0.5, 0.5, 0.5 }, { 0.25, 0.25, 0.25, 0.25, 0.25, 0.25, 0.25, 0.25, 0.25, 0.25, 0.25, 0.25 } };
        case Air:       return { { 2, 2 }, { 2, 1, 1 }, { 1.5, 0.5, 2 }, { 1, 1, 2 }, { 1.5, 0.5, 1, 1 }, { 1, 0.75, 0.25, 2 } };
        case Toccata:   return { { 1, 1, 1, 1 }, { 0.5, 0.5, 0.5, 0.5, 1, 1 }, { 0.25, 0.25, 0.25, 0.25, 0.5, 0.5, 1, 1 }, { 0.25, 0.25, 0.25, 0.25, 0.25, 0.25, 0.25, 0.25, 1, 1 } };
        case Concerto:  return { { 1, 1, 2 }, { 1, 0.5, 0.5, 1, 1 }, { 0.5, 0.5, 0.5, 0.5, 1, 1 }, { 0.25, 0.25, 0.25, 0.25, 0.5, 0.5, 1, 1 } };
        case Courante:  return { { 2, 1 }, { 1, 1, 1 }, { 1, 0.5, 0.5, 1 }, { 0.5, 0.5, 0.5, 0.5, 1 }, { 0.5, 0.5, 0.5, 0.5, 0.5, 0.5 } };
        default:        return { { 1, 1, 1, 1 } };
    }
}

struct Motif { std::vector<double> rhythm; std::vector<int> steps; };

Motif makeMotif (const std::vector<double>& rhythm, juce::Random& r)
{
    Motif m { rhythm, {} };
    int pos = 0;
    for (size_t k = 0; k < rhythm.size(); ++k)
    {
        if (k == 0) { m.steps.push_back (0); continue; }
        const float x = r.nextFloat();
        int s = x < 0.34f ? -1 : x < 0.63f ? 1 : x < 0.71f ? -2 : x < 0.81f ? 2 : x < 0.87f ? 0 : x < 0.94f ? 3 : -3;
        if (std::abs (pos + s) > 5) s = -s;
        pos += s;
        m.steps.push_back (pos);
    }
    return m;
}

int pickRhythm (int count, float density, float intensity, juce::Random& r)
{
    const float x = juce::jlimit (0.0f, 1.0f, 0.65f * density + 0.35f * intensity + (r.nextFloat() - 0.5f) * 0.35f);
    return juce::jlimit (0, count - 1, (int) std::round (x * (float) (count - 1)));
}

/** A cadence written as an ornament: a trill on the note, ending on the note itself. */
void trill (std::vector<Note>& out, const Harmony& h, int pitch, double start, double length, float vel, double bpm)
{
    const double step = bpm > 110 ? 1.0 / 6.0 : 0.125;
    const int upper = stepFrom (h, pitch, 1);
    double t = start;
    bool up = true;
    const double endTrill = start + length * 0.72;
    while (t + step <= endTrill + 1.0e-6) { addNote (out, up ? upper : pitch, t, step * 0.95, vel * (up ? 0.95f : 0.8f)); up = ! up; t += step; }
    addNote (out, pitch, t, start + length - t, vel);
}

void writeMelody (Ctx& c, std::vector<Note>& out, juce::Random& r, std::vector<std::pair<double, std::vector<Note>>>* subjectOut)
{
    const auto& p = c.p;
    const int lo = 64 - (int) (p.range * 5.0f), hi = 81 + (int) (p.range * 7.0f);
    const auto rhythms = rhythmsOf (c.form);
    const bool flourish = (c.plan.texture & TexFlourish) != 0;
    const bool solo = (c.plan.texture & TexSolo) != 0;
    const float intensity = c.plan.intensity;
    int prevBase = (lo + hi) / 2, prevLast = prevBase;
    int prevRootDeg = 0;
    const double bpmLike = forms()[(size_t) c.form].bpm;
    for (auto& ph : c.phrases)
    {
        int ri = pickRhythm ((int) rhythms.size(), p.density, intensity, r);
        if (c.form == Chaconne) ri = juce::jlimit (0, (int) rhythms.size() - 1, c.plan.variation * (int) rhythms.size() / 8 + r.nextInt (2) - (r.nextFloat() < 0.5f ? 1 : 0));
        Motif a = makeMotif (rhythms[(size_t) ri], r);
        Motif b = makeMotif (rhythms[(size_t) juce::jlimit (0, (int) rhythms.size() - 1, ri + (r.nextBool() ? 1 : -1))], r);
        for (int j = 0; j < ph.bars; ++j)
        {
            const auto& bar = c.bars[(size_t) (ph.firstBar + j)];
            const Harmony& h0 = chordAt (c, bar.start);
            const bool lastBar = j == ph.bars - 1, penult = j == ph.bars - 2;
            const float vel = 0.62f + 0.22f * c.plan.intensity;
            if (lastBar && ph.cad != NoCad)
            {
                // the cadence: a long note on the chord (the tonic after a perfect cadence)
                const auto tones = (ph.cad == PAC || ph.cad == Final) ? std::vector<int> { h0.root } : h0.tones;
                const int target = Pitches::nearest (tones, prevLast, lo, hi);
                const double len = ph.cad == Final ? bar.beats : (c.barBeats >= 3 ? c.barBeats - c.beat : c.barBeats);
                addNote (out, target, bar.start, len * 0.97, vel);
                prevLast = prevBase = target;
                continue;
            }
            if (solo && r.nextFloat() < 0.55f) continue;   // the magic arpeggios are the soloist here
            Motif m = (j % 4 == 2 || (j % 4 == 3 && ph.bars > 4)) ? b : a;
            if (flourish)
            {
                // fast scales across the bar, alternately falling and rising
                m.rhythm.assign ((size_t) std::round (bar.beats / 0.25), 0.25);
                m.steps.clear();
                const int dir = (j % 2 == 0) ? -1 : 1;
                for (size_t k = 0; k < m.rhythm.size(); ++k) m.steps.push_back (dir * (int) k);
            }
            // where the motif starts: the sequence follows the harmony's root movement
            const int rootDeg = scaleDegreeOf (h0, h0.root);
            int delta = rootDeg - prevRootDeg;
            while (delta > 3) delta -= 7;
            while (delta < -3) delta += 7;
            int base = Pitches::nearest (h0.tones, stepFrom (h0, prevBase, delta), lo + 2, hi - 3);
            if (flourish) base = Pitches::nearest (h0.tones, j % 2 == 0 ? hi : lo + 2, lo, hi);
            prevRootDeg = rootDeg;
            double t = bar.start;
            std::vector<Note> barNotes;
            for (size_t k = 0; k < m.rhythm.size() && t < bar.start + bar.beats - 1.0e-6; ++k)
            {
                const double len = juce::jmin (m.rhythm[k], bar.start + bar.beats - t);
                const Harmony& h = chordAt (c, t);
                int pitch = stepFrom (h, base, m.steps[k]);
                const bool strong = std::abs (std::fmod (t - bar.start, c.beat)) < 1.0e-6 || std::abs (h.start - t) < 1.0e-6;
                if (strong && ! flourish) pitch = Pitches::nearest (h.tones, pitch, lo, hi);
                while (pitch > hi) pitch -= 12;
                while (pitch < lo) pitch += 12;
                float v = vel + (std::abs (t - bar.start) < 1.0e-6 ? 0.08f : 0.0f) + (r.nextFloat() - 0.5f) * 0.06f;
                if (c.form == Sarabande && std::abs (t - bar.start - 1.0) < 1.0e-6) v += 0.1f;
                Note n;
                n.pitch = pitch; n.start = t; n.length = len * 0.92; n.velocity = v;
                barNotes.push_back (n);
                t += len;
            }
            // the cadence's approach: the last note of the penultimate bar is the leading tone or the supertonic, trilled
            if (penult && (ph.cad == PAC || ph.cad == Final) && ! barNotes.empty())
            {
                auto& last = barNotes.back();
                const Harmony& h = chordAt (c, last.start);
                const int sup = h.scale[1], lead = h.scale[6];
                last.pitch = Pitches::nearest ({ sup, lead }, last.pitch, lo, hi);
                if (last.length >= 0.45)
                {
                    const auto n = last;
                    barNotes.pop_back();
                    for (auto& x : barNotes) out.push_back (x);
                    barNotes.clear();
                    trill (out, h, n.pitch, n.start, n.length / 0.92, n.velocity, bpmLike);
                    prevLast = n.pitch;
                }
            }
            // ornaments: mordents and appoggiaturas, now and then
            for (auto& n : barNotes)
            {
                const Harmony& h = chordAt (c, n.start);
                const float x = r.nextFloat();
                if (n.length >= 0.45 && x < 0.07f + 0.06f * p.density && ! flourish)
                {
                    const int lower = stepFrom (h, n.pitch, -1);
                    addNote (out, n.pitch, n.start, 0.11, n.velocity);
                    addNote (out, lower, n.start + 0.125, 0.11, n.velocity * 0.85f);
                    addNote (out, n.pitch, n.start + 0.25, n.length - 0.25, n.velocity);
                }
                else if (n.length >= 0.9 && x > 0.93f && ! flourish)
                {
                    const int upper = stepFrom (h, n.pitch, 1);
                    addNote (out, upper, n.start, n.length * 0.5, n.velocity + 0.05f);
                    addNote (out, n.pitch, n.start + n.length * 0.5, n.length * 0.5, n.velocity - 0.08f);
                }
                else if (&n == &barNotes.front() || r.nextFloat() >= p.rest * 0.6f) out.push_back (n);
                prevLast = n.pitch;
            }
            if (subjectOut != nullptr && j == 0)
            {
                std::vector<Note> s;
                for (auto& n : out) if (n.start >= bar.start - 1.0e-6 && n.start < bar.start + bar.beats - 1.0e-6) s.push_back (n);
                subjectOut->push_back ({ bar.start, s });
            }
            prevBase = base;
        }
    }
}

// ---------------------------------------------------------------- continuo
std::vector<int> voicing (const Harmony& h, const std::vector<int>& prev)
{
    std::vector<int> pcs = h.tones;
    if (pcs.size() > 3) pcs.erase (pcs.begin() + 2);   // a seventh chord drops its fifth
    std::vector<int> best;
    int bestCost = 1 << 30;
    for (size_t rot = 0; rot < pcs.size(); ++rot)
        for (int lowest = 53; lowest <= 64; ++lowest)
        {
            if (((lowest % 12) + 12) % 12 != pcs[rot]) continue;
            std::vector<int> v { lowest };
            for (size_t k = 1; k < pcs.size(); ++k)
            {
                int q = v.back() + 1;
                while (((q % 12) + 12) % 12 != pcs[(rot + k) % pcs.size()]) ++q;
                v.push_back (q);
            }
            if (v.back() > 77) continue;
            int cost = 0;
            if (prev.size() == v.size()) for (size_t k = 0; k < v.size(); ++k) cost += std::abs (v[k] - prev[k]);
            else cost = std::abs (v.front() - 58) * 2;
            if (cost < bestCost) { bestCost = cost; best = v; }
        }
    return best;
}

void writeContinuo (const Ctx& c, std::vector<Note>& out, juce::Random& r)
{
    std::vector<int> prev;
    const bool solo = (c.plan.texture & TexSolo) != 0;
    for (size_t k = 0; k < c.chords.size(); ++k)
    {
        const auto& h = c.chords[k];
        const auto v = voicing (h, prev);
        prev = v;
        const double end = h.start + h.length;
        std::vector<std::tuple<double, double, float>> hits;   // offset, length, velocity factor
        for (double t = h.start; t < end - 1.0e-6;)
        {
            const auto& bar = c.bars.front();
            const double inBar = std::fmod (t - bar.start, c.barBeats);
            const double left = end - t;
            double len = 0; float vf = 1.0f;
            switch (c.form)
            {
                case Prelude: case Toccata: case Air:
                    len = juce::jmin (left, c.barBeats - inBar); break;
                case Chaconne:
                    if (c.plan.variation < 3) len = juce::jmin (left, c.barBeats - inBar);
                    else { len = juce::jmin (left, c.beat); vf = inBar < 1.0e-6 ? 1.0f : 0.75f; }
                    break;
                case Minuet: case Courante:
                    len = juce::jmin (left, c.beat); vf = inBar < 1.0e-6 ? 1.0f : 0.7f; break;
                case Sarabande:
                    if (inBar < 1.0e-6) len = juce::jmin (left, 1.0);
                    else { len = juce::jmin (left, c.barBeats - inBar); vf = 1.08f; }
                    break;
                case Gigue:
                    len = juce::jmin (left, 1.5); break;
                case Invention:
                    len = juce::jmin (left, 2.0); vf = 0.7f; break;
                default:
                    len = juce::jmin (left, solo ? 2.0 : c.beat); vf = inBar < 1.0e-6 ? 1.0f : 0.8f; break;
            }
            if (len <= 1.0e-6) len = left;
            hits.push_back ({ t, len, vf });
            t += len;
        }
        for (auto& [t, len, vf] : hits)
            for (size_t i = 0; i < v.size(); ++i)
            {
                const double roll = (c.form == Prelude || c.form == Toccata) ? 0.0 : 0.018 * (double) i;
                addNote (out, v[i], t + roll, juce::jmax (0.1, len * 0.9 - roll),
                         (0.48f + 0.16f * c.plan.intensity) * vf * (solo ? 0.8f : 1.0f) + (r.nextFloat() - 0.5f) * 0.04f);
            }
    }
}

// ---------------------------------------------------------------- bass
void writeBass (const Ctx& c, std::vector<Note>& out, juce::Random& r, const std::vector<std::pair<double, std::vector<Note>>>& subject)
{
    const int lo = 36, hi = 55;
    int prev = 43;
    const float vel = 0.62f + 0.18f * c.plan.intensity;
    // an Invention's bass answers the melody's subject a bar later (or leads it, in the Answer)
    std::vector<std::pair<double, double>> imitated;
    if ((c.plan.texture & (TexSubjectMel | TexSubjectBass)) != 0 && ! subject.empty())
    {
        const auto& [from, notes] = subject.front();
        const double shift = (c.plan.texture & TexSubjectBass) ? 0.0 : c.barBeats;
        const double at = from + shift;
        if (at + c.barBeats <= c.bars.back().start + c.bars.back().beats + 1.0e-6)
        {
            int transpose = -24;
            if (! notes.empty() && notes.front().pitch - 24 < lo) transpose = -12;
            if (! notes.empty() && notes.front().pitch - 12 > hi) transpose = -36;
            for (auto n : notes)
            {
                n.start += shift;
                const Harmony& h = chordAt (c, n.start);
                n.pitch += transpose;
                if (std::find (h.scale.begin(), h.scale.end(), ((n.pitch % 12) + 12) % 12) == h.scale.end())
                    n.pitch = Pitches::nearest (scaleVec (h), n.pitch, n.pitch - 2, n.pitch + 2);
                while (n.pitch < lo) n.pitch += 12;
                while (n.pitch > hi + 5) n.pitch -= 12;
                n.velocity = vel;
                out.push_back (n);
                prev = n.pitch;
            }
            imitated.push_back ({ at, at + c.barBeats });
        }
    }
    auto busy = [&] (double t) { for (auto& [a, z] : imitated) if (t >= a - 1.0e-6 && t < z - 1.0e-6) return true; return false; };

    enum Style { Held, Quarters, Walk8, Dance3, Dotted };
    Style style = Quarters;
    switch (c.form)
    {
        case Prelude: case Toccata: style = Held; break;
        case Sarabande: style = Held; break;
        case Air: style = Quarters; break;
        case Invention: case Bourree: style = Walk8; break;
        case Minuet: case Courante: style = Dance3; break;
        case Gigue: style = Dotted; break;
        case Chaconne: style = c.plan.variation < 3 ? Held : c.plan.variation < 6 ? Quarters : Walk8; break;
        case Concerto: style = (c.plan.texture & TexSolo) ? Quarters : Walk8; break;
        default: style = Quarters; break;
    }
    for (size_t k = 0; k < c.chords.size(); ++k)
    {
        const auto& h = c.chords[k];
        const Harmony* next = k + 1 < c.chords.size() ? &c.chords[k + 1] : nullptr;
        const int pc = h.pedal ? h.pedalPc : h.bass;
        const double end = h.start + h.length;
        int root = Pitches::nearest ({ pc }, prev, lo, hi);
        const int nextPc = next != nullptr ? (next->pedal ? next->pedalPc : next->bass) : pc;
        const int nextPitch = Pitches::nearest ({ nextPc }, root, lo, hi);
        if (h.pedal)
        {
            for (double t = h.start; t < end - 1.0e-6; t += c.barBeats)
                if (! busy (t)) addNote (out, root, t, juce::jmin (c.barBeats, end - t) * 0.97, vel);
            prev = root;
            continue;
        }
        double t = h.start;
        int cur = root;
        while (t < end - 1.0e-6)
        {
            const double inBar = std::fmod (t - c.bars.front().start, c.barBeats);
            double len = c.beat;
            int pitch = cur;
            switch (style)
            {
                case Held: len = juce::jmin (end - t, c.barBeats - inBar); pitch = root; break;
                case Quarters:
                    len = 1.0;
                    if (t > h.start + 1.0e-6)
                        pitch = (end - t <= 1.0 + 1.0e-6 && next != nullptr && std::abs (nextPitch - cur) <= 4 && nextPitch != cur)
                                    ? stepFrom (h, cur, nextPitch > cur ? 1 : -1)
                                    : Pitches::nearest (h.tones, cur + (r.nextBool() ? 7 : -5), lo, hi);
                    break;
                case Walk8:
                    len = 0.5;
                    if (t > h.start + 1.0e-6)
                    {
                        const bool onBeat = std::abs (std::fmod (t - h.start, 1.0)) < 1.0e-6;
                        if (onBeat) pitch = Pitches::nearest (h.tones, cur + (r.nextBool() ? 2 : -2), lo, hi);
                        else if (r.nextFloat() < 0.15f) pitch = cur + (cur + 12 <= hi ? 12 : -12);
                        else pitch = stepFrom (h, cur, (next != nullptr && nextPitch > cur) ? 1 : -1);
                    }
                    break;
                case Dance3:
                    if (inBar < 1.0e-6 && r.nextFloat() < 0.45f) { len = juce::jmin (end - t, c.barBeats); pitch = root; }
                    else { len = 1.0; if (t > h.start + 1.0e-6) pitch = Pitches::nearest (h.tones, cur + (r.nextBool() ? 7 : 4), lo, hi); }
                    break;
                case Dotted:
                    len = 1.5;
                    if (t > h.start + 1.0e-6) pitch = Pitches::nearest (h.tones, cur + (r.nextBool() ? 7 : -5), lo, hi);
                    break;
            }
            len = juce::jmin (len, end - t);
            while (pitch < lo) pitch += 12;
            while (pitch > hi) pitch -= 12;
            if (! busy (t)) addNote (out, pitch, t, len * (style == Held ? 0.97 : 0.85), vel + (inBar < 1.0e-6 ? 0.06f : 0.0f));
            cur = pitch;
            t += len;
        }
        prev = cur;
    }
}

// ---------------------------------------------------------------- magic arpeggios
void writeMagic (const Ctx& c, std::vector<Note>& out, const std::vector<Note>& melody, juce::Random& r)
{
    const auto& p = c.p;
    const auto& md = magicStyles()[(size_t) juce::jlimit (0, (int) magicStyles().size() - 1, p.magic)];
    const int reg = md.fig == FEcho ? 0 : md.reg;
    const int lo = 72 - (int) (p.range * 4.0f) + reg, hi = juce::jmin (108, 93 + (int) (p.range * 6.0f) + reg);
    const int top = juce::jmin (hi, lo + 12 * md.span + 2);
    const float solo = (c.plan.texture & TexSolo) ? 1.0f : 0.0f;
    const float dens = juce::jlimit (0.2f, 1.0f, 0.45f * p.density + 0.55f * c.plan.intensity + 0.3f * solo);
    const double beat = c.beat, step = md.step;
    const double len = md.len > 0 ? md.len : juce::jmax (0.15, step * 1.6);
    const double sectionEnd = c.bars.back().start + c.bars.back().beats;
    auto velAt = [&] (double t)
    {
        const double inBar = std::fmod (t - c.bars.front().start, c.barBeats) / c.barBeats;
        float v = (0.34f + 0.16f * c.plan.intensity + 0.1f * solo) * (0.8f + 0.3f * (float) std::sin (juce::MathConstants<double>::pi * inBar));
        if (md.vel == VelSoft) v *= 0.82f;
        return v + (r.nextFloat() - 0.5f) * 0.05f;
    };
    auto shape = [&] (int k, int n) -> float
    {
        switch (md.vel)
        {
            case VelAccent: return k == 0 ? 1.12f : 0.85f;
            case VelDecay: return 1.1f - 0.5f * (float) k / (float) juce::jmax (1, n);
            default: return 1.0f;
        }
    };
    auto poolOf = [&] (const Harmony& h)
    {
        std::vector<int> pcs = h.tones;
        const int d = scaleDegreeOf (h, h.root);
        if (md.colour == ColNinth) pcs.push_back (h.scale[(size_t) (d + 1) % 7]);
        if (md.colour == ColSixth) pcs.push_back (h.scale[(size_t) (d + 5) % 7]);
        if (md.colour == ColSeventh && pcs.size() < 4) pcs.push_back (h.scale[(size_t) (d + 6) % 7]);
        auto v = Pitches::inRange (pcs, lo, top);
        if (v.size() < 3) v = Pitches::inRange (pcs, lo, hi);
        return v;
    };
    int idx = 0, dir = 1, k2 = 0;
    for (const auto& h : c.chords)
    {
        const double end = juce::jmin (h.start + h.length, sectionEnd);
        const auto pl = poolOf (h);
        const int n = (int) pl.size();
        if (n < 3) continue;
        idx = juce::jlimit (0, n - 1, idx);
        auto at = [&] (int i) { return pl[(size_t) juce::jlimit (0, n - 1, i)]; };
        for (double b = h.start; b < end - 1.0e-6; b += beat)
        {
            const double inBar = std::fmod (b - c.bars.front().start, c.barBeats);
            const int beatNo = (int) std::round (inBar / beat);
            const bool barStart = inBar < 1.0e-6, chordStart = std::abs (b - h.start) < 1.0e-6;
            const bool halfBar = std::abs (inBar - std::floor (c.barBeats / beat / 2.0) * beat) < 1.0e-6;
            bool on = true;
            switch (md.gate)
            {
                case GateDensity:    on = barStart || r.nextFloat() <= dens; break;
                case GateAlways:     on = true; break;
                case GateEveryOther: on = beatNo % 2 == 0 && (barStart || r.nextFloat() <= dens + 0.2f); break;
                case GateHalfBar:    on = barStart || halfBar; break;
                case GateChord:      on = barStart || chordStart; break;
                case GateBar:        on = barStart; break;
            }
            const double bEnd = juce::jmin (end, b + beat);
            if (! on)
            {
                if (md.fig == FSweep && r.nextFloat() < 0.6f)   // sparks between the sweeps
                    addNote (out, at (n / 2 + r.nextInt (juce::jmax (1, n / 2))), b + (r.nextBool() ? 0.0 : beat / 2), 0.5, velAt (b) * 0.75f);
                continue;
            }
            // the unit a figure fills: a beat, or up to the next gate for the sparse gates
            double uEnd = bEnd;
            if (md.gate == GateBar || md.gate == GateHalfBar || md.gate == GateChord)
            {
                const double barEnd = b - inBar + c.barBeats;
                uEnd = juce::jmin (end, md.gate == GateHalfBar && ! halfBar ? b - inBar + std::floor (c.barBeats / beat / 2.0) * beat : barEnd);
                if (uEnd <= b + 1.0e-6) uEnd = juce::jmin (end, barEnd);
            }
            const int count = juce::jmax (1, (int) std::floor ((bEnd - b) / step + 1.0e-6));
            int k = 0;
            switch (md.fig)
            {
                case FRipple:
                    for (double t = b; t < bEnd - 1.0e-6; t += step, ++k)
                    {
                        addNote (out, at (idx), t, len, velAt (t) * shape (k, count));
                        idx += dir;
                        if (idx >= n - 1 || idx <= 0) { dir = -dir; idx = juce::jlimit (0, n - 1, idx); }
                    }
                    break;
                case FAscend:
                    for (double t = b; t < bEnd - 1.0e-6; t += step, ++k) { addNote (out, at (idx), t, len, velAt (t) * shape (k, count)); if (++idx >= n) idx = 0; }
                    break;
                case FDescend:
                    for (double t = b; t < bEnd - 1.0e-6; t += step, ++k) { if (--idx < 0) idx = n - 1; addNote (out, at (idx), t, len, velAt (t) * shape (k, count)); }
                    break;
                case FCascade:
                {
                    int i = n - 1 - r.nextInt (3);
                    const int runs = (int) std::floor ((uEnd - b) / step);
                    for (double t = b; t < uEnd - 1.0e-6 && i >= 0 && k < runs; t += step, --i, ++k)
                        addNote (out, at (i), t, len, velAt (t) * shape (k, runs) * (0.7f + 0.3f * (float) i / (float) n));
                    break;
                }
                case FSpiral:
                    if (barStart || chordStart) idx = r.nextInt (juce::jmax (1, n / 3));
                    for (double t = b; t < bEnd - 1.0e-6; t += step, ++k)
                        addNote (out, at (idx + (k % 2 == 0 ? k / 2 : k / 2 + 2)), t, len, velAt (t) * shape (k, count));
                    idx += 2;
                    if (idx >= n - 4) idx = 0;
                    break;
                case FAlberti:
                {
                    const int mid = n / 2;
                    const int pat[4] = { mid - 1, mid + 1, mid, mid + 1 };
                    for (double t = b; t < bEnd - 1.0e-6; t += step, ++k) addNote (out, at (pat[k % 4]), t, len, velAt (t) * (k % 4 == 0 ? 1.0f : 0.85f) * shape (k, count));
                    break;
                }
                case FSweep:
                {
                    int i = juce::jmax (0, n - 11);
                    double t = b;
                    for (; i < n - 1 && t < uEnd - 0.2; ++i, t += step) addNote (out, at (i), t, 0.25, velAt (t) * 0.85f * shape (k++, 10));
                    addNote (out, at (i), t, juce::jmax (0.3, uEnd - t), velAt (t) + 0.08f);
                    break;
                }
                case FTremolo:
                {
                    const int t0 = n - 1 - r.nextInt (2);
                    const int a = at (t0 - 2), z = at (t0 - 1);
                    for (double t = b; t < uEnd - 1.0e-6; t += step, ++k) addNote (out, k % 2 == 0 ? a : z, t, len, velAt (t) * 0.85f * shape (k, count));
                    break;
                }
                case FPendulum:
                    for (double t = b; t < bEnd - 1.0e-6; t += step, ++k, ++k2)
                        addNote (out, k2 % 2 == 0 ? at (0) : at (1 + (k2 / 2) % juce::jmax (1, n - 1)), t, len, velAt (t) * (k2 % 2 == 0 ? 0.8f : 1.0f) * shape (k, count));
                    break;
                case FEcho:
                    if (barStart)
                        for (int i = n / 3; i < n && k < 4; ++i, ++k) addNote (out, at (i), b + 0.125 * k, 0.4, velAt (b));
                    for (auto& m : melody)
                    {
                        if (m.start < b - 1.0e-6 || m.start >= bEnd - 1.0e-6 || m.length < 0.24 || r.nextFloat() > 0.7f) continue;
                        int e = m.pitch + md.reg;
                        while (e > hi + 3) e -= 12;
                        while (e < lo) e += 12;
                        addNote (out, e, m.start + step, len, velAt (m.start) * 0.95f);
                        if (m.start + 2.0 * step < sectionEnd) addNote (out, e, m.start + 2.0 * step, len * 0.9, velAt (m.start) * 0.6f);
                    }
                    break;
                case FLeap:
                    for (double t = b; t < bEnd - 1.0e-6; t += step, ++k, ++k2)
                    {
                        int pch = at (idx);
                        if (k2 % 2 == 1) { pch += 12; if (pch > hi + 3) pch -= 24; }
                        addNote (out, pch, t, len, velAt (t) * shape (k, count));
                        if (k2 % 2 == 1) { idx += dir; if (idx >= n - 1 || idx <= 0) { dir = -dir; idx = juce::jlimit (0, n - 1, idx); } }
                    }
                    break;
                case FZigzag:
                    for (double t = b; t < bEnd - 1.0e-6; t += step, ++k, ++k2)
                    {
                        addNote (out, at (idx), t, len, velAt (t) * shape (k, count));
                        idx += (k2 % 3 == 2) ? -1 : 1;
                        if (idx >= n) idx = 0;
                    }
                    break;
                case FSparkle:
                    for (double t = b; t < bEnd - 1.0e-6; t += step, ++k)
                        if (r.nextFloat() < 0.6f) addNote (out, at (n / 3 + r.nextInt (juce::jmax (1, n - n / 3))), t, len, velAt (t) * (0.75f + 0.3f * r.nextFloat()));
                    break;
                case FChime:
                {
                    const int topI = n - 1 - (k2 % 2);
                    const int pat[4] = { topI, topI - 2, topI - 4, topI - 2 };
                    for (double t = b; t < bEnd - 1.0e-6; t += step, ++k, ++k2) addNote (out, at (pat[k2 % 4]), t, len, velAt (t) * shape (k, count));
                    break;
                }
                case FRoll:
                {
                    double t = b;
                    for (int i = 0; i < n && t < uEnd - 0.1; ++i, t += step, ++k) addNote (out, at (i), t, juce::jmax (0.2, uEnd - t), velAt (t) * shape (k, n));
                    break;
                }
                case FPedal:
                    for (double t = b; t < bEnd - 1.0e-6; t += step, ++k, ++k2)
                    {
                        if (k2 % 2 == 0) addNote (out, at (n - 1), t, len, velAt (t) * 0.85f);
                        else { if (--idx < 0 || idx >= n - 1) idx = n - 2; addNote (out, at (idx), t, len, velAt (t) * shape (k, count)); }
                    }
                    break;
                default: break;
            }
        }
    }
    // keep everything inside the section
    out.erase (std::remove_if (out.begin(), out.end(), [&] (const Note& n) { return n.start >= sectionEnd - 1.0e-6; }), out.end());
}

// ============================================================================ the whole piece
struct BuiltSection { SectionPlan plan; std::vector<Harmony> chords; std::vector<PhraseSpan> phrases; int bars = 0; };

/** Chords of a section (beats from 0). The same plan and seed give the same chords. */
BuiltSection buildSection (const Params& p, int form, const SectionPlan& plan, int groundChoice)
{
    BuiltSection s;
    s.plan = plan;
    const auto& fd = forms()[(size_t) form];
    const double barBeats = fd.num * 4.0 / fd.den;
    const int cpb = chordsPerBar (form);
    const bool minor = minorish (p.scale);
    Local home { p.key, p.scale };
    Local mod = minor ? Local { (p.key + 3) % 12, 0 } : Local { (p.key + 7) % 12, p.scale };
    const int pivot = minor ? 5 : 3;   // the home tonic, as a degree of the new key
    juce::Random r (p.seed * 7919 + plan.label.hashCode());
    int bar = 0;
    for (auto ph : plan.phrases)
    {
        if (ph.role == Ground) ph.bars = groundBars (groundChoice);
        const Local l = ph.modKey ? mod : home;
        const int slots = ph.role == Ground ? ph.bars : ph.bars * cpb;
        auto tokens = phraseTokens (ph, slots, pivot, minorish (l.scale), r, groundChoice);
        if (ph.role == Ground && ph.cad == Final) { tokens.push_back (Token {}); ph.bars += 1; }
        const double slotLen = ph.role == Ground ? barBeats : barBeats / cpb;
        const double phraseStart = bar * barBeats;
        for (size_t k = 0; k < tokens.size(); ++k)
        {
            const bool cadV = tokens[k].degree == 4 && ! tokens[k].applied && k + 1 < tokens.size() && tokens[k + 1].degree == 0 && r.nextFloat() < 0.6f;
            Harmony h = makeChord (tokens[k], l, cadV);
            h.start = phraseStart + (double) k * slotLen;
            h.length = slotLen;
            if (ph.role == PedalV || ph.role == PedalI)
            {
                h.pedal = true;
                h.pedalPc = scalePcs (l)[ph.role == PedalV ? 4 : 0];
                h.name = chordName (h.root, h.tones, h.pedalPc);
            }
            // merge a repeated chord into the one before
            if (! s.chords.empty() && s.chords.back().name == h.name && std::abs (s.chords.back().start + s.chords.back().length - h.start) < 1.0e-6
                && std::fmod (h.start, barBeats) > 1.0e-6)
                s.chords.back().length += h.length;
            else
                s.chords.push_back (h);
        }
        s.phrases.push_back ({ phraseStart, phraseStart + ph.bars * barBeats, bar, ph.bars, ph.cad });
        bar += ph.bars;
    }
    s.bars = bar;
    return s;
}

std::vector<BuiltSection> buildAll (const Params& p)
{
    const int form = juce::jlimit (0, (int) forms().size() - 1, p.form);
    juce::Random r (p.seed);
    const int groundChoice = minorish (p.scale) ? (r.nextBool() ? 0 : 1) : (r.nextBool() ? 2 : 3);
    std::vector<BuiltSection> v;
    for (auto& plan : planOf (form, r, groundChoice)) v.push_back (buildSection (p, form, plan, groundChoice));
    return v;
}
} // namespace

std::vector<Section> sectionsOf (const Params& p)
{
    std::vector<Section> v;
    int bar = 0;
    for (auto& s : buildAll (p)) { v.push_back ({ s.plan.label, bar, s.bars, s.plan.intensity }); bar += s.bars; }
    return v;
}

Piece compose (const Params& p)
{
    Piece piece;
    const int form = juce::jlimit (0, (int) forms().size() - 1, p.form);
    const auto& fd = forms()[(size_t) form];
    const double barBeats = fd.num * 4.0 / fd.den;
    const double beat = fd.den == 8 ? 1.5 : 1.0;
    auto all = buildAll (p);
    std::vector<int> chosen;
    for (int k = 0; k < (int) all.size(); ++k)
        if (p.onlySection < 0 || p.onlySection == k) chosen.push_back (k);
    if (chosen.empty()) chosen.push_back (0);

    std::map<juce::String, std::array<std::vector<Note>, NumTracks>> cache;   // repeated sections share their music
    int barIndex = 0;
    for (size_t ci = 0; ci < chosen.size(); ++ci)
    {
        const auto& s = all[(size_t) chosen[ci]];
        const double offset = barIndex * barBeats;
        Ctx c { p, form, barBeats, beat, {}, s.chords, s.phrases, s.plan, ci + 1 == chosen.size() && p.onlySection < 0 };
        for (int b = 0; b < s.bars; ++b) c.bars.push_back ({ b * barBeats, barBeats, fd.num, fd.den });
        std::array<std::vector<Note>, NumTracks> parts;
        auto it = cache.find (s.plan.label);
        juce::Random mr (p.melodySeed * 31 + s.plan.label.hashCode());
        if (it != cache.end())
        {
            parts = it->second;
            parts[Magic].clear();
        }
        else
        {
            std::vector<std::pair<double, std::vector<Note>>> subject;
            writeMelody (c, parts[Melody], mr, &subject);
            writeContinuo (c, parts[Continuo], mr);
            writeBass (c, parts[Bass], mr, subject);
            if ((s.plan.texture & TexSubjectBass) != 0 && s.bars > 1)
            {
                // the bass leads with the subject; the melody holds a note, then answers it a bar later
                auto& mel = parts[Melody];
                std::vector<Note> first, rest;
                for (auto& n : mel) (n.start < barBeats - 1.0e-6 ? first : rest).push_back (n);
                rest.erase (std::remove_if (rest.begin(), rest.end(), [&] (const Note& n) { return n.start < 2.0 * barBeats - 1.0e-6; }), rest.end());
                std::vector<Note> answer;
                if (! first.empty())
                {
                    const Harmony& h0 = chordAt (c, 0.0);
                    addNote (answer, Pitches::nearest (h0.tones, first.front().pitch, 60, 84), 0.0, barBeats * 0.95, first.front().velocity * 0.85f);
                }
                for (auto n : first)
                {
                    n.start += barBeats;
                    const Harmony& h = chordAt (c, n.start);
                    const bool strong = std::abs (std::fmod (n.start, c.beat)) < 1.0e-6;
                    n.pitch = strong ? Pitches::nearest (h.tones, n.pitch, n.pitch - 4, n.pitch + 4)
                                     : Pitches::nearest (scaleVec (h), n.pitch, n.pitch - 2, n.pitch + 2);
                    answer.push_back (n);
                }
                for (auto& n : rest) answer.push_back (n);
                mel = answer;
            }
            cache[s.plan.label] = parts;
        }
        // a minor movement may end on a major chord (a Picardy third)
        if (c.lastSection && minorish (p.scale) && ! c.chords.empty() && juce::Random (p.seed + 5).nextFloat() < 0.6f)
        {
            auto& h = c.chords.back();
            if (h.root == p.key % 12 && (h.tones[1] - h.root + 12) % 12 == 3)
            {
                const int minorThird = h.tones[1];
                h.tones[1] = (h.tones[1] + 1) % 12;
                h.scale[2] = h.tones[1];
                h.name = chordName (h.root, h.tones, h.pedal ? h.pedalPc : h.bass);
                for (int tr = 0; tr < NumTracks; ++tr)
                    for (auto& n : parts[(size_t) tr])
                        if (n.start >= h.start - 1.0e-6 && ((n.pitch % 12) + 12) % 12 == minorThird) n.pitch += 1;
            }
        }
        juce::Random gr (p.melodySeed * 131 + (juce::int64) ci * 977 + 3);
        writeMagic (c, parts[Magic], parts[Melody], gr);
        // the final chord rings: a last sweep of the magic up to a held top note
        if (c.lastSection && ! c.chords.empty())
        {
            const auto& h = c.chords.back();
            const auto pl = Pitches::inRange (h.tones, 72, 96);
            const double t0 = c.bars.back().start;
            parts[Magic].erase (std::remove_if (parts[Magic].begin(), parts[Magic].end(), [&] (const Note& n) { return n.start >= t0 - 1.0e-6; }), parts[Magic].end());
            double t = t0;
            for (size_t k = 0; k < pl.size(); ++k, t += 0.125) addNote (parts[Magic], pl[k], t, barBeats - (t - t0) + 1.0, 0.45f);
        }
        for (int tr = 0; tr < NumTracks; ++tr)
            for (auto n : parts[(size_t) tr]) { n.start += offset; piece.parts[(size_t) tr].push_back (n); }
        for (auto b : c.bars) { b.start += offset; piece.bars.push_back (b); }
        for (auto h : c.chords) { h.start += offset; piece.chords.push_back (h); }
        piece.sections.push_back ({ s.plan.label, barIndex, s.bars, s.plan.intensity });
        barIndex += s.bars;
    }
    piece.lengthBeats = barIndex * barBeats;
    for (auto& v : piece.parts)
        std::stable_sort (v.begin(), v.end(), [] (const Note& a, const Note& b) { return a.start < b.start; });
    return piece;
}
} // namespace bq
