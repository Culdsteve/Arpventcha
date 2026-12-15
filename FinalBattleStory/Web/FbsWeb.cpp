// Final Battle Story Web: the style composer (StyleComposer.cpp, driven by the 13 example styles),
// Arpventcha's generators and synth, Bardbarian's orchestra and battle drums (BardBridge.cpp), FX,
// MIDI / MP3 / WAV export, compiled to WebAssembly. The page (www/) talks to it with JSON, like Arpventcha Web.
#include <emscripten/bind.h>
#include <emscripten/val.h>
#include "StyleComposer.h"
#include "BardBridge.h"
#include "Engine/Generator.h"
#include "Engine/Transforms.h"
#include "Engine/SynthPresets.h"
#include "Engine/OfflineRenderer.h"
#include "Engine/NameGenerator.h"
#include "Engine/ExtraModes.h"

using namespace fbs;
using arp::Note;

namespace
{
// ============================================================================ instruments
enum Engine { EngineArpventcha = 0, EngineBardbarian = 1 };

struct Instrument
{
    juce::String name, category;
    int engine = EngineBardbarian;
    std::map<juce::String, float> values;
    int gm = 48;
};

std::map<juce::String, float> arpValues (const juce::String& preset)
{
    std::map<juce::String, float> v;
    for (auto& p : arp::SynthPresets::factory())
        if (p.name == preset) { for (auto& kv : p.values) v[kv.first] = kv.second; break; }
    return v;
}

std::map<juce::String, float> bardValues (const juce::String& preset)
{
    for (auto& p : bard::presets()) if (p.name == preset) return p.values;
    return bard::presets().front().values;
}

const std::vector<Instrument>& instruments()
{
    static const std::vector<Instrument> list = []
    {
        std::vector<Instrument> v;
        struct Def { const char* cat; const char* name; int engine; const char* base; int gm; std::initializer_list<std::pair<const char*, float>> kv; };
        const Def defs[] = {
            // the instruments of the examples, built on Arpventcha's synth (A) or Bardbarian's orchestra (B)
            { "Strings", "Violins", 1, "High Strings", 48, {} },
            { "Strings", "String Section", 1, "Full Strings", 48, {} },
            { "Strings", "Staccato Strings", 1, "Spiccato Army", 48, { { "s_level", -5 } } },
            { "Strings", "Tremolo Strings", 0, "Tremolo Strings", 44, {} },
            { "Strings", "Slow Strings", 1, "Sorrow Strings", 49, {} },
            { "Strings", "Chamber Strings", 0, "String Ensemble", 48, {} },
            { "Strings", "Cellos", 1, "Cello Lament", 42, {} },
            { "Strings", "Contrabass", 1, "Dark Contrabass", 43, {} },
            { "Strings", "Bass Strings", 1, "Low Strings Ostinato", 48, {} },
            { "Strings", "Pizzicato", 0, "Pizzicato Strings", 45, {} },
            { "Brass", "Trumpet", 1, "Steel Trumpets", 56, {} },
            { "Brass", "Fanfare Trumpets", 1, "Victory Trumpets", 56, {} },
            { "Brass", "French Horns", 1, "Horn Section", 60, {} },
            { "Brass", "Horn Choir", 1, "Soft Horn Chorale", 60, {} },
            { "Brass", "Trombones", 1, "Bronze Trombones", 57, {} },
            { "Brass", "Tuba", 1, "Tuba Bass", 58, {} },
            { "Brass", "Brass Section", 1, "Brass Choir", 61, {} },
            { "Brass", "Battle Brass", 1, "Warlord Brass", 61, { { "s_level", -6 } } },
            { "Woodwinds", "Flute", 1, "Shepherd Flute", 73, {} },
            { "Woodwinds", "Concert Flute", 0, "Silver Flute", 73, {} },
            { "Woodwinds", "Piccolo", 1, "Piccolo Call", 72, {} },
            { "Woodwinds", "Oboe", 1, "Solo Oboe", 68, {} },
            { "Woodwinds", "Clarinet", 0, "Clarinet Shadow", 71, {} },
            { "Woodwinds", "Bassoon", 0, "Bassoon Grumble", 70, {} },
            { "Harp, Keys & Bells", "Concert Harp", 0, "Celtic Harp", 46, {} },
            { "Harp, Keys & Bells", "Harp Glissando", 0, "Golden Harp Glissando", 46, {} },
            { "Harp, Keys & Bells", "Grand Piano", 0, "Moonlit Grand", 0, {} },
            { "Harp, Keys & Bells", "Celesta", 0, "Celesta of Dreams", 8, {} },
            { "Harp, Keys & Bells", "Glockenspiel", 0, "Steel Glockenspiel", 9, {} },
            { "Harp, Keys & Bells", "Vibraphone", 0, "Soft Vibraphone", 11, {} },
            { "Harp, Keys & Bells", "Marimba", 0, "Woodland Marimba", 12, {} },
            { "Harp, Keys & Bells", "Tubular Bells", 0, "Cathedral Toll", 14, {} },
            { "Voices", "Choir Aahs", 0, "Choir Pad Ahh", 52, {} },
            { "Voices", "Battle Choir", 1, "Barbarian Choir", 52, {} },
            { "Timpani", "Timpani", 1, "War Timpani", 47, {} },
            { "Timpani", "Timpani Thunder", 1, "Timpani Thunder", 47, {} },
        };
        for (auto& d : defs)
        {
            Instrument i { d.name, juce::String ("Final Battle Story · ") + d.cat, d.engine,
                           d.engine == EngineArpventcha ? arpValues (d.base) : bardValues (d.base), d.gm };
            for (auto& kv : d.kv) i.values[kv.first] = kv.second;
            v.push_back (i);
        }
        for (auto& p : arp::SynthPresets::factory())
        {
            Instrument i { p.name, "Arpventcha · " + p.category, EngineArpventcha, {}, 48 };
            for (auto& kv : p.values) i.values[kv.first] = kv.second;
            v.push_back (i);
        }
        for (auto& p : bard::presets())
        {
            // names shared with the lists above get a mark so every name is unique
            juce::String name = p.name;
            for (auto& o : v) if (o.name == name) { name << " (Bardbarian)"; break; }
            v.push_back ({ name, "Bardbarian · " + p.category, EngineBardbarian, p.values, 48 });
        }
        return v;
    }();
    return list;
}

const Instrument& instrument (const juce::String& name)
{
    for (auto& i : instruments()) if (i.name == name) return i;
    return instruments().front();
}

/** The instrument a role of a style starts on: the one the example uses. */
juce::String defaultInstrument (int role, int gm)
{
    switch (gm)
    {
        case 0: return "Grand Piano";
        case 8: return "Celesta";
        case 9: return "Glockenspiel";
        case 11: return "Vibraphone";
        case 12: return "Marimba";
        case 14: return "Tubular Bells";
        case 42: return "Cellos";
        case 43: return "Contrabass";
        case 44: return "Tremolo Strings";
        case 45: return "Pizzicato";
        case 46: return "Concert Harp";
        case 47: return "Timpani";
        case 52: case 53: return "Choir Aahs";
        case 56: case 59: return "Trumpet";
        case 57: return "Trombones";
        case 58: return "Tuba";
        case 60: return "French Horns";
        case 61: case 62: return "Brass Section";
        case 68: case 69: return "Oboe";
        case 70: return "Bassoon";
        case 71: return "Clarinet";
        case 72: return "Piccolo";
        case 73: case 74: case 75: return "Flute";
        default: break;
    }
    switch (role)
    {
        case Melody: case Counter: return "Violins";
        case Accomp: return "Staccato Strings";
        case Pad: return "Slow Strings";
        case Bass: return "Bass Strings";
        default: return "String Section";
    }
}

/** Mix level of each role (dB), before the auto-level. */
float roleGain (int role)
{
    static const float g[] = { 0.0f, -3.0f, -5.0f, -5.0f, -7.0f, -2.5f, -3.0f, -7.0f, -3.0f };
    return g[juce::jlimit (0, NumRoles - 1, role)];
}

// ============================================================================ the idea
constexpr int modeSong = 0, modeSection = 1;   // then Arpventcha's Arpeggio, Motif, Theme, Groove, Phrase
constexpr int numModes = 7;

struct Idea
{
    int style = 0, mode = modeSong, arpStyle = 0, section = 0;
    int key = 0, scale = 0;
    double bpm = 120.0;
    juce::int64 seed = 1;
    float density = 0.6f, range = 0.4f, rest = 0.0f;
    std::array<bool, NumRoles> on {};
    std::array<juce::String, NumRoles> sound;
    bool fxOn = true, loop = true;
    juce::String name;
    bool edited = false;
    Song song;
};

struct State
{
    Idea idea;
    std::vector<Idea> history;
    int historyIndex = -1;
    juce::Random rng;
    std::vector<float> audio;
    double sampleRate = 44100.0;
};

State& st()
{
    static State s;
    return s;
}

const Style& styleOf (const Idea& i) { return styles()[(size_t) juce::jlimit (0, (int) styles().size() - 1, i.style)]; }

juce::StringArray modeNames() { return { "Song", "Section", "Arpeggio", "Motif", "Theme", "Groove", "Phrase" }; }
arp::GenMode arpMode (int mode) { return (arp::GenMode) juce::jlimit (0, 4, mode - 2); }

juce::StringArray sectionNames (const Style& s)
{
    juce::StringArray a;
    for (int i = 0; i < (int) s.sections.size(); ++i)
        a.add (juce::String (i + 1) + ". " + s.sections[(size_t) i].label + " (" + juce::String ((int) s.sections[(size_t) i].bars.size()) + " bars)");
    return a;
}

/** The melody of Arpventcha's generators, over one section of the style. */
void arpventchaMelody (Idea& i)
{
    auto& song = i.song;
    if (song.bars.empty()) return;
    arp::Clip c;
    c.key = i.key;
    c.scaleIndex = i.scale;
    c.sig = song.bars.front().sig;
    c.bpm = i.bpm;
    c.progression.clear();
    for (auto& b : song.bars)
    {
        int d = 0;
        for (auto& ch : song.chords) if (ch.start <= b.start + 1e-6) d = ch.degree;
        c.progression.push_back (d);
    }
    arp::GenParams g;
    g.mode = arpMode (i.mode);
    g.style = i.arpStyle;
    g.density = i.density;
    g.range = i.range;
    g.lengthBars = (int) song.bars.size();
    g.seed = i.seed;
    auto gen = arp::Generator::generate (c, g);
    arp::Generator::applyRests (gen, i.rest, i.seed);
    std::vector<Note> mel;
    for (auto n : gen.notes) if (n.start < song.lengthBeats - 1e-6) mel.push_back (n);
    song.parts[Melody] = mel;
    if (styleOf (i).roles[Counter].present)
    {
        gen.notes = mel;
        song.parts[Counter] = arp::Generator::makeCounter (gen, i.seed);
    }
}

void composeIdea (Idea& i)
{
    ComposeParams p;
    p.style = i.style;
    p.key = i.key;
    p.scale = i.scale;
    p.seed = i.seed;
    p.density = i.density;
    p.range = i.range;
    p.rest = i.rest;
    p.onlySection = i.mode == modeSong ? -1 : i.section;
    i.song = compose (p);
    if (i.mode >= 2) arpventchaMelody (i);
    i.edited = false;
}

juce::String freshName (const Idea& i)
{
    arp::Clip c;
    c.key = i.key;
    c.scaleIndex = i.scale;
    c.bpm = i.bpm;
    c.mode = arp::GenMode::Theme;
    juce::Random r (i.seed * 17 + 3);
    return arp::NameGenerator::generate (c, r);
}

/** A style's starting settings: its key, mode, tempo and instruments. */
void applyStyle (Idea& i, int style)
{
    i.style = juce::jlimit (0, (int) styles().size() - 1, style);
    const auto& s = styleOf (i);
    i.key = s.key;
    i.scale = s.scale;
    i.bpm = s.bpm;
    i.section = 0;
    for (int r = 0; r < NumRoles; ++r)
    {
        i.on[(size_t) r] = s.roles[(size_t) r].present;
        if (r != Drums) i.sound[(size_t) r] = defaultInstrument (r, s.roles[(size_t) r].program);
    }
    i.sound[Drums] = "Battle Drums";
}

void commit (Idea i)
{
    auto& s = st();
    s.idea = i;
    if (s.historyIndex + 1 < (int) s.history.size()) s.history.resize ((size_t) s.historyIndex + 1);
    s.history.push_back (i);
    if (s.history.size() > 60) s.history.erase (s.history.begin());
    s.historyIndex = (int) s.history.size() - 1;
}

void newSeed (Idea& i) { i.seed = st().rng.nextInt64() & 0x7fffffff; }

// ============================================================================ sound
std::vector<bard::Event> eventsOf (const std::vector<Note>& notes, double bpm, double sr, int total, bool drums)
{
    std::vector<bard::Event> ev;
    const double spb = 60.0 / juce::jmax (1.0, bpm);
    for (auto& n : notes)
    {
        const int on = (int) (n.start * spb * sr);
        const int off = (int) ((n.start + juce::jmax (drums ? 0.05 : 0.04, n.playedLength())) * spb * sr);
        if (on >= total) continue;
        int pitch = n.pitch;
        if (drums) pitch = juce::jlimit (0, 127, pitch);
        ev.push_back ({ on, true, pitch, n.velocity });
        ev.push_back ({ juce::jmin (total - 1, juce::jmax (on + 1, off)), false, pitch, 0.0f });
    }
    std::stable_sort (ev.begin(), ev.end(), [] (const bard::Event& a, const bard::Event& b)
                      { return a.sample < b.sample || (a.sample == b.sample && ! a.on && b.on); });
    return ev;
}

juce::AudioBuffer<float> renderArpventcha (const std::vector<bard::Event>& events, const std::map<juce::String, float>& values, double sr, int total)
{
    constexpr int block = 512;
    auto sp = arp::defaultsOf (arp::SynthParams::descriptors());
    arp::ParamValues pv;
    for (auto& kv : values) pv[kv.first] = kv.second;
    arp::applyValues (sp, arp::SynthParams::descriptors(), pv);
    arp::HybridSynth synth;
    synth.prepare (sr, block);
    juce::AudioBuffer<float> out (2, juce::jmax (1, total)), tmp (2, block);
    out.clear();
    juce::MidiBuffer midi;
    size_t e = 0;
    for (int pos = 0; pos < total; pos += block)
    {
        const int n = juce::jmin (block, total - pos);
        midi.clear();
        for (; e < events.size() && events[e].sample < pos + n; ++e)
        {
            const auto& ev = events[e];
            const int at = juce::jlimit (0, n - 1, ev.sample - pos);
            if (ev.on) midi.addEvent (juce::MidiMessage::noteOn (1, ev.pitch, juce::jlimit (0.01f, 1.0f, ev.velocity)), at);
            else       midi.addEvent (juce::MidiMessage::noteOff (1, ev.pitch), at);
        }
        tmp.setSize (2, n, false, false, true);
        tmp.clear();
        synth.setParams (sp);
        synth.renderNextBlock (tmp, midi, 0, n);
        for (int ch = 0; ch < 2; ++ch) out.copyFrom (ch, pos, tmp, ch, 0, n);
    }
    return out;
}

/** Every part through its instrument, then the FX and the mixer. `notes[r]` are in beats from 0. */
juce::AudioBuffer<float> mixParts (const Idea& i, const std::array<std::vector<Note>, NumRoles>& notes, double lengthBeats, double tail)
{
    const double sr = st().sampleRate;
    double end = lengthBeats;
    for (auto& v : notes) for (auto& n : v) end = juce::jmax (end, n.start + n.playedLength());
    const int total = (int) ((end * 60.0 / juce::jmax (1.0, i.bpm) + tail) * sr);
    std::vector<juce::AudioBuffer<float>> parts;
    std::vector<float> gains;
    for (int r = 0; r < NumRoles; ++r)
    {
        if (! i.on[(size_t) r] || notes[(size_t) r].empty()) continue;
        const auto ev = eventsOf (notes[(size_t) r], i.bpm, sr, total, r == Drums);
        if (r == Drums) parts.push_back (bard::renderDrums (ev, sr, total));
        else
        {
            const auto& ins = instrument (i.sound[(size_t) r]);
            parts.push_back (ins.engine == EngineArpventcha ? renderArpventcha (ev, ins.values, sr, total)
                                                            : bard::renderSynth (ev, ins.values, sr, total));
        }
        gains.push_back (roleGain (r));
    }
    if (parts.empty()) { parts.push_back (juce::AudioBuffer<float> (2, juce::jmax (1, total))); parts.back().clear(); gains.push_back (0.0f); }
    return arp::OfflineRenderer::mixAndMaster (parts, gains, arp::defaultsOf (arp::FxParams::descriptors()), i.bpm, sr, i.fxOn);
}

float levelGain (float peak)
{
    if (peak <= 0.0f) return 1.0f;
    const float peakDb = juce::Decibels::gainToDecibels (peak);
    const float outDb = juce::jmin (-1.0f, -1.0f + 0.5f * (peakDb + 13.0f));
    return juce::jlimit (0.25f, 12.0f, juce::Decibels::decibelsToGain (outDb - peakDb));
}

struct Segments { std::vector<std::pair<double, double>> beats; };
Segments& segments()
{
    static Segments s;
    return s;
}
constexpr double segmentTail = 3.0;

// ============================================================================ JSON
juce::var notesVar (const std::vector<Note>& v)
{
    juce::Array<juce::var> a;
    for (auto& n : v) a.add (juce::Array<juce::var> { n.pitch, n.start, n.length, n.velocity });
    return a;
}

juce::String sigName (TimeSig s) { return juce::String (s.num) + "/" + juce::String (s.den); }

juce::String describeStyle (const Style& s)
{
    juce::StringArray parts;
    for (int r = 0; r < NumRoles; ++r)
        if (s.roles[(size_t) r].present)
            parts.add (roleName (r).toLowerCase() + (r == Drums ? juce::String() : " (" + defaultInstrument (r, s.roles[(size_t) r].program) + ")"));
    juce::StringArray metres;
    for (auto& sec : s.sections) for (auto& b : sec.bars) metres.addIfNotAlreadyThere (sigName (b));
    return juce::String ((int) s.bpm) + " bpm, " + metres.joinIntoString (" & ") + ", "
           + arp::Theory::keyNames()[s.key] + " " + arp::Theory::scales()[(size_t) s.scale].name
           + ". Form: " + s.formText() + ". Parts: " + parts.joinIntoString (", ") + ".";
}

std::string ideaJson()
{
    auto& s = st();
    const auto& i = s.idea;
    const auto& song = i.song;
    const auto& sc = arp::Theory::scales()[(size_t) i.scale];
    auto* o = new juce::DynamicObject();
    o->setProperty ("name", i.name);
    o->setProperty ("key", i.key);
    o->setProperty ("scale", i.scale);
    o->setProperty ("bpm", i.bpm);
    o->setProperty ("sigText", song.bars.empty() ? juce::String ("4/4") : sigName (song.bars.front().sig));
    o->setProperty ("beatsPerBar", song.bars.empty() ? 4.0 : song.bars.front().beats);
    juce::Array<juce::var> bars, secs, chords, parts;
    for (auto& b : song.bars) bars.add (juce::Array<juce::var> { b.start, b.beats, sigName (b.sig) });
    for (auto& x : song.sections)
        secs.add (juce::Array<juce::var> { x.label, song.bars[(size_t) x.firstBar].start, x.numBars });
    for (size_t k = 0; k < song.chords.size(); ++k)
        if (k == 0 || song.chords[k].degree != song.chords[k - 1].degree
            || std::any_of (song.bars.begin(), song.bars.end(), [&] (const Bar& b) { return std::abs (b.start - song.chords[k].start) < 1e-6; }))
            chords.add (juce::Array<juce::var> { song.chords[k].start, arp::Theory::diatonicChordName (i.key, sc, song.chords[k].degree) });
    for (int r = 0; r < NumRoles; ++r)
    {
        if (! styleOf (i).roles[(size_t) r].present) continue;
        auto* p = new juce::DynamicObject();
        p->setProperty ("role", r);
        p->setProperty ("id", roleId (r));
        p->setProperty ("name", roleName (r));
        p->setProperty ("on", i.on[(size_t) r]);
        p->setProperty ("sound", i.sound[(size_t) r]);
        p->setProperty ("notes", notesVar (song.parts[(size_t) r]));
        parts.add (juce::var (p));
    }
    o->setProperty ("bars", bars);
    o->setProperty ("sections", secs);
    o->setProperty ("chords", chords);
    o->setProperty ("parts", parts);
    o->setProperty ("lengthBeats", song.lengthBeats);
    o->setProperty ("saga", i.style);
    o->setProperty ("mode", i.mode);
    o->setProperty ("style", i.arpStyle);
    o->setProperty ("section", i.section);
    o->setProperty ("sectionNames", sectionNames (styleOf (i)));
    o->setProperty ("form", styleOf (i).formText());
    o->setProperty ("sagaDescription", describeStyle (styleOf (i)));
    auto figure = i.mode >= 2 ? arp::ExtraModes::describe (arpMode (i.mode), i.arpStyle) : juce::String();
    if (i.mode >= 2 && figure.isEmpty())
        figure = "An Arpventcha figure in place of the melody, over the example's chords, metre and instruments.";
    o->setProperty ("description", i.mode >= 2 ? figure
                                   : i.mode == modeSong ? juce::String ("The whole piece, in the form of the example: each section plays the example's instruments at its strength; sections with the same letter share their themes.")
                                                       : juce::String ("One section of the form, as a loop."));
    o->setProperty ("canUndo", s.historyIndex > 0);
    o->setProperty ("canRedo", s.historyIndex + 1 < (int) s.history.size());
    o->setProperty ("density", i.density);
    o->setProperty ("range", i.range);
    o->setProperty ("rest", i.rest);
    o->setProperty ("fxOn", i.fxOn);
    o->setProperty ("loop", i.loop);
    return juce::JSON::toString (juce::var (o), true).toStdString();
}

juce::String baseName()
{
    const auto& i = st().idea;
    return arp::ClipIO::safeFileName (arp::Theory::keyNames()[i.key] + " " + arp::Theory::scales()[(size_t) i.scale].name + " "
                                      + juce::String ((int) std::round (i.bpm)) + "bpm " + styleOf (i).name
                                      + (i.mode == modeSong ? juce::String() : " " + modeNames()[i.mode]) + " - " + i.name);
}

juce::String zipUp (const juce::Array<juce::File>& files, const juce::String& name)
{
    if (files.size() == 1) return files[0].getFileName();
    juce::ZipFile::Builder b;
    for (auto& f : files) b.addFile (f, 0, f.getFileName());
    auto z = juce::File ("/out").getChildFile (name + ".zip");
    juce::FileOutputStream os (z);
    if (! os.openedOk()) return {};
    b.writeToStream (os, nullptr);
    return z.getFileName();
}

/** A MIDI file with the tempo, every metre change and the given parts (one track each, with its program). */
bool writeMidi (const Idea& i, const std::vector<int>& roles, const juce::File& f)
{
    constexpr int tpq = 960;
    juce::MidiFile mf;
    mf.setTicksPerQuarterNote (tpq);
    juce::MidiMessageSequence meta;
    meta.addEvent (juce::MidiMessage::tempoMetaEvent ((int) (60000000.0 / juce::jmax (1.0, i.bpm))), 0);
    TimeSig last { 0, 0 };
    for (auto& b : i.song.bars)
        if (b.sig.num != last.num || b.sig.den != last.den)
        {
            meta.addEvent (juce::MidiMessage::timeSignatureMetaEvent (b.sig.num, b.sig.den), b.start * tpq);
            last = b.sig;
        }
    meta.addEvent (juce::MidiMessage::textMetaEvent (3, i.name), 0);
    mf.addTrack (meta);
    int channel = 1;
    for (auto r : roles)
    {
        const auto& notes = i.song.parts[(size_t) r];
        if (notes.empty()) continue;
        const bool drums = r == Drums;
        const int ch = drums ? 10 : channel;
        if (! drums) channel = channel == 9 ? 11 : channel + 1;
        juce::MidiMessageSequence seq;
        seq.addEvent (juce::MidiMessage::textMetaEvent (3, roleName (r) + (drums ? juce::String() : " - " + i.sound[(size_t) r])), 0);
        if (! drums) seq.addEvent (juce::MidiMessage::programChange (ch, instrument (i.sound[(size_t) r]).gm), 0);
        for (auto& n : notes)
        {
            const double a = n.start * tpq, z = (n.start + juce::jmax (0.05, n.playedLength())) * tpq;
            seq.addEvent (juce::MidiMessage::noteOn (ch, n.pitch, juce::jlimit (0.01f, 1.0f, n.velocity)), a);
            seq.addEvent (juce::MidiMessage::noteOff (ch, n.pitch), z);
        }
        seq.updateMatchedPairs();
        mf.addTrack (seq);
    }
    juce::FileOutputStream os (f);
    return os.openedOk() && mf.writeTo (os);
}

juce::String notesToText (const std::vector<Note>& v)
{
    juce::StringArray a;
    for (auto& n : v)
        a.add (juce::String (n.pitch) + "," + juce::String (n.start, 4) + "," + juce::String (n.length, 4) + "," + juce::String (n.velocity, 3));
    return a.joinIntoString (";");
}

std::vector<Note> notesFromText (const juce::String& t)
{
    std::vector<Note> v;
    for (auto& item : juce::StringArray::fromTokens (t, ";", ""))
    {
        auto f = juce::StringArray::fromTokens (item, ",", "");
        if (f.size() < 4) continue;
        Note n;
        n.pitch = f[0].getIntValue(); n.start = f[1].getDoubleValue(); n.length = f[2].getDoubleValue(); n.velocity = f[3].getFloatValue();
        v.push_back (n);
    }
    return v;
}

std::string fresh (Idea i, bool rename = true)
{
    composeIdea (i);
    if (rename) i.name = freshName (i);
    commit (i);
    return ideaJson();
}

juce::StringArray melodicInstruments()
{
    juce::StringArray a;
    for (auto& i : instruments())
        if (! i.category.contains ("Timpani") && ! i.category.contains ("Bass") && ! i.category.contains ("Percussion")
            && ! i.category.contains ("Low End") && ! i.category.contains ("Ambience") && ! i.category.contains ("Drone"))
            a.add (i.name);
    return a;
}
} // namespace

