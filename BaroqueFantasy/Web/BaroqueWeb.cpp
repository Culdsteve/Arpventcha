// Baroque Fantasy Web: the baroque composer (BaroqueComposer.cpp), the Arcana synth (ArcanaSynth.cpp) and
// the Aether granular synth (GrainSynth.cpp),
// Arpventcha's FX, mixer and MP3 encoder, compiled to WebAssembly. The page (www/) talks to it with JSON,
// like Arpventcha Web.
#include <emscripten/bind.h>
#include <emscripten/val.h>
#include "BaroqueComposer.h"
#include "ArcanaSynth.h"
#include "GrainSynth.h"
#include "Engine/Theory.h"
#include "Engine/Transforms.h"
#include "Engine/OfflineRenderer.h"
#include "Engine/NameGenerator.h"
#include "Engine/FxChain.h"

using namespace bq;

namespace
{
constexpr int modeMovement = 0, modeSection = 1, numModes = 2;

struct Idea
{
    int form = 0, mode = modeMovement, magic = 0, section = 0;
    int key = 0, scale = 0;            // scale: index into arp::Theory::scales()
    double bpm = 72.0;
    juce::int64 seed = 1, melodySeed = 1;
    float density = 0.6f, range = 0.5f, rest = 0.0f;
    std::array<bool, NumTracks> on { true, true, true, true };
    std::array<juce::String, NumTracks> sound;
    bool fxOn = true, loop = true;
    int synth = 0;                     // 0 Arcana (modelled), 1 Aether (granular)
    juce::String name;
    bool edited = false;
    Piece piece;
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

const FormDef& formOf (const Idea& i) { return forms()[(size_t) juce::jlimit (0, (int) forms().size() - 1, i.form)]; }

int scaleIndexToChoice (int scale)
{
    const auto& c = scaleChoices();
    for (int k = 0; k < (int) c.size(); ++k) if (c[(size_t) k] == scale) return k;
    return 0;
}
int choiceToScale (int choice) { const auto& c = scaleChoices(); return c[(size_t) juce::jlimit (0, (int) c.size() - 1, choice)]; }
int validScale (int scale) { return choiceToScale (scaleIndexToChoice (scale)); }

Params paramsOf (const Idea& i)
{
    Params p;
    p.form = i.form; p.magic = i.magic; p.key = i.key; p.scale = i.scale;
    p.seed = i.seed; p.melodySeed = i.melodySeed;
    p.density = i.density; p.range = i.range; p.rest = i.rest;
    p.onlySection = i.mode == modeSection ? i.section : -1;
    return p;
}

void composeIdea (Idea& i)
{
    i.piece = compose (paramsOf (i));
    i.edited = false;
}

juce::String freshName (const Idea& i)
{
    arp::Clip c;
    c.key = i.key;
    c.scaleIndex = i.scale;
    c.bpm = i.bpm;
    c.mode = arp::GenMode::Theme;
    juce::Random r (i.seed * 17 + i.melodySeed * 3 + 1);
    return arp::NameGenerator::generate (c, r);
}

/** A form's starting settings: its tempo, magic style and instruments. */
void applyForm (Idea& i, int form)
{
    i.form = juce::jlimit (0, (int) forms().size() - 1, form);
    const auto& f = formOf (i);
    i.bpm = f.bpm;
    i.magic = f.defaultMagic;
    i.section = 0;
    i.sound = { f.melodySound, f.magicSound, f.continuoSound, f.bassSound };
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

juce::int64 nextSeed() { return st().rng.nextInt64() & 0x7fffffff; }

// ============================================================================ sound
float trackGain (int t)
{
    static const float g[] = { 0.0f, -5.0f, -7.5f, -3.0f };
    return g[juce::jlimit (0, NumTracks - 1, t)];
}

arp::FxParams fxParams()
{
    auto fx = arp::defaultsOf (arp::FxParams::descriptors());
    fx.chOn = 0;                 // the synth has its own ensemble
    fx.dlMix = 0.14f; fx.dlFeedback = 0.35f;
    fx.rvSize = 0.82f; fx.rvDamp = 0.4f; fx.rvMix = 0.3f; fx.rvPreDelay = 22;
    return fx;
}

std::vector<arcana::Event> eventsOf (const std::vector<Note>& notes, double bpm, double sr, int total)
{
    std::vector<arcana::Event> ev;
    const double spb = 60.0 / juce::jmax (1.0, bpm);
    for (auto& n : notes)
    {
        const int on = (int) (n.start * spb * sr);
        const int off = (int) ((n.start + juce::jmax (0.03, n.playedLength())) * spb * sr);
        if (on >= total) continue;
        ev.push_back ({ on, true, n.pitch, n.velocity });
        ev.push_back ({ juce::jmin (total - 1, juce::jmax (on + 1, off)), false, n.pitch, 0.0f });
    }
    std::stable_sort (ev.begin(), ev.end(), [] (const arcana::Event& a, const arcana::Event& b)
                      { return a.sample < b.sample || (a.sample == b.sample && ! a.on && b.on); });
    return ev;
}

juce::AudioBuffer<float> mixParts (const Idea& i, const std::array<std::vector<Note>, NumTracks>& notes, double lengthBeats, double tail)
{
    const double sr = st().sampleRate;
    double end = lengthBeats;
    for (auto& v : notes) for (auto& n : v) end = juce::jmax (end, n.start + n.playedLength());
    const int total = (int) ((end * 60.0 / juce::jmax (1.0, i.bpm) + tail) * sr);
    std::vector<juce::AudioBuffer<float>> parts;
    std::vector<float> gains;
    for (int t = 0; t < NumTracks; ++t)
    {
        if (! i.on[(size_t) t] || notes[(size_t) t].empty()) continue;
        const auto ev = eventsOf (notes[(size_t) t], i.bpm, sr, total);
        const auto& sp = arcana::find (i.sound[(size_t) t]).p;
        parts.push_back (i.synth == 1 ? aether::render (ev, sp, sr, total) : arcana::render (ev, sp, sr, total));
        gains.push_back (trackGain (t));
    }
    if (parts.empty()) { parts.push_back (juce::AudioBuffer<float> (2, juce::jmax (1, total))); parts.back().clear(); gains.push_back (0.0f); }
    return arp::OfflineRenderer::mixAndMaster (parts, gains, fxParams(), i.bpm, sr, i.fxOn);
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

juce::String sigText (const FormDef& f) { return juce::String (f.num) + "/" + juce::String (f.den); }

juce::StringArray sectionNames (const Idea& i)
{
    juce::StringArray a;
    auto secs = sectionsOf (paramsOf (i));
    for (int k = 0; k < (int) secs.size(); ++k)
        a.add (juce::String (k + 1) + ". " + secs[(size_t) k].label + " (" + juce::String (secs[(size_t) k].numBars) + " bars)");
    return a;
}

juce::String formText (const Idea& i)
{
    juce::StringArray a;
    for (auto& s : sectionsOf (paramsOf (i))) a.add (s.label);
    return a.joinIntoString (" · ");
}

std::string ideaJson()
{
    auto& s = st();
    const auto& i = s.idea;
    const auto& pc = i.piece;
    const auto& f = formOf (i);
    auto* o = new juce::DynamicObject();
    o->setProperty ("name", i.name);
    o->setProperty ("key", i.key);
    o->setProperty ("scale", scaleIndexToChoice (i.scale));
    o->setProperty ("bpm", i.bpm);
    o->setProperty ("sigText", sigText (f));
    juce::Array<juce::var> bars, secs, chords, parts;
    for (auto& b : pc.bars) bars.add (juce::Array<juce::var> { b.start, b.beats, juce::String (b.num) + "/" + juce::String (b.den) });
    for (auto& x : pc.sections)
        secs.add (juce::Array<juce::var> { x.label, pc.bars.empty() ? 0.0 : pc.bars[(size_t) x.firstBar].start, x.numBars });
    juce::String last;
    for (auto& h : pc.chords)
    {
        const bool barStart = std::any_of (pc.bars.begin(), pc.bars.end(), [&] (const Bar& b) { return std::abs (b.start - h.start) < 1e-6; });
        if (h.name != last || barStart) chords.add (juce::Array<juce::var> { h.start, h.name });
        last = h.name;
    }
    for (int t = 0; t < NumTracks; ++t)
    {
        auto* p = new juce::DynamicObject();
        p->setProperty ("role", t);
        p->setProperty ("id", trackId (t));
        p->setProperty ("name", trackName (t));
        p->setProperty ("on", i.on[(size_t) t]);
        p->setProperty ("sound", i.sound[(size_t) t]);
        p->setProperty ("notes", notesVar (pc.parts[(size_t) t]));
        parts.add (juce::var (p));
    }
    o->setProperty ("bars", bars);
    o->setProperty ("sections", secs);
    o->setProperty ("chords", chords);
    o->setProperty ("parts", parts);
    o->setProperty ("lengthBeats", pc.lengthBeats);
    o->setProperty ("form", i.form);
    o->setProperty ("mode", i.mode);
    o->setProperty ("magic", i.magic);
    o->setProperty ("section", i.section);
    o->setProperty ("sectionNames", sectionNames (i));
    o->setProperty ("formText", formText (i));
    o->setProperty ("formDescription", juce::String (f.description) + " " + sigText (f) + ", around " + juce::String ((int) f.bpm) + " bpm.");
    o->setProperty ("magicDescription", magicStyles()[(size_t) juce::jlimit (0, (int) magicStyles().size() - 1, i.magic)].description);
    o->setProperty ("canUndo", s.historyIndex > 0);
    o->setProperty ("canRedo", s.historyIndex + 1 < (int) s.history.size());
    o->setProperty ("density", i.density);
    o->setProperty ("range", i.range);
    o->setProperty ("rest", i.rest);
    o->setProperty ("fxOn", i.fxOn);
    o->setProperty ("synth", i.synth);
    o->setProperty ("loop", i.loop);
    return juce::JSON::toString (juce::var (o), true).toStdString();
}

juce::String baseName()
{
    const auto& i = st().idea;
    return arp::ClipIO::safeFileName (arp::Theory::keyNames()[i.key] + " " + arp::Theory::scales()[(size_t) i.scale].name + " "
                                      + juce::String ((int) std::round (i.bpm)) + "bpm " + juce::String::fromUTF8 (formOf (i).name)
                                      + (i.mode == modeSection ? juce::String (" (section)") : juce::String()) + " - " + i.name);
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

bool writeMidi (const Idea& i, const std::vector<int>& tracks, const juce::File& file)
{
    constexpr int tpq = 960;
    const auto& f = formOf (i);
    juce::MidiFile mf;
    mf.setTicksPerQuarterNote (tpq);
    juce::MidiMessageSequence meta;
    meta.addEvent (juce::MidiMessage::tempoMetaEvent ((int) (60000000.0 / juce::jmax (1.0, i.bpm))), 0);
    meta.addEvent (juce::MidiMessage::timeSignatureMetaEvent (f.num, f.den), 0);
    meta.addEvent (juce::MidiMessage::textMetaEvent (3, i.name), 0);
    mf.addTrack (meta);
    int channel = 1;
    for (auto t : tracks)
    {
        const auto& notes = i.piece.parts[(size_t) t];
        if (notes.empty()) continue;
        juce::MidiMessageSequence seq;
        seq.addEvent (juce::MidiMessage::textMetaEvent (3, trackName (t) + " - " + i.sound[(size_t) t]), 0);
        seq.addEvent (juce::MidiMessage::programChange (channel, arcana::find (i.sound[(size_t) t]).p.gm), 0);
        for (auto& n : notes)
        {
            seq.addEvent (juce::MidiMessage::noteOn (channel, n.pitch, juce::jlimit (0.01f, 1.0f, n.velocity)), n.start * tpq);
            seq.addEvent (juce::MidiMessage::noteOff (channel, n.pitch), (n.start + juce::jmax (0.03, n.playedLength())) * tpq);
        }
        seq.updateMatchedPairs();
        mf.addTrack (seq);
        ++channel;
    }
    juce::FileOutputStream os (file);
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

/** The presets of these families, plus these instruments with all their variants. */
juce::StringArray soundsIn (std::initializer_list<const char*> categories, std::initializer_list<const char*> extra = {})
{
    juce::StringArray a;
    for (auto& p : arcana::presets())
    {
        bool in = false;
        for (auto* c : categories) if (p.category == c) in = true;
        for (auto* e : extra) if (p.group.endsWith (juce::String (" · ") + e)) in = true;
        if (in) a.add (p.name);
    }
    return a;
}
} // namespace

// ============================================================================ API (JSON strings)
std::string lists()
{
    auto* o = new juce::DynamicObject();
    juce::StringArray f, m;
    for (auto& x : forms()) f.add (juce::String::fromUTF8 (x.name));
    o->setProperty ("forms", f);
    o->setProperty ("modes", juce::StringArray { "Whole movement", "One section" });
    juce::Array<juce::var> mg;
    for (auto& x : magicStyles()) mg.add (juce::Array<juce::var> { x.name, x.group });
    o->setProperty ("magic", mg);
    o->setProperty ("keys", arp::Theory::keyNames());
    juce::StringArray scales;
    for (auto s : scaleChoices()) scales.add (arp::Theory::scales()[(size_t) s].name);
    o->setProperty ("scales", scales);
    juce::Array<juce::var> ins;
    for (auto& p : arcana::presets()) ins.add (juce::Array<juce::var> { p.name, p.group });
    o->setProperty ("presets", ins);
    o->setProperty ("synths", juce::StringArray { "Arcana (modelled)", "Aether (granular)" });
    return juce::JSON::toString (juce::var (o), true).toStdString();
}

std::string init (double sampleRate, int seed)
{
    auto& s = st();
    s.sampleRate = sampleRate;
    s.rng.setSeed (seed);
    Idea i;
    i.seed = seed & 0x7fffffff;
    i.melodySeed = nextSeed();
    applyForm (i, 0);   // a Prelude
    i.scale = 0;
    return fresh (i);
}

std::string setForm (int form)
{
    Idea i = st().idea;
    applyForm (i, form);
    i.seed = nextSeed();
    i.melodySeed = nextSeed();
    return fresh (i);
}

std::string generateNew (bool seedToo)
{
    Idea i = st().idea;
    if (seedToo) i.seed = nextSeed();
    i.melodySeed = nextSeed();
    return fresh (i);
}

std::string setMode (int mode)
{
    Idea i = st().idea;
    i.mode = juce::jlimit (0, numModes - 1, mode);
    return fresh (i, false);
}

std::string setMagic (int magic)
{
    Idea i = st().idea;
    i.magic = juce::jlimit (0, (int) magicStyles().size() - 1, magic);
    return fresh (i, false);
}

std::string setSection (int section)
{
    Idea i = st().idea;
    i.section = juce::jlimit (0, (int) sectionsOf (paramsOf (i)).size() - 1, section);
    return fresh (i, false);
}

std::string setKnobs (float density, float range, float rest)
{
    Idea i = st().idea;
    i.density = density; i.range = range; i.rest = rest;
    return fresh (i, false);
}

std::string setContext (int key, int scaleChoice, double bpm)
{
    Idea i = st().idea;
    const int scale = choiceToScale (scaleChoice);
    const bool harmony = key != i.key || scale != i.scale;
    i.key = juce::jlimit (0, 11, key);
    i.scale = scale;
    i.bpm = juce::jlimit (30.0, 300.0, bpm);
    if (harmony) return fresh (i, false);
    commit (i);
    return ideaJson();
}

std::string dice()
{
    auto& r = st().rng;
    Idea i = st().idea;
    applyForm (i, r.nextInt ((int) forms().size()));
    i.mode = r.nextFloat() < 0.8f ? modeMovement : modeSection;
    if (r.nextFloat() < 0.75f) i.magic = r.nextInt ((int) magicStyles().size());
    i.key = r.nextInt (12);
    const float x = r.nextFloat();
    const auto& choices = scaleChoices();
    i.scale = x < 0.4f ? 0 : x < 0.75f ? 1 : choices[(size_t) r.nextInt ((int) choices.size())];
    i.bpm = std::round (formOf (i).bpm * (0.92 + 0.16 * r.nextFloat()));
    i.density = 0.35f + 0.55f * r.nextFloat();
    i.range = 0.2f + 0.7f * r.nextFloat();
    i.rest = r.nextFloat() < 0.7f ? 0.0f : 0.05f + 0.2f * r.nextFloat();
    i.seed = nextSeed();
    i.melodySeed = nextSeed();
    i.section = r.nextInt (juce::jmax (1, (int) sectionsOf (paramsOf (i)).size()));
    // new sounds for some of the tracks, each from the families that suit it
    auto pickFrom = [&] (int t, const juce::StringArray& list) { if (r.nextFloat() < 0.6f && list.size() > 0) i.sound[(size_t) t] = list[r.nextInt (list.size())]; };
    pickFrom (Melody, soundsIn ({ "Strings", "Winds & Brass" }, { "Sylvan Recorder", "Alto Recorder", "Traverso Flute", "Glass Flute", "Grand Harpsichord", "Dreaming Recorder", "Celesta", "Tenor Recorder", "Gemshorn", "Will-o'-Wisp Flute" }));
    pickFrom (Magic, soundsIn ({ "Bells & Glass", "Magical" }, { "Triple Harp", "Psaltery", "Enchanted Harpsichord", "Hammered Dulcimer", "Cittern", "Pixie Plucks" }));
    pickFrom (Continuo, soundsIn ({ "Harpsichords & Lutes" }, { "Chamber Organ", "Gedackt Flute Stop", "Celestial Organ", "Positive Organ" }));
    pickFrom (Bass, soundsIn ({}, { "Continuo Cello", "Violone", "Viola da Gamba", "Bassoon", "Organ Pedal 16'", "Theorbo", "Single Manual Harpsichord", "Sackbut", "Lirone", "Bass Recorder", "Archlute" }));
    if (i.sound[Magic] == i.sound[Melody]) i.sound[Magic] = formOf (i).magicSound;
    return fresh (i);
}

/** A new melody (and new figures for the other parts) over the same harmony and form. */
std::string variation()
{
    Idea i = st().idea;
    i.melodySeed = nextSeed();
    return fresh (i, false);
}

std::string setPart (int t, bool on)
{
    Idea i = st().idea;
    if (t >= 0 && t < NumTracks) i.on[(size_t) t] = on;
    commit (i);
    return ideaJson();
}

std::string setPartSound (int t, std::string sound)
{
    Idea i = st().idea;
    if (t >= 0 && t < NumTracks) i.sound[(size_t) t] = juce::String (sound);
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

std::string setSynth (int synth)
{
    Idea i = st().idea;
    i.synth = juce::jlimit (0, 1, synth);
    st().idea = i;
    if (st().historyIndex >= 0) st().history[(size_t) st().historyIndex] = i;
    return ideaJson();
}

std::string transform (std::string what)
{
    Idea i = st().idea;
    arp::Clip c;
    c.key = i.key; c.scaleIndex = i.scale; c.bpm = i.bpm;
    c.lengthBeats = i.piece.lengthBeats;
    c.notes = i.piece.parts[Melody];
    auto& r = st().rng;
    if (what == "octUp" || what == "octDown") { arp::Transforms::selectAll (c, false); arp::Transforms::transposeOctave (c, what == "octUp" ? 1 : -1); }
    else if (what == "quantize") arp::Transforms::quantize (c, 0.25);
    else if (what == "humanize") arp::Transforms::humanize (c, r);
    else if (what == "scatter")  arp::Transforms::scatterPitch (c, r);
    else if (what == "velocity") arp::Transforms::randomizeVelocities (c, r);
    else if (what == "gates")    arp::Transforms::randomizeGates (c, r);
    else return ideaJson();
    i.piece.parts[Melody] = c.notes;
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
    if (i.name.isEmpty()) { i.melodySeed = nextSeed(); i.name = freshName (i); i.melodySeed = st().idea.melodySeed; }
    commit (i);
    return ideaJson();
}

/** Splits the piece into segments of whole bars (the first short so playback starts soon, then about 7 seconds each). */
std::string prepareSegments()
{
    const auto& i = st().idea;
    auto& seg = segments();
    seg.beats.clear();
    const double spb = 60.0 / juce::jmax (1.0, i.bpm);
    const auto& bars = i.piece.bars;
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
    if (seg.beats.empty()) seg.beats.push_back ({ 0.0, juce::jmax (1.0, i.piece.lengthBeats) });
    auto* o = new juce::DynamicObject();
    o->setProperty ("clipSeconds", i.piece.lengthBeats * spb);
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
        std::array<std::vector<Note>, NumTracks> cut;
        bool any = false;
        for (int t = 0; t < NumTracks; ++t)
            for (auto n : i.piece.parts[(size_t) t])
                if (n.start >= from - 1e-6 && n.start < to - 1e-6) { n.start -= from; cut[(size_t) t].push_back (n); any = true; }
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
        for (int t = 0; t < NumTracks; ++t)
            if (i.on[(size_t) t] && ! i.piece.parts[(size_t) t].empty())
            {
                all.push_back (t);
                auto f = dir.getChildFile (base + " " + trackName (t) + ".mid");
                if (writeMidi (i, { t }, f)) files.add (f);
            }
        auto f = dir.getChildFile (base + " All Parts.mid");
        if (all.size() > 1 && writeMidi (i, all, f)) files.insert (0, f);
    }
    if (kind == "mp3" || kind == "wav" || kind == "mp3midi")
    {
        auto mix = mixParts (i, i.piece.parts, i.piece.lengthBeats, 5.0);
        mix.applyGain (levelGain (mix.getMagnitude (0, mix.getNumSamples())));
        auto f = dir.getChildFile (base + (kind == "wav" ? ".wav" : ".mp3"));
        if (arp::OfflineRenderer::writeAudioFile (mix, st().sampleRate, f)) files.insert (0, f);
    }
    auto* o = new juce::DynamicObject();
    o->setProperty ("file", files.isEmpty() ? juce::String() : "/out/" + zipUp (files, base));
    return juce::JSON::toString (juce::var (o), true).toStdString();
}

/** The idea as small XML (for keeping and for share links): the settings and sounds; the melody's notes
    only if it was edited, since the composer writes the same piece again from the settings. */
std::string saveState()
{
    const auto& i = st().idea;
    juce::ValueTree v ("BaroqueFantasy");
    v.setProperty ("form", i.form, nullptr);
    v.setProperty ("mode", i.mode, nullptr);
    v.setProperty ("magic", i.magic, nullptr);
    v.setProperty ("section", i.section, nullptr);
    v.setProperty ("key", i.key, nullptr);
    v.setProperty ("scale", i.scale, nullptr);
    v.setProperty ("bpm", i.bpm, nullptr);
    v.setProperty ("seed", (juce::int64) i.seed, nullptr);
    v.setProperty ("mseed", (juce::int64) i.melodySeed, nullptr);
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
    if (i.synth != 0) v.setProperty ("synth", i.synth, nullptr);
    v.setProperty ("name", i.name, nullptr);
    if (i.edited) v.setProperty ("melody", notesToText (i.piece.parts[Melody]), nullptr);
    return v.toXmlString().toStdString();
}

std::string loadState (std::string xml)
{
    auto v = juce::ValueTree::fromXml (juce::String (xml));
    if (! v.isValid() || ! v.hasType ("BaroqueFantasy")) return ideaJson();
    Idea i;
    applyForm (i, v.getProperty ("form", 0));
    i.mode = juce::jlimit (0, numModes - 1, (int) v.getProperty ("mode", 0));
    i.magic = juce::jlimit (0, (int) magicStyles().size() - 1, (int) v.getProperty ("magic", i.magic));
    i.key = juce::jlimit (0, 11, (int) v.getProperty ("key", 0));
    i.scale = validScale ((int) v.getProperty ("scale", 0));
    i.bpm = juce::jlimit (30.0, 300.0, (double) v.getProperty ("bpm", i.bpm));
    i.seed = (juce::int64) v.getProperty ("seed", 1);
    i.melodySeed = (juce::int64) v.getProperty ("mseed", 1);
    i.density = v.getProperty ("density", i.density);
    i.range = v.getProperty ("range", i.range);
    i.rest = v.getProperty ("rest", i.rest);
    i.section = juce::jlimit (0, juce::jmax (0, (int) sectionsOf (paramsOf (i)).size() - 1), (int) v.getProperty ("section", 0));
    const auto on = v.getProperty ("on").toString();
    for (int t = 0; t < NumTracks && t < on.length(); ++t) i.on[(size_t) t] = on[t] == '1';
    const auto sounds = juce::StringArray::fromTokens (v.getProperty ("sounds").toString(), "|", "");
    for (int t = 0; t < NumTracks && t < sounds.size(); ++t) if (sounds[t].isNotEmpty()) i.sound[(size_t) t] = sounds[t];
    i.fxOn = v.getProperty ("fx", true);
    i.loop = v.getProperty ("loop", true);
    i.synth = juce::jlimit (0, 1, (int) v.getProperty ("synth", 0));
    composeIdea (i);
    i.name = v.getProperty ("name", freshName (i)).toString();
    if (v.hasProperty ("melody")) { i.piece.parts[Melody] = notesFromText (v.getProperty ("melody").toString()); i.edited = true; }
    commit (i);
    return ideaJson();
}

EMSCRIPTEN_BINDINGS (baroquefantasy)
{
    emscripten::function ("lists", &lists);
    emscripten::function ("init", &init);
    emscripten::function ("setForm", &setForm);
    emscripten::function ("generateNew", &generateNew);
    emscripten::function ("setMode", &setMode);
    emscripten::function ("setMagic", &setMagic);
    emscripten::function ("setSection", &setSection);
    emscripten::function ("setKnobs", &setKnobs);
    emscripten::function ("setContext", &setContext);
    emscripten::function ("dice", &dice);
    emscripten::function ("variation", &variation);
    emscripten::function ("setPart", &setPart);
    emscripten::function ("setPartSound", &setPartSound);
    emscripten::function ("setFx", &setFx);
    emscripten::function ("setSynth", &setSynth);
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
