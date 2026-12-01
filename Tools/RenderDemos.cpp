// Headless demo renderer: uses the exact Arpventcha engine (generator, names, hybrid synth,
// FX chain, chord-play player and MP3 encoder) to produce the audio demos in docs/audio.
#include "Engine/Generator.h"
#include "Engine/Transforms.h"
#include "Engine/SynthPresets.h"
#include "Engine/OfflineRenderer.h"

using namespace arp;

namespace
{
const SynthPreset& presetByName (const juce::String& n)
{
    for (auto& p : SynthPresets::factory()) if (p.name == n) return p;
    return SynthPresets::factory().front();
}

int scaleByName (const juce::String& n)
{
    const auto& s = Theory::scales();
    for (int i = 0; i < (int) s.size(); ++i) if (juce::String (s[(size_t) i].name).startsWith (n)) return i;
    return 0;
}

int chordByName (const juce::String& n)
{
    const auto& c = Theory::chordTypes();
    for (int i = 0; i < (int) c.size(); ++i) if (juce::String (c[(size_t) i].name) == n) return i;
    return 1;
}

struct Demo
{
    const char* title;
    const char* preset;
    GenMode mode;
    const char* style;
    const char* scale;
    int key;
    double bpm;
    const char* progression;
    float density, range;
    int bars;
    juce::int64 seed;
    int passes;
    const char* chord;     // nullptr = normal playback
    double speed;
    TimeSig sig;
};

juce::String slug (const juce::String& s)
{
    return s.retainCharacters ("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789 ").trim().replace (" ", "-");
}
}

static int selfTest()
{
    int failures = 0;
    auto check = [&failures] (bool ok, const char* what)
    {
        std::cout << (ok ? "  PASS  " : "  FAIL  ") << what << "\n";
        if (! ok) ++failures;
    };

    Clip ctx;
    ctx.key = 9; ctx.scaleIndex = 1; ctx.bpm = 120;
    GenParams gp; gp.seed = 1234; gp.lengthBars = 2; gp.density = 0.4f;
    auto a = Generator::generate (ctx, gp);
    auto b = Generator::generate (ctx, gp);
    check (a.notes == b.notes && a.name == b.name, "generator is deterministic for a seed");
    gp.density = 0.9f;
    auto dense = Generator::generate (ctx, gp);
    check (dense.notes.size() >= a.notes.size(), "higher density gives at least as many notes");
    bool inScale = true;
    for (auto& n : a.notes) inScale &= Theory::isInScale (n.pitch, a.key, a.scale());
    check (inScale, "arp notes are in scale");

    auto mf = a.toMidiFile();
    auto back = Clip::fromMidiFile (mf, a.name);
    check (back.notes.size() == a.notes.size(), "MIDI export/import round-trip keeps every note");

    auto moved = a;
    Transforms::moveScale (moved, 1);
    bool movedIn = true;
    for (auto& n : moved.notes) movedIn &= Theory::isInScale (n.pitch, a.key, a.scale());
    check (movedIn, "up-arrow keeps notes in scale");

    // ---- chord mode: one held key + Octave doubles every note, transposed by the key
    {
        Clip c; c.bpm = 120; c.key = 0; c.lengthBeats = 4; c.notes = { { 60, 0.0, 0.5, 0.8f }, { 64, 1.0, 0.5, 0.8f }, { 67, 2.0, 0.5, 0.8f } };
        ArpPlayer p; p.prepare (48000); p.setClip (std::make_shared<Clip> (c));
        ArpPlayer::Settings st; st.chordMode = true; st.loop = false; st.recording = true;
        st.chordType = chordByName ("Octave");
        juce::MidiBuffer m;
        std::vector<int> ons;
        m.addEvent (juce::MidiMessage::noteOn (1, 62, 0.9f), 0); // D: +2 semitones over C root
        for (int blk = 0; blk < 200; ++blk)
        {
            p.process (m, 512, c.bpm, st);
            for (auto meta : m) if (meta.getMessage().isNoteOn()) ons.push_back (meta.getMessage().getNoteNumber());
            m.clear();
        }
        std::sort (ons.begin(), ons.end());
        check (ons == std::vector<int> ({ 62, 66, 69, 74, 78, 81 }), "chord mode: held D + Octave plays every note as transposed octaves");
        int recOn = 0;
        p.recordFifo.drain ([&recOn] (const RecEvent& e) { if (e.velocity > 0) ++recOn; });
        check (recOn == 6, "recording captures every chord-mode note");
    }

    // ---- normal mode: live keys pass through and are recorded with the arp
    {
        Clip c; c.bpm = 120; c.lengthBeats = 4; c.notes = { { 72, 0.0, 1.0, 0.8f } };
        ArpPlayer p; p.prepare (48000); p.setClip (std::make_shared<Clip> (c));
        ArpPlayer::Settings st; st.transportPlaying = true; st.recording = true; st.loop = true;
        juce::MidiBuffer m;
        m.addEvent (juce::MidiMessage::noteOn (1, 48, 0.7f), 100);
        int passOn = 0, arpOn = 0;
        for (int blk = 0; blk < 150; ++blk) // 1.6 s: less than one 4-beat loop at 120 bpm
        {
            p.process (m, 512, c.bpm, st);
            for (auto meta : m)
                if (meta.getMessage().isNoteOn()) (meta.getMessage().getNoteNumber() == 48 ? passOn : arpOn)++;
            m.clear();
        }
        std::cout << "    (pass-through ons " << passOn << ", arp ons " << arpOn << ")\n";
        check (passOn == 1 && arpOn == 1, "live keyboard passes through alongside the arp");
        int rec = 0;
        p.recordFifo.drain ([&rec] (const RecEvent& e) { if (e.velocity > 0) ++rec; });
        check (rec == 2, "recording captures live notes plus generated notes");
    }

    // ---- chain conforms to the first clip's key / scale / bpm
    {
        Clip x = a; Clip y = a;
        y.key = 2; y.scaleIndex = 0; y.bpm = 70;
        auto ch = Transforms::chain ({ x, y }, { 1, 2 });
        bool ok = ch.bpm == x.bpm && std::abs (ch.lengthBeats - 3 * a.lengthBeats) < 1e-9;
        for (auto& n : ch.notes) ok &= Theory::isInScale (n.pitch, x.key, x.scale());
        check (ok, "pattern chain matches first clip's key, scale and bpm");
    }

    // ---- mp3 writer produces a valid stream
    {
        juce::AudioBuffer<float> buf (2, 44100);
        for (int i = 0; i < buf.getNumSamples(); ++i)
            buf.setSample (0, i, 0.3f * std::sin (i * 0.06f)), buf.setSample (1, i, 0.3f * std::sin (i * 0.05f));
        auto f = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("arpv-selftest.mp3");
        const bool ok = OfflineRenderer::writeAudioFile (buf, 44100, f);
        juce::MemoryBlock mb;
        f.loadFileAsData (mb);
        const auto* d = static_cast<const unsigned char*> (mb.getData());
        check (ok && mb.getSize() > 1000 && d[0] == 0xff && (d[1] & 0xe0) == 0xe0, "MP3 encoder writes MPEG frames");
        f.deleteFile();
    }

    std::cout << (failures == 0 ? "All self-tests passed\n" : "Self-tests FAILED\n");
    return failures == 0 ? 0 : 1;
}