// ============================================================================ API (JSON strings)
std::string lists()
{
    auto* o = new juce::DynamicObject();
    juce::StringArray names;
    for (auto& s : styles()) names.add (s.name);
    o->setProperty ("sagas", names);
    o->setProperty ("modes", modeNames());
    juce::Array<juce::var> styleLists;
    for (int m = 0; m < numModes; ++m) styleLists.add (m >= 2 ? arp::Generator::stylesFor (arpMode (m)) : juce::StringArray());
    o->setProperty ("styles", styleLists);
    o->setProperty ("keys", arp::Theory::keyNames());
    juce::StringArray scales;
    for (auto& sc : arp::Theory::scales()) scales.add (sc.name);
    o->setProperty ("scales", scales);
    juce::Array<juce::var> ins;
    for (auto& i : instruments()) ins.add (juce::Array<juce::var> { i.name, i.category });
    o->setProperty ("presets", ins);
    return juce::JSON::toString (juce::var (o), true).toStdString();
}

std::string setSaga (int style)
{
    Idea i = st().idea;
    applyStyle (i, style);
    newSeed (i);
    return fresh (i);
}

std::string init (double sampleRate, int seed)
{
    auto& s = st();
    s.sampleRate = sampleRate;
    s.rng.setSeed (seed);
    Idea i;
    i.seed = seed & 0x7fffffff;
    applyStyle (i, 0);   // Title
    return fresh (i);
}

