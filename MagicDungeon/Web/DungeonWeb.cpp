// Magic Dungeon Web: the Magic Dungeon engine (DungeonCore) compiled to WebAssembly. It runs in a Web Worker
// (www/worker.js); the page talks to it with small JSON messages.
#include <emscripten/bind.h>
#include <emscripten/val.h>
#include "DungeonCore.h"
#include "Atmosphere.h"

using namespace arp;
using namespace arp::dungeon;

namespace
{
Core& core()
{
    static Core c;
    return c;
}

juce::var notesVar (const std::vector<Note>& v)
{
    juce::Array<juce::var> a;
    for (auto& n : v) a.add (juce::Array<juce::var> { n.pitch, n.start, n.length, n.velocity });
    return a;
}

std::string toJson (juce::DynamicObject* o) { return juce::JSON::toString (juce::var (o), true).toStdString(); }

std::string state()
{
    auto& k = core();
    auto& c = k.clip;
    auto& s = k.s;
    auto* o = new juce::DynamicObject();
    o->setProperty ("name", c.name);
    o->setProperty ("bpm", c.bpm);
    o->setProperty ("loopSeconds", k.loopSeconds());
    o->setProperty ("lengthBeats", c.lengthBeats);
    o->setProperty ("beatsPerBar", c.beatsPerBar());
    juce::Array<juce::var> chords;
    for (int b = 0; b < c.numBars(); ++b)
        chords.add (Theory::diatonicChordName (c.key, c.scale(), c.degreeAtBeat (b * c.beatsPerBar() + 1.0e-3)));
    o->setProperty ("chords", chords);
    o->setProperty ("wash", notesVar (c.notes));
    o->setProperty ("arps", notesVar (c.counter));
    o->setProperty ("pad", notesVar (c.bass));
    o->setProperty ("description", scenes()[(size_t) s.scene].description);
    o->setProperty ("canUndo", k.canUndo());
    o->setProperty ("canRedo", k.canRedo());
    auto* st = new juce::DynamicObject();
    st->setProperty ("scene", s.scene);
    st->setProperty ("key", s.key);
    st->setProperty ("scale", s.scale);
    st->setProperty ("bpm", s.bpm);
    st->setProperty ("progression", s.progression);
    st->setProperty ("pause", s.pause);
    st->setProperty ("wash", s.wash);
    st->setProperty ("noteLength", s.noteLength);
    st->setProperty ("arps", s.arps);
    st->setProperty ("arpStyle", s.arpStyle);
    st->setProperty ("echo", s.echo);
    st->setProperty ("sevenths", s.sevenths);
    st->setProperty ("chordBars", s.chordBars);
    st->setProperty ("washOn", s.washOn);
    st->setProperty ("arpsOn", s.arpsOn);
    st->setProperty ("padOn", s.padOn);
    st->setProperty ("synth", s.synth);
    st->setProperty ("washPreset", s.washPreset);
    st->setProperty ("arpPreset", s.arpPreset);
    st->setProperty ("padPreset", s.padPreset);
    st->setProperty ("atmosphere", s.atmosphere);
    st->setProperty ("atmosLevel", s.atmosLevel);
    st->setProperty ("space", s.space);
    st->setProperty ("fxOn", s.fxOn);
    st->setProperty ("loop", s.loop);
    o->setProperty ("s", juce::var (st));
    juce::Array<juce::var> user;
    for (auto& p : k.userPresets) user.add (p.name);
    o->setProperty ("userPresets", user);
    return toJson (o);
}

struct Segments
{
    std::vector<std::pair<double, double>> beats;
    std::vector<float> audio;
};
Segments& seg()
{
    static Segments s;
    return s;
}
constexpr double segmentTail = 6.0;

/** Writes text straight into the file (File::replaceWithText needs a file copy the web build lacks). */
bool writeText (const juce::File& f, const juce::String& text)
{
    f.deleteFile();
    juce::FileOutputStream os (f);
    if (! os.openedOk()) return false;
    os.writeText (text, false, false, nullptr);
    return true;
}

juce::File outDir()
{
    juce::File d ("/out");
    d.deleteRecursively();
    d.createDirectory();
    return d;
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
} // namespace

// ============================================================================ API (JSON strings)
std::string lists()
{
    auto* o = new juce::DynamicObject();
    juce::StringArray sceneNames;
    for (auto& s : scenes()) sceneNames.add (s.name);
    o->setProperty ("scenes", sceneNames);
    juce::Array<juce::var> progs;
    for (auto& p : progressions()) progs.add (juce::String (p.text) + (p.pause ? "  (pauses)" : ""));
    o->setProperty ("progressions", progs);
    o->setProperty ("keys", Theory::keyNames());
    juce::StringArray scales;
    for (auto& sc : Theory::scales()) scales.add (sc.name);
    o->setProperty ("scales", scales);
    juce::Array<juce::var> presets;
    for (auto& p : dungeon::presets()) presets.add (juce::Array<juce::var> { p.name, p.category });
    o->setProperty ("presets", presets);
    o->setProperty ("synths", synthNames());
    o->setProperty ("atmospheres", Atmosphere::names());
    o->setProperty ("spaces", spaceNames());
    o->setProperty ("arpStyles", arpStyleNames());
    return toJson (o);
}

std::string init (double sampleRate, int seed)
{
    core().sampleRate = sampleRate;
    core().init (seed);
    return state();
}

std::string newIdea() { core().newIdea(); return state(); }
std::string setScene (int i) { core().setScene (i); return state(); }
std::string dice() { core().dice(); return state(); }
std::string vary()
{
    auto& k = core();
    k.s.seed = juce::Random::getSystemRandom().nextInt64() & 0x7fffffff;
    k.reshape();
    return state();
}

/** Changes settings ({ key: value, ... }). Musical changes recompose the loop (same seed and name). */
std::string update (std::string json)
{
    auto& k = core();
    auto& s = k.s;
    auto v = juce::JSON::parse (juce::String (json));
    auto* o = v.getDynamicObject();
    if (o == nullptr) return state();
    bool music = false;
    for (auto& p : o->getProperties())
    {
        const auto n = p.name.toString();
        const auto& x = p.value;
        auto set = [&] (auto& field, bool isMusic) { field = x; music |= isMusic; };
        if (n == "key") set (s.key, true);
        else if (n == "scale") set (s.scale, true);
        else if (n == "bpm") { s.bpm = juce::jlimit (40.0, 160.0, (double) x); music = true; }
        else if (n == "progression") { s.progression = x.toString(); music = true; }
        else if (n == "pause") set (s.pause, true);
        else if (n == "wash") set (s.wash, true);
        else if (n == "noteLength") set (s.noteLength, true);
        else if (n == "arps") set (s.arps, true);
        else if (n == "arpStyle") set (s.arpStyle, true);
        else if (n == "echo") set (s.echo, true);
        else if (n == "sevenths") set (s.sevenths, true);
        else if (n == "chordBars") set (s.chordBars, true);
        else if (n == "washOn") set (s.washOn, false);
        else if (n == "arpsOn") set (s.arpsOn, false);
        else if (n == "padOn") set (s.padOn, false);
        else if (n == "synth") { s.synth = juce::jlimit (0, synthNames().size() - 1, (int) x); }
        else if (n == "washPreset") s.washPreset = x.toString();
        else if (n == "arpPreset") s.arpPreset = x.toString();
        else if (n == "padPreset") s.padPreset = x.toString();
        else if (n == "atmosphere") s.atmosphere = juce::jlimit (0, Atmosphere::names().size() - 1, (int) x);
        else if (n == "atmosLevel") s.atmosLevel = x;
        else if (n == "space") s.space = juce::jlimit (0, spaceNames().size() - 1, (int) x);
        else if (n == "fxOn") s.fxOn = x;
        else if (n == "loop") s.loop = x;
    }
    if (music) k.reshape();
    else k.rename (k.clip.name);   // records the change for undo
    return state();
}

std::string undo() { core().undo(); return state(); }
std::string redo() { core().redo(); return state(); }
std::string renameClip (std::string n) { core().rename (juce::String (n)); return state(); }

/** Splits the loop into segments of whole bars (about 8 seconds). { loopSeconds, tail, segments: [[a, b] s] } */
std::string prepareSegments()
{
    auto& k = core();
    auto& g = seg();
    g.beats.clear();
    const double spb = 60.0 / juce::jmax (1.0, k.clip.bpm);
    const double bar = k.clip.beatsPerBar(), total = juce::jmax (bar, k.clip.lengthBeats);
    const int barsPer = juce::jlimit (1, 8, (int) std::floor (8.0 / (bar * spb)));
    for (double b = 0.0; b < total - 1.0e-6; b += bar * barsPer)
        g.beats.push_back ({ b, juce::jmin (total, b + bar * barsPer) });
    k.atmosphere();   // make the atmosphere now, once
    auto* o = new juce::DynamicObject();
    o->setProperty ("loopSeconds", total * spb);
    o->setProperty ("tail", segmentTail);
    juce::Array<juce::var> list;
    for (auto& [a, b] : g.beats) list.add (juce::Array<juce::var> { a * spb, b * spb });
    o->setProperty ("segments", list);
    return toJson (o);
}

std::string renderSegment (int i)
{
    auto& k = core();
    auto& g = seg();
    g.audio.clear();
    int n = 0;
    if (i >= 0 && i < (int) g.beats.size())
    {
        const auto [from, to] = g.beats[(size_t) i];
        Clip part = k.clip;
        auto cut = [from = from, to = to] (std::vector<Note>& v)
        {
            std::vector<Note> out;
            for (auto x : v)
                if (x.start >= from - 1.0e-6 && x.start < to - 1.0e-6) { x.start -= from; out.push_back (x); }
            v = out;
        };
        cut (part.notes); cut (part.counter); cut (part.bass);
        part.lengthBeats = to - from;
        auto mix = k.renderSlice (part, from * 60.0 / juce::jmax (1.0, k.clip.bpm), segmentTail);
        n = mix.getNumSamples();
        g.audio.assign ((size_t) n * 2, 0.0f);
        for (int s = 0; s < n; ++s)
        {
            g.audio[(size_t) s * 2] = mix.getSample (0, s);
            g.audio[(size_t) s * 2 + 1] = mix.getSample (juce::jmin (1, mix.getNumChannels() - 1), s);
        }
    }
    auto* o = new juce::DynamicObject();
    o->setProperty ("frames", n);
    o->setProperty ("sampleRate", k.sampleRate);
    return toJson (o);
}

emscripten::val audioData()
{
    auto& a = seg().audio;
    return emscripten::val (emscripten::typed_memory_view (a.size(), a.data()));
}

/** Writes the export into /out and returns { file } (one file, or a .zip of several). */
std::string exportFiles (std::string kind)
{
    auto& k = core();
    const auto dir = outDir();
    const auto base = k.baseName();
    juce::Array<juce::File> files;
    if (kind == "midi" || kind == "mp3midi") files.addArray (k.writeMidi (dir));
    if (kind == "mp3" || kind == "wav" || kind == "mp3midi")
    {
        auto f = dir.getChildFile (base + (kind == "wav" ? ".wav" : ".mp3"));
        if (k.writeAudio (f)) files.insert (0, f);
    }
    if (kind == "atmos")
    {
        auto f = dir.getChildFile (base + " Atmosphere.wav");
        if (k.writeAtmosphere (f)) files.add (f);
    }
    if (kind == "idea")
    {
        auto f = dir.getChildFile (base + ".mdungeon");
        if (writeText (f, k.saveState())) files.add (f);
    }
    if (kind == "presets")   // the three sounds as Arpventcha-style .arsynth presets
    {
        for (auto* name : { &k.s.washPreset, &k.s.arpPreset, &k.s.padPreset })
        {
            auto f = dir.getChildFile (ClipIO::safeFileName (*name) + ".arsynth");
            if (! f.existsAsFile() && writeText (f, k.exportPresetXml (*name))) files.add (f);
        }
    }
    auto* o = new juce::DynamicObject();
    o->setProperty ("file", files.isEmpty() ? juce::String() : "/out/" + zipUp (files, base + (kind == "presets" ? " Sounds" : "")));
    return toJson (o);
}

/** Imports a file the page wrote to /in/<name>: a MIDI file, a .mdungeon idea or an .arsynth preset. */
std::string importFile (std::string path)
{
    auto& k = core();
    juce::File f { juce::String (path) };
    auto* o = new juce::DynamicObject();
    juce::String err, done;
    const auto ext = f.getFileExtension().toLowerCase();
    if (ext == ".mid" || ext == ".midi")
    {
        juce::FileInputStream in (f);
        juce::MidiFile mf;
        if (! in.openedOk() || ! mf.readFrom (in, true)) err = "Could not read " + f.getFileName();
        else if (k.importMidi (mf, f.getFileNameWithoutExtension(), err)) done = "Imported " + f.getFileName();
    }
    else if (ext == ".arsynth" || ext == ".xml")
    {
        const auto name = k.importPreset (f.loadFileAsString());
        if (name.isEmpty()) err = f.getFileName() + " is not a synth preset";
        else done = "Added the sound \"" + name + "\" (in the User group)";
    }
    else if (ext == ".mdungeon")
    {
        if (k.loadState (f.loadFileAsString())) done = "Opened " + f.getFileName();
        else err = f.getFileName() + " is damaged";
    }
    else err = "Magic Dungeon opens .mid, .mdungeon and .arsynth files";
    o->setProperty ("message", err.isNotEmpty() ? err : done);
    o->setProperty ("ok", err.isEmpty());
    o->setProperty ("state", juce::JSON::parse (juce::String (state())));
    return toJson (o);
}

std::string saveState() { return core().saveState().toStdString(); }
std::string loadState (std::string xml) { core().loadState (juce::String (xml)); return state(); }
std::string getState() { return state(); }
std::string userPresetsXml()
{
    juce::ValueTree v ("USERPRESETS");
    for (auto& p : core().userPresets) v.appendChild (SynthPresets::toValueTree (p), nullptr);
    return v.toXmlString().toStdString();
}
std::string setUserPresets (std::string xml)
{
    auto v = juce::ValueTree::fromXml (juce::String (xml));
    if (v.isValid())
        for (auto c : v) core().importPreset (c.toXmlString());
    return state();
}

/** Test helper: RMS (dB) of a fixed phrase on `preset` through `synth` (no FX), and render speed. */
std::string testRender (std::string preset, int synth)
{
    auto& k = core();
    Clip c;
    c.bpm = 90;
    c.lengthBeats = 8;
    const int pitches[] = { 60, 64, 67, 72, 67, 64, 60, 55 };
    for (int i = 0; i < 8; ++i) { Note n; n.pitch = pitches[i]; n.start = i * 0.5; n.length = 0.9; n.velocity = 0.75f; c.notes.push_back (n); }
    Note ch; ch.pitch = 48; ch.start = 4; ch.length = 3; ch.velocity = 0.7f; c.notes.push_back (ch);
    const auto old = k.s.synth;
    k.s.synth = synth;
    k.s.washOn = true; k.s.arpsOn = false; k.s.padOn = false;
    const auto oldPreset = k.s.washPreset; const auto oldAtm = k.s.atmosphere; const auto oldFx = k.s.fxOn;
    k.s.washPreset = preset; k.s.atmosphere = 0; k.s.fxOn = false;
    const auto t0 = juce::Time::getMillisecondCounterHiRes();
    auto buf = k.renderSlice (c, 0, 2.0);
    const auto ms = juce::Time::getMillisecondCounterHiRes() - t0;
    double sum = 0; int nan = 0;
    for (int chn = 0; chn < buf.getNumChannels(); ++chn)
        for (int i = 0; i < buf.getNumSamples(); ++i) { const float x = buf.getSample (chn, i); if (! std::isfinite (x)) ++nan; else sum += x * x; }
    k.s.synth = old; k.s.washPreset = oldPreset; k.s.atmosphere = oldAtm; k.s.fxOn = oldFx; k.s.arpsOn = k.s.padOn = true;
    auto* o = new juce::DynamicObject();
    o->setProperty ("rms", juce::Decibels::gainToDecibels (std::sqrt (sum / juce::jmax (1, buf.getNumSamples() * 2)), -120.0));
    o->setProperty ("peak", juce::Decibels::gainToDecibels (buf.getMagnitude (0, buf.getNumSamples()), -120.0f));
    o->setProperty ("rt", ms / 1000.0 / (buf.getNumSamples() / k.sampleRate));
    o->setProperty ("nan", nan);
    return toJson (o);
}

EMSCRIPTEN_BINDINGS (magicdungeon)
{
    emscripten::function ("lists", &lists);
    emscripten::function ("init", &init);
    emscripten::function ("newIdea", &newIdea);
    emscripten::function ("setScene", &setScene);
    emscripten::function ("dice", &dice);
    emscripten::function ("vary", &vary);
    emscripten::function ("update", &update);
    emscripten::function ("undo", &undo);
    emscripten::function ("redo", &redo);
    emscripten::function ("rename", &renameClip);
    emscripten::function ("prepareSegments", &prepareSegments);
    emscripten::function ("renderSegment", &renderSegment);
    emscripten::function ("audioData", &audioData);
    emscripten::function ("exportFiles", &exportFiles);
    emscripten::function ("importFile", &importFile);
    emscripten::function ("saveState", &saveState);
    emscripten::function ("loadState", &loadState);
    emscripten::function ("getState", &getState);
    emscripten::function ("userPresetsXml", &userPresetsXml);
    emscripten::function ("setUserPresets", &setUserPresets);
    emscripten::function ("testRender", &testRender);
}
