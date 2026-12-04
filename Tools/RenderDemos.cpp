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
    // ---- left hand matches the right hand
    {
        Clip rctx; rctx.key = 2; rctx.scaleIndex = scaleByName ("Lydian"); rctx.bpm = 84; rctx.progression = Theory::parseProgression ("I II vi V");
        GenParams g2; g2.seed = 7; g2.lengthBars = 4;
        auto rh = Generator::generate (rctx, g2);
        GenParams lg; lg.seed = 8; lg.density = 0.4f; lg.range = 0.2f;
        auto lh = Generator::generateLeftHand (rh, lg, 1);
        double avgR = 0, avgL = 0;
        for (auto& n : rh.notes) avgR += n.pitch;
        for (auto& n : lh.notes) avgL += n.pitch;
        avgR /= juce::jmax (1, (int) rh.notes.size()); avgL /= juce::jmax (1, (int) lh.notes.size());
        bool inKey = ! lh.notes.empty();
        for (auto& n : lh.notes) inKey &= Theory::isInScale (n.pitch, rh.key, rh.scale());
        check (lh.key == rh.key && lh.scaleIndex == rh.scaleIndex && lh.bpm == rh.bpm && lh.progression == rh.progression
               && lh.lengthBeats == rh.lengthBeats && inKey && avgL < avgR - 6, "left hand matches the right hand (key, chords, length) and sits lower");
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
        check (ClipIO::exportBaseName (c) == "D Lydian 90bpm - Moonlit Glade", "export file name: \"D Lydian 90bpm - Name\"");
    }
    // ---- two-hand MIDI: one track per hand, left hand on channel 2
    {
        Clip r; r.notes = { { 72, 0.0, 1.0, 0.8f }, { 76, 1.0, 1.0, 0.8f } };
        Clip l; l.notes = { { 48, 0.0, 2.0, 0.7f } };
        auto f = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("arpv-twohands.mid");
        ClipIO::writeMidiTracks ({ r, l }, f);
        juce::FileInputStream in (f);
        juce::MidiFile mf;
        bool ok = in.openedOk() && mf.readFrom (in) && mf.getNumTracks() == 2;
        int ch2 = 0, total = 0;
        if (ok)
            for (int t = 0; t < 2; ++t)
                for (auto* e : *mf.getTrack (t))
                    if (e->message.isNoteOn()) { ++total; if (t == 1 && e->message.getChannel() == 2) ++ch2; }
        check (ok && total == 3 && ch2 == 1, "two-hand MIDI export: two tracks, left hand on channel 2");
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
              << (d.mode == GenMode::Arp ? "Arp" : "Motif") << " / " << d.style << (d.chord ? juce::String (" (chord: ") + d.chord + ")" : juce::String())
              << " | " << Theory::keyNames()[d.key] << " " << Theory::scales()[(size_t) ctx.scaleIndex].name << " | " << (int) d.bpm
              << " | " << (juce::String (d.feature).isEmpty() ? juce::String ("Ear-Safe Ambient mixer") : juce::String (d.feature)) << " |\n";
        ++num;
    }
    // ======================================================================== 1.2: two hands, baked exports
    struct Demo12
    {
        const char* title; const char* rhPreset; const char* lhPreset;
        GenMode mode; const char* style; GenMode lhMode; const char* lhStyle;
        const char* scale; int key; double bpm; const char* progression;
        float density, range, lhDensity, lhRange, rest, lhRest; double loopEndBars;
        juce::int64 seed;
        const char* chord; const char* lhChord;
        int strumType; double strumMs; float strumVary;
        bool echo; int mixerPreset; int exportKey; int exportOctave; int passes;
        const char* feature;
    };
    const std::vector<Demo12> demos12 {
        { "Two hands: harp over felt piano", "Elven Harp", "Felt Lullaby Piano", GenMode::Arp, "Up-Down", GenMode::Arp, "Up",
          "Lydian", 2, 84, "I II vi V", 0.65f, 0.5f, 0.35f, 0.2f, 0.10f, 0.15f, 0.25, 1201,
          nullptr, nullptr, 0, 0.0, 0.0f, false, 2, -1, 0, 2, "Left hand (Arp / Up, Octave -1) + right hand, Rest 10%, Loop End 1/4" },
        { "Chord mode from Play + Down strum", "Silver Dulcimer", "Warm Hearth Pad", GenMode::Motif, "Arch", GenMode::Motif, "Arch",
          "Dorian", 9, 76, "i IV i VII", 0.30f, 0.35f, 0.20f, 0.15f, 0.0f, 0.2f, 0.25, 1202,
          "Sus2", "Power (5th)", (int) StrumType::Down, 120.0, 0.25f, false, 2, -1, 0, 1, "Play As Chord (Sus2) from the Play button, Strum Down 120 ms, LH chords (5th)" },
        { "Rests + loop end + tape echo tails", "Music Box", "Moonwell", GenMode::Arp, "Sparkle", GenMode::Motif, "Wave",
          "Major Pentatonic", 7, 92, "I vi IV V", 0.75f, 0.6f, 0.3f, 0.25f, 0.35f, 0.25f, 0.5, 1203,
          nullptr, nullptr, 0, 0.0, 0.0f, true, 2, -1, 0, 2, "Rest 35%, Loop End 1/2 bar so the echo rings out" },
        { "Export key E, octave +1", "Crystal Chime", "Rhodes of Rivendale", GenMode::Arp, "Broken", GenMode::Arp, "Pendulum",
          "Natural Minor", 9, 88, "i VI III VII", 0.55f, 0.4f, 0.35f, 0.2f, 0.15f, 0.2f, 0.25, 1204,
          nullptr, "Octave", (int) StrumType::Up, 60.0, 0.2f, false, 4, 4, 1, 1, "Generated in A minor, exported in E (+1 octave): file name says E" },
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
        auto rh = Generator::generate (ctx, gp);
        GenParams lg;
        lg.mode = d.lhMode; lg.style = juce::jmax (0, Generator::stylesFor (d.lhMode).indexOf (d.lhStyle));
        lg.density = d.lhDensity; lg.range = d.lhRange; lg.seed = d.seed + 1;
        auto lh = Generator::generateLeftHand (rh, lg, 1);
        Generator::applyRests (rh, d.rest, gp.seed);
        Generator::applyRests (lh, d.lhRest, lg.seed);
        Generator::applyLoopEnd (rh, d.loopEndBars * rh.beatsPerBar());
        Generator::applyLoopEnd (lh, d.loopEndBars * lh.beatsPerBar());

        ArpPlayer::Settings rs;
        rs.chordMode = d.chord != nullptr; rs.chordType = d.chord ? chordByName (d.chord) : 0;
        rs.strumType = d.strumType; rs.strumMs = d.strumMs; rs.strumVary = d.strumVary;
        auto ls = rs;
        ls.chordMode = d.lhChord != nullptr; ls.chordType = d.lhChord ? chordByName (d.lhChord) : 0;
        ls.octave = -1;
        std::vector<Clip> baked { OfflineRenderer::bake (rh, rs, d.passes), OfflineRenderer::bake (lh, ls, d.passes) };
        for (auto& b : baked) Transforms::transposeForExport (b, d.exportKey, d.exportOctave);

        auto spOf = [] (const char* name)
        {
            auto sp = defaultsOf (SynthParams::descriptors());
            applyValues (sp, SynthParams::descriptors(), presetByName (name).values);
            return sp;
        };
        const auto& rp = presetByName (d.rhPreset);
        auto fp = defaultsOf (FxParams::descriptors());
        const auto& eq = FxChain::eqPresets()[(size_t) FxChain::eqPresetForCategory (rp.category)];
        fp.eqLowCut = eq.lowCut; fp.eqLowGain = eq.lowGain; fp.eqMidFreq = eq.midFreq; fp.eqMidGain = eq.midGain;
        fp.eqMidQ = eq.midQ; fp.eqHighGain = eq.highGain; fp.eqHighCut = eq.highCut;
        if (d.echo)
        {
            fp.ecOn = 1; fp.ecSync = 1; fp.ecTime = 3; fp.ecFeedback = 0.6f; fp.ecWow = 0.4f; fp.ecTone = 0.5f; fp.ecMix = 0.35f;
            fp.dlOn = 0;
        }
        FxChain::applyMixerPreset (fp, Mixer::presets()[(size_t) d.mixerPreset]);
        const double sr = 44100.0;
        std::vector<juce::AudioBuffer<float>> parts { OfflineRenderer::renderDry (baked[0], spOf (d.rhPreset), sr, 5.0),
                                                      OfflineRenderer::renderDry (baked[1], spOf (d.lhPreset), sr, 5.0) };
        auto audio = OfflineRenderer::mixAndMaster (parts, { 0.0f, -3.0f }, fp, rh.bpm, sr, true);
        OfflineRenderer::normalise (audio, -2.0f);

        const auto base = ClipIO::exportBaseName (baked[0]);
        const auto fileName = juce::String (num).paddedLeft ('0', 2) + "-" + slug (base) + ".mp3";
        auto f = outDir.getChildFile (fileName);
        const bool ok = OfflineRenderer::writeAudioFile (audio, sr, f);
        ClipIO::writeMidiTracks (baked, f.withFileExtension ("mid"));
        std::cout << (ok ? "wrote " : "FAILED ") << f.getFullPathName() << "  (RH " << baked[0].notes.size() << " / LH "
                  << baked[1].notes.size() << " notes, \"" << base << "\")\n";
        index << "| " << num << " | **" << rh.name << "** | [" << d.title << "](docs/audio/" << fileName << ") · [MIDI, 2 tracks](docs/audio/"
              << f.withFileExtension ("mid").getFileName() << ") | " << d.rhPreset << " + LH " << d.lhPreset << " | "
              << (d.mode == GenMode::Arp ? "Arp" : "Motif") << " / " << d.style << (d.chord ? juce::String (" (chord: ") + d.chord + ")" : juce::String())
              << " | " << Theory::keyNames()[baked[0].key] << " " << Theory::scales()[(size_t) ctx.scaleIndex].name << " | " << (int) d.bpm
              << " | " << d.feature << " |\n";
        ++num;
    }
    outDir.getChildFile ("index.md").replaceWithText (index);
    std::cout << index;
    return 0;
}
