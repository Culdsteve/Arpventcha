#include "Song.h"
#include "ExtraModes.h"

namespace arp::Song
{
juce::StringArray formNames()
{
    return { "Ballad", "Hero's Journey", "Short Song", "Lullaby", "Epic Saga", "Rondo" };
}

std::vector<Section> formSections (int form)
{
    using S = Section;
    switch (juce::jlimit (0, formNames().size() - 1, form))
    {
        case 1:  return { S::Intro, S::Verse, S::PreChorus, S::Chorus, S::Interlude, S::Verse, S::PreChorus, S::Chorus, S::Chorus, S::Outro };
        case 2:  return { S::Intro, S::Verse, S::Chorus, S::Chorus, S::Ending };
        case 3:  return { S::Intro, S::Verse, S::Verse, S::Chorus, S::Verse, S::Ending };
        case 4:  return { S::Intro, S::Verse, S::PreChorus, S::Chorus, S::Breakdown, S::BuildUp, S::Chorus, S::Bridge, S::Chorus, S::Ending };
        case 5:  return { S::Chorus, S::Verse, S::Chorus, S::Bridge, S::Chorus, S::Ending };
        default: return { S::Intro, S::Verse, S::Chorus, S::Verse, S::Chorus, S::Bridge, S::Chorus, S::Ending };
    }
}

int formFor (juce::int64 seed)
{
    return (int) ((seed & 0x7fffffff) % formNames().size());
}

juce::String describe (int form)
{
    juce::StringArray names;
    for (auto sec : formSections (form)) names.add (Generator::sectionNames()[(int) sec]);
    return names.joinIntoString (" - ") + ". One main theme returns in every chorus; melody, bass and counter take turns.";
}

int sectionBars (int progressionLength)
{
    const int p = juce::jlimit (1, 16, progressionLength);
    return p * ((4 + p - 1) / p);
}

int sectionParts (Section s, int occurrence)
{
    switch (s)
    {
        case Section::Intro:     return partMelody;
        case Section::Verse:     return occurrence == 0 ? partMelody | partBass : occurrence == 1 ? partMelody | partCounter : partMelody;
        case Section::PreChorus: return partCounter | partBass;
        case Section::Chorus:    return occurrence == 0 ? partMelody | partBass : partAll;
        case Section::Bridge:    return partMelody | partCounter;
        case Section::Breakdown: return partBass;
        case Section::BuildUp:
        case Section::Interlude: return partCounter | partBass;
        case Section::Outro:     return partMelody | partCounter;
        case Section::Ending:    return partMelody | partBass;
        case Section::Free:      break;
    }
    return partAll;
}

namespace
{
/** A light variation of a returning section: a few neighbour tones; every bar's first note and the
    last note stay, so the theme is always recognisable. */
void varyLightly (Clip& c, juce::int64 seed)
{
    if (c.notes.size() < 3) return;
    c.sortNotes();
    juce::Random r (seed);
    const auto& sc = c.scale();
    const double bpb = c.beatsPerBar();
    double lastStart = -1.0;
    for (auto& n : c.notes) lastStart = juce::jmax (lastStart, n.start);
    int prevBar = -1;
    for (auto& n : c.notes)
    {
        const int bar = (int) std::floor (n.start / bpb + 1.0e-9);
        const bool firstInBar = bar != prevBar;
        prevBar = bar;
        if (firstInBar || n.start >= lastStart - 1.0e-9) continue;
        if (r.nextFloat() >= 0.14f) continue;
        const int deg = Theory::pitchToDegree (c.rootMidi(), sc, Theory::snapToScale (n.pitch, c.key, sc));
        n.pitch = juce::jlimit (0, 127, Theory::degreeToPitch (c.rootMidi(), sc, deg + (r.nextBool() ? 1 : -1)));
    }
    // ...and sometimes a small turn into the phrase end.
    if (r.nextFloat() < 0.4f)
    {
        auto& last = c.notes.back();
        if (last.length >= 1.0)
        {
            Note turn = last;
            turn.length = 0.25;
            turn.velocity *= 0.8f;
            const int deg = Theory::pitchToDegree (c.rootMidi(), sc, Theory::snapToScale (last.pitch, c.key, sc));
            turn.pitch = Theory::degreeToPitch (c.rootMidi(), sc, deg + 1);
            last.start += 0.25;
            last.length -= 0.25;
            c.notes.push_back (turn);
        }
    }
    c.sortNotes();
}

Clip material (const Clip& context, const GenParams& p, int mood, Section s, juce::int64 seed, int bars)
{
    GenParams q = p;
    q.mode = GenMode::Theme;
    q.style = mood;
    q.section = (int) s;
    q.seed = seed;
    q.lengthBars = bars;
    return Generator::generate (context, q);
}

void append (Clip& song, const Clip& part, double offset)
{
    for (auto n : part.notes)
    {
        n.start += offset;
        n.selected = false;
        song.notes.push_back (n);
    }
}
} // namespace

Clip generate (const Clip& context, const GenParams& p)
{
    Clip song = context;
    song.notes.clear();
    song.bass.clear();
    song.counter.clear();
    song.arrangement.clear();

    const int form = formFor (p.seed);
    const auto sections = formSections (form);
    const int bars = sectionBars ((int) context.progression.size());
    juce::Random r (p.seed * 6151 + 29);
    const int numMoods = juce::jmax (1, (int) ExtraModes::moods().size());
    const int mood = juce::jlimit (0, numMoods - 1, p.style);   // the song's mood (the Theme moods)
    const int bridgeMood = numMoods > 1 ? (mood + 1 + r.nextInt (numMoods - 1)) % numMoods : mood;

    // ---- the materials: one main theme (the chorus), and the sections built from or against it
    const Clip chorus = material (context, p, mood, Section::Chorus, p.seed, bars);
    Clip verse = material (context, p, mood, Section::Verse, p.seed + 101, bars);
    {
        // the verse opens with the main motif, a third lower
        const double bpb = verse.beatsPerBar();
        const auto& sc = verse.scale();
        verse.notes.erase (std::remove_if (verse.notes.begin(), verse.notes.end(), [bpb] (const Note& n) { return n.start < bpb - 1.0e-9; }),
                           verse.notes.end());
        for (auto n : chorus.notes)
            if (n.start < bpb - 1.0e-9)
            {
                const int deg = Theory::pitchToDegree (verse.rootMidi(), sc, Theory::snapToScale (n.pitch, verse.key, sc));
                n.pitch = juce::jlimit (0, 127, Theory::degreeToPitch (verse.rootMidi(), sc, deg - 2));
                n.length = juce::jmin (n.length, bpb - n.start);
                verse.notes.push_back (n);
            }
        verse.sortNotes();
    }
    const Clip bridge = material (context, p, bridgeMood, Section::Bridge, p.seed + 202, bars);
    const Clip preChorus = material (context, p, mood, Section::PreChorus, p.seed + 303, bars);
    const Clip breakdown = material (context, p, mood, Section::Breakdown, p.seed + 404, bars);
    const Clip buildUp = material (context, p, mood, Section::BuildUp, p.seed + 505, bars);
    const Clip interlude = material (context, p, bridgeMood, Section::Interlude, p.seed + 606, bars);
    auto restated = [&chorus, &p] (Section s)
    {
        Clip c = chorus;
        Generator::shapeSection (c, (int) s, p.seed + 700 + (int) s, false);
        return c;
    };

    // ---- lay the song out
    const double sectionBeats = bars * song.beatsPerBar();
    const int allowed = (p.partsOn & partAll) | partMelody;
    std::array<int, 11> seen {};
    double offset = 0.0;
    for (size_t i = 0; i < sections.size(); ++i)
    {
        const auto s = sections[i];
        const int occurrence = seen[(size_t) s]++;
        Clip part;
        switch (s)
        {
            case Section::Chorus:    part = chorus; break;
            case Section::Verse:     part = verse; break;
            case Section::Bridge:    part = bridge; break;
            case Section::PreChorus: part = preChorus; break;
            case Section::Breakdown: part = breakdown; break;
            case Section::BuildUp:   part = buildUp; break;
            case Section::Interlude: part = interlude; break;
            case Section::Intro:
            {
                // the theme, softly and thinned out: the listener hears the idea before the song begins
                part = restated (Section::Intro);
                for (auto& n : part.notes) n.velocity = juce::jmax (0.2f, n.velocity * 0.8f);
                break;
            }
            case Section::Outro:     part = restated (Section::Outro); break;
            case Section::Ending:    part = restated (Section::Ending); break;
            case Section::Free:      part = chorus; break;
        }
        if (occurrence > 0 && (s == Section::Chorus || s == Section::Verse))
            varyLightly (part, p.seed * 31 + (juce::int64) i * 977);

        int bits = sectionParts (s, occurrence) & allowed;
        if (bits == 0) bits = partMelody;
        for (int b = 0; b < bars; ++b) song.arrangement.push_back (bits);

        append (song, part, offset);
        offset += sectionBeats;
    }

    song.lengthBeats = offset;
    song.mode = GenMode::Song;
    song.style = mood;
    song.section = 0;
    song.name = chorus.name;
    song.clampToLength();
    song.applyArrangement (partMelody);
    return song;
}
} // namespace arp::Song