int main (int argc, char** argv)
{
    if (argc > 1 && juce::String (argv[1]) == "--selftest") return selfTest();

    auto outDir = juce::File::getCurrentWorkingDirectory().getChildFile (argc > 1 ? argv[1] : "docs/audio");
    outDir.createDirectory();

    const std::vector<Demo> demos {
        { "Elven harp arpeggio",            "Elven Harp",         GenMode::Arp,   "Harp Sweep",       "Lydian",          2, 84,  "I II vi V",     0.70f, 0.55f, 4, 11, 2, nullptr, 1.0, {4,4} },
        { "Fantasy pad motif",              "Moonwell",           GenMode::Motif, "Arch",             "Dorian",          2, 70,  "i IV i VII",    0.35f, 0.40f, 4, 23, 1, nullptr, 1.0, {4,4} },
        { "Music-box lullaby",              "Music Box",          GenMode::Arp,   "Up-Down",          "Major Pentatonic",7, 96,  "I vi IV V",     0.60f, 0.35f, 4, 5,  2, nullptr, 1.0, {3,4} },
        { "Monastery choir lament",         "Monastery Ahh",      GenMode::Motif, "Falling Lament",   "Harmonic Minor",  4, 64,  "i iv V i",      0.30f, 0.45f, 4, 77, 1, nullptr, 1.0, {4,4} },
        { "Dreamy piano question & answer", "Dream Keys",         GenMode::Motif, "Question & Answer","Natural Minor",   9, 78,  "i VI III VII",  0.60f, 0.45f, 4, 42, 1, nullptr, 1.0, {4,4} },
        { "Chord-play: octave crystal arp", "Crystal Chime",      GenMode::Arp,   "Broken",           "Major (Ionian)",  0, 100, "I V vi IV",     0.55f, 0.25f, 4, 9,  1, "Octave", 1.0, {4,4} },
        { "Chord-play: sus4 harp",          "Silver Dulcimer",    GenMode::Arp,   "Pendulum",         "Mixolydian",      5, 92,  "I VII IV I",    0.65f, 0.30f, 4, 31, 1, "Sus4",   1.0, {4,4} },
        { "Dragon's lair cascade",          "Dragon's Breath",    GenMode::Arp,   "Cascade",          "Phrygian Dominant",4,88,  "i II i VII",    0.80f, 0.50f, 4, 66, 1, nullptr, 1.0, {4,4} },
        { "Starlight bells (half speed)",   "Starlight Bells",    GenMode::Arp,   "Sparkle",          "Elven",           11, 110,"I II iii II",   0.55f, 0.70f, 4, 3,  1, nullptr, 0.5, {4,4} },
        { "Wanderer's flute in 6/8",        "Shepherd Flute",     GenMode::Motif, "Wanderer",         "Celtic",          2, 100, "i VII i VI",    0.65f, 0.40f, 4, 15, 1, nullptr, 1.0, {6,8} },
    };

    juce::String index;
    index << "| # | Generated name | Demo | Instrument | Mode / Style | Key & scale | BPM |\n|---|---|---|---|---|---|---|\n";
    int num = 1;
    for (auto& d : demos)
    {
        Clip ctx;
        ctx.key = d.key;
        ctx.scaleIndex = scaleByName (d.scale);
        ctx.bpm = d.bpm;
        ctx.sig = d.sig;
        ctx.progression = Theory::parseProgression (d.progression);
        ctx.rootOctave = 4;

        GenParams gp;
        gp.mode = d.mode;
        gp.style = juce::jmax (0, Generator::stylesFor (d.mode).indexOf (d.style));
        gp.density = d.density;
        gp.range = d.range;
        gp.lengthBars = d.bars;
        gp.seed = d.seed;
        auto clip = Generator::generate (ctx, gp);

        const auto& preset = presetByName (d.preset);
        auto sp = defaultsOf (SynthParams::descriptors());
        applyValues (sp, SynthParams::descriptors(), preset.values);
        auto fp = defaultsOf (FxParams::descriptors());
        const auto& eq = FxChain::eqPresets()[(size_t) FxChain::eqPresetForCategory (preset.category)];
        fp.eqLowCut = eq.lowCut; fp.eqLowGain = eq.lowGain; fp.eqMidFreq = eq.midFreq; fp.eqMidGain = eq.midGain;
        fp.eqMidQ = eq.midQ; fp.eqHighGain = eq.highGain; fp.eqHighCut = eq.highCut;

        RenderOptions ro;
        ro.passes = d.passes;
        ro.speed = d.speed;
        ro.tailSeconds = 5.0;
        ro.chordType = d.chord != nullptr ? chordByName (d.chord) : -1;

        auto audio = OfflineRenderer::render (clip, sp, fp, ro);
        OfflineRenderer::normalise (audio, -1.0f);
        const auto fileName = juce::String (num).paddedLeft ('0', 2) + "-" + slug (clip.name) + ".mp3";
        auto f = outDir.getChildFile (fileName);
        const bool ok = OfflineRenderer::writeAudioFile (audio, ro.sampleRate, f);
        std::cout << (ok ? "wrote " : "FAILED ") << f.getFullPathName() << "  (" << clip.notes.size() << " notes, \"" << clip.name << "\")\n";

        // Also keep the MIDI so the demo can be inspected / dragged into a DAW.
        ClipIO::writeMidi (clip, f.withFileExtension ("mid"));

        index << "| " << num << " | **" << clip.name << "** | [" << d.title << "](docs/audio/" << fileName << ") · [MIDI](docs/audio/"
              << f.withFileExtension ("mid").getFileName() << ") | " << d.preset << " | "
              << (d.mode == GenMode::Arp ? "Arp" : "Motif") << " / " << d.style << (d.chord ? juce::String (" (chord: ") + d.chord + ")" : juce::String())
              << " | " << Theory::keyNames()[d.key] << " " << Theory::scales()[(size_t) ctx.scaleIndex].name << " | " << (int) d.bpm << " |\n";
        ++num;
    }
    outDir.getChildFile ("index.md").replaceWithText (index);
    std::cout << index;
    return 0;
}