std::string generateNew (bool seedToo)
{
    Idea i = st().idea;
    if (seedToo) newSeed (i);
    return fresh (i);
}

std::string setMode (int mode)
{
    Idea i = st().idea;
    i.mode = juce::jlimit (0, numModes - 1, mode);
    i.arpStyle = 0;
    if (i.mode != modeSong)
    {
        // a section with the melody playing, preferably a main theme (A)
        const auto& s = styleOf (i);
        if (i.section >= (int) s.sections.size() || s.sections[(size_t) i.section].label == "Intro" || s.sections[(size_t) i.section].label == "Ending")
            for (int k = 0; k < (int) s.sections.size(); ++k)
                if (s.sections[(size_t) k].label != "Intro" && s.sections[(size_t) k].label != "Ending") { i.section = k; break; }
    }
    newSeed (i);
    return fresh (i);
}

std::string setStyle (int arpStyle)
{
    Idea i = st().idea;
    i.arpStyle = arpStyle;
    newSeed (i);
    return fresh (i);
}

std::string setSection (int section)
{
    Idea i = st().idea;
    i.section = juce::jlimit (0, (int) styleOf (i).sections.size() - 1, section);
    return fresh (i, false);
}

std::string setKnobs (float density, float range, float rest, int)
{
    Idea i = st().idea;
    i.density = density; i.range = range; i.rest = rest;
    return fresh (i, false);
}

