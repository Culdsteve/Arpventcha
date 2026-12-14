#include <set>
// Headless demo renderer: uses the exact Arpventcha engine (generator, names, hybrid synth,
// FX chain, chord-play player and MP3 encoder) to produce the audio demos in docs/audio.
#include "Engine/Generator.h"
#include "Engine/ExtraModes.h"
#include "Engine/HostedPresets.h"
#include <array>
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
    // 1.1 options
    int strumType = 0;
    double strumMs = 0;
    float strumVary = 0;
    int octave = 0;
    std::vector<int> keyOffsets {};  // held keys relative to the clip root (keyed playback)
    bool echo = false;
    int mixerPreset = -1;            // -1 = default mixer settings
    const char* feature = "";
};

/** Runs a player for `blocks` blocks of 512 samples and collects note-ons and note-offs. */
struct Hit { long long sample; int pitch; float vel; };
struct RunResult { std::vector<Hit> ons, offs; };
RunResult runPlayer (ArpPlayer& p, const ArpPlayer::Settings& st, double bpm, int blocks,
                     std::vector<std::pair<long long, juce::MidiMessage>> input = {})
{
    RunResult r;
    juce::MidiBuffer m;
    for (int b = 0; b < blocks; ++b)
    {
        m.clear();
        const long long base = (long long) b * 512;
        for (auto& in : input)
            if (in.first >= base && in.first < base + 512) m.addEvent (in.second, (int) (in.first - base));
        p.process (m, 512, bpm, st);
        for (auto meta : m)
        {
            const auto msg = meta.getMessage();
            if (msg.isNoteOn()) r.ons.push_back ({ base + meta.samplePosition, msg.getNoteNumber(), msg.getFloatVelocity() });
            else if (msg.isNoteOff()) r.offs.push_back ({ base + meta.samplePosition, msg.getNoteNumber(), 0 });
        }
    }
    return r;
}

std::vector<int> pitchesOf (const std::vector<Hit>& h)
{
    std::vector<int> v;
    for (auto& x : h) v.push_back (x.pitch);
    return v;
}

