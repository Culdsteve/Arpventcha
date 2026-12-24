#include "DungeonCore.h"
#include "Atmosphere.h"
#include "WavetableSynth.h"
#include "PhaseDistSynth.h"
#include "GrainSynth.h"
#include "AnalogSynth.h"
#include "AdditiveSynth.h"
#include "FmSynth.h"
#include "Engine/OfflineRenderer.h"

namespace arp::dungeon
{
// ============================================================================ tables
const std::vector<ProgressionDef>& progressions()
{
    static const std::vector<ProgressionDef> p {
        { "1, 2, 3, 4, 1, 5", true }, { "1, 6, 3, 7", false }, { "1, 4, 6, 5", false }, { "1, 7, 6, 7", false },
        { "1, 6, 4, 5", false }, { "1, 5, 6, 4", false }, { "6, 4, 1, 5", false }, { "1, 3, 4, 1", true },
        { "1, 4, 1, 5", true }, { "1, 2, 1, 7", false }, { "1, 6, 2, 5", false }, { "1, 7, 6, 5", false },
        { "4, 5, 1, 1", false }, { "1, 3, 6, 4", false }, { "2, 5, 1, 6", false }, { "1, 5, 4, 1, 6, 7", true },
        { "1, 4, 7, 3, 6, 2, 5, 1", false }, { "1, 1, 4, 4, 6, 6, 5, 5", false }, { "1, 2, 6, 5", true },
        { "1, 6, 7, 1", false }, { "1, 4", false }, { "1", false }, { "1, 2, 3, 4, 5, 6, 7, 1", true },
        { "6, 7, 1, 1", false }, { "1, 3, 2, 5", true }, { "1, 6, 1, 4", true } };
    return p;
}

juce::StringArray spaceNames() { return { "Echoing cavern", "Stone crypt", "Great hall", "Small chamber", "Bottomless abyss" }; }

FxParams spaceFx (int space)
{
    FxParams f;
    f.uniOn = 0;
    f.chOn = 1; f.chMix = 0.22f; f.chRate = 0.25f;
    switch (space)
    {
        case 1:   // crypt: dark reverb, a slow tape echo
            f.rvSize = 0.88f; f.rvDamp = 0.6f; f.rvMix = 0.38f; f.rvPreDelay = 25;
            f.dlOn = 0;
            f.ecOn = 1; f.ecTime = 6; f.ecFeedback = 0.5f; f.ecTone = 0.35f; f.ecMix = 0.28f; f.ecWow = 0.25f;
            break;
        case 2:   // hall: big and bright, a dotted-quarter delay
            f.rvSize = 0.9f; f.rvDamp = 0.4f; f.rvMix = 0.36f; f.rvPreDelay = 35;
            f.dlOn = 1; f.dlTime = 5; f.dlFeedback = 0.4f; f.dlMix = 0.22f; f.dlTone = 0.55f;
            f.ecOn = 0;
            break;
        case 3:   // chamber: closer
            f.rvSize = 0.72f; f.rvDamp = 0.5f; f.rvMix = 0.3f; f.rvPreDelay = 15;
            f.dlOn = 1; f.dlTime = 3; f.dlFeedback = 0.3f; f.dlMix = 0.18f;
            f.ecOn = 0;
            break;
        case 4:   // abyss: endless reverb, a bar-long echo
            f.rvSize = 0.98f; f.rvDamp = 0.3f; f.rvMix = 0.5f; f.rvPreDelay = 60;
            f.dlOn = 0;
            f.ecOn = 1; f.ecTime = 9; f.ecFeedback = 0.42f; f.ecTone = 0.4f; f.ecMix = 0.24f;
            break;
        default:  // cavern: long reverb, a washy tape echo and a dotted-eighth delay
            f.rvSize = 0.93f; f.rvDamp = 0.35f; f.rvMix = 0.42f; f.rvPreDelay = 40;
            f.dlOn = 1; f.dlTime = 3; f.dlFeedback = 0.35f; f.dlMix = 0.16f; f.dlTone = 0.5f;
            f.ecOn = 1; f.ecTime = 5; f.ecFeedback = 0.45f; f.ecTone = 0.45f; f.ecMix = 0.24f; f.ecWow = 0.2f;
            break;
    }
    return f;
}

juce::StringArray synthNames()
{
    return { "Hybrid synth", "Granular synth", "Analog synth", "Additive synth", "FM synth", "Wavetable synth", "Phase distortion synth" };
}

const std::vector<Scene>& scenes()
{
    // scales: 0 major, 1 natural minor, 2 dorian, 3 phrygian, 4 lydian, 5 mixolydian, 7 harmonic minor,
    // 8 melodic minor, 13 major pentatonic, 20 celtic, 21 elven, 22 dragon
    static const std::vector<Scene> s {
        { "Crystal Caverns", "Glittering water drops echo through caves of living crystal.", { 4, 0 }, 70, { 0, 2, 13, 18 },
          0.5f, 0.55f, 0.6f, 0.65f, 0, 0.4f, true, "Echoing Drops", "Crystal Cascade", "Glass Lantern Pad", 1, 0 },
        { "Forgotten Crypt", "Dust, candle smoke and the dead who do not quite sleep.", { 1, 3 }, 62, { 1, 3, 11, 23 },
          0.25f, 0.45f, 0.7f, 0.35f, 2, 0.45f, false, "Ghostly Keys", "Haunted Music Box", "Catacomb Haze", 6, 1 },
        { "Wizard's Tower", "Stairs spiral past humming books, star charts and bubbling glass.", { 2 }, 76, { 9, 14, 10, 16 },
          0.5f, 0.5f, 0.55f, 0.75f, 5, 0.3f, true, "Moonlit Electric Piano", "Celesta of Stars", "Fantasia Glow", 8, 2 },
        { "Goblin Warrens", "Narrow tunnels, flickering torches and something giggling in the dark.", { 3, 7 }, 84, { 3, 9, 23 },
          0.5f, 0.4f, 0.35f, 0.5f, 3, 0.3f, false, "Kalimba Runes", "Retro Arp Blip", "Runestone Pad", 3, 3 },
        { "Sunken Temple", "Flooded halls where old gods dream beneath the water.", { 2, 1 }, 66, { 13, 4, 2 },
          0.25f, 0.55f, 0.8f, 0.45f, 4, 0.5f, false, "Underwater Chimes", "Fairy Harp", "Velvet Abyss", 5, 0 },
        { "Elven Ruins", "Moonlight through broken arches; the stones still remember songs.", { 21, 4, 13 }, 72, { 2, 5, 17, 19 },
          0.5f, 0.5f, 0.6f, 0.6f, 1, 0.35f, true, "Rain on Runes", "Elven Lyre", "Starlit Grotto", 2, 2 },
        { "Dragon's Lair", "Mountains of gold, and the slow breath of something enormous.", { 22, 7 }, 60, { 3, 11, 21, 20 },
          0.0f, 0.35f, 0.9f, 0.25f, 0, 0.4f, false, "Grave Bells", "Glockenspiel Spark", "Dragon Sleeping", 10, 4 },
        { "Enchanted Library", "Candlelit shelves whose books whisper their own stories.", { 0, 5 }, 74, { 0, 8, 7, 10 },
          0.5f, 0.5f, 0.55f, 0.55f, 4, 0.3f, true, "Soft Mallet Wash", "Music Box of Secrets", "Old World Organ Pad", 3, 3 },
        { "Underground Lake", "A black mirror of water under a sky of stone.", { 4, 2 }, 64, { 20, 13, 2 },
          0.25f, 0.6f, 0.85f, 0.4f, 0, 0.55f, true, "Watery Bell Wash", "Glass Harp Arp", "Moss and Stone", 1, 0 },
        { "Haunted Catacombs", "Bones line the walls and chains rattle somewhere far away.", { 7, 3 }, 58, { 1, 23, 3 },
          0.5f, 0.4f, 0.6f, 0.3f, 3, 0.5f, false, "Distant Crystal", "Haunted Music Box", "Necromancer Pad", 7, 1 },
        { "Moonlit Shrine", "A quiet altar, offerings of silver and far temple bells.", { 13, 4 }, 68, { 2, 5, 19 },
          0.5f, 0.5f, 0.6f, 0.5f, 2, 0.35f, true, "Vapor Bells", "Silver Dulcimer", "Halo of the Lich", 9, 2 },
        { "Endless Labyrinth", "Every corridor looks the same, and the footsteps are not yours.", { 2, 8 }, 80, { 16, 22, 15 },
          0.5f, 0.55f, 0.45f, 0.6f, 5, 0.35f, false, "FM Crystal Keys", "Square Sparkle", "Labyrinth Mist", 11, 3 },
        { "Dwarven Halls", "Great forges sleep under halls carved from the mountain's heart.", { 5, 2 }, 78, { 8, 12, 4 },
          0.25f, 0.45f, 0.5f, 0.45f, 4, 0.3f, false, "Fading Lute Wash", "Harpsichord of Bones", "Torchlight Warmth", 4, 2 },
        { "Fairy Grotto", "Tiny lights dance over mushrooms and a singing spring.", { 4, 0 }, 82, { 5, 2, 18 },
          0.5f, 0.6f, 0.4f, 0.8f, 5, 0.4f, true, "Shimmer Wash", "Fairy Dust", "Healing Light", 8, 0 },
        { "Necromancer's Sanctum", "Green candles, a book bound in shadow, voices in the walls.", { 3, 22 }, 56, { 21, 3, 1 },
          0.0f, 0.35f, 0.9f, 0.2f, 2, 0.6f, false, "Whispering Shades", "Arcane Bells", "Abyssal Drone", 6, 4 },
        { "Frozen Depths", "Ice caves where every sound rings and hangs in the cold air.", { 1, 2 }, 64, { 1, 6, 4 },
          0.5f, 0.5f, 0.7f, 0.55f, 0, 0.45f, true, "Hollow Glass Wash", "Tinkling Treasure", "Frozen Throne Pad", 2, 0 },
        { "Alchemist's Cellar", "Bubbling cauldrons, glowing jars and the smell of strange herbs.", { 2, 7 }, 76, { 9, 14, 8 },
          0.25f, 0.5f, 0.5f, 0.5f, 3, 0.35f, false, "Echo Drop 90", "Marimba Cascade", "16-bit Warm Pad", 12, 3 },
        { "Cathedral of Shadows", "A vast black nave where a choir of spirits still sings.", { 1, 20 }, 60, { 16, 10, 1 },
          0.5f, 0.4f, 0.75f, 0.4f, 1, 0.4f, true, "Glass Choir", "Celesta of Stars", "Cathedral of Night", 9, 4 },
    };
    return s;
}

float levelGain (float peak)
{
    if (peak <= 0.0f) return 1.0f;
    const float peakDb = juce::Decibels::gainToDecibels (peak);
    const float outDb = juce::jmin (-1.0f, -1.0f + 0.5f * (peakDb + 13.0f));
    return juce::jlimit (0.25f, 12.0f, juce::Decibels::decibelsToGain (outDb - peakDb));
}

// ============================================================================ core
Core::Core() {}

ComposeParams Core::composeParams() const
{
    ComposeParams p;
    p.key = s.key;
    p.scaleIndex = s.scale;
    p.bpm = s.bpm;
    p.progression = Theory::parseProgression (s.progression);
    p.pause = s.pause;
    p.wash = s.wash;
    p.noteLength = s.noteLength;
    p.arps = s.arps;
    p.arpStyle = s.arpStyle;
    p.echo = s.echo;
    p.sevenths = s.sevenths;
    p.chordBars = s.chordBars;
    p.seed = s.seed;
    return p;
}

void Core::commit()
{
    atmosKey = {};
    if (index + 1 < (int) history.size()) history.resize ((size_t) index + 1);
    history.push_back ({ clip, s });
    if (history.size() > 100) history.erase (history.begin());
    index = (int) history.size() - 1;
}

void Core::init (juce::int64 seed)
{
    rng.setSeed (seed);
    s.seed = seed & 0x7fffffff;
    setScene (0);
}

void Core::compose (bool newName)
{
    const auto name = clip.name;
    clip = dungeon::compose (composeParams());
    if (newName || name.isEmpty() || name == "Untitled Glade") clip.name = dungeonName (rng);
    else clip.name = name;
    commit();
}

void Core::newIdea()
{
    s.seed = rng.nextInt64() & 0x7fffffff;
    compose (true);
}

void Core::reshape() { compose (false); }

void Core::setScene (int index)
{
    const auto& all = scenes();
    s.scene = juce::jlimit (0, (int) all.size() - 1, index);
    const auto& sc = all[(size_t) s.scene];
    s.scale = sc.scales[(size_t) rng.nextInt ((int) sc.scales.size())];
    static const int keys[] = { 9, 2, 4, 7, 0, 5, 11, 3, 10 };   // A D E G C F B Eb Bb
    s.key = keys[rng.nextInt (6)];
    s.bpm = sc.bpm;
    const auto& pr = progressions()[(size_t) sc.progressions[(size_t) rng.nextInt ((int) sc.progressions.size())]];
    s.progression = pr.text;
    s.pause = pr.pause ? juce::jmax (0.5f, sc.pause) : sc.pause;
    s.wash = sc.wash; s.noteLength = sc.noteLength; s.arps = sc.arps; s.arpStyle = sc.arpStyle; s.echo = sc.echo;
    s.sevenths = sc.sevenths;
    s.chordBars = 1;
    s.washPreset = sc.washPreset; s.arpPreset = sc.arpPreset; s.padPreset = sc.padPreset;
    s.atmosphere = sc.atmosphere;
    s.space = sc.space;
    s.seed = rng.nextInt64() & 0x7fffffff;
    compose (true);
}

void Core::dice()
{
    const auto& all = scenes();
    const int scene = rng.nextInt ((int) all.size());
    const auto saveSynth = s.synth;
    setScene (scene);   // commits; adjust and commit once more below (one undo step back is the scene)
    index = juce::jmax (0, index - 1);
    history.resize ((size_t) index + 1);
    s.synth = saveSynth;
    s.key = rng.nextInt (12);
    const auto& pr = progressions()[(size_t) rng.nextInt ((int) progressions().size())];
    s.progression = pr.text;
    s.pause = pr.pause ? 0.5f : (rng.nextFloat() < 0.4f ? 0.25f : 0.0f);
    s.wash = 0.3f + rng.nextFloat() * 0.5f;
    s.noteLength = 0.3f + rng.nextFloat() * 0.6f;
    s.arps = 0.2f + rng.nextFloat() * 0.7f;
    s.arpStyle = rng.nextInt (6);
    s.echo = 0.2f + rng.nextFloat() * 0.45f;
    s.sevenths = rng.nextBool();
    s.bpm = 58 + rng.nextInt (28);
    // new sounds from Magic Dungeon's own groups
    auto pick = [this] (std::initializer_list<const char*> cats)
    {
        juce::StringArray names;
        for (auto& p : presets()) for (auto c : cats) if (p.category == c) names.add (p.name);
        return names.isEmpty() ? juce::String() : names[rng.nextInt (names.size())];
    };
    if (rng.nextFloat() < 0.7f) s.washPreset = pick ({ "Washes & Echoes", "Cascade Arps", "Retro 90s Synth", "Magic & Sparkle" });
    if (rng.nextFloat() < 0.7f) s.arpPreset = pick ({ "Cascade Arps", "Magic & Sparkle" });
    if (rng.nextFloat() < 0.7f) s.padPreset = pick ({ "Dungeon Pads", "Choirs & Spirits", "Dark & Eerie" });
    s.atmosphere = rng.nextInt (Atmosphere::names().size());
    s.seed = rng.nextInt64() & 0x7fffffff;
    compose (true);
}

bool Core::importMidi (const juce::MidiFile& mfIn, const juce::String& name, juce::String& error)
{
    auto mf = mfIn;
    const double ppq = mf.getTimeFormat() > 0 ? mf.getTimeFormat() : 960.0;
    double bpm = 0, maxEnd = 0;
    std::vector<std::vector<Note>> tracks;
    for (int t = 0; t < mf.getNumTracks(); ++t)
    {
        auto seq = *mf.getTrack (t);
        seq.updateMatchedPairs();
        std::vector<Note> notes;
        for (int i = 0; i < seq.getNumEvents(); ++i)
        {
            auto* e = seq.getEventPointer (i);
            const auto& m = e->message;
            if (m.isTempoMetaEvent() && bpm <= 0) bpm = 60.0 / juce::jmax (1.0e-6, m.getTempoSecondsPerQuarterNote());
            if (m.isNoteOn())
            {
                Note n;
                n.pitch = m.getNoteNumber();
                n.velocity = m.getFloatVelocity();
                n.start = m.getTimeStamp() / ppq;
                const double off = e->noteOffObject != nullptr ? e->noteOffObject->message.getTimeStamp() / ppq : n.start + 0.25;
                n.length = juce::jmax (1.0 / 64.0, off - n.start);
                maxEnd = juce::jmax (maxEnd, n.end());
                notes.push_back (n);
            }
        }
        if (! notes.empty()) tracks.push_back (notes);
    }
    if (tracks.empty()) { error = name + " has no notes"; return false; }
    Clip c = clip;
    c.name = name;
    c.notes.clear(); c.counter.clear(); c.bass.clear();
    if (tracks.size() >= 2 && tracks.size() <= 3)   // Magic Dungeon's own files: wash, arps, pad
    {
        c.notes = tracks[0];
        c.counter = tracks[1];
        if (tracks.size() == 3) c.bass = tracks[2];
    }
    else for (auto& t : tracks) c.notes.insert (c.notes.end(), t.begin(), t.end());
    if (bpm > 0) c.bpm = juce::jlimit (30.0, 240.0, bpm);
    c.sig = { 4, 4 };
    c.lengthBeats = juce::jlimit (4.0, 4.0 * 128.0, std::ceil (maxEnd / 4.0 - 1.0e-6) * 4.0);
    c.sortNotes();
    clip = c;
    s.bpm = c.bpm;
    commit();
    return true;
}

void Core::rename (const juce::String& n)
{
    clip.name = n.trim();
    if (clip.name.isEmpty()) clip.name = dungeonName (rng);
    commit();
}

bool Core::undo()
{
    if (index <= 0) return false;
    --index;
    clip = history[(size_t) index].clip;
    s = history[(size_t) index].s;
    atmosKey = {};
    return true;
}

bool Core::redo()
{
    if (index + 1 >= (int) history.size()) return false;
    ++index;
    clip = history[(size_t) index].clip;
    s = history[(size_t) index].s;
    atmosKey = {};
    return true;
}

// ============================================================================ rendering
double Core::loopSeconds() const { return clip.lengthBeats * 60.0 / juce::jmax (1.0, clip.bpm); }

Clip Core::washClip() const { Clip c = clip; c.bass.clear(); c.counter.clear(); return c; }
Clip Core::arpsClip() const { Clip c = clip; c.notes = clip.counter; c.bass.clear(); c.counter.clear(); c.name = clip.name + " Arps"; return c; }
Clip Core::padClip() const { Clip c = clip; c.notes = clip.bass; c.bass.clear(); c.counter.clear(); c.name = clip.name + " Pad"; return c; }

juce::AudioBuffer<float> Core::renderPart (const Clip& part, const SynthParams& sp, double tail) const
{
    switch (s.synth)
    {
        case 1:  return GrainSynth::renderDry (part, sp, sampleRate, tail);
        case 2:  return AnalogSynth::renderDry (part, sp, sampleRate, tail);
        case 3:  return AdditiveSynth::renderDry (part, sp, sampleRate, tail);
        case 4:  return FmSynth::renderDry (part, sp, sampleRate, tail);
        case 5:  return WavetableSynth::renderDry (part, sp, sampleRate, tail);
        case 6:  return PhaseDistSynth::renderDry (part, sp, sampleRate, tail);
        default: return OfflineRenderer::renderDry (part, sp, sampleRate, tail);
    }
}

const juce::AudioBuffer<float>& Core::atmosphere()
{
    const auto key = juce::String (s.atmosphere) + ":" + juce::String (loopSeconds(), 4) + ":" + juce::String (s.seed) + ":" + juce::String (sampleRate);
    if (key != atmosKey)
    {
        atmosKey = key;
        atmosCache = Atmosphere::render (s.atmosphere, loopSeconds(), sampleRate, s.seed);
    }
    return atmosCache;
}

juce::AudioBuffer<float> Core::renderSlice (const Clip& part, double atmosFrom, double tail)
{
    const double secs = part.lengthBeats * 60.0 / juce::jmax (1.0, part.bpm);
    const int len = (int) ((secs + tail) * sampleRate);
    std::vector<juce::AudioBuffer<float>> parts;
    std::vector<float> gains;
    auto add = [&] (const std::vector<Note>& notes, const juce::String& preset, float gainDb)
    {
        if (notes.empty()) return;
        Clip c = part;
        c.notes = notes; c.bass.clear(); c.counter.clear();
        parts.push_back (renderPart (c, presetParams (preset, userPresets), tail));
        gains.push_back (gainDb);
    };
    if (s.washOn) add (part.notes, s.washPreset, 0.0f);
    if (s.arpsOn) add (part.counter, s.arpPreset, -3.0f);
    if (s.padOn) add (part.bass, s.padPreset, -6.0f);
    // the atmosphere slice (it loops), through the same FX
    if (s.atmosphere > 0 && s.atmosLevel > 0.001f)
    {
        const auto& at = atmosphere();
        const int alen = at.getNumSamples();
        juce::AudioBuffer<float> a (2, juce::jmax (1, (int) (secs * sampleRate)));
        const int from = (int) (atmosFrom * sampleRate);
        for (int ch = 0; ch < 2; ++ch)
            for (int i = 0; i < a.getNumSamples(); ++i)
                a.setSample (ch, i, alen > 0 ? at.getSample (ch, (from + i) % alen) : 0.0f);
        parts.push_back (a);
        gains.push_back (juce::Decibels::gainToDecibels (s.atmosLevel * 2.5f));
    }
    if (parts.empty()) { juce::AudioBuffer<float> silent (2, juce::jmax (1, len)); silent.clear(); return silent; }
    for (auto& p : parts)
        if (p.getNumSamples() != len) p.setSize (2, len, true, true);
    return OfflineRenderer::mixAndMaster (parts, gains, spaceFx (s.space), part.bpm, sampleRate, s.fxOn);
}

juce::AudioBuffer<float> Core::renderLoop()
{
    const double tail = 8.0;
    auto mix = renderSlice (clip, 0.0, tail);
    const int len = (int) (loopSeconds() * sampleRate);
    juce::AudioBuffer<float> out (2, len);
    out.clear();
    for (int ch = 0; ch < 2; ++ch)
    {
        const auto* m = mix.getReadPointer (juce::jmin (ch, mix.getNumChannels() - 1));
        auto* o = out.getWritePointer (ch);
        for (int i = 0; i < mix.getNumSamples(); ++i) o[i % len] += m[i];   // the tail wraps round into the start
    }
    out.applyGain (levelGain (out.getMagnitude (0, len)));
    // a safety soft clip for the folded peaks
    for (int ch = 0; ch < 2; ++ch)
    {
        auto* o = out.getWritePointer (ch);
        for (int i = 0; i < len; ++i) if (std::abs (o[i]) > 0.89f) o[i] = std::tanh (o[i] / 0.89f) * 0.89f;
    }
    return out;
}

// ============================================================================ files
juce::String Core::baseName() const { return ClipIO::safeFileName (ClipIO::exportBaseName (clip)); }

juce::Array<juce::File> Core::writeMidi (const juce::File& dir) const
{
    return writeMidiTo (dir.getChildFile (baseName() + ".mid"));
}

juce::Array<juce::File> Core::writeMidiTo (const juce::File& allFile) const
{
    juce::Array<juce::File> files;
    const auto dir = allFile.getParentDirectory();
    const auto base = allFile.getFileNameWithoutExtension();
    std::vector<Clip> tracks;
    auto w = washClip(); w.name = clip.name + " Wash";
    for (auto* c : { &w })
        if (! c->notes.empty()) tracks.push_back (*c);
    if (! clip.counter.empty()) tracks.push_back (arpsClip());
    if (! clip.bass.empty()) tracks.push_back (padClip());
    if (tracks.empty()) return files;
    if (ClipIO::writeMidiTracks (tracks, allFile)) files.add (allFile);
    for (auto& t : tracks)
    {
        const auto part = t.name.fromLastOccurrenceOf (" ", false, false);
        auto f = dir.getChildFile (base + " " + part + ".mid");
        if (ClipIO::writeMidi (t, f)) files.add (f);
    }
    return files;
}

bool Core::writeAudio (const juce::File& file)
{
    OfflineRenderer::Progress::reset();
    auto loop = renderLoop();
    return OfflineRenderer::writeAudioFile (loop, sampleRate, file);
}

bool Core::writeAtmosphere (const juce::File& file)
{
    if (s.atmosphere <= 0) return false;
    auto a = atmosphere();
    a.applyGain (levelGain (a.getMagnitude (0, a.getNumSamples())));
    return OfflineRenderer::writeAudioFile (a, sampleRate, file);
}

juce::String Core::saveState() const
{
    auto v = clip.toValueTree();
    v.setProperty ("md_scene", s.scene, nullptr);
    v.setProperty ("md_key", s.key, nullptr);
    v.setProperty ("md_scale", s.scale, nullptr);
    v.setProperty ("md_bpm", s.bpm, nullptr);
    v.setProperty ("md_prog", s.progression, nullptr);
    v.setProperty ("md_pause", s.pause, nullptr);
    v.setProperty ("md_wash", s.wash, nullptr);
    v.setProperty ("md_noteLength", s.noteLength, nullptr);
    v.setProperty ("md_arps", s.arps, nullptr);
    v.setProperty ("md_arpStyle", s.arpStyle, nullptr);
    v.setProperty ("md_echo", s.echo, nullptr);
    v.setProperty ("md_sevenths", s.sevenths, nullptr);
    v.setProperty ("md_chordBars", s.chordBars, nullptr);
    v.setProperty ("md_washOn", s.washOn, nullptr);
    v.setProperty ("md_arpsOn", s.arpsOn, nullptr);
    v.setProperty ("md_padOn", s.padOn, nullptr);
    v.setProperty ("md_synth", s.synth, nullptr);
    v.setProperty ("md_washPreset", s.washPreset, nullptr);
    v.setProperty ("md_arpPreset", s.arpPreset, nullptr);
    v.setProperty ("md_padPreset", s.padPreset, nullptr);
    v.setProperty ("md_atmos", s.atmosphere, nullptr);
    v.setProperty ("md_atmosLevel", s.atmosLevel, nullptr);
    v.setProperty ("md_space", s.space, nullptr);
    v.setProperty ("md_fx", s.fxOn, nullptr);
    v.setProperty ("md_loop", s.loop, nullptr);
    v.setProperty ("md_seed", (juce::int64) s.seed, nullptr);
    // user presets the idea uses travel with it
    for (auto* name : { &s.washPreset, &s.arpPreset, &s.padPreset })
        for (auto& p : userPresets)
            if (p.name == *name && ! v.getChildWithProperty ("name", p.name).isValid())
                v.appendChild (SynthPresets::toValueTree (p), nullptr);
    return v.toXmlString();
}

bool Core::loadState (const juce::String& xml)
{
    auto v = juce::ValueTree::fromXml (xml);
    if (! v.isValid()) return false;
    for (auto child : v)
        if (child.hasType ("SYNTHPRESET"))
        {
            auto p = SynthPresets::fromValueTree (child);
            p.category = "User";
            bool have = false;
            for (auto& u : userPresets) if (u.name == p.name) { u = p; have = true; }
            if (! have) userPresets.push_back (p);
        }
    s.scene = juce::jlimit (0, (int) scenes().size() - 1, (int) v.getProperty ("md_scene", s.scene));
    s.key = v.getProperty ("md_key", s.key);
    s.scale = v.getProperty ("md_scale", s.scale);
    s.bpm = v.getProperty ("md_bpm", s.bpm);
    s.progression = v.getProperty ("md_prog", s.progression).toString();
    s.pause = v.getProperty ("md_pause", s.pause);
    s.wash = v.getProperty ("md_wash", s.wash);
    s.noteLength = v.getProperty ("md_noteLength", s.noteLength);
    s.arps = v.getProperty ("md_arps", s.arps);
    s.arpStyle = v.getProperty ("md_arpStyle", s.arpStyle);
    s.echo = v.getProperty ("md_echo", s.echo);
    s.sevenths = v.getProperty ("md_sevenths", s.sevenths);
    s.chordBars = v.getProperty ("md_chordBars", s.chordBars);
    s.washOn = v.getProperty ("md_washOn", s.washOn);
    s.arpsOn = v.getProperty ("md_arpsOn", s.arpsOn);
    s.padOn = v.getProperty ("md_padOn", s.padOn);
    s.synth = juce::jlimit (0, synthNames().size() - 1, (int) v.getProperty ("md_synth", s.synth));
    s.washPreset = v.getProperty ("md_washPreset", s.washPreset).toString();
    s.arpPreset = v.getProperty ("md_arpPreset", s.arpPreset).toString();
    s.padPreset = v.getProperty ("md_padPreset", s.padPreset).toString();
    s.atmosphere = juce::jlimit (0, Atmosphere::names().size() - 1, (int) v.getProperty ("md_atmos", s.atmosphere));
    s.atmosLevel = v.getProperty ("md_atmosLevel", s.atmosLevel);
    s.space = juce::jlimit (0, spaceNames().size() - 1, (int) v.getProperty ("md_space", s.space));
    s.fxOn = v.getProperty ("md_fx", s.fxOn);
    s.loop = v.getProperty ("md_loop", s.loop);
    s.seed = (juce::int64) v.getProperty ("md_seed", (juce::int64) s.seed);
    clip = Clip::fromValueTree (v);
    commit();
    return true;
}

juce::String Core::presetXml (const SynthPreset& p) { return SynthPresets::toValueTree (p).toXmlString(); }

juce::String Core::importPreset (const juce::String& xml)
{
    auto v = juce::ValueTree::fromXml (xml);
    if (! v.isValid() || ! v.hasType ("SYNTHPRESET")) return {};
    auto p = SynthPresets::fromValueTree (v);
    p.category = "User";
    for (auto& u : userPresets) if (u.name == p.name) { u = p; return p.name; }
    userPresets.push_back (p);
    return p.name;
}

juce::String Core::exportPresetXml (const juce::String& name) const
{
    for (auto& p : userPresets) if (p.name == name) return presetXml (p);
    for (auto& p : presets()) if (p.name == name) return presetXml (p);
    return {};
}
} // namespace arp::dungeon