std::string setContext (int key, int scale, double bpm, int, std::string)
{
    Idea i = st().idea;
    const bool harmony = key != i.key || scale != i.scale;
    i.key = juce::jlimit (0, 11, key);
    i.scale = juce::jlimit (0, (int) arp::Theory::scales().size() - 1, scale);
    i.bpm = juce::jlimit (30.0, 300.0, bpm);
    if (harmony) return fresh (i, false);
    commit (i);
    return ideaJson();
}

std::string dice()
{
    auto& r = st().rng;
    Idea i = st().idea;
    applyStyle (i, r.nextInt ((int) styles().size()));
    const float x = r.nextFloat();
    i.mode = x < 0.6f ? modeSong : x < 0.75f ? modeSection : 2 + r.nextInt (5);
    i.arpStyle = i.mode >= 2 ? r.nextInt (juce::jmax (1, arp::Generator::stylesFor (arpMode (i.mode)).size())) : 0;
    i.section = r.nextInt ((int) styleOf (i).sections.size());
    if (r.nextFloat() < 0.4f) i.key = r.nextInt (12);
    i.bpm = std::round (styleOf (i).bpm * (0.94 + 0.12 * r.nextFloat()));
    i.density = 0.35f + 0.55f * r.nextFloat();
    i.range = 0.2f + 0.6f * r.nextFloat();
    i.rest = r.nextFloat() < 0.6f ? 0.0f : 0.05f + 0.25f * r.nextFloat();
    // new sounds for the melody and the counter melody, often from the style's own families
    const auto melodic = melodicInstruments();
    auto pickSound = [&] (int role)
    {
        if (r.nextFloat() < 0.4f) return;
        if (r.nextFloat() < 0.6f)
        {
            juce::StringArray fbsList;
            for (auto& ins : instruments()) if (ins.category.startsWith ("Final Battle Story") && ! ins.category.contains ("Timpani")) fbsList.add (ins.name);
            i.sound[(size_t) role] = fbsList[r.nextInt (fbsList.size())];
        }
        else i.sound[(size_t) role] = melodic[r.nextInt (melodic.size())];
    };
    pickSound (Melody);
    if (styleOf (i).roles[Counter].present)
    {
        pickSound (Counter);
        if (i.sound[Counter] == i.sound[Melody]) i.sound[Counter] = defaultInstrument (Counter, styleOf (i).roles[Counter].program);
    }
    newSeed (i);
    return fresh (i);
}