juce::String slug (const juce::String& s)
{
    auto t = s.retainCharacters ("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789 ").trim();
    while (t.contains ("  ")) t = t.replace ("  ", " ");
    return t.replace (" ", "-");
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

    // ---- chord mode OFF: a held key plays the clip transposed to that key (no pass-through)
    {
        Clip c; c.bpm = 120; c.key = 0; c.lengthBeats = 4; c.notes = { { 72, 0.0, 0.5, 0.8f }, { 76, 1.0, 0.5, 0.8f } };
        ArpPlayer p; p.prepare (48000); p.setClip (std::make_shared<Clip> (c));
        ArpPlayer::Settings st; st.loop = false;
        auto r = runPlayer (p, st, c.bpm, 60, { { 0, juce::MidiMessage::noteOn (1, 62, 0.9f) } });
        check (pitchesOf (r.ons) == std::vector<int> ({ 74, 78 }), "chord off: held D plays the motif transposed to D (keys are not passed through)");
    }
    // ---- chord mode OFF, several keys: the clip is played on every held key
    {
        Clip c; c.bpm = 120; c.key = 0; c.lengthBeats = 4; c.notes = { { 60, 0.0, 0.5, 0.8f } };
        ArpPlayer p; p.prepare (48000); p.setClip (std::make_shared<Clip> (c));
        ArpPlayer::Settings st; st.loop = false;
        auto r = runPlayer (p, st, c.bpm, 20, { { 0, juce::MidiMessage::noteOn (1, 60, 0.9f) }, { 0, juce::MidiMessage::noteOn (1, 67, 0.9f) } });
        auto ons = pitchesOf (r.ons); std::sort (ons.begin(), ons.end());
        check (ons == std::vector<int> ({ 60, 67 }), "chord off: two held keys play the motif on both keys");
    }
    // ---- transport playback with an octave shift, and recording what you hear
    {
        Clip c; c.bpm = 120; c.lengthBeats = 4; c.notes = { { 60, 0.0, 1.0, 0.8f } };
        ArpPlayer p; p.prepare (48000); p.setClip (std::make_shared<Clip> (c));
        ArpPlayer::Settings st; st.transportPlaying = true; st.recording = true; st.octave = 1;
        auto r = runPlayer (p, st, c.bpm, 100);
        check (pitchesOf (r.ons) == std::vector<int> ({ 72 }), "octave +1 shifts playback up an octave");
        int rec = 0;
        p.recordFifo.drain ([&rec] (const RecEvent& e) { if (e.velocity > 0 && e.pitch == 72 && e.clipPos == 0.0) ++rec; });
        check (rec == 1, "recording captures the played note with its clip position");
    }
    // ---- strum: Down spreads a chord low -> high over the strum time, Up reverses it
    for (int type : { (int) StrumType::Down, (int) StrumType::Up })
    {
        Clip c; c.bpm = 120; c.lengthBeats = 4; c.notes = { { 60, 0.0, 2.0, 0.8f }, { 64, 0.0, 2.0, 0.8f }, { 67, 0.0, 2.0, 0.8f } };
        ArpPlayer p; p.prepare (48000); p.setClip (std::make_shared<Clip> (c));
        ArpPlayer::Settings st; st.transportPlaying = true; st.loop = false; st.strumType = type; st.strumMs = 100.0;
        auto r = runPlayer (p, st, c.bpm, 60);
        const bool down = type == (int) StrumType::Down;
        bool ok = r.ons.size() == 3
               && pitchesOf (r.ons) == (down ? std::vector<int> ({ 60, 64, 67 }) : std::vector<int> ({ 67, 64, 60 }))
               && std::abs (r.ons[2].sample - r.ons[0].sample - 4800) < 64      // 100 ms at 48 kHz
               && std::abs (r.ons[1].sample - r.ons[0].sample - 2400) < 64;
        check (ok, down ? "strum Down: low to high, 100 ms across the chord" : "strum Up: high to low, 100 ms across the chord");
    }
    // ---- strum longer than a block (2 s harp roll) uses the pending queue
    {
        Clip c; c.bpm = 120; c.lengthBeats = 8; c.notes = { { 60, 0.0, 6.0, 0.8f }, { 64, 0.0, 6.0, 0.8f }, { 67, 0.0, 6.0, 0.8f }, { 72, 0.0, 6.0, 0.8f } };
        ArpPlayer p; p.prepare (48000); p.setClip (std::make_shared<Clip> (c));
        ArpPlayer::Settings st; st.transportPlaying = true; st.loop = false; st.strumType = (int) StrumType::Down; st.strumMs = 2000.0;
        auto r = runPlayer (p, st, c.bpm, 300);
        check (r.ons.size() == 4 && std::abs (r.ons.back().sample - 96000) < 64, "2-second strum spreads notes across many audio blocks");
    }
    // ---- gate 50% halves the sounding length
    {
        Clip c; c.bpm = 120; c.lengthBeats = 4; c.notes = { { 60, 0.0, 1.0, 0.8f, false, 0.5f } };
        ArpPlayer p; p.prepare (48000); p.setClip (std::make_shared<Clip> (c));
        ArpPlayer::Settings st; st.transportPlaying = true; st.loop = false;
        auto r = runPlayer (p, st, c.bpm, 60);
        check (r.ons.size() == 1 && r.offs.size() >= 1 && std::abs (r.offs[0].sample - r.ons[0].sample - 12000) < 64,
               "gate 50% plays half the note length");
    }
    // ---- restart on release: next key press starts from the top; off = continues
    for (bool restart : { true, false })
    {
        Clip c; c.bpm = 120; c.key = 0; c.lengthBeats = 4;
        c.notes = { { 60, 0.0, 0.5, 0.8f }, { 62, 1.0, 0.5, 0.8f }, { 64, 2.0, 0.5, 0.8f }, { 65, 3.0, 0.5, 0.8f } };
        ArpPlayer p; p.prepare (48000); p.setClip (std::make_shared<Clip> (c));
        ArpPlayer::Settings st; st.restartOnRelease = restart;
        // hold C for 1.5 beats (36000 samples), release, press again at 2 beats
        auto r = runPlayer (p, st, c.bpm, 120, { { 0, juce::MidiMessage::noteOn (1, 60, 0.9f) },
                                                 { 36000, juce::MidiMessage::noteOff (1, 60) },
                                                 { 48000, juce::MidiMessage::noteOn (1, 60, 0.9f) } });
        int after = -1;
        for (auto& h : r.ons) if (h.sample >= 48000) { after = h.pitch; break; }
        check (after == (restart ? 60 : 64), restart ? "restart on release: motif starts again from the top"
                                                     : "restart off: motif continues where it stopped");
    }
    // ---- seek: playback starts from the clicked position
    {
        Clip c; c.bpm = 120; c.lengthBeats = 4; c.notes = { { 60, 0.0, 0.5, 0.8f }, { 64, 2.0, 0.5, 0.8f } };
        ArpPlayer p; p.prepare (48000); p.setClip (std::make_shared<Clip> (c));
        p.seek (2.0);
        ArpPlayer::Settings st; st.transportPlaying = true; st.loop = false;
        auto r = runPlayer (p, st, c.bpm, 30);
        check (! r.ons.empty() && r.ons.front().pitch == 64 && r.ons.front().sample < 64, "seek: play starts at the playhead position");
    }
    // ---- mixer: the limiter never lets a peak past the ceiling, even with +12 dB into it
    {
        auto fp = defaultsOf (FxParams::descriptors());
        FxChain::applyMixerPreset (fp, Mixer::presets()[7]);   // Loud & Safe
        fp.mxOut = 12.0f;
        FxChain fx; fx.prepare (48000, 512);
        juce::AudioBuffer<float> b (2, 512);
        float peak = 0;
        for (int blk = 0; blk < 200; ++blk)
        {
            for (int i = 0; i < 512; ++i)
            {
                const float x = 0.95f * std::sin ((float) (blk * 512 + i) * 0.031f) + ((blk * 512 + i) % 9000 == 0 ? 0.9f : 0.0f);
                b.setSample (0, i, x); b.setSample (1, i, -x);
            }
            fx.process (b, fp, 120.0, false);
            peak = juce::jmax (peak, b.getMagnitude (0, 512));
        }
        check (peak <= juce::Decibels::decibelsToGain (fp.mxCeiling) + 1.0e-4f, "mixer limiter holds every peak at or below the ceiling");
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

    // ======================================================================== 1.2
    // ---- Play button in chord mode: the transport plays every note as the chord (no keys held)
    {
        Clip c; c.bpm = 120; c.key = 0; c.lengthBeats = 4; c.notes = { { 60, 0.0, 0.5, 0.8f }, { 64, 1.0, 0.5, 0.8f } };
        ArpPlayer p; p.prepare (48000); p.setClip (std::make_shared<Clip> (c));
        ArpPlayer::Settings st; st.transportPlaying = true; st.loop = false; st.chordMode = true; st.chordType = chordByName ("Major");
        auto r = runPlayer (p, st, c.bpm, 60);
        auto ons = pitchesOf (r.ons); std::sort (ons.begin(), ons.end());
        check (ons == std::vector<int> ({ 60, 64, 64, 67, 68, 71 }), "chord mode plays from the Play button (no keys held)");
    }
    // ---- bake: chords + strum end up in the exported clip (what you hear)
    {
        Clip c; c.bpm = 120; c.key = 0; c.lengthBeats = 4; c.notes = { { 60, 0.0, 1.0, 0.8f }, { 62, 2.0, 1.0, 0.8f } };
        ArpPlayer::Settings st; st.chordMode = true; st.chordType = chordByName ("Major");
        st.strumType = (int) StrumType::Down; st.strumMs = 100.0;
        auto baked = OfflineRenderer::bake (c, st);
        std::vector<double> firstGroup;
        for (auto& n : baked.notes) if (n.start < 1.0) firstGroup.push_back (n.start);
        std::sort (firstGroup.begin(), firstGroup.end());
        const bool strummed = firstGroup.size() == 3 && std::abs (firstGroup.back() - firstGroup.front() - 0.2) < 0.01;   // 100 ms at 120 bpm
        check (baked.notes.size() == 6 && strummed, "bake: exported clip contains the chords with their strum offsets");
    }
    // ---- recording keeps the strum offset of every chord note
    {
        Clip c; c.bpm = 120; c.lengthBeats = 4; c.notes = { { 60, 0.0, 1.0, 0.8f }, { 64, 0.0, 1.0, 0.8f }, { 67, 0.0, 1.0, 0.8f } };
        ArpPlayer p; p.prepare (48000); p.setClip (std::make_shared<Clip> (c));
        ArpPlayer::Settings st; st.transportPlaying = true; st.loop = false; st.recording = true;
        st.strumType = (int) StrumType::Down; st.strumMs = 100.0;
        runPlayer (p, st, c.bpm, 60);
        std::vector<RecEvent> ev;
        p.recordFifo.drain ([&ev] (const RecEvent& e) { if (e.velocity > 0) ev.push_back (e); });
        bool ok = ev.size() == 3;
        for (auto& e : ev) ok &= std::abs (e.beat - e.strum) < 0.01 && e.clipPos == 0.0;   // un-strummed start is the chord's
        ok &= ev.size() == 3 && std::abs (ev[2].strum - 0.2) < 0.01;
        check (ok, "recording: strummed notes carry their strum offset (quantize snaps the chord, keeps the strum)");
    }
    // ---- rest knob: seeded and monotonic (more rest removes a superset)
    {
        GenParams g2; g2.seed = 99; g2.lengthBars = 4; g2.density = 0.8f;
        auto full = Generator::generate (ctx, g2);
        auto r1 = full, r2 = full;
        Generator::applyRests (r1, 0.3f, 99);
        Generator::applyRests (r2, 0.7f, 99);
        bool subset = true;
        for (auto& n : r2.notes) subset &= std::find (r1.notes.begin(), r1.notes.end(), n) != r1.notes.end();
        check (r2.notes.size() < r1.notes.size() && r1.notes.size() < full.notes.size() && subset, "rest knob removes more of the same notes as it rises");
    }
    // ---- loop end: no note starts in the last quarter bar
    {
        GenParams g2; g2.seed = 5; g2.lengthBars = 2; g2.density = 1.0f;
        auto c = Generator::generate (ctx, g2);
        Generator::applyLoopEnd (c, 0.25 * c.beatsPerBar());
        bool ok = ! c.notes.empty();
        for (auto& n : c.notes) ok &= n.start < c.lengthBeats - 1.0 + 1.0e-9;
        check (ok, "loop end (1/4 bar) clears the tail of the last bar");
    }
    // ---- 1.3 song sections
    {
        Clip sctx; sctx.key = 2; sctx.scaleIndex = scaleByName ("Lydian"); sctx.bpm = 84; sctx.progression = Theory::parseProgression ("I II vi V");
        auto gen = [&] (Section sec, juce::int64 sd = 31)
        {
            GenParams g; g.seed = sd; g.lengthBars = 4; g.density = 0.6f; g.range = 0.5f; g.section = (int) sec;
            return Generator::generate (sctx, g);
        };
        auto a1 = gen (Section::Chorus), a2 = gen (Section::Chorus);
        check (a1.notes == a2.notes && ! a1.notes.empty(), "song sections are deterministic for a seed");
        int denser = 0;
        for (juce::int64 sd = 1; sd <= 10; ++sd)
            if (gen (Section::Chorus, sd).notes.size() > gen (Section::Intro, sd).notes.size()) ++denser;
        check (denser == 10, "Chorus is denser than Intro (same seed)");
        int buildOk = 0, introOk = 0;
        for (juce::int64 sd = 1; sd <= 10; ++sd)
        {
            auto b = gen (Section::BuildUp, sd);
            const double half = b.lengthBeats * 0.5;
            int first = 0, second = 0;
            for (auto& n : b.notes) (n.start < half ? first : second)++;
            if (second > first) ++buildOk;
            auto in = gen (Section::Intro, sd);
            double v1 = 0, v2 = 0; int c1 = 0, c2 = 0;
            for (auto& n : in.notes) { if (n.start < in.lengthBeats * 0.5) { v1 += n.velocity; ++c1; } else { v2 += n.velocity; ++c2; } }
            if (c1 > 0 && c2 > 0 && v2 / c2 > v1 / c1) ++introOk;
        }
        check (buildOk == 10, "Build-Up: second half denser than the first");
        check (introOk == 10, "Intro gets louder (gentle crescendo)");
        auto e = gen (Section::Ending);
        const double lastBar = e.lengthBeats - e.beatsPerBar();
        bool tonic = false, nothingElse = true;
        for (auto& n : e.notes)
        {
            if (n.start >= lastBar - 1.0e-6)
            {
                if (n.pitch % 12 == e.key && n.length >= e.beatsPerBar() - 1.0e-6) tonic = true;
                else nothingElse = false;
            }
            else if (n.start + n.length > lastBar + 1.0e-6) nothingElse = false;
        }
        check (tonic && nothingElse, "Ending finishes on a long tonic in the last bar");
        auto free1 = gen (Section::Free);
        GenParams g0; g0.seed = 31; g0.lengthBars = 4; g0.density = 0.6f; g0.range = 0.5f;
        check (free1.notes == Generator::generate (sctx, g0).notes, "section Free leaves the style untouched");
    }
    // ---- export key / octave
    {
        Clip c; c.key = 2; c.notes = { { 62, 0.0, 1.0, 0.8f } };
        auto toC = c; Transforms::transposeForExport (toC, 0, 1);
        auto toA = c; Transforms::transposeForExport (toA, 9, 0);
        check (toC.notes[0].pitch == 72 && toC.key == 0 && toA.notes[0].pitch == 57 && toA.key == 9,
               "export key / octave: nearest key, then octave shift");
    }
    // ---- file names start with key, scale and tempo
    {
        Clip c; c.key = 2; c.scaleIndex = scaleByName ("Lydian"); c.bpm = 90; c.name = "Moonlit Glade";
        check (ClipIO::exportBaseName (c) == "D Lydian 90bpm - Moonlit Glade", "export file name: \"D Lydian 90bpm - Name\" (section Free)");
    }
    // ---- MIDI export: a single track on channel 1
    {
        Clip r; r.notes = { { 72, 0.0, 1.0, 0.8f }, { 76, 1.0, 1.0, 0.8f } };
        auto f = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("arpv-onetrack.mid");
        ClipIO::writeMidiTracks ({ r }, f);
        juce::FileInputStream in (f);
        juce::MidiFile mf;
        bool ok = in.openedOk() && mf.readFrom (in) && mf.getNumTracks() == 1;
        int ch1 = 0;
        if (ok)
            for (auto* ev : *mf.getTrack (0))
                if (ev->message.isNoteOn() && ev->message.getChannel() == 1) ++ch1;
        check (ok && ch1 == 2, "MIDI export: one track, channel 1");
        f.deleteFile();
    }

    // ---- 1.4 bass track
    {
        Clip c; c.key = 0; c.scaleIndex = 0; c.bpm = 100; c.lengthBeats = 16; c.progression = { 0, 3, 4, 0 };
        c.notes = { { 72, 0.0, 0.5, 0.8f }, { 76, 1.0, 0.5, 0.7f }, { 79, 2.5, 0.5, 0.7f }, { 77, 4.0, 1.0, 0.8f },
                    { 74, 8.0, 0.5, 0.8f }, { 71, 9.0, 0.5, 0.8f }, { 72, 12.0, 2.0, 0.8f } };
        auto bass = Generator::makeBass (c);
        bool roots = true, under = true, onBars = true;
        const int expectPc[] = { 0, 5, 7, 0 };   // C F G C
        for (int bar = 0; bar < 4; ++bar)
        {
            bool found = false;
            for (auto& n : bass)
                if (std::abs (n.start - bar * 4.0) < 1.0e-9) { found = true; roots &= (n.pitch % 12) == expectPc[bar]; }
            onBars &= found;
        }
        for (auto& n : bass) under &= n.pitch < 71 && n.pitch >= 28;
        check (onBars && roots, "bass: chord root on every bar's downbeat (C F G C)");
        check (under, "bass: stays in a bass register under the melody");
        bool follows = false;
        for (auto& n : bass) follows |= std::abs (n.start - 1.0) < 1.0e-9;   // melody onset on beat 2 of bar 1
        check (follows, "bass: adds notes where the melody has onsets");
        check (Generator::makeBass (c) == bass, "bass: deterministic");

        // played with the clip, never recorded, never chorded
        c.bass = bass;
        ArpPlayer p; p.prepare (48000); p.setClip (std::make_shared<Clip> (c));
        ArpPlayer::Settings st; st.transportPlaying = true; st.recording = true; st.loop = false;
        st.chordMode = true; st.chordType = chordByName ("Major");
        auto r = runPlayer (p, st, c.bpm, 1200);
        int bassOns = 0, recBass = 0;
        for (auto& h : r.ons) if (h.pitch < 60) ++bassOns;
        p.recordFifo.drain ([&recBass] (const RecEvent& e) { if (e.velocity > 0 && e.pitch < 60) ++recBass; });
        check (bassOns == (int) bass.size() && recBass == 0, "bass: plays every note once (no chord), is not recorded");

        // bake keeps it as a separate track
        auto baked = OfflineRenderer::bake (c, st);
        bool melodyClean = true;
        for (auto& n : baked.notes) melodyClean &= n.pitch >= 60;
        check (baked.bass.size() == bass.size() && melodyClean, "bake: bass stays a separate track");

        // two MIDI files, the second with "Bass" after the name
        c.name = "Moonlit Glade"; c.section = (int) Section::Ending;
        auto dir = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("arpv-bass-test");
        dir.deleteRecursively(); dir.createDirectory();
        auto f = dir.getChildFile (ClipIO::exportBaseName (c) + ".mid");
        auto files = ClipIO::writeMidiWithParts (c, f);
        check (files.size() == 3 && files[1].getFileName() == "C Major (Ionian) 100bpm Ending - Moonlit Glade Bass.mid"
                   && files[0].getFileName() == "C Major (Ionian) 100bpm Ending - Moonlit Glade.mid"
                   && files[2].getFileName() == "C Major (Ionian) 100bpm Ending - Moonlit Glade All Parts.mid",
               "MIDI export: melody file + \"... Bass.mid\" + \"... All Parts.mid\"");
        juce::FileInputStream in (files[1]);
        juce::MidiFile mf;
        int n = 0;
        if (in.openedOk() && mf.readFrom (in))
            for (auto* ev : *mf.getTrack (0)) if (ev->message.isNoteOn()) ++n;
        check (n == (int) bass.size(), "bass MIDI file holds exactly the bass notes");
        dir.deleteRecursively();

        // session round trip and transforms
        auto back = Clip::fromValueTree (c.toValueTree());
        check (back.bass == c.bass && back.section == c.section && back.notes == c.notes, "clip state keeps the bass track and section");
        auto up = c; Transforms::transposeForExport (up, -1, 1);
        check (up.bass.front().pitch == c.bass.front().pitch + 12, "export octave moves the bass too");
        auto ch = Transforms::chain ({ c, c }, { 1, 1 });
        check (ch.bass.size() == 2 * c.bass.size() && ch.section == 0, "pattern chain carries the bass (and no single section)");
    }
    // ---- 1.4 song type in the export name
    {
        Clip c; c.key = 2; c.scaleIndex = scaleByName ("Lydian"); c.bpm = 84; c.name = "Spiral"; c.section = (int) Section::Intro;
        check (ClipIO::exportBaseName (c) == "D Lydian 84bpm Intro - Spiral", "export name: section after the BPM, before the name");
        Clip ctx; ctx.key = 2; GenParams g; g.seed = 9; g.section = (int) Section::PreChorus;
        check (Generator::generate (ctx, g).section == (int) Section::PreChorus, "generated clips remember their section");
    }
    // ---- 1.4 note length
    {
        Clip c; c.lengthBeats = 8; c.notes = { { 60, 0.0, 0.25, 0.8f }, { 64, 1.0, 0.25, 0.8f }, { 67, 7.5, 0.25, 0.8f } };
        c.bass = { { 36, 0.0, 4.0, 0.8f } };
        const auto names = Transforms::noteLengthNames();
        auto q = c; Transforms::setNoteLength (q, names.indexOf ("1/4"));
        bool all = true;
        for (auto& n : q.notes) all &= std::abs (n.length - (n.start > 7.0 ? 0.5 : 1.0)) < 1.0e-9;   // clamped at the clip end
        check (all && std::abs (q.bass[0].length - 1.0) < 1.0e-9, "note length 1/4 sets every note (and the bass), clamped to the end");
        auto l = c; Transforms::setNoteLength (l, names.indexOf ("Legato"));
        check (std::abs (l.notes[0].length - 1.0) < 1.0e-9 && std::abs (l.notes[1].length - 6.5) < 1.0e-9, "note length Legato: until the next note");
        auto f = c; Transforms::setNoteLength (f, 0);
        check (f.notes == c.notes, "note length Free leaves the notes alone");
    }
    // ---- 1.5 bar select
    {
        Clip ctx; ctx.key = 2; ctx.scaleIndex = scaleByName ("Dorian"); ctx.progression = Theory::parseProgression ("i IV i VII");
        GenParams g; g.seed = 41; g.lengthBars = 4; g.density = 0.7f;
        auto a = Generator::generate (ctx, g);
        a.bass = Generator::makeBass (a);
        g.seed = 42;
        auto b = Generator::generate (ctx, g);
        b.bass = Generator::makeBass (b);
        const int bar = 2;
        double b0, b1; Transforms::barRange (a, bar, b0, b1);
        auto outside = [&] (const std::vector<Note>& v)
        {
            std::vector<Note> o;
            for (auto& n : v) if (n.start < b0 - 1.0e-9 || n.start >= b1 - 1.0e-9) o.push_back (n);
            return o;
        };
        auto inside = [&] (const std::vector<Note>& v)
        {
            std::vector<Note> o;
            for (auto& n : v) if (n.start >= b0 - 1.0e-9 && n.start < b1 - 1.0e-9) o.push_back (n);
            return o;
        };
        auto m = Transforms::mergeBar (a, b, bar);
        check (outside (m.notes) == outside (a.notes) && outside (m.bass) == outside (a.bass),
               "bar merge leaves every other bar untouched (melody and bass)");
        bool inB = ! inside (m.notes).empty() && inside (m.notes).size() == inside (b.notes).size();
        for (auto& n : inside (m.notes)) inB &= n.start + n.length <= b1 + 1.0e-9;
        check (inB, "bar merge takes the new bar's notes, cut at the bar line");
        check (Transforms::mergeBar (a, b, -1).notes == b.notes, "no bar selected: the whole clip changes");

        auto t = a;
        Transforms::applyInBar (t, bar, [] (Clip& c) { Transforms::moveTime (c, 3); });
        bool wrapped = outside (t.notes) == outside (a.notes) && inside (t.notes).size() == inside (a.notes).size();
        for (auto& n : inside (t.notes)) wrapped &= n.start >= b0 - 1.0e-9 && n.start < b1;
        check (wrapped, "arrows inside a bar wrap inside the bar, other bars untouched");
        auto q = a;
        Transforms::applyInBar (q, 0, [] (Clip& c) { c.notes.clear(); c.bass.clear(); });
        double c0, c1; Transforms::barRange (a, 0, c0, c1);
        bool cleared = true;
        for (auto& n : q.notes) cleared &= n.start >= c1 - 1.0e-9;
        check (cleared && q.notes.size() + 0 < a.notes.size() && q.bass.size() < a.bass.size(), "Clear in bar 1 empties only bar 1");
    }

    // ---- inversions
    {
        Clip c; c.key = 0; c.scaleIndex = 0; c.bpm = 100; c.lengthBeats = 16; c.progression = { 0, 3, 4, 5 };   // C F G Am
        c.notes = { { 60, 0.0, 0.5, 0.8f }, { 64, 0.5, 0.5, 0.6f }, { 67, 1.0, 0.5, 0.7f }, { 62, 1.5, 0.25, 0.5f },
                    { 72, 2.0, 1.0, 0.9f }, { 67, 3.0, 0.5, 0.6f },
                    { 50, 4.0, 1.0, 0.5f }, { 55, 9.0, 1.0, 0.5f } };   // other bars: replaced
        auto pcIn = [] (int p, std::initializer_list<int> pcs) { for (auto x : pcs) if (p % 12 == x) return true; return false; };
        const std::vector<std::vector<int>> triads { { 0, 4, 7 }, { 5, 9, 0 }, { 7, 11, 2 }, { 9, 0, 4 } };
        const auto bar1 = std::vector<Note> (c.notes.begin(), c.notes.begin() + 6);
        juce::Random rng (11);
        auto x = c;
        auto inv = Transforms::inversions (x, rng);
        bool kinds = inv.size() == 4 && inv[0] == -1, differ = true;
        for (size_t b = 1; b < inv.size(); ++b) { kinds &= inv[b] >= 0 && inv[b] <= 2; differ &= inv[b] != (b == 1 ? 0 : inv[b - 1]); }
        check (kinds && differ, "inversions: a random inversion for bars 2-4, never the same twice in a row");
        check (std::vector<Note> (x.notes.begin(), x.notes.begin() + 6) == bar1, "inversions: bar 1 stays exactly as it is");
        bool rhythm = x.notes.size() == 24, chordTones = true;
        for (int b = 1; b < 4 && rhythm; ++b)
            for (int i = 0; i < 6; ++i)
            {
                const auto& n = x.notes[(size_t) (b * 6 + i)];
                rhythm &= std::abs (n.start - (bar1[(size_t) i].start + b * 4.0)) < 1.0e-9 && n.length == bar1[(size_t) i].length
                          && n.velocity == bar1[(size_t) i].velocity;
                if (i != 3) { const auto& t = triads[(size_t) b]; chordTones &= pcIn (n.pitch, { t[0], t[1], t[2] }); }
            }
        check (rhythm, "inversions: every bar plays bar 1's rhythm, lengths and velocities");
        check (chordTones, "inversions: bar 1's chord tones land on the chord tones of each bar's chord");
        auto lowestChordTone = [&] (int bar, int k)
        {
            auto f = Transforms::invertedFigure (c, bar, k);
            int lo = 127;
            for (size_t i = 0; i < f.size(); ++i) if (i != 3) lo = juce::jmin (lo, f[i].pitch);
            return lo % 12;
        };
        check (lowestChordTone (1, 0) == 5 && lowestChordTone (1, 1) == 9 && lowestChordTone (1, 2) == 0,
               "inversions: root position / 1st / 2nd put the root / third / fifth lowest (F major: F, A, C)");
        auto f0 = Transforms::invertedFigure (c, 1, 0), f2 = Transforms::invertedFigure (c, 1, 2);
        double m0 = 0, m2 = 0, m1 = 0;
        for (auto& n : f0) m0 += n.pitch;
        for (auto& n : f2) m2 += n.pitch;
        for (auto& n : bar1) m1 += n.pitch;
        check (std::abs (m0 - m1) / 6.0 <= 6.0 && std::abs (m2 - m1) / 6.0 <= 6.0, "inversions: stay in bar 1's register");
        std::set<std::vector<int>> seen;
        for (int sd = 1; sd <= 12; ++sd) { juce::Random r2 (sd); auto y = c; seen.insert (Transforms::inversions (y, r2)); }
        check (seen.size() >= 3, "inversions: random, different on every click");
        auto one = c;
        juce::Random r3 (5);
        auto invOne = Transforms::inversions (one, r3, 2);
        bool onlyThird = invOne[0] == -1 && invOne[1] == -1 && invOne[2] >= 0 && invOne[3] == -1;
        for (auto& n : one.notes) if (n.start < 8.0 || n.start >= 12.0) onlyThird &= std::find (c.notes.begin(), c.notes.end(), n) != c.notes.end();
        check (onlyThird, "inversions with bar 3 selected: only bar 3 changes");
        auto first = c;
        juce::Random r4 (6);
        auto invFirst = Transforms::inversions (first, r4, 0);
        bool firstInv = invFirst[0] == 1 || invFirst[0] == 2;
        bool changed = false;
        for (int i = 0; i < 6; ++i) changed |= first.notes[(size_t) i].pitch != bar1[(size_t) i].pitch;
        check (firstInv && changed, "inversions with bar 1 selected: bar 1 gets a 1st or 2nd inversion of its own chord");
        Clip pent = c; pent.scaleIndex = 0;
        for (int i = 0; i < (int) Theory::scales().size(); ++i) if (Theory::scales()[(size_t) i].steps.size() == 5) { pent.scaleIndex = i; break; }
        for (auto& n : pent.notes) n.pitch = Theory::snapToScale (n.pitch, pent.key, pent.scale());
        juce::Random r5 (8);
        Transforms::inversions (pent, r5);
        bool inScale = true;
        for (auto& n : pent.notes) inScale &= Theory::isInScale (n.pitch, pent.key, pent.scale());
        check (inScale && pent.scale().steps.size() == 5, "inversions: stay in a pentatonic scale too");
        Clip empty = c; empty.notes.erase (empty.notes.begin(), empty.notes.begin() + 6);
        juce::Random r6 (1);
        auto none = Transforms::inversions (empty, r6);
        check (std::all_of (none.begin(), none.end(), [] (int k) { return k < 0; }), "inversions: empty bar 1 changes nothing");
    }

    // ---- Theme (moods), Groove, Phrase and the hosted-VST3 random preset
    {
        using namespace ExtraModes;
        check (genModeFromInt (3) == GenMode::Groove && genModeFromInt (7) == GenMode::Arp && genModeFromInt (-1) == GenMode::Arp,
               "modes: stored mode numbers load (unknown ones fall back to Arpeggio)");
        check (Generator::modeNames().size() == numGenModes && Generator::stylesFor (GenMode::Theme) == moodNames()
                   && Generator::stylesFor (GenMode::Groove).size() == (int) grooves().size()
                   && Generator::stylesFor (GenMode::Phrase).size() == (int) phraseStyles().size(),
               "modes: Arpeggio, Motif, Theme, Groove, Phrase; Theme's styles are the moods");
        juce::Random dr (5);
        std::set<int> seen;
        for (int i = 0; i < 600; ++i) seen.insert ((int) Generator::randomMode (dr));
        check (seen.size() == (size_t) numGenModes - 1 && seen.count ((int) GenMode::Song) == 0,
               "dice: picks every one of the five clip modes (never a whole Song)");
        check (Generator::stylesFor (GenMode::Song) == moodNames(), "modes: Song's styles are the Theme moods");

        Clip base;
        base.key = 2; base.scaleIndex = 1; base.bpm = 100; base.progression = { 0, 5, 3, 4 };
        bool allOk = true, det = true;
        for (auto m : { GenMode::Theme, GenMode::Groove, GenMode::Phrase })
            for (int s = 0; s < Generator::stylesFor (m).size(); ++s)
                for (int bars : { 1, 2, 4, 8 })
                    for (juce::int64 seed : { 3, 77 })
                    {
                        GenParams g; g.mode = m; g.style = s; g.lengthBars = bars; g.seed = seed; g.density = 0.6f; g.range = 0.5f;
                        auto c = Generator::generate (base, g);
                        auto c2 = Generator::generate (base, g);
                        det &= c.notes == c2.notes;
                        bool ok = ! c.notes.empty() && c.mode == m;
                        for (auto& n : c.notes) ok &= n.start >= -1.0e-9 && n.end() <= c.lengthBeats + 1.0e-6 && n.pitch >= 12 && n.pitch <= 120 && n.length > 0;
                        if (! ok) std::cout << "        " << Generator::modeShortName (m) << " / " << Generator::stylesFor (m)[s] << " / " << bars << " bars failed\n";
                        allOk &= ok;
                    }
        check (allOk, "Theme / Groove / Phrase: every style writes notes inside the clip at 1, 2, 4 and 8 bars");
        check (det, "Theme / Groove / Phrase: deterministic for a seed");

        bool ctxOk = true;
        juce::Random mr (11);
        for (int m = 0; m < (int) moods().size(); ++m)
            for (int i = 0; i < 20; ++i)
            {
                auto x = moodContext (m, mr);
                bool scaleOk = false;
                for (auto* s : moods()[(size_t) m].scales) scaleOk |= juce::String (Theory::scales()[(size_t) x.scaleIndex].name) == s;
                ctxOk &= scaleOk && x.bpm >= moods()[(size_t) m].bpmLo && x.bpm <= moods()[(size_t) m].bpmHi
                         && ! Theory::parseProgression (x.progression).empty();
            }
        check (ctxOk, "moods: each suggests one of its own scales, a tempo in its range and a progression");
        bool consonant = true;
        for (int m = 0; m < (int) moods().size(); ++m)
            for (int i = 0; i < 40; ++i)
            {
                auto x = moodContext (m, mr);
                const auto& sc = Theory::scales()[(size_t) x.scaleIndex];
                if (fifthAbove (sc, 0)) consonant &= progressionIsConsonant (sc, x.progression);
            }
        check (consonant, "moods: the suggested progression has no diminished chords in the suggested scale");
        {
            Clip t = base; t.mode = GenMode::Theme; t.style = (int) moods().size() - 1; t.name = "Hollow";
            check (ClipIO::exportBaseName (t).endsWith (juce::String ("bpm") + (true ? "" : " Verse") + " " + moodNames()[t.style] + " - Hollow"),
                   "export name: a Theme carries its mood after the song type");
        }

        // moods without chromatic colour stay in the scale
        bool inScale = true;
        int tested = 0;
        for (int m = 0; m < (int) moods().size(); ++m)
        {
            const auto& f = moods()[(size_t) m];
            if (f.chromatic > 0 || f.tritone > 0 || f.accomp == LowCluster || f.accomp == TritoneDrone) continue;
            ++tested;
            for (juce::int64 seed = 1; seed < 6; ++seed)
            {
                GenParams g; g.mode = GenMode::Theme; g.style = m; g.lengthBars = 4; g.seed = seed;
                auto c = Generator::generate (base, g);
                for (auto& n : c.notes) inScale &= Theory::isInScale (n.pitch, c.key, c.scale());
            }
        }
        check (tested > 0 && inScale, "Theme: moods without chromatic colour stay in the scale");

        // moods sound different: the brightest mood vs the darkest (average pitch, loudness, busyness)
        auto stats = [&base] (int mood)
        {
            double pitch = 0, vel = 0; int n = 0;
            for (juce::int64 seed = 1; seed <= 12; ++seed)
            {
                GenParams g; g.mode = GenMode::Theme; g.style = mood; g.lengthBars = 4; g.seed = seed; g.density = 0.6f;
                for (auto& x : Generator::generate (base, g).notes) { pitch += x.pitch; vel += x.velocity; ++n; }
            }
            return std::array<double, 3> { pitch / juce::jmax (1, n), vel / juce::jmax (1, n), (double) n };
        };
        const int hi = moodNames().indexOf ("Happy") >= 0 ? moodNames().indexOf ("Happy") : moodNames().indexOf ("Battle");
        const int lo = moodNames().indexOf ("Sad") >= 0 ? moodNames().indexOf ("Sad") : moodNames().indexOf ("Respite");
        const auto a1 = stats (hi), a2 = stats (lo);
        const bool byPitch = moodNames().contains ("Happy");   // Battle sits low on its ostinato: louder and busier, not higher
        check ((! byPitch || a1[0] > a2[0]) && a1[1] > a2[1] && a1[2] > a2[2],
               (juce::String ("Theme: ") + moodNames()[hi] + (byPitch ? " is higher, louder and busier than " : " is louder and busier than ")
                + moodNames()[lo]).toRawUTF8());

        // a groove repeats bar after bar on its chord roots (density 1 keeps every hit)
        bool periodic = true, onRoot = true;
        for (int s = 0; s < (int) grooves().size(); ++s)
        {
            GenParams g; g.mode = GenMode::Groove; g.style = s; g.lengthBars = 4; g.seed = 9; g.density = 1.0f; g.range = 0.2f;
            Clip same = base; same.progression = { 0 };
            auto c = Generator::generate (same, g);
            const double bpb = c.beatsPerBar();
            std::vector<std::pair<double, int>> b0, b1;
            for (auto& n : c.notes)
            {
                if (n.start < bpb - 1.0e-9) b0.push_back ({ n.start, n.pitch });
                else if (n.start < 2 * bpb - 1.0e-9) b1.push_back ({ n.start - bpb, n.pitch });
            }
            std::sort (b0.begin(), b0.end()); std::sort (b1.begin(), b1.end());
            periodic &= b0 == b1 && ! b0.empty();
            auto c2 = Generator::generate (base, g);
            for (int bar = 0; bar < c2.numBars(); ++bar)
            {
                int first = -1;
                for (auto& n : c2.notes) if (std::abs (n.start - bar * bpb) < 1.0e-6) { first = n.pitch; break; }
                const int rootPc = (c2.key + c2.scale().steps[(size_t) (c2.progression[(size_t) bar % c2.progression.size()] % (int) c2.scale().steps.size())]) % 12;
                onRoot &= first >= 0 && (first % 12) == rootPc;
            }
        }
        check (periodic, "Groove: the riff repeats bar after bar");
        check (onRoot, "Groove: every bar starts on its chord's root");

        // a phrase ends on a held chord tone (a cadence)
        bool cadence = true;
        for (int s = 0; s < (int) phraseStyles().size(); ++s)
        {
            const auto acc = phraseStyles()[(size_t) s].feel.accomp;
            if (acc != NoAccomp && acc != Pad && acc != OpenFifth) continue;
            for (juce::int64 seed = 1; seed < 5; ++seed)
            {
                GenParams g; g.mode = GenMode::Phrase; g.style = s; g.lengthBars = 4; g.seed = seed; g.density = 0.5f;
                auto c = Generator::generate (base, g);
                const Note* last = nullptr;
                for (auto& n : c.notes) if (last == nullptr || n.start > last->start + 1.0e-9 || (std::abs (n.start - last->start) < 1.0e-9 && n.pitch > last->pitch)) last = &n;
                const auto chord = Theory::diatonicChord (c.scale(), c.degreeAtBeat (last->start + 1.0e-4), false);
                bool tone = false;
                for (auto iv : chord) tone |= ((c.rootMidi() + iv) % 12 + 12) % 12 == last->pitch % 12;
                cadence &= tone && last->length >= 0.5;
            }
        }
        check (cadence, "Phrase: ends on a held chord tone (a cadence)");

        // random preset: folders and picking
        auto root = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("vst3-presets-selftest");
        root.deleteRecursively();
        for (auto* p : { "Vendor Inc/My Synth/Bank A/a.vstpreset", "Vendor Inc/My Synth/b.vstpreset", "Other Co/My Synth/c.vstpreset",
                         "Vendor Inc/Other Synth/d.vstpreset", "Vendor Inc/My Synth/readme.txt" })
        {
            auto f = root.getChildFile (p);
            f.getParentDirectory().createDirectory();
            f.replaceWithText ("x");
        }
        auto names = [] (const juce::Array<juce::File>& fs) { juce::StringArray s; for (auto& f : fs) s.add (f.getFileName()); s.sort (true); return s.joinIntoString (","); };
        check (names (HostedPresets::find ("Vendor Inc", "My Synth", { root })) == "a.vstpreset,b.vstpreset",
               "random preset: finds <vendor>/<plugin> .vstpreset files (sub-folders too, nothing else)");
        check (names (HostedPresets::find ("Somebody", "my-synth", { root })) == "a.vstpreset,b.vstpreset,c.vstpreset",
               "random preset: plugin folder matched loosely when the vendor folder differs");
        check (HostedPresets::find ("Vendor Inc", "Missing", { root }).isEmpty(), "random preset: no folder, no presets");
        root.deleteRecursively();
        juce::Random pr (3);
        std::set<int> got;
        bool never = true;
        for (int i = 0; i < 300; ++i) { const int k = HostedPresets::pickOther (5, 2, pr); never &= k != 2 && k >= 0 && k < 5; got.insert (k); }
        check (never && got.size() == 4 && HostedPresets::pickOther (1, 0, pr) == 0 && HostedPresets::pickOther (0, 0, pr) == -1,
               "random preset: always a different program, every other one reachable");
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
        // ---- 1.1 features
        { "Strummed harp chords (Down strum)", "Elven Harp",      GenMode::Arp,   "Pendulum",         "Dorian",          2, 76,  "i IV i VII",    0.30f, 0.30f, 4, 101, 1, "Power + Oct", 1.0, {4,4},
          (int) StrumType::Down, 90.0, 0.30f, 0, {}, false, 2, "Chord mode + Strum: Down 90 ms, Vary 30%" },
        { "Slow harp-glide rolls",           "Silver Dulcimer",   GenMode::Motif, "Arch",             "Lydian",          7, 66,  "I II I vi",     0.20f, 0.35f, 4, 7,   1, "Double Octave", 1.0, {4,4},
          (int) StrumType::HarpGlide, 900.0, 0.20f, 0, {}, false, 2, "Chord mode + Strum: Harp Glide 900 ms" },
        { "Tape-echo music box",             "Music Box",         GenMode::Arp,   "Sparkle",          "Major Pentatonic",0, 84,  "I vi IV V",     0.35f, 0.35f, 4, 55,  1, nullptr, 1.0, {4,4},
          0, 0.0, 0.0f, 0, {}, true, 2, "Echo: 1/8 dot, feedback 65%, wow 50%" },
        { "Keyed motif on two keys",         "Moonwell",          GenMode::Motif, "Wave",             "Natural Minor",   9, 72,  "i VI III VII",  0.45f, 0.35f, 4, 19,  1, nullptr, 1.0, {4,4},
          0, 0.0, 0.0f, -1, { 0, 7 }, false, 2, "Play-as-chord OFF, holding A + E, Octave -1" },
        { "Bright bells, Crystal Bell Tamer", "Starlight Bells",  GenMode::Arp,   "Cascade",          "Lydian",          4, 96,  "I II vi V",     0.70f, 0.70f, 4, 23,  1, "Octave", 1.0, {4,4},
          (int) StrumType::Swell, 60.0, 0.25f, 0, {}, false, 4, "Mixer: Crystal Bell Tamer, Strum: Swell" },
        { "Lo-fi cassette keys (Down-Up)",   "Dream Keys",        GenMode::Arp,   "Broken",           "Dorian",          5, 80,  "i VII IV i",    0.40f, 0.40f, 4, 64,  1, "Power (5th)", 1.0, {4,4},
          (int) StrumType::DownUp, 70.0, 0.40f, 0, {}, true, 9, "Mixer: Lo-Fi Cassette Calm, Strum: Down-Up, Echo" },
    };

    juce::String index;
    index << "| # | Generated name | Demo | Instrument | Mode / Style | Key & scale | BPM | Shows |\n|---|---|---|---|---|---|---|---|\n";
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

        if (d.echo)
        {
            fp.ecOn = 1; fp.ecSync = 1; fp.ecTime = 3; fp.ecFeedback = 0.65f; fp.ecWow = 0.5f; fp.ecTone = 0.45f; fp.ecMix = 0.38f;
            fp.dlOn = 0;
        }
        if (d.mixerPreset >= 0) FxChain::applyMixerPreset (fp, Mixer::presets()[(size_t) d.mixerPreset]);

        RenderOptions ro;
        ro.passes = d.passes;
        ro.strumType = d.strumType;
        ro.strumMs = d.strumMs;
        ro.strumVary = d.strumVary;
        ro.octave = d.octave;
        for (auto k : d.keyOffsets) ro.heldKeys.push_back (clip.rootMidi() + k);
        ro.speed = d.speed;
        ro.tailSeconds = 5.0;
        ro.chordType = d.chord != nullptr ? chordByName (d.chord) : -1;

        auto audio = OfflineRenderer::render (clip, sp, fp, ro);
        OfflineRenderer::normalise (audio, -2.0f);   // 2 dB headroom: MP3 encoding adds inter-sample overshoot
        const auto fileName = juce::String (num).paddedLeft ('0', 2) + "-" + slug (clip.name) + ".mp3";
        auto f = outDir.getChildFile (fileName);
        const bool ok = OfflineRenderer::writeAudioFile (audio, ro.sampleRate, f);
        std::cout << (ok ? "wrote " : "FAILED ") << f.getFullPathName() << "  (" << clip.notes.size() << " notes, \"" << clip.name << "\")\n";

        // Also keep the MIDI so the demo can be inspected / dragged into a DAW.
        ClipIO::writeMidi (clip, f.withFileExtension ("mid"));

        index << "| " << num << " | **" << clip.name << "** | [" << d.title << "](docs/audio/" << fileName << ") · [MIDI](docs/audio/"
              << f.withFileExtension ("mid").getFileName() << ") | " << d.preset << " | "
              << Generator::modeShortName (d.mode) << " / " << d.style << (d.chord ? juce::String (" (chord: ") + d.chord + ")" : juce::String())
              << " | " << Theory::keyNames()[d.key] << " " << Theory::scales()[(size_t) ctx.scaleIndex].name << " | " << (int) d.bpm
              << " | " << (juce::String (d.feature).isEmpty() ? juce::String ("Ear-Safe Ambient mixer") : juce::String (d.feature)) << " |\n";
        ++num;
    }
    // ======================================================================== 1.2 / 1.3: baked exports, song sections
    auto spOf = [] (const char* name)
    {
        auto sp = defaultsOf (SynthParams::descriptors());
        applyValues (sp, SynthParams::descriptors(), presetByName (name).values);
        return sp;
    };
    auto fxFor = [] (const char* presetName, bool echo, int mixerPreset)
    {
        const auto& rp = presetByName (presetName);
        auto fp = defaultsOf (FxParams::descriptors());
        const auto& eq = FxChain::eqPresets()[(size_t) FxChain::eqPresetForCategory (rp.category)];
        fp.eqLowCut = eq.lowCut; fp.eqLowGain = eq.lowGain; fp.eqMidFreq = eq.midFreq; fp.eqMidGain = eq.midGain;
        fp.eqMidQ = eq.midQ; fp.eqHighGain = eq.highGain; fp.eqHighCut = eq.highCut;
        if (echo)
        {
            fp.ecOn = 1; fp.ecSync = 1; fp.ecTime = 3; fp.ecFeedback = 0.6f; fp.ecWow = 0.4f; fp.ecTone = 0.5f; fp.ecMix = 0.35f;
            fp.dlOn = 0;
        }
        FxChain::applyMixerPreset (fp, Mixer::presets()[(size_t) mixerPreset]);
        return fp;
    };
    auto writeBaked = [&] (const Clip& baked, const char* preset, const FxParams& fp, const juce::String& title,
                           const juce::String& name, const juce::String& modeText, const juce::String& feature)
    {
        const double sr = 44100.0;
        auto audio = OfflineRenderer::mixAndMaster ({ OfflineRenderer::renderDry (baked, spOf (preset), sr, 5.0) }, { 0.0f }, fp, baked.bpm, sr, true);
        OfflineRenderer::normalise (audio, -2.0f);
        const auto base = ClipIO::exportBaseName (baked);
        const auto fileName = juce::String (num).paddedLeft ('0', 2) + "-" + slug (base) + ".mp3";
        auto f = outDir.getChildFile (fileName);
        const bool ok = OfflineRenderer::writeAudioFile (audio, sr, f);
        Clip melody = baked; melody.bass.clear();
        ClipIO::writeMidiTracks ({ melody }, f.withFileExtension ("mid"));
        std::cout << (ok ? "wrote " : "FAILED ") << f.getFullPathName() << "  (" << baked.notes.size() << " notes, \"" << base << "\")\n";
        index << "| " << num << " | **" << name << "** | [" << title << "](docs/audio/" << fileName << ") · [MIDI](docs/audio/"
              << f.withFileExtension ("mid").getFileName() << ")";
        if (! baked.bass.empty())   // the bass as its own file, as the app exports it (no spaces: release asset names)
        {
            auto bf = f.getSiblingFile (f.getFileNameWithoutExtension() + "-Bass.mid");
            ClipIO::writeMidi (ClipIO::bassClip (baked), bf);
            index << " · [Bass MIDI](docs/audio/" << bf.getFileName() << ")";
        }
        index << " | " << preset << " | " << modeText
              << " | " << Theory::keyNames()[baked.key] << " " << Theory::scales()[(size_t) baked.scaleIndex].name << " | " << (int) baked.bpm
              << " | " << feature << " |\n";
        ++num;
    };

    struct Demo12
    {
        const char* title; const char* preset;
        GenMode mode; const char* style;
        const char* scale; int key; double bpm; const char* progression;
        float density, range, rest; double loopEndBars;
        juce::int64 seed;
        const char* chord;
        int strumType; double strumMs; float strumVary;
        bool echo; int mixerPreset; int exportKey; int exportOctave; int passes;
        const char* feature;
    };
    const std::vector<Demo12> demos12 {
        { "Chord mode from Play + Down strum", "Silver Dulcimer", GenMode::Motif, "Arch",
          "Dorian", 9, 76, "i IV i VII", 0.30f, 0.35f, 0.0f, 0.25, 1202,
          "Sus2", (int) StrumType::Down, 120.0, 0.25f, false, 2, -1, 0, 1, "Play As Chord (Sus2) from the Play button, Strum Down 120 ms" },
        { "Rests + loop end + tape echo tails", "Music Box", GenMode::Arp, "Sparkle",
          "Major Pentatonic", 7, 92, "I vi IV V", 0.75f, 0.6f, 0.35f, 0.5, 1203,
          nullptr, 0, 0.0, 0.0f, true, 2, -1, 0, 2, "Rest 35%, Loop End 1/2 bar so the echo rings out" },
        { "Export key E, octave +1", "Crystal Chime", GenMode::Arp, "Broken",
          "Natural Minor", 9, 88, "i VI III VII", 0.55f, 0.4f, 0.15f, 0.25, 1204,
          nullptr, (int) StrumType::Up, 60.0, 0.2f, false, 4, 4, 1, 1, "Generated in A minor, exported in E (+1 octave): file name says E" },
    };
    for (auto& d : demos12)
    {
        Clip ctx;
        ctx.key = d.key;
        ctx.scaleIndex = scaleByName (d.scale);
        ctx.bpm = d.bpm;
        ctx.progression = Theory::parseProgression (d.progression);
        GenParams gp;
        gp.mode = d.mode; gp.style = juce::jmax (0, Generator::stylesFor (d.mode).indexOf (d.style));
        gp.density = d.density; gp.range = d.range; gp.lengthBars = 4; gp.seed = d.seed;
        auto clip = Generator::generate (ctx, gp);
        Generator::applyRests (clip, d.rest, gp.seed);
        Generator::applyLoopEnd (clip, d.loopEndBars * clip.beatsPerBar());
        ArpPlayer::Settings rs;
        rs.chordMode = d.chord != nullptr; rs.chordType = d.chord ? chordByName (d.chord) : 0;
        rs.strumType = d.strumType; rs.strumMs = d.strumMs; rs.strumVary = d.strumVary;
        auto baked = OfflineRenderer::bake (clip, rs, d.passes);
        Transforms::transposeForExport (baked, d.exportKey, d.exportOctave);
        writeBaked (baked, d.preset, fxFor (d.preset, d.echo, d.mixerPreset), d.title, clip.name,
                    Generator::modeShortName (d.mode) + " / " + d.style + (d.chord ? juce::String (" (chord: ") + d.chord + ")" : juce::String()),
                    d.feature);
    }

    // ---- 1.3: song sections. One idea (same key, progression, style), shaped per section.
    {
        Clip ctx;
        ctx.key = 2; ctx.scaleIndex = scaleByName ("Lydian"); ctx.bpm = 84;
        ctx.progression = Theory::parseProgression ("I II vi V");
        const char* preset = "Elven Harp";
        auto sectionClip = [&] (Section sec, juce::int64 sd)
        {
            GenParams gp;
            gp.mode = GenMode::Arp; gp.style = juce::jmax (0, Generator::stylesFor (GenMode::Arp).indexOf ("Up-Down"));
            gp.density = 0.6f; gp.range = 0.5f; gp.lengthBars = 4; gp.seed = sd; gp.section = (int) sec;
            return Generator::generate (ctx, gp);
        };
        ArpPlayer::Settings rs;   // plain playback
        const auto names = Generator::sectionNames();
        for (auto sec : { Section::Intro, Section::Chorus, Section::BuildUp, Section::Ending })
        {
            auto c = sectionClip (sec, 1301);
            const auto secName = names[(int) sec];
            c.name << " " << secName;
            writeBaked (OfflineRenderer::bake (c, rs, 1), preset, fxFor (preset, false, 2), "Section: " + secName, c.name,
                        "Arp / Up-Down, Section " + secName, "Song section \"" + secName + "\" (same seed as the other sections)");
        }
        // a song: Intro -> Verse x2 -> Chorus x2 -> Ending, chained like the Patterns tab does it
        std::vector<Clip> parts;
        for (auto sec : { Section::Intro, Section::Verse, Section::Chorus, Section::Ending })
            parts.push_back (sectionClip (sec, 1301));
        auto song = Transforms::chain (parts, { 1, 2, 2, 1 });
        writeBaked (OfflineRenderer::bake (song, rs, 1), preset, fxFor (preset, true, 2), "Song from sections (pattern chain)", song.name,
                    "Arp / Up-Down, chained sections", "Intro, Verse x2, Chorus x2, Ending chained in the pattern chain, tape echo");
    }
    // ---- 1.5: bass + bar select
    {
        Clip ctx;
        ctx.key = 9; ctx.scaleIndex = scaleByName ("Dorian"); ctx.bpm = 80;
        ctx.progression = Theory::parseProgression ("i IV i VII");
        const char* preset = "Elven Harp";
        GenParams gp;
        gp.mode = GenMode::Arp; gp.style = juce::jmax (0, Generator::stylesFor (GenMode::Arp).indexOf ("Pendulum"));
        gp.density = 0.65f; gp.range = 0.45f; gp.lengthBars = 4; gp.seed = 1501; gp.section = (int) Section::Verse;
        auto clip = Generator::generate (ctx, gp);
        clip.bass = Generator::makeBass (clip);
        ArpPlayer::Settings rs;
        writeBaked (OfflineRenderer::bake (clip, rs, 2), preset, fxFor (preset, false, 2), "Harp arp + Bass", clip.name,
                    "Arp / Pendulum + Bass", "Bass button: a matching bass line on the chord roots and the melody's onsets (separate Bass MIDI)");

        // bar select: the same clip, then again with only bar 3 re-rolled by the dice (melody and bass)
        gp.seed = 1502;
        auto other = Generator::generate (clip, gp);
        other.bass = Generator::makeBass (other);
        auto varied = Transforms::mergeBar (clip, other, 2);
        auto both = Transforms::chain ({ clip, varied }, { 1, 1 });
        both.name = clip.name + " (bar 3 variation)";
        both.section = (int) Section::Verse;
        writeBaked (OfflineRenderer::bake (both, rs, 1), preset, fxFor (preset, false, 2), "Bar select: bar 3 re-rolled", both.name,
                    "Arp / Pendulum + Bass", "Bar select: the clip, then the same clip with only bar 3 re-generated by the dice; bars 1, 2 and 4 unchanged");
    }
    // ---- 1.6: the Inversion button
    {
        Clip ctx;
        ctx.key = 2; ctx.scaleIndex = scaleByName ("Lydian"); ctx.bpm = 84;
        ctx.progression = Theory::parseProgression ("I vi IV V");
        const char* preset = "Silver Dulcimer";
        GenParams gp;
        gp.mode = GenMode::Arp; gp.style = juce::jmax (0, Generator::stylesFor (GenMode::Arp).indexOf ("Up-Down"));
        gp.density = 0.6f; gp.range = 0.4f; gp.lengthBars = 4; gp.seed = 1601; gp.section = (int) Section::Verse;
        auto clip = Generator::generate (ctx, gp);
        clip.bass = Generator::makeBass (clip);
        auto inv = clip;
        juce::Random r (1602);
        const auto kinds = Transforms::inversions (inv, r);
        inv.bass = Generator::makeBass (inv);
        juce::StringArray names;
        for (size_t b = 1; b < kinds.size(); ++b) names.add ("bar " + juce::String ((int) b + 1) + " " + Transforms::inversionName (kinds[b]));
        auto both = Transforms::chain ({ clip, inv }, { 1, 1 });
        both.name = clip.name + " (inversions)";
        both.section = (int) Section::Verse;
        writeBaked (OfflineRenderer::bake (both, ArpPlayer::Settings(), 1), preset, fxFor (preset, false, 2), "Inversion button", both.name,
                    "Arp / Up-Down + Bass", "Inversion: the clip as generated, then after the Inversion button (bar 1's figure on every chord: "
                    + names.joinIntoString (", ") + ")");
    }
    // ---- 1.7: Theme (moods), Groove and Phrase modes
    {
        auto render = [&] (GenMode mode, const juce::String& style, int key, const char* preset, juce::int64 seed,
                           int scaleIndex, double bpm, const juce::String& prog, float density, const juce::String& title, const juce::String& feature)
        {
            Clip ctx;
            ctx.key = key; ctx.scaleIndex = scaleIndex; ctx.bpm = bpm;
            ctx.progression = Theory::parseProgression (prog);
            GenParams gp;
            gp.mode = mode; gp.style = juce::jmax (0, Generator::stylesFor (mode).indexOf (style));
            gp.density = density; gp.range = 0.45f; gp.lengthBars = 4; gp.seed = seed; gp.section = (int) Section::Free;
            auto clip = Generator::generate (ctx, gp);
            writeBaked (OfflineRenderer::bake (clip, ArpPlayer::Settings(), 2), preset, fxFor (preset, false, 2), title, clip.name,
                        Generator::modeShortName (mode) + " / " + style,
                        feature + " (" + Theory::scales()[(size_t) scaleIndex].name + ", " + juce::String ((int) bpm) + " BPM, " + prog + ")");
        };
        struct M { const char* mood; const char* preset; int key; };
        const M moodsDemo[] = { { "Relaxing", "Felt Lullaby Piano", 7 }, { "Mysterious", "Koto Mist", 2 }, { "Spooky", "Celesta of Dreams", 4 },
                                { "Suspense", "Ancient Strings", 9 }, { "Whimsical", "Woodland Marimba", 0 }, { "Nostalgic", "Memory Piano", 5 },
                                { "Scary", "Cello of Sorrows", 4 }, { "Happy", "Glass Vibes", 0 }, { "Sad", "Dream Keys", 9 } };
        juce::int64 seed = 1701;
        for (auto& m : moodsDemo)
        {
            const int mi = ExtraModes::moodNames().indexOf (m.mood);
            juce::Random r (seed);
            const auto mc = ExtraModes::moodContext (mi, r);
            render (GenMode::Theme, m.mood, m.key, m.preset, seed++, mc.scaleIndex, mc.bpm, mc.progression, 0.6f,
                    juce::String ("Theme: ") + m.mood, juce::String ("Theme mode, mood ") + m.mood + ": " + ExtraModes::moods()[(size_t) mi].description);
        }
        render (GenMode::Groove, "Syncopated Funk", 2, "Woodland Marimba", 1711, scaleByName ("Dorian"), 104, "i IV i VII", 0.75f,
                "Groove: Syncopated Funk", "Groove mode: a one-bar riff on each chord's root with ghost notes and a fill into bar 4");
        render (GenMode::Phrase, "Question & Reply", 9, "Shepherd Flute", 1712, scaleByName ("Natural Minor"), 86, "i VI III VII", 0.5f,
                "Phrase: Question & Reply", "Phrase mode: a two-bar question that ends open on the fifth, answered by a reply that comes home");
    }
    outDir.getChildFile ("index.md").replaceWithText (index);
    std::cout << index;
    return 0;
}
