// Magic Dungeon's engine state, shared by the web app (WebAssembly) and the plugin: scenes, settings, undo,
// rendering through the seven synths with FX and atmosphere, seamless loops, MIDI / MP3 / WAV export, MIDI
// import, saved state and preset import / export.
#pragma once
#include "DungeonComposer.h"
#include "DungeonPresets.h"
#include "Engine/FxChain.h"

namespace arp::dungeon
{
struct Scene
{
    const char* name;
    const char* description;
    std::vector<int> scales;          // Theory::scales() indices, one picked
    double bpm;
    std::vector<int> progressions;    // indices into progressions()
    float pause, wash, noteLength, arps;
    int arpStyle;
    float echo;
    bool sevenths;
    const char* washPreset;
    const char* arpPreset;
    const char* padPreset;
    int atmosphere;
    int space;                        // spaceNames()
};

const std::vector<Scene>& scenes();
struct ProgressionDef { const char* text; bool pause; };
const std::vector<ProgressionDef>& progressions();
juce::StringArray synthNames();
juce::StringArray spaceNames();
FxParams spaceFx (int space);

struct Settings
{
    int scene = 0;
    int key = 9, scale = 4;
    double bpm = 70.0;                // the wanted tempo; the clip's tempo is fitted to a ~30 s loop
    juce::String progression { "1, 2, 3, 4, 1, 5" };
    float pause = 0.5f, wash = 0.55f, noteLength = 0.6f, arps = 0.6f, echo = 0.4f;
    int arpStyle = 0;
    bool sevenths = true;
    int chordBars = 1;
    bool washOn = true, arpsOn = true, padOn = true;
    int synth = 0;                    // synthNames()
    juce::String washPreset { "Echoing Drops" }, arpPreset { "Crystal Cascade" }, padPreset { "Glass Lantern Pad" };
    int atmosphere = 1;
    float atmosLevel = 0.5f;
    int space = 0;
    bool fxOn = true, loop = true;
    juce::int64 seed = 1;
};

class Core
{
public:
    Core();

    Settings s;
    Clip clip;                                  // notes = wash, counter = arps, bass = pad
    std::vector<SynthPreset> userPresets;
    double sampleRate = 44100.0;

    // ---- generating (each commits to the undo history)
    void init (juce::int64 seed);
    void compose (bool newName);                // from the settings
    void newIdea();                             // new seed, same settings
    void setScene (int scene);                  // the scene's key, scale, tempo, chords, sounds and atmosphere
    void dice();                                // a random scene, key, chords, sounds and settings
    void reshape();                             // the settings changed: same seed, same name
    bool importMidi (const juce::MidiFile&, const juce::String& name, juce::String& error);
    void rename (const juce::String&);
    bool undo();
    bool redo();
    bool canUndo() const { return index > 0; }
    bool canRedo() const { return index + 1 < (int) history.size(); }

    // ---- rendering
    double loopSeconds() const;
    /** Every part of `part` (a slice of the clip, starting at 0) through its sound + FX + atmosphere slice
        [atmosFrom, +length of the slice), with `tail` seconds of release / reverb after it. */
    juce::AudioBuffer<float> renderSlice (const Clip& part, double atmosFromSeconds, double tail);
    /** The whole loop, its tail folded back into its start: exactly loopSeconds() long and seamless. */
    juce::AudioBuffer<float> renderLoop();
    const juce::AudioBuffer<float>& atmosphere();   // the cached atmosphere loop (empty when none)

    // ---- files
    juce::String baseName() const;
    /** "<base>.mid" (all parts, one track each) and "<base> Wash.mid", "... Arps.mid", "... Pad.mid". */
    juce::Array<juce::File> writeMidi (const juce::File& dir) const;
    /** The same, with the all-parts file at `allParts` and the part files next to it. */
    juce::Array<juce::File> writeMidiTo (const juce::File& allParts) const;
    bool writeAudio (const juce::File& file);   // .mp3 or .wav, the seamless loop
    bool writeAtmosphere (const juce::File& wavFile);
    juce::String saveState() const;
    bool loadState (const juce::String& xml);
    static juce::String presetXml (const SynthPreset&);
    /** Adds a .arsynth preset (XML) to the user presets; returns its name or empty. */
    juce::String importPreset (const juce::String& xml);
    juce::String exportPresetXml (const juce::String& name) const;

    Clip washClip() const;
    Clip arpsClip() const;
    Clip padClip() const;

private:
    struct Snapshot { Clip clip; Settings s; };
    std::vector<Snapshot> history;
    int index = -1;
    juce::Random rng;
    juce::AudioBuffer<float> atmosCache;
    juce::String atmosKey;
    void commit();
    juce::AudioBuffer<float> renderPart (const Clip&, const SynthParams&, double tail) const;
    ComposeParams composeParams() const;
};

/** Auto-level for the loop: half of the way to -1 dB peak from a typical pad (-13 dB), as in Arpventcha. */
float levelGain (float peak);
} // namespace arp::dungeon