std::string variation()
{
    Idea i = st().idea;
    if (i.song.bars.empty()) return ideaJson();
    arp::Clip c;
    c.key = i.key; c.scaleIndex = i.scale; c.sig = i.song.bars.front().sig; c.bpm = i.bpm;
    c.lengthBeats = i.song.lengthBeats;
    c.notes = i.song.parts[Melody];
    c.progression.clear();
    for (auto& b : i.song.bars)
    {
        int d = 0;
        for (auto& ch : i.song.chords) if (ch.start <= b.start + 1e-6) d = ch.degree;
        c.progression.push_back (d);
    }
    i.song.parts[Melody] = arp::Generator::variation (c, st().rng).notes;
    i.edited = true;
    commit (i);
    return ideaJson();
}

std::string setPart (int role, bool on)
{
    Idea i = st().idea;
    if (role >= 0 && role < NumRoles) i.on[(size_t) role] = on;
    commit (i);
    return ideaJson();
}

std::string setPartSound (int role, std::string sound)
{
    Idea i = st().idea;
    if (role >= 0 && role < NumRoles) i.sound[(size_t) role] = juce::String (sound);
    commit (i);
    return ideaJson();
}

std::string setFx (bool fxOn, bool loop)
{
    Idea i = st().idea;
    i.fxOn = fxOn; i.loop = loop;
    st().idea = i;
    if (st().historyIndex >= 0) st().history[(size_t) st().historyIndex] = i;
    return ideaJson();
}

