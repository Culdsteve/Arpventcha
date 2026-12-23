// Arpventcha Web: the Arpventcha engine (generator, Song, bass, counter melody, hybrid and granular synths, FX, MIDI and
// MP3 export) compiled to WebAssembly. It runs in a Web Worker (web/worker.js); the page talks to it with
// small JSON messages. The logic mirrors ArpventchaProcessor (generate -> rests / loop end -> bass + counter).
#include <emscripten/bind.h>
#include <emscripten/val.h>
#include "Engine/Generator.h"
#include "Engine/ExtraModes.h"
#include "Engine/Song.h"
#include "Engine/Transforms.h"
#include "Engine/SynthPresets.h"
#include "Engine/OfflineRenderer.h"
#include "Engine/NameGenerator.h"
#include "GrainSynth.h"
#include "AnalogSynth.h"
#include "AdditiveSynth.h"
#include "FmSynth.h"

using namespace arp;

namespace
{
struct State
{
    Clip clip;
    GenMode mode = GenMode::Theme;
    int style = 0, section = 0;
    float density = 0.6f, range = 0.4f, rest = 0.0f, loopEnd = 0.25f;
    int lengthBars = 4;
    juce::int64 seed = 1;
    bool melodyOn = true, bassOn = true, counterOn = true, fxOn = true, loop = true;
    int synth = 0;              // 0 hybrid, 1 granular, 2 analog, 3 additive-subtractive, 4 FM
    juce::String preset { "Elven Aurora" }, bassPreset { "Same as melody" }, counterPreset { "Solo Cello" };
    std::vector<Clip> history;
    int historyIndex = -1;
    juce::Random rng;
    std::vector<float> audio;   // the last render, interleaved stereo
    double sampleRate = 44100.0;
};

State& st()
{
    static State s;
    return s;
}

juce::var notesVar (const std::vector<Note>& v)
{
    juce::Array<juce::var> a;
    for (auto& n : v)
        a.add (juce::Array<juce::var> { n.pitch, n.start, n.length, n.velocity });
    return a;
}

std::string clipJson()
{
    auto& s = st();
    auto& c = s.clip;
    auto* o = new juce::DynamicObject();
    o->setProperty ("name", c.name);
    o->setProperty ("key", c.key);
    o->setProperty ("scale", c.scaleIndex);
    o->setProperty ("bpm", c.bpm);
    int sig = 0;
    for (int i = 0; i < (int) Theory::timeSigs().size(); ++i)
        if (Theory::timeSigs()[(size_t) i].num == c.sig.num && Theory::timeSigs()[(size_t) i].den == c.sig.den) sig = i;
    o->setProperty ("sig", sig);
    o->setProperty ("beatsPerBar", c.beatsPerBar());
    o->setProperty ("progression", Theory::progressionToText (c.progression, c.scale()));
    juce::Array<juce::var> chords;
    for (int b = 0; b < c.numBars(); ++b)
    {
        const int deg = c.degreeAtBeat (b * c.beatsPerBar() + 1.0e-3);
        chords.add (Theory::diatonicChordName (c.key, c.scale(), deg));
    }
    o->setProperty ("chords", chords);
    o->setProperty ("lengthBeats", c.lengthBeats);
    o->setProperty ("notes", notesVar (c.notes));
    o->setProperty ("bass", notesVar (c.bass));
    o->setProperty ("counter", notesVar (c.counter));
    juce::Array<juce::var> arr;
    for (auto b : c.arrangement) arr.add (b);
    o->setProperty ("arrangement", arr);
    o->setProperty ("mode", (int) s.mode);
    o->setProperty ("style", s.style);
    o->setProperty ("section", s.section);
    o->setProperty ("form", s.mode == GenMode::Song ? Song::formNames()[Song::formFor (s.seed)] : juce::String());
    o->setProperty ("description", ExtraModes::describe (s.mode, s.style));
    o->setProperty ("canUndo", s.historyIndex > 0);
    o->setProperty ("canRedo", s.historyIndex + 1 < (int) s.history.size());
    o->setProperty ("bassOn", s.bassOn);
    o->setProperty ("counterOn", s.counterOn);
    o->setProperty ("melodyOn", s.melodyOn);
    o->setProperty ("preset", s.preset);
    o->setProperty ("bassPreset", s.bassPreset);
    o->setProperty ("counterPreset", s.counterPreset);
    o->setProperty ("density", s.density);
    o->setProperty ("range", s.range);
    o->setProperty ("rest", s.rest);
    o->setProperty ("lengthBars", s.lengthBars);
    o->setProperty ("fxOn", s.fxOn);
    o->setProperty ("synth", s.synth);
    o->setProperty ("loop", s.loop);
    return juce::JSON::toString (juce::var (o), true).toStdString();
}

void commit (Clip c)
{
    auto& s = st();
    c.sortNotes();
    s.clip = c;
    if (s.historyIndex + 1 < (int) s.history.size()) s.history.resize ((size_t) s.historyIndex + 1);
    s.history.push_back (c);
    if (s.history.size() > 100) s.history.erase (s.history.begin());
    s.historyIndex = (int) s.history.size() - 1;
}

void refreshParts (Clip& c)
{
    auto& s = st();
    c.bass.clear();
    c.counter.clear();
    if (s.bassOn) { c.bass = Generator::makeBass (c); c.applyArrangement (partBass); }
    if (s.counterOn) { c.counter = Generator::makeCounter (c, s.seed); c.applyArrangement (partCounter); }
}

GenParams genParams()
{
    auto& s = st();
    GenParams g;
    g.mode = s.mode;
    g.style = s.style;
    g.section = s.section;
    g.density = s.density;
    g.range = s.range;
    g.lengthBars = s.lengthBars;
    g.seed = s.seed;
    g.partsOn = partMelody | (s.bassOn ? partBass : 0) | (s.counterOn ? partCounter : 0);
    return g;
}

Clip generated (const Clip& ctx)
{
    auto& s = st();
    Clip c = Generator::generate (ctx, genParams());
    Generator::applyRests (c, s.rest, s.seed);
    Generator::applyLoopEnd (c, s.loopEnd * c.beatsPerBar());
    refreshParts (c);
    return c;
}

void applyMoodContext (Clip& c, int mood)
{
    const auto m = ExtraModes::moodContext (mood, st().rng);
    c.scaleIndex = m.scaleIndex;
    c.bpm = m.bpm;
    if (m.progression.isNotEmpty()) c.progression = Theory::parseProgression (m.progression);
}

bool usesMoods (GenMode m) { return m == GenMode::Theme || m == GenMode::Song; }

/** The factory presets and, on the web, classic analog sounds made for the analog synth (they play on every synth). */
const std::vector<SynthPreset>& allPresets()
{
    static const std::vector<SynthPreset> all = []
    {
        auto v = SynthPresets::factory();
        using KV = std::initializer_list<std::pair<const char*, float>>;
        auto add = [&v] (const char* cat, const char* name, KV kv)
        {
            SynthPreset p;
            p.category = cat;
            p.name = name;
            p.values = collectValues (defaultsOf (SynthParams::descriptors()), SynthParams::descriptors());
            for (auto& e : kv) p.values[e.first] = e.second;
            v.push_back (p);
        };
        const char* A = "Analog Classics";
        const char* B = "Analog Bass";
        add (A, "Warm Poly Chords", { { "s_osc2Detune", 9 }, { "s_uniVoices", 2 }, { "s_uniDetune", 8 }, { "s_cutoff", 1800 }, { "s_reso", 0.25f }, { "s_fEnv", 0.35f }, { "s_fA", 0.01f }, { "s_fD", 0.8f }, { "s_fS", 0.3f }, { "s_aA", 0.01f }, { "s_aD", 0.6f }, { "s_aS", 0.8f }, { "s_aR", 0.8f }, { "s_lfoPitch", 2 } });
        add (A, "String Machine", { { "s_osc2Semi", 12 }, { "s_osc2Level", 0.3f }, { "s_uniVoices", 5 }, { "s_uniDetune", 16 }, { "s_uniSpread", 0.9f }, { "s_cutoff", 3500 }, { "s_reso", 0.1f }, { "s_fEnv", 0 }, { "s_aA", 0.45f }, { "s_aR", 1.8f }, { "s_lfoPitch", 6 }, { "s_lfoRate", 5.5f }, { "s_choirLevel", 0.15f }, { "s_choirVowel", 0.3f } });
        add (A, "Brass Stab", { { "s_osc2Detune", 6 }, { "s_uniVoices", 2 }, { "s_cutoff", 700 }, { "s_reso", 0.2f }, { "s_fEnv", 0.8f }, { "s_fA", 0.06f }, { "s_fD", 0.35f }, { "s_fS", 0.35f }, { "s_aA", 0.02f }, { "s_aD", 0.4f }, { "s_aS", 0.7f }, { "s_aR", 0.3f }, { "s_lfoPitch", 2 } });
        add (A, "Mono Lead", { { "s_osc2Wave", 3 }, { "s_osc2Semi", 12 }, { "s_osc2Level", 0.3f }, { "s_uniVoices", 1 }, { "s_cutoff", 1600 }, { "s_reso", 0.45f }, { "s_fEnv", 0.5f }, { "s_fA", 0.005f }, { "s_fD", 0.5f }, { "s_fS", 0.4f }, { "s_aA", 0.005f }, { "s_aD", 0.5f }, { "s_aS", 0.9f }, { "s_aR", 0.25f }, { "s_lfoPitch", 8 }, { "s_lfoRate", 5 } });
        add (A, "Hollow Square Lead", { { "s_osc1Wave", 3 }, { "s_osc2Level", 0 }, { "s_uniVoices", 1 }, { "s_cutoff", 2500 }, { "s_reso", 0.3f }, { "s_fEnv", 0.2f }, { "s_fA", 0.01f }, { "s_fD", 0.6f }, { "s_aA", 0.01f }, { "s_aS", 0.9f }, { "s_aR", 0.3f }, { "s_lfoPitch", 5 }, { "s_lfoRate", 5.2f } });
        add (A, "PWM Pad", { { "s_osc1Wave", 3 }, { "s_osc2Wave", 4 }, { "s_osc2Detune", 5 }, { "s_uniVoices", 3 }, { "s_cutoff", 1400 }, { "s_fEnv", 0.2f }, { "s_aA", 1.2f }, { "s_aR", 3 }, { "s_lfoFilter", 0.2f } });
        add (A, "Sweeping Pad", { { "s_osc2Detune", 10 }, { "s_uniVoices", 4 }, { "s_cutoff", 400 }, { "s_reso", 0.55f }, { "s_fEnv", 0.8f }, { "s_fA", 3 }, { "s_fD", 3 }, { "s_fS", 0.5f }, { "s_aA", 1.5f }, { "s_aR", 4 } });
        add (A, "Soft Analog Keys", { { "s_osc1Wave", 1 }, { "s_osc2Wave", 3 }, { "s_osc2Semi", 12 }, { "s_osc2Level", 0.2f }, { "s_uniVoices", 1 }, { "s_cutoff", 1200 }, { "s_fEnv", 0.5f }, { "s_fA", 0.002f }, { "s_fD", 0.7f }, { "s_fS", 0.2f }, { "s_aA", 0.003f }, { "s_aD", 1.5f }, { "s_aS", 0.4f }, { "s_aR", 0.6f } });
        add (A, "Analog Bell Keys", { { "s_osc1Wave", 0 }, { "s_osc1Level", 0.3f }, { "s_osc2Level", 0 }, { "s_uniVoices", 1 }, { "s_fmLevel", 0.6f }, { "s_fmRatio", 3.5f }, { "s_fmIndex", 0.5f }, { "s_fmDecay", 1.5f }, { "s_aA", 0.002f }, { "s_aD", 2.5f }, { "s_aS", 0.2f }, { "s_aR", 1.5f }, { "s_cutoff", 6000 }, { "s_fEnv", 0 } });
        add (A, "Resonant Pluck", { { "s_osc2Level", 0 }, { "s_uniVoices", 1 }, { "s_cutoff", 300 }, { "s_reso", 0.6f }, { "s_fEnv", 0.9f }, { "s_fA", 0.001f }, { "s_fD", 0.25f }, { "s_fS", 0 }, { "s_aA", 0.002f }, { "s_aD", 0.6f }, { "s_aS", 0 }, { "s_aR", 0.3f } });
        add (A, "Arp Blip", { { "s_osc1Wave", 3 }, { "s_osc2Level", 0 }, { "s_uniVoices", 1 }, { "s_cutoff", 600 }, { "s_reso", 0.4f }, { "s_fEnv", 0.8f }, { "s_fA", 0.001f }, { "s_fD", 0.15f }, { "s_fS", 0.05f }, { "s_aA", 0.002f }, { "s_aD", 0.25f }, { "s_aS", 0 }, { "s_aR", 0.15f } });
        add (A, "Dreamy Detune Pad", { { "s_osc2Semi", 7 }, { "s_osc2Level", 0.3f }, { "s_uniVoices", 6 }, { "s_uniDetune", 20 }, { "s_cutoff", 1000 }, { "s_aA", 2 }, { "s_aR", 5 }, { "s_lfoFilter", 0.25f }, { "s_lfoRate", 0.1f } });
        add (A, "Analog Choir Vox", { { "s_osc1Level", 0.2f }, { "s_osc2Level", 0 }, { "s_choirLevel", 0.7f }, { "s_choirVowel", 0.2f }, { "s_choirBreath", 0.1f }, { "s_aA", 0.6f }, { "s_aR", 2.5f }, { "s_cutoff", 3000 } });
        add (A, "Space Sweep", { { "s_noise", 0.1f }, { "s_uniVoices", 3 }, { "s_cutoff", 500 }, { "s_reso", 0.7f }, { "s_lfoFilter", 0.6f }, { "s_lfoRate", 0.07f }, { "s_aA", 2 }, { "s_aR", 5 } });
        add (B, "Fat Analog Bass", { { "s_osc2Wave", 3 }, { "s_osc2Semi", -12 }, { "s_osc2Level", 0.5f }, { "s_subLevel", 0.5f }, { "s_uniVoices", 1 }, { "s_cutoff", 300 }, { "s_reso", 0.3f }, { "s_fEnv", 0.6f }, { "s_fA", 0.002f }, { "s_fD", 0.3f }, { "s_fS", 0.2f }, { "s_aA", 0.003f }, { "s_aD", 0.5f }, { "s_aS", 0.8f }, { "s_aR", 0.15f }, { "s_lfoPitch", 0 }, { "s_level", -5 } });
        add (B, "Squelch Bass", { { "s_osc2Level", 0 }, { "s_uniVoices", 1 }, { "s_cutoff", 180 }, { "s_reso", 0.8f }, { "s_fEnv", 0.9f }, { "s_fA", 0.001f }, { "s_fD", 0.2f }, { "s_fS", 0.05f }, { "s_aA", 0.002f }, { "s_aS", 0.9f }, { "s_aR", 0.1f }, { "s_lfoPitch", 0 } });
        add (B, "Round Sub Bass", { { "s_osc1Wave", 1 }, { "s_osc2Level", 0 }, { "s_subLevel", 0.6f }, { "s_uniVoices", 1 }, { "s_cutoff", 500 }, { "s_fEnv", 0 }, { "s_aA", 0.005f }, { "s_aS", 1 }, { "s_aR", 0.2f }, { "s_lfoPitch", 0 } });
        add (B, "Pluck Bass", { { "s_osc1Wave", 3 }, { "s_osc2Level", 0 }, { "s_uniVoices", 1 }, { "s_cutoff", 250 }, { "s_reso", 0.35f }, { "s_fEnv", 0.8f }, { "s_fA", 0.001f }, { "s_fD", 0.18f }, { "s_fS", 0 }, { "s_aA", 0.002f }, { "s_aD", 0.5f }, { "s_aS", 0.2f }, { "s_aR", 0.15f }, { "s_lfoPitch", 0 } });
        // made for the additive-subtractive synth: rich spectra that the per-partial filter, comb and decay shape
        const char* D = "Additive Spectra";
        add (D, "Glass Organ", { { "s_osc1Wave", 3 }, { "s_osc2Wave", 0 }, { "s_osc2Semi", 12 }, { "s_osc2Level", 0.5f }, { "s_uniVoices", 1 }, { "s_cutoff", 5000 }, { "s_fEnv", 0 }, { "s_aA", 0.02f }, { "s_aS", 1 }, { "s_aR", 0.8f }, { "s_lfoPitch", 0 } });
        add (D, "Spectral Choir", { { "s_osc1Level", 0.15f }, { "s_osc2Level", 0 }, { "s_choirLevel", 0.8f }, { "s_choirVowel", 0.1f }, { "s_choirBreath", 0.05f }, { "s_uniVoices", 3 }, { "s_uniSpread", 0.9f }, { "s_aA", 1.2f }, { "s_aR", 3 }, { "s_cutoff", 4500 }, { "s_fEnv", 0 } });
        add (D, "Phaser Silk Pad", { { "s_osc2Detune", 8 }, { "s_uniVoices", 3 }, { "s_uniDetune", 14 }, { "s_cutoff", 2500 }, { "s_reso", 0.3f }, { "s_fEnv", 0.2f }, { "s_aA", 1.8f }, { "s_aR", 5 }, { "s_lfoRate", 0.4f } });
        add (D, "Harmonic Bell Pad", { { "s_osc1Wave", 0 }, { "s_osc1Level", 0.4f }, { "s_osc2Wave", 0 }, { "s_osc2Semi", 19 }, { "s_osc2Level", 0.25f }, { "s_fmLevel", 0.5f }, { "s_fmRatio", 3.01f }, { "s_fmIndex", 0.35f }, { "s_fmDecay", 4 }, { "s_aA", 0.6f }, { "s_aR", 5 }, { "s_cutoff", 7000 }, { "s_fEnv", 0 } });
        add (D, "Resonant Sweep Pad", { { "s_uniVoices", 3 }, { "s_cutoff", 500 }, { "s_reso", 0.75f }, { "s_fEnv", 0.7f }, { "s_fA", 4 }, { "s_fD", 4 }, { "s_fS", 0.4f }, { "s_aA", 2 }, { "s_aR", 5 } });
        add (D, "Crystal Harp", { { "s_osc1Level", 0 }, { "s_osc2Level", 0 }, { "s_pluckLevel", 0.9f }, { "s_pluckBright", 0.85f }, { "s_pluckDecay", 0.5f }, { "s_pluckBody", 0.3f }, { "s_uniVoices", 2 }, { "s_aA", 0.001f }, { "s_aD", 4 }, { "s_aS", 0 }, { "s_aR", 2 }, { "s_cutoff", 9000 }, { "s_fEnv", 0 } });
        add (D, "Airy Vowel Lead", { { "s_osc1Level", 0.3f }, { "s_osc2Level", 0 }, { "s_choirLevel", 0.6f }, { "s_choirVowel", 0.6f }, { "s_uniVoices", 1 }, { "s_aA", 0.05f }, { "s_aS", 0.9f }, { "s_aR", 0.6f }, { "s_cutoff", 5000 }, { "s_fEnv", 0 }, { "s_lfoPitch", 7 }, { "s_lfoRate", 5 } });
        add (D, "Bright Saw Stack", { { "s_osc2Semi", 12 }, { "s_osc2Level", 0.35f }, { "s_uniVoices", 2 }, { "s_uniDetune", 18 }, { "s_uniSpread", 1 }, { "s_cutoff", 6000 }, { "s_fEnv", 0 }, { "s_aA", 0.01f }, { "s_aS", 0.9f }, { "s_aR", 0.5f } });
        add (D, "Evolving Drone", { { "s_osc1Wave", 2 }, { "s_osc2Wave", 3 }, { "s_osc2Semi", 7 }, { "s_osc2Level", 0.4f }, { "s_subLevel", 0.3f }, { "s_cutoff", 1200 }, { "s_reso", 0.5f }, { "s_lfoFilter", 0.5f }, { "s_lfoRate", 0.05f }, { "s_aA", 3 }, { "s_aR", 6 } });
        add (D, "Hollow Additive Bass", { { "s_osc1Wave", 3 }, { "s_osc2Level", 0 }, { "s_subLevel", 0.5f }, { "s_uniVoices", 1 }, { "s_cutoff", 600 }, { "s_reso", 0.3f }, { "s_fEnv", 0.5f }, { "s_fD", 0.4f }, { "s_fS", 0.3f }, { "s_aA", 0.004f }, { "s_aS", 0.9f }, { "s_aR", 0.2f }, { "s_lfoPitch", 0 } });
        // made for the FM synth: classic digital sounds
        const char* F = "FM Classics";
        add (F, "Tine Electric Piano", { { "s_osc1Level", 0 }, { "s_osc2Level", 0 }, { "s_pluckLevel", 0.9f }, { "s_pluckBright", 0.6f }, { "s_pluckDecay", 0.35f }, { "s_uniVoices", 1 }, { "s_aA", 0.002f }, { "s_aD", 2.5f }, { "s_aS", 0.25f }, { "s_aR", 0.6f }, { "s_cutoff", 8000 }, { "s_fEnv", 0 }, { "s_lfoPitch", 0 }, { "s_lfoAmp", 0.15f }, { "s_lfoRate", 4.5f } });
        add (F, "Glassy DX Bells", { { "s_osc1Level", 0 }, { "s_osc2Level", 0 }, { "s_fmLevel", 0.9f }, { "s_fmRatio", 3.5f }, { "s_fmIndex", 0.55f }, { "s_fmDecay", 1.2f }, { "s_aA", 0.001f }, { "s_aD", 4 }, { "s_aS", 0 }, { "s_aR", 3 }, { "s_cutoff", 12000 }, { "s_fEnv", 0 }, { "s_uniVoices", 1 }, { "s_level", -14 } });
        add (F, "FM Brass", { { "s_osc1Wave", 2 }, { "s_osc2Level", 0 }, { "s_uniVoices", 2 }, { "s_uniDetune", 6 }, { "s_cutoff", 900 }, { "s_fEnv", 0.7f }, { "s_fA", 0.08f }, { "s_fD", 0.6f }, { "s_fS", 0.5f }, { "s_aA", 0.04f }, { "s_aS", 0.85f }, { "s_aR", 0.3f }, { "s_lfoPitch", 4 }, { "s_lfoRate", 5 } });
        add (F, "Slap Bass", { { "s_osc1Wave", 3 }, { "s_osc2Level", 0 }, { "s_fmLevel", 0.5f }, { "s_fmRatio", 1 }, { "s_fmIndex", 0.6f }, { "s_fmDecay", 0.15f }, { "s_uniVoices", 1 }, { "s_cutoff", 1500 }, { "s_fEnv", 0.6f }, { "s_fA", 0.001f }, { "s_fD", 0.2f }, { "s_fS", 0.2f }, { "s_aA", 0.002f }, { "s_aD", 0.6f }, { "s_aS", 0.4f }, { "s_aR", 0.15f }, { "s_lfoPitch", 0 } });
        add (F, "Marimba Digital", { { "s_osc1Level", 0 }, { "s_osc2Level", 0 }, { "s_fmLevel", 0.8f }, { "s_fmRatio", 4 }, { "s_fmIndex", 0.4f }, { "s_fmDecay", 0.08f }, { "s_aA", 0.001f }, { "s_aD", 0.9f }, { "s_aS", 0 }, { "s_aR", 0.5f }, { "s_cutoff", 9000 }, { "s_fEnv", 0 }, { "s_uniVoices", 1 }, { "s_level", -12 } });
        add (F, "Crystal Pluck", { { "s_osc1Level", 0 }, { "s_osc2Level", 0 }, { "s_fmLevel", 0.6f }, { "s_fmRatio", 7 }, { "s_fmIndex", 0.35f }, { "s_fmDecay", 0.3f }, { "s_pluckLevel", 0.4f }, { "s_pluckBright", 0.8f }, { "s_pluckDecay", 0.25f }, { "s_aA", 0.001f }, { "s_aD", 1.5f }, { "s_aS", 0 }, { "s_aR", 1 }, { "s_cutoff", 10000 }, { "s_fEnv", 0 }, { "s_uniVoices", 1 }, { "s_level", -12 } });
        add (F, "Metallic Pad", { { "s_osc1Wave", 0 }, { "s_osc1Level", 0.4f }, { "s_osc2Level", 0 }, { "s_fmLevel", 0.6f }, { "s_fmRatio", 1.41f }, { "s_fmIndex", 0.4f }, { "s_fmDecay", 6 }, { "s_fmFeedback", 0.3f }, { "s_uniVoices", 3 }, { "s_aA", 1.5f }, { "s_aR", 4 }, { "s_cutoff", 5000 }, { "s_fEnv", 0 } });
        add (F, "Digital Harp", { { "s_osc1Level", 0 }, { "s_osc2Level", 0 }, { "s_pluckLevel", 0.8f }, { "s_pluckBright", 0.45f }, { "s_pluckDecay", 0.55f }, { "s_pluckBody", 0.2f }, { "s_uniVoices", 1 }, { "s_aA", 0.001f }, { "s_aD", 3 }, { "s_aS", 0 }, { "s_aR", 1.5f }, { "s_cutoff", 7000 }, { "s_fEnv", 0 } });
        add (F, "FM Flute", { { "s_osc1Wave", 1 }, { "s_osc2Level", 0 }, { "s_noise", 0.04f }, { "s_uniVoices", 1 }, { "s_cutoff", 2500 }, { "s_fEnv", 0.2f }, { "s_aA", 0.06f }, { "s_aS", 0.9f }, { "s_aR", 0.3f }, { "s_lfoPitch", 6 }, { "s_lfoRate", 5 } });
        add (F, "Feedback Lead", { { "s_osc1Level", 0.2f }, { "s_osc2Level", 0 }, { "s_fmLevel", 0.7f }, { "s_fmRatio", 1 }, { "s_fmIndex", 0.35f }, { "s_fmDecay", 8 }, { "s_fmFeedback", 0.8f }, { "s_uniVoices", 1 }, { "s_aA", 0.01f }, { "s_aS", 0.9f }, { "s_aR", 0.3f }, { "s_cutoff", 6000 }, { "s_fEnv", 0 }, { "s_lfoPitch", 6 }, { "s_lfoRate", 5.5f } });
        add (F, "Deep FM Bass", { { "s_osc1Wave", 0 }, { "s_osc1Level", 0.6f }, { "s_osc2Level", 0 }, { "s_fmLevel", 0.5f }, { "s_fmRatio", 0.5f }, { "s_fmIndex", 0.4f }, { "s_fmDecay", 0.4f }, { "s_subLevel", 0.3f }, { "s_uniVoices", 1 }, { "s_cutoff", 1200 }, { "s_fEnv", 0 }, { "s_aA", 0.003f }, { "s_aS", 0.9f }, { "s_aR", 0.15f }, { "s_lfoPitch", 0 } });
        add (F, "Vowel Choir FM", { { "s_osc1Level", 0.1f }, { "s_osc2Level", 0 }, { "s_choirLevel", 0.8f }, { "s_choirVowel", 0.35f }, { "s_uniVoices", 2 }, { "s_aA", 0.8f }, { "s_aR", 2.5f }, { "s_cutoff", 5000 }, { "s_fEnv", 0 }, { "s_lfoPitch", 5 }, { "s_lfoRate", 4.5f } });
        return v;
    }();
    return all;
}

SynthParams presetParams (const juce::String& name)
{
    SynthParams sp = defaultsOf (SynthParams::descriptors());
    for (auto& p : allPresets())
        if (p.name == name) { applyValues (sp, SynthParams::descriptors(), p.values); break; }
    return sp;
}

/** One part through the chosen synth. */
juce::AudioBuffer<float> renderPart (const Clip& part, const SynthParams& sp, double sr, double tail)
{
    switch (st().synth)
    {
        case 1:  return GrainSynth::renderDry (part, sp, sr, tail);
        case 2:  return AnalogSynth::renderDry (part, sp, sr, tail);
        case 3:  return AdditiveSynth::renderDry (part, sp, sr, tail);
        case 4:  return FmSynth::renderDry (part, sp, sr, tail);
        default: return OfflineRenderer::renderDry (part, sp, sr, tail);
    }
}

/** Auto-level: half of the way to -1 dB peak from a typical pad (-13 dB), so each sound keeps some of its
    own level: soft plucks stay softer and bells gentler, while nothing gets lost. Same rule as app.js. */
float levelGain (float peak)
{
    if (peak <= 0.0f) return 1.0f;
    const float peakDb = juce::Decibels::gainToDecibels (peak);
    const float outDb = juce::jmin (-1.0f, -1.0f + 0.5f * (peakDb + 13.0f));
    return juce::jlimit (0.25f, 12.0f, juce::Decibels::decibelsToGain (outDb - peakDb));
}

/** Renders an already-baked clip: every part through its sound, then the FX chain and mixer. */
juce::AudioBuffer<float> mixBaked (const Clip& baked, double tail, bool normalise)
{
    auto& s = st();
    const double sr = s.sampleRate;
    std::vector<juce::AudioBuffer<float>> parts;
    std::vector<float> gains;
    const auto melodySp = presetParams (s.preset);
    if (s.melodyOn || (baked.bass.empty() && baked.counter.empty()))   // the melody can be muted (not when it is alone)
    {
        parts.push_back (renderPart (ClipIO::melodyClip (baked), melodySp, sr, tail));
        gains.push_back (0.0f);
    }
    if (! baked.bass.empty())
    {
        parts.push_back (renderPart (ClipIO::bassClip (baked),
                                                     s.bassPreset == "Same as melody" ? melodySp : presetParams (s.bassPreset), sr, tail));
        gains.push_back (-2.0f);
    }
    if (! baked.counter.empty())
    {
        parts.push_back (renderPart (ClipIO::counterClip (baked), presetParams (s.counterPreset), sr, tail));
        gains.push_back (-4.0f);
    }
    int len = 0;
    for (auto& p : parts) len = juce::jmax (len, p.getNumSamples());
    for (auto& p : parts)
        if (p.getNumSamples() < len) p.setSize (2, len, true, true);
    auto mix = OfflineRenderer::mixAndMaster (parts, gains, defaultsOf (FxParams::descriptors()), baked.bpm, sr, s.fxOn);
    // Auto-level (exports here, playback in app.js with the same rule from its first segment).
    if (normalise) mix.applyGain (levelGain (mix.getMagnitude (0, mix.getNumSamples())));
    return mix;
}

Clip bakeOf (const Clip& c, int passes)
{
    ArpPlayer::Settings ps;
    ps.transportPlaying = true;
    ps.loop = false;
    return OfflineRenderer::bake (c, ps, passes);
}

/** Playback renders the clip in segments of whole bars, so a long song starts playing after the first one. */
struct Segments
{
    Clip baked;
    std::vector<std::pair<double, double>> beats;   // [from, to) in beats
};
Segments& segments()
{
    static Segments s;
    return s;
}
constexpr double segmentTail = 3.5;

juce::String baseName()
{
    return ClipIO::safeFileName (ClipIO::exportBaseName (st().clip));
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

// ============================================================================ API (all return JSON strings)
std::string lists()
{
    auto* o = new juce::DynamicObject();
    o->setProperty ("modes", Generator::modeNames());
    juce::Array<juce::var> styles;
    for (int m = 0; m < numGenModes; ++m) styles.add (Generator::stylesFor ((GenMode) m));
    o->setProperty ("styles", styles);
    o->setProperty ("sections", Generator::sectionNames());
    o->setProperty ("keys", Theory::keyNames());
    juce::StringArray scales;
    for (auto& sc : Theory::scales()) scales.add (sc.name);
    o->setProperty ("scales", scales);
    juce::StringArray sigs;
    for (auto& t : Theory::timeSigs()) sigs.add (juce::String (t.num) + "/" + juce::String (t.den));
    o->setProperty ("sigs", sigs);
    o->setProperty ("progressions", Theory::progressionPresets());
    juce::Array<juce::var> presets;
    for (auto& p : allPresets())
        presets.add (juce::Array<juce::var> { p.name, p.category });
    o->setProperty ("presets", presets);
    o->setProperty ("synths", juce::StringArray { "Hybrid synth", "Granular synth", "Analog synth", "Additive synth", "FM synth" });
    return juce::JSON::toString (juce::var (o), true).toStdString();
}

std::string init (double sampleRate, int seed)
{
    auto& s = st();
    s.sampleRate = sampleRate;
    s.rng.setSeed (seed);
    s.seed = seed & 0x7fffffff;
    Clip ctx;
    applyMoodContext (ctx, s.style);
    commit (generated (ctx));
    return clipJson();
}

std::string generateNew (bool newSeed)
{
    auto& s = st();
    if (newSeed) s.seed = s.rng.nextInt64() & 0x7fffffff;
    commit (generated (s.clip));
    return clipJson();
}

std::string setMode (int mode)
{
    auto& s = st();
    const auto m = genModeFromInt (mode);
    if (m != s.mode && usesMoods (m)) { s.bassOn = true; s.counterOn = true; }
    s.mode = m;
    s.style = 0;
    Clip ctx = s.clip;
    if (usesMoods (m)) applyMoodContext (ctx, 0);
    s.seed = s.rng.nextInt64() & 0x7fffffff;
    commit (generated (ctx));
    return clipJson();
}

std::string setStyle (int style)
{
    auto& s = st();
    s.style = juce::jlimit (0, Generator::stylesFor (s.mode).size() - 1, style);
    Clip ctx = s.clip;
    if (usesMoods (s.mode)) applyMoodContext (ctx, s.style);
    s.seed = s.rng.nextInt64() & 0x7fffffff;
    commit (generated (ctx));
    return clipJson();
}

std::string setSection (int section)
{
    st().section = juce::jlimit (0, Generator::sectionNames().size() - 1, section);
    return generateNew (false);
}

/** Knobs: the same seed, so the idea is reshaped rather than replaced. */
std::string setKnobs (float density, float range, float rest, int lengthBars)
{
    auto& s = st();
    s.density = density; s.range = range; s.rest = rest; s.lengthBars = juce::jlimit (1, 16, lengthBars);
    auto c = generated (s.clip);
    c.name = s.clip.name;
    commit (c);
    return clipJson();
}

/** Key, scale, tempo, time signature and progression. Key / scale changes move the notes into the new key. */
std::string setContext (int key, int scale, double bpm, int sig, std::string progression)
{
    auto& s = st();
    Clip c = s.clip;
    const bool keyChanged = key != c.key || scale != c.scaleIndex;
    const auto newSig = Theory::timeSigs()[(size_t) juce::jlimit (0, (int) Theory::timeSigs().size() - 1, sig)];
    const bool sigChanged = newSig.num != c.sig.num || newSig.den != c.sig.den;
    auto prog = Theory::parseProgression (juce::String (progression));
    const bool progChanged = ! prog.empty() && prog != c.progression;
    if (keyChanged) { Transforms::conformTo (c, key, scale); refreshParts (c); }
    c.bpm = juce::jlimit (30.0, 300.0, bpm);
    c.sig = newSig;
    if (! prog.empty()) c.progression = prog;
    if (sigChanged || progChanged)
    {
        auto g = generated (c);
        g.name = c.name;
        c = g;
    }
    commit (c);
    return clipJson();
}

std::string dice()
{
    auto& s = st();
    auto& r = s.rng;
    Clip c = s.clip;
    s.mode = Generator::randomMode (r);
    s.style = r.nextInt (Generator::stylesFor (s.mode).size());
    s.section = r.nextInt (Generator::sectionNames().size());
    c.key = r.nextInt (12);
    c.scaleIndex = r.nextInt ((int) Theory::scales().size());
    static const int weights[] = { 1, 3, 6, 1, 3, 1, 1, 1, 1, 1 };
    int total = 0; for (auto w : weights) total += w;
    int pick = r.nextInt (total), i = 0;
    while (pick >= weights[i]) pick -= weights[i++];
    c.sig = Theory::timeSigs()[(size_t) juce::jmin (i, (int) Theory::timeSigs().size() - 1)];
    c.bpm = std::round (60.0 + r.nextFloat() * 68.0);
    auto presets = Theory::progressionPresets();
    c.progression = Theory::parseProgression (presets[r.nextInt (presets.size())]);
    if (usesMoods (s.mode)) applyMoodContext (c, s.style);
    s.density = 0.25f + r.nextFloat() * 0.65f;
    s.range = 0.1f + r.nextFloat() * 0.7f;
    s.rest = r.nextFloat() < 0.5f ? 0.0f : 0.05f + r.nextFloat() * 0.35f;
    static const int bars[] = { 2, 4, 4, 4, 8 };
    s.lengthBars = bars[r.nextInt (5)];
    s.seed = r.nextInt64() & 0x7fffffff;
    // new sounds for the melody and the counter melody (not bass or drone sounds, not the same one twice)
    juce::StringArray melodic;
    for (auto& p : allPresets())
        if (! p.category.containsIgnoreCase ("Bass") && p.category != "Ambience") melodic.add (p.name);
    if (melodic.size() > 1)
    {
        s.preset = melodic[r.nextInt (melodic.size())];
        do s.counterPreset = melodic[r.nextInt (melodic.size())]; while (s.counterPreset == s.preset);
    }
    commit (generated (c));
    return clipJson();
}

std::string variation()
{
    auto& s = st();
    auto c = Generator::variation (s.clip, s.rng);
    refreshParts (c);
    commit (c);
    return clipJson();
}

/** Mutes or unmutes the melody in playback and audio exports (MIDI exports still contain it). */
std::string setMelody (bool on)
{
    st().melodyOn = on;
    return clipJson();
}

std::string setParts (bool bassOn, bool counterOn)
{
    auto& s = st();
    s.bassOn = bassOn;
    s.counterOn = counterOn;
    if (s.mode == GenMode::Song && ! s.clip.arrangement.empty()) return generateNew (false);   // the arrangement depends on the parts
    Clip c = s.clip;
    refreshParts (c);
    commit (c);
    return clipJson();
}

std::string setSound (std::string preset, std::string bassPreset, std::string counterPreset, bool fxOn, bool loop)
{
    auto& s = st();
    s.preset = preset;
    s.bassPreset = bassPreset;
    s.counterPreset = counterPreset;
    s.fxOn = fxOn;
    s.loop = loop;
    return clipJson();
}

std::string setSynth (int synth)
{
    st().synth = juce::jlimit (0, 4, synth);
    return clipJson();
}

std::string transform (std::string what)
{
    auto& s = st();
    Clip c = s.clip;
    juce::Random& r = s.rng;
    if (what == "octUp" || what == "octDown")
    {
        Transforms::selectAll (c, false);
        Transforms::transposeOctave (c, what == "octUp" ? 1 : -1);
    }
    else if (what == "quantize")  Transforms::quantize (c, c.grid);
    else if (what == "humanize")  Transforms::humanize (c, r);
    else if (what == "scatter")   Transforms::scatterPitch (c, r);
    else if (what == "velocity")  Transforms::randomizeVelocities (c, r);
    else if (what == "gates")     Transforms::randomizeGates (c, r);
    else return clipJson();
    refreshParts (c);
    commit (c);
    return clipJson();
}

std::string undo()
{
    auto& s = st();
    if (s.historyIndex > 0) s.clip = s.history[(size_t) --s.historyIndex];
    return clipJson();
}

std::string redo()
{
    auto& s = st();
    if (s.historyIndex + 1 < (int) s.history.size()) s.clip = s.history[(size_t) ++s.historyIndex];
    return clipJson();
}

std::string renameClip (std::string name)
{
    auto& s = st();
    Clip c = s.clip;
    c.name = juce::String (name).trim();
    if (c.name.isEmpty()) c.name = NameGenerator::generate (c, s.rng);
    commit (c);
    return clipJson();
}

/** Bakes the clip for playback and splits it into segments of whole bars (about 8 seconds each).
    Returns { clipSeconds, tail, segments: [[startSeconds, endSeconds], ...] }. */
std::string prepareSegments()
{
    auto& s = st();
    auto& seg = segments();
    seg.baked = bakeOf (s.clip, 1);
    seg.beats.clear();
    const double secPerBeat = 60.0 / juce::jmax (1.0, seg.baked.bpm);
    const double bar = seg.baked.beatsPerBar(), total = juce::jmax (bar * 0.25, seg.baked.lengthBeats);
    const int barsPerSegment = juce::jlimit (1, 8, (int) std::floor (8.0 / (bar * secPerBeat)));
    for (double b = 0.0; b < total - 1.0e-6; b += bar * barsPerSegment)
        seg.beats.push_back ({ b, juce::jmin (total, b + bar * barsPerSegment) });
    auto* o = new juce::DynamicObject();
    o->setProperty ("clipSeconds", total * secPerBeat);
    o->setProperty ("tail", segmentTail);
    juce::Array<juce::var> list;
    for (auto& [a, b] : seg.beats) list.add (juce::Array<juce::var> { a * secPerBeat, b * secPerBeat });
    o->setProperty ("segments", list);
    return juce::JSON::toString (juce::var (o), true).toStdString();
}

/** Renders segment i (its notes, plus their tails) into the shared audio buffer. Returns { frames, sampleRate }. */
std::string renderSegment (int i)
{
    auto& s = st();
    auto& seg = segments();
    s.audio.clear();
    int n = 0;
    if (i >= 0 && i < (int) seg.beats.size())
    {
        const auto [from, to] = seg.beats[(size_t) i];
        Clip part = seg.baked;
        auto cut = [from = from, to = to] (std::vector<Note>& v)
        {
            std::vector<Note> out;
            for (auto n : v)
                if (n.start >= from - 1.0e-6 && n.start < to - 1.0e-6) { n.start -= from; out.push_back (n); }
            v = out;
        };
        cut (part.notes); cut (part.bass); cut (part.counter);
        part.lengthBeats = to - from;
        if (! (part.notes.empty() && part.bass.empty() && part.counter.empty()))
        {
            auto mix = mixBaked (part, segmentTail, false);
            n = mix.getNumSamples();
            s.audio.assign ((size_t) n * 2, 0.0f);
            for (int k = 0; k < n; ++k)
            {
                s.audio[(size_t) k * 2] = mix.getSample (0, k);
                s.audio[(size_t) k * 2 + 1] = mix.getSample (juce::jmin (1, mix.getNumChannels() - 1), k);
            }
        }
    }
    auto* o = new juce::DynamicObject();
    o->setProperty ("frames", n);
    o->setProperty ("sampleRate", s.sampleRate);
    return juce::JSON::toString (juce::var (o), true).toStdString();
}

emscripten::val audioData()
{
    auto& a = st().audio;
    return emscripten::val (emscripten::typed_memory_view (a.size(), a.data()));
}

/** Writes the export into /out and returns { file } (a .mid, .mp3, .wav or a .zip of several). */
std::string exportFiles (std::string kind)
{
    auto& s = st();
    const auto dir = outDir();
    const auto base = baseName();
    juce::Array<juce::File> files;
    if (kind == "midi" || kind == "mp3midi")
    {
        files.addArray (ClipIO::writeMidiWithParts (bakeOf (s.clip, 1), dir.getChildFile (base + ".mid")));
    }
    if (kind == "mp3" || kind == "wav" || kind == "mp3midi")
    {
        OfflineRenderer::Progress::reset();
        auto mix = mixBaked (bakeOf (s.clip, 1), 5.0, true);
        auto f = dir.getChildFile (base + (kind == "wav" ? ".wav" : ".mp3"));
        if (OfflineRenderer::writeAudioFile (mix, s.sampleRate, f)) files.insert (0, f);
    }
    auto* o = new juce::DynamicObject();
    o->setProperty ("file", files.isEmpty() ? juce::String() : "/out/" + zipUp (files, base));
    return juce::JSON::toString (juce::var (o), true).toStdString();
}

std::string saveState()
{
    auto& s = st();
    auto v = s.clip.toValueTree();
    v.setProperty ("web_mode", (int) s.mode, nullptr);
    v.setProperty ("web_style", s.style, nullptr);
    v.setProperty ("web_section", s.section, nullptr);
    v.setProperty ("web_seed", (juce::int64) s.seed, nullptr);
    v.setProperty ("web_density", s.density, nullptr);
    v.setProperty ("web_range", s.range, nullptr);
    v.setProperty ("web_rest", s.rest, nullptr);
    v.setProperty ("web_length", s.lengthBars, nullptr);
    v.setProperty ("web_bass", s.bassOn, nullptr);
    v.setProperty ("web_counter", s.counterOn, nullptr);
    v.setProperty ("web_melody", s.melodyOn, nullptr);
    v.setProperty ("web_preset", s.preset, nullptr);
    v.setProperty ("web_bassPreset", s.bassPreset, nullptr);
    v.setProperty ("web_counterPreset", s.counterPreset, nullptr);
    v.setProperty ("web_fx", s.fxOn, nullptr);
    v.setProperty ("web_loop", s.loop, nullptr);
    if (s.synth != 0) v.setProperty ("web_synth", s.synth, nullptr);
    return v.toXmlString().toStdString();
}

std::string loadState (std::string xml)
{
    auto& s = st();
    auto v = juce::ValueTree::fromXml (juce::String (xml));
    if (! v.isValid()) return clipJson();
    s.mode = genModeFromInt ((int) v.getProperty ("web_mode", (int) s.mode));
    s.style = v.getProperty ("web_style", s.style);
    s.section = v.getProperty ("web_section", s.section);
    s.seed = (juce::int64) v.getProperty ("web_seed", (juce::int64) s.seed);
    s.density = v.getProperty ("web_density", s.density);
    s.range = v.getProperty ("web_range", s.range);
    s.rest = v.getProperty ("web_rest", s.rest);
    s.lengthBars = v.getProperty ("web_length", s.lengthBars);
    s.bassOn = v.getProperty ("web_bass", s.bassOn);
    s.counterOn = v.getProperty ("web_counter", s.counterOn);
    s.melodyOn = v.getProperty ("web_melody", true);
    s.preset = v.getProperty ("web_preset", s.preset).toString();
    s.bassPreset = v.getProperty ("web_bassPreset", s.bassPreset).toString();
    s.counterPreset = v.getProperty ("web_counterPreset", s.counterPreset).toString();
    s.fxOn = v.getProperty ("web_fx", s.fxOn);
    s.loop = v.getProperty ("web_loop", s.loop);
    s.synth = juce::jlimit (0, 4, (int) v.getProperty ("web_synth", 0));
    commit (Clip::fromValueTree (v));
    return clipJson();
}

EMSCRIPTEN_BINDINGS (arpventcha)
{
    emscripten::function ("lists", &lists);
    emscripten::function ("init", &init);
    emscripten::function ("generateNew", &generateNew);
    emscripten::function ("setMode", &setMode);
    emscripten::function ("setStyle", &setStyle);
    emscripten::function ("setSection", &setSection);
    emscripten::function ("setKnobs", &setKnobs);
    emscripten::function ("setContext", &setContext);
    emscripten::function ("dice", &dice);
    emscripten::function ("variation", &variation);
    emscripten::function ("setParts", &setParts);
    emscripten::function ("setMelody", &setMelody);
    emscripten::function ("setSound", &setSound);
    emscripten::function ("setSynth", &setSynth);
    emscripten::function ("transform", &transform);
    emscripten::function ("undo", &undo);
    emscripten::function ("redo", &redo);
    emscripten::function ("rename", &renameClip);
    emscripten::function ("prepareSegments", &prepareSegments);
    emscripten::function ("renderSegment", &renderSegment);
    emscripten::function ("audioData", &audioData);
    emscripten::function ("exportFiles", &exportFiles);
    emscripten::function ("saveState", &saveState);
    emscripten::function ("loadState", &loadState);
}