std::string transform (std::string what)
{
    Idea i = st().idea;
    arp::Clip c;
    c.key = i.key; c.scaleIndex = i.scale; c.bpm = i.bpm;
    c.lengthBeats = i.song.lengthBeats;
    c.notes = i.song.parts[Melody];
    auto& r = st().rng;
    if (what == "octUp" || what == "octDown") { arp::Transforms::selectAll (c, false); arp::Transforms::transposeOctave (c, what == "octUp" ? 1 : -1); }
    else if (what == "quantize") arp::Transforms::quantize (c, 0.25);
    else if (what == "humanize") arp::Transforms::humanize (c, r);
    else if (what == "scatter")  arp::Transforms::scatterPitch (c, r);
    else if (what == "velocity") arp::Transforms::randomizeVelocities (c, r);
    else if (what == "gates")    arp::Transforms::randomizeGates (c, r);
    else return ideaJson();
    i.song.parts[Melody] = c.notes;
    i.edited = true;
    commit (i);
    return ideaJson();
}

std::string undo()
{
    auto& s = st();
    if (s.historyIndex > 0) s.idea = s.history[(size_t) --s.historyIndex];
    return ideaJson();
}

std::string redo()
{
    auto& s = st();
    if (s.historyIndex + 1 < (int) s.history.size()) s.idea = s.history[(size_t) ++s.historyIndex];
    return ideaJson();
}

std::string renameIdea (std::string name)
{
    Idea i = st().idea;
    i.name = juce::String (name).trim();
    if (i.name.isEmpty()) { newSeed (i); i.name = freshName (i); }
    commit (i);
    return ideaJson();
}

/** Splits the idea into segments of whole bars (the first short so playback starts soon, then about 7 seconds each) for playback. */
std::string prepareSegments()
{
    const auto& i = st().idea;
    auto& seg = segments();
    seg.beats.clear();
    const double spb = 60.0 / juce::jmax (1.0, i.bpm);
    const auto& bars = i.song.bars;
    double from = 0.0;
    for (size_t b = 0; b < bars.size(); ++b)
    {
        const double end = bars[b].start + bars[b].beats;
        if ((end - from) * spb >= (seg.beats.empty() ? 2.5 : 7.0) || b + 1 == bars.size())
        {
            seg.beats.push_back ({ from, end });
            from = end;
        }
    }
    if (seg.beats.empty()) seg.beats.push_back ({ 0.0, juce::jmax (1.0, i.song.lengthBeats) });
    auto* o = new juce::DynamicObject();
    o->setProperty ("clipSeconds", i.song.lengthBeats * spb);
    o->setProperty ("tail", segmentTail);
    juce::Array<juce::var> list;
    for (auto& [a, z] : seg.beats) list.add (juce::Array<juce::var> { a * spb, z * spb });
    o->setProperty ("segments", list);
    return juce::JSON::toString (juce::var (o), true).toStdString();
}

std::string renderSegment (int index)
{
    auto& s = st();
    const auto& i = s.idea;
    auto& seg = segments();
    s.audio.clear();
    int frames = 0;
    if (index >= 0 && index < (int) seg.beats.size())
    {
        const auto [from, to] = seg.beats[(size_t) index];
        std::array<std::vector<Note>, NumRoles> cut;
        bool any = false;
        for (int r = 0; r < NumRoles; ++r)
            for (auto n : i.song.parts[(size_t) r])
                if (n.start >= from - 1e-6 && n.start < to - 1e-6) { n.start -= from; cut[(size_t) r].push_back (n); any = true; }
        if (any)
        {
            auto mix = mixParts (i, cut, to - from, segmentTail);
            frames = mix.getNumSamples();
            s.audio.assign ((size_t) frames * 2, 0.0f);
            for (int k = 0; k < frames; ++k)
            {
                s.audio[(size_t) k * 2] = mix.getSample (0, k);
                s.audio[(size_t) k * 2 + 1] = mix.getSample (juce::jmin (1, mix.getNumChannels() - 1), k);
            }
        }
    }
    auto* o = new juce::DynamicObject();
    o->setProperty ("frames", frames);
    o->setProperty ("sampleRate", s.sampleRate);
    return juce::JSON::toString (juce::var (o), true).toStdString();
}

emscripten::val audioData()
{
    auto& a = st().audio;
    return emscripten::val (emscripten::typed_memory_view (a.size(), a.data()));
}

std::string exportFiles (std::string kind)
{
    const auto& i = st().idea;
    juce::File dir ("/out");
    dir.deleteRecursively();
    dir.createDirectory();
    const auto base = baseName();
    juce::Array<juce::File> files;
    if (kind == "midi" || kind == "mp3midi")
    {
        std::vector<int> all;
        for (int r = 0; r < NumRoles; ++r)
            if (i.on[(size_t) r] && ! i.song.parts[(size_t) r].empty())
            {
                all.push_back (r);
                auto f = dir.getChildFile (base + " " + roleName (r) + ".mid");
                if (writeMidi (i, { r }, f)) files.add (f);
            }
        auto f = dir.getChildFile (base + " All Parts.mid");
        if (all.size() > 1 && writeMidi (i, all, f)) files.insert (0, f);
    }
    if (kind == "mp3" || kind == "wav" || kind == "mp3midi")
    {
        auto mix = mixParts (i, i.song.parts, i.song.lengthBeats, 5.0);
        mix.applyGain (levelGain (mix.getMagnitude (0, mix.getNumSamples())));
        auto f = dir.getChildFile (base + (kind == "wav" ? ".wav" : ".mp3"));
        if (arp::OfflineRenderer::writeAudioFile (mix, st().sampleRate, f)) files.insert (0, f);
    }
    auto* o = new juce::DynamicObject();
    o->setProperty ("file", files.isEmpty() ? juce::String() : "/out/" + zipUp (files, base));
    return juce::JSON::toString (juce::var (o), true).toStdString();
}

/** The idea as small XML (for keeping and for share links): the settings and sounds; the notes only
    if the melody was edited, since the composer writes the same piece again from the settings. */
std::string saveState()
{
    const auto& i = st().idea;
    juce::ValueTree v ("FBS");
    v.setProperty ("style", i.style, nullptr);
    v.setProperty ("mode", i.mode, nullptr);
    v.setProperty ("arpStyle", i.arpStyle, nullptr);
    v.setProperty ("section", i.section, nullptr);
    v.setProperty ("key", i.key, nullptr);
    v.setProperty ("scale", i.scale, nullptr);
    v.setProperty ("bpm", i.bpm, nullptr);
    v.setProperty ("seed", (juce::int64) i.seed, nullptr);
    v.setProperty ("density", i.density, nullptr);
    v.setProperty ("range", i.range, nullptr);
    v.setProperty ("rest", i.rest, nullptr);
    juce::String on;
    for (auto b : i.on) on << (b ? "1" : "0");
    v.setProperty ("on", on, nullptr);
    juce::StringArray sounds;
    for (auto& x : i.sound) sounds.add (x);
    v.setProperty ("sounds", sounds.joinIntoString ("|"), nullptr);
    v.setProperty ("fx", i.fxOn, nullptr);
    v.setProperty ("loop", i.loop, nullptr);
    v.setProperty ("name", i.name, nullptr);
    if (i.edited) v.setProperty ("melody", notesToText (i.song.parts[Melody]), nullptr);
    return v.toXmlString().toStdString();
}

std::string loadState (std::string xml)
{
    auto v = juce::ValueTree::fromXml (juce::String (xml));
    if (! v.isValid() || ! v.hasType ("FBS")) return ideaJson();
    Idea i;
    applyStyle (i, v.getProperty ("style", 0));
    i.mode = juce::jlimit (0, numModes - 1, (int) v.getProperty ("mode", 0));
    i.arpStyle = v.getProperty ("arpStyle", 0);
    i.section = juce::jlimit (0, (int) styleOf (i).sections.size() - 1, (int) v.getProperty ("section", 0));
    i.key = juce::jlimit (0, 11, (int) v.getProperty ("key", i.key));
    i.scale = juce::jlimit (0, (int) arp::Theory::scales().size() - 1, (int) v.getProperty ("scale", i.scale));
    i.bpm = v.getProperty ("bpm", i.bpm);
    i.seed = (juce::int64) v.getProperty ("seed", 1);
    i.density = v.getProperty ("density", i.density);
    i.range = v.getProperty ("range", i.range);
    i.rest = v.getProperty ("rest", i.rest);
    const auto on = v.getProperty ("on").toString();
    for (int r = 0; r < NumRoles && r < on.length(); ++r) i.on[(size_t) r] = on[r] == '1' && styleOf (i).roles[(size_t) r].present;
    const auto sounds = juce::StringArray::fromTokens (v.getProperty ("sounds").toString(), "|", "");
    for (int r = 0; r < NumRoles && r < sounds.size(); ++r) if (sounds[r].isNotEmpty()) i.sound[(size_t) r] = sounds[r];
    i.fxOn = v.getProperty ("fx", true);
    i.loop = v.getProperty ("loop", true);
    composeIdea (i);
    i.name = v.getProperty ("name", freshName (i)).toString();
    if (v.hasProperty ("melody")) { i.song.parts[Melody] = notesFromText (v.getProperty ("melody").toString()); i.edited = true; }
    commit (i);
    return ideaJson();
}

EMSCRIPTEN_BINDINGS (finalbattlestory)
{
    emscripten::function ("lists", &lists);
    emscripten::function ("init", &init);
    emscripten::function ("setSaga", &setSaga);
    emscripten::function ("generateNew", &generateNew);
    emscripten::function ("setMode", &setMode);
    emscripten::function ("setStyle", &setStyle);
    emscripten::function ("setSection", &setSection);
    emscripten::function ("setKnobs", &setKnobs);
    emscripten::function ("setContext", &setContext);
    emscripten::function ("dice", &dice);
    emscripten::function ("variation", &variation);
    emscripten::function ("setPart", &setPart);
    emscripten::function ("setPartSound", &setPartSound);
    emscripten::function ("setFx", &setFx);
    emscripten::function ("transform", &transform);
    emscripten::function ("undo", &undo);
    emscripten::function ("redo", &redo);
    emscripten::function ("rename", &renameIdea);
    emscripten::function ("prepareSegments", &prepareSegments);
    emscripten::function ("renderSegment", &renderSegment);
    emscripten::function ("audioData", &audioData);
    emscripten::function ("exportFiles", &exportFiles);
    emscripten::function ("saveState", &saveState);
    emscripten::function ("loadState", &loadState);
}
