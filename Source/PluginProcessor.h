#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include "Engine/Generator.h"
#include "Engine/Transforms.h"
#include "Engine/ArpPlayer.h"
#include "Engine/HybridSynth.h"
#include "Engine/SynthPresets.h"
#include "Engine/FxChain.h"
#include "Engine/OfflineRenderer.h"

namespace IDs
{
    inline const juce::String density   = "g_density";
    inline const juce::String range     = "g_range";
    inline const juce::String speed     = "g_speed";
    inline const juce::String length    = "g_length";
    inline const juce::String rest      = "g_rest";
    inline const juce::String loopEnd   = "g_loopEnd";
    inline const juce::String sound     = "p_sound";
    inline const juce::String fx        = "p_fx";
    inline const juce::String loop      = "p_loop";
    inline const juce::String chord     = "p_chord";
    inline const juce::String chordType = "p_chordType";
    inline const juce::String hostSync  = "p_hostSync";
    inline const juce::String strumType = "p_strumType";
    inline const juce::String strum     = "p_strum";
    inline const juce::String strumVary = "p_strumVary";
    inline const juce::String octave    = "p_octave";
    inline const juce::String restart   = "p_restart";
}

struct ChainEntry { int clipIndex = 0; int repeats = 1; };

class ArpventchaProcessor : public juce::AudioProcessor,
                            public juce::ChangeBroadcaster,
                            private juce::Timer,
                            private juce::AudioProcessorValueTreeState::Listener
{
public:
    ArpventchaProcessor();
    ~ArpventchaProcessor() override;

    // ---- AudioProcessor
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Arpventcha"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return true; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 8.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "Default"; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::AudioProcessorValueTreeState apvts;
    juce::MidiKeyboardState keyboardState;

    // ---- clip & history (message thread)
    const arp::Clip& getClip() const { return clip; }
    void commitClip (arp::Clip c, bool pushUndo = true);
    void updateClipNoUndo (arp::Clip c);     // live edits while dragging
    void beginEditGesture();                 // snapshot for undo before a drag
    bool canUndo() const { return historyIndex > 0; }
    bool canRedo() const { return historyIndex < (int) history.size() - 1; }
    void undo();
    void redo();

    // ---- generator
    arp::GenParams genParams() const;
    void generateNew (bool newSeed = true);
    void regenerateFromKnobs();
    void makeVariation();
    /** Inversion button: bar 1's figure on every other bar's chord in random inversions (or just the
        selected bar). Returns the inversion per bar (-1 = unchanged), empty when bar 1 has no notes. */
    std::vector<int> makeInversions();
    void rollDice();
    /** Theme and Song turn Bass and Counter on when you switch to them. */
    void setGenMode (arp::GenMode m);
    arp::GenMode getGenMode() const { return genMode; }
    void setGenStyle (int s) { genStyle = s; }
    /** Theme mode: choose a mood. Its scale, tempo and progression are applied (each unless locked),
        then a new theme is generated. */
    void pickMood (int mood);
    /** The scale / tempo / progression a mood suggests, written into `c` where not locked. */
    void applyMoodContext (arp::Clip& c, int mood, juce::Random& r) const;
    int getGenStyle() const { return genStyle; }
    juce::int64 getSeed() const { return seed; }
    void setGenSection (int s) { genSection = juce::jlimit (0, arp::Generator::sectionNames().size() - 1, s); }
    int getGenSection() const { return genSection; }

    // ---- bass track: while on, every generated clip gets a matching bass (Clip::bass)
    bool isBassOn() const { return bassOn; }
    void setBassOn (bool on);
    /** Rebuilds (or clears, when bass is off) the bass of `c` from its notes and progression. */
    void refreshBass (arp::Clip& c) const;

    // ---- counter melody: while on, every generated clip gets a counter line (Clip::counter)
    bool isCounterOn() const { return counterOn; }
    void setCounterOn (bool on);
    void refreshCounter (arp::Clip& c) const;
    /** Rebuilds bass and counter (each only where it is on and where the arrangement lets it play). */
    void refreshParts (arp::Clip& c) const { refreshBass (c); refreshCounter (c); }

    // ---- the bass and the counter play on their own built-in instruments (MIDI channels 2 and 3)
    enum Part { bassPart = 0, counterPart = 1 };
    /** Built-in presets offered for the part (bass: bass-like instruments first; counter: melodic ones). */
    static juce::StringArray partPresetNames (int part);
    /** The bass's default: it plays on the melody's instrument (built-in preset or the loaded VST3 / AUv3). */
    static juce::String sameAsMelody() { return "Same as melody"; }
    juce::String getPartPreset (int part) const { return part == bassPart ? bassPresetName : counterPresetName; }
    void setPartPreset (int part, const juce::String& name);

    // ---- bar select: while a bar is selected (0-based; -1 = all), it is the only bar that changes
    int getSelectedBar() const { return selectedBar; }
    void setSelectedBar (int bar);
    /** Runs a note transform on the selected bar only (or on the whole clip), as one undo step. */
    void applyTransform (const std::function<void (arp::Clip&)>& fn);

    // ---- note length (index into Transforms::noteLengthNames(); 0 = Free)
    int getNoteLength() const { return noteLength; }
    void setNoteLength (int index);

    // ---- generator templates: every setting incl. locks, no notes
    bool saveGeneratorTemplate (const juce::File&);
    bool loadGeneratorTemplate (const juce::File&);
    static juce::File generatorTemplateDir() { return arp::ClipIO::userSubDir ("Generator Templates"); }
    static juce::String generatorTemplateExt() { return ".arpgen"; }

    // locks: keys like "key", "scale", "section", "density", "vel", "gate"; true = protected from dice
    bool isLocked (const juce::String& k) const { return locks.count (k) > 0 && locks.at (k); }
    void setLocked (const juce::String& k, bool v) { locks[k] = v; }

    // ---- velocity / gate randomise (selected or all)
    void randomizeVelocities();
    void randomizeGates();

    // ---- transport
    std::atomic<bool> playing { false }, recording { false };
    /** True after Stop (and when the plugin is first loaded): the host's transport no longer starts the
        clip until the host itself stops and starts again, or Play is pressed. So nothing plays by default
        and Stop always stops, even while AUM / the DAW keeps running. */
    std::atomic<bool> hostStopLatch { true };
    /** True while the clip plays because the host's transport runs (Play button lights up too). */
    std::atomic<bool> hostDriving { false };
    void setPlaying (bool);
    /** Stop pauses; pressing it again while stopped returns to the beginning. */
    void stopPressed();
    void seek (double beat);
    void setRecording (bool);
    void panic() { panicRequested.store (true); }
    double getPlayheadBeat() const { return player.getPlayheadBeat(); }
    /** Audition a note on the instrument without going through the arp. */
    void previewNote (int pitch, bool on);
    bool recLoop = false, recOverdub = false;
    /** Notes captured so far in the current take. */
    const std::vector<arp::Note>& getRecordPreview() const { return recPreview; }
    int getRecordPreviewVersion() const { return recPreviewVersion; }
    std::array<bool, 128> getActiveOutNotes() const { return player.getActiveOut(); }
    float getOutputLevel() const { return outLevel.load(); }
    bool snapRecording = true;

    // ---- synth presets & templates
    void applySynthPreset (const arp::SynthPreset&);
    arp::SynthPreset currentSynthAsPreset (const juce::String& name) const;
    juce::String currentPresetName { "Elven Aurora" }, currentPresetCategory { "Fantasy Pad" };
    void applyEqPreset (int index);
    void randomSynthPreset (const juce::String& category = {});

    bool saveInstrumentTemplate (const juce::String& name);
    bool loadInstrumentTemplate (const juce::File&);
    bool saveFxTemplate (const juce::String& name);
    bool loadFxTemplate (const juce::File&);
    static juce::File instrumentTemplateDir() { return arp::ClipIO::userSubDir ("Instrument Templates"); }
    static juce::File fxTemplateDir()         { return arp::ClipIO::userSubDir ("FX Templates"); }
    static juce::File presetDir()             { return arp::ClipIO::userSubDir ("Presets"); }

    // ---- whole-state presets (named after the clip)
    bool savePreset (const juce::File&);
    bool loadPreset (const juce::File&);

    // ---- export ("what you hear": chords, strum, octave, gate baked in)
    int exportKey = -1;       // -1 = original, 0..11 = C..B
    int exportOctave = 0;     // -2..+2
    /** The clip as you hear it (performance settings baked in), transposed for export. */
    arp::Clip bakeClip (const arp::Clip&, int passes = 1) const;
    juce::String exportBaseName() const { return exportBaseName (clip); }   // "D Lydian 90bpm - Name"
    juce::String exportBaseName (const arp::Clip&) const;
    bool exportMidi (const juce::File& f) { return exportClipMidi (clip, f); }
    bool exportAudio (const juce::File& f, int passes, double tail) { return exportClipAudio (clip, f, passes, tail); }
    bool exportClipMidi (const arp::Clip&, const juce::File&);
    bool exportClipAudio (const arp::Clip&, const juce::File&, int passes, double tailSeconds);
    juce::StringArray writeTempMidiForDrag();   // melody (+ "... Bass.mid" when there is a bass)
    /** Render a baked clip (built-in synth or hosted VST3) + FX + mixer. */
    juce::AudioBuffer<float> renderAudio (const arp::Clip& baked, double tailSeconds);

    // ---- batch
    /** Fresh random clip (thread-safe: reads only atomics and `context`). */
    arp::Clip makeRandomClip (const arp::Clip& context, juce::Random&, bool dice) const;
    /** Bakes and writes one clip; returns the base file name used, or empty on failure. */
    juce::String exportItem (const arp::Clip&, const juce::File& folder, bool midi, bool mp3, bool wav);

    // ---- pattern section
    std::vector<arp::Clip> library;
    std::vector<ChainEntry> chain;
    void saveClipToLibrary();
    void addSequencerToChain();
    void buildChainIntoSequencer();
    arp::Clip chainClip() const;            // the chain as one clip (empty if no chain)
    bool playChain();                       // plays the chain without touching the sequencer clip
    void stopChain();
    bool isChainPlaying() const { return chainPlaying; }

    // ---- editing / import
    void clearAll();
    bool importMidi (const juce::File&, juce::String& error);

    // ---- mixer
    void applyMixerPreset (int index);
    int currentMixerPreset = arp::Mixer::defaultPreset();
    float getCompReductionDb() const { return fxChain.getMixer().getCompReductionDb(); }
    float getLimiterReductionDb() const { return fxChain.getMixer().getLimiterReductionDb(); }

    // ---- hosted VST3 instrument
    juce::AudioPluginFormatManager formatManager;
    juce::KnownPluginList knownPlugins;
    bool loadHostedPlugin (const juce::PluginDescription&, juce::String& error);
    /** Loads any instrument, including AUv3 instruments that can only be created asynchronously.
        done (ok, error) is called on the message thread. */
    void loadHostedPluginAsync (const juce::PluginDescription&, std::function<void (bool, const juce::String&)> done,
                                juce::MemoryBlock stateToRestore = {});
    void unloadHostedPlugin();
    juce::AudioPluginInstance* getHostedPlugin() const { return hosted.get(); }
    /** Random Preset: one of the hosted VST3's own programs (a different one), or - when it has none - a random
        .vstpreset from the standard VST3 preset folders / the plugin bundle. Returns the preset's name, or an
        empty string when there is no plugin or nothing to pick. The big dice calls this when the "vstPreset"
        lock is open. */
    juce::String randomHostedPreset();
    /** Name of the preset the last dice roll picked for the hosted VST3 (empty if it didn't pick one). */
    juce::String getDiceHostedPreset() const { return diceHostedPreset; }
    juce::File knownPluginsFile() const { return arp::ClipIO::userDir().getChildFile ("KnownPlugins.xml"); }
    void saveKnownPlugins();

    // ---- UI state persisted with the session
    juce::String themeName { "Elven Dusk" };
    float uiScale = 1.0f;
    /** Mobile layout: page buttons across the top and big touch controls (always on for Android / iOS). */
   #if JUCE_ANDROID || JUCE_IOS || ARPV_MOBILE_DEFAULT
    bool mobileLayout = true;
   #else
    bool mobileLayout = false;
   #endif

    arp::SynthParams synthParamsSnapshot() const;
    arp::FxParams fxParamsSnapshot() const;
    arp::ArpPlayer::Settings playerSettings (bool transport) const;

private:
    arp::Clip clip;
    std::vector<arp::Clip> history;
    int historyIndex = -1;
    std::vector<std::shared_ptr<const arp::Clip>> retired;   // keeps audio-side clips alive
    arp::ArpPlayer player;
    arp::HybridSynth synth;
    arp::HybridSynth bassSynth, counterSynth;
    std::shared_ptr<const arp::SynthParams> bassParams, counterParams;   // atomic_load / atomic_store
    juce::String bassPresetName { "Same as melody" }, counterPresetName { "Solo Cello" };
    std::atomic<bool> bassFollowsMelody { true };
    juce::MidiBuffer mainMidi, bassMidi, counterMidi;
    juce::AudioBuffer<float> partBuffer;
    /** Gain of the bass / counter instrument under the melody. */
    static constexpr float bassGainDb = -2.0f, counterGainDb = -4.0f;
    arp::GenMode genMode = arp::GenMode::Arp;
    int genStyle = 0, genSection = 0;
    juce::int64 seed = 1;
    std::vector<arp::RecEvent> recEvents;
    std::vector<arp::Note> recPreview;
    double recStartPos = 0;
    std::unique_ptr<juce::AudioPluginInstance> hosted;
    juce::CriticalSection hostedLock;
    juce::File lastHostedPresetFile;
    juce::String diceHostedPreset;
    juce::AudioBuffer<float> hostBuffer;
    juce::MidiBuffer hostedMidi;
    bool chainPlaying = false;

    void timerCallback() override;
    void parameterChanged (const juce::String&, float) override;
    void pushClipToAudio();
    arp::Clip postProcess (arp::Clip, juce::int64 seed, int noteLen = -1) const;   // -1 = current note length
    bool bassOn = false, counterOn = false;
    int noteLength = 0;
    int selectedBar = -1;
    arp::Clip confine (arp::Clip) const;   // keeps everything but the selected bar from the current clip
    void replaceCurrent (arp::Clip c);   // change without a new undo step
    void diceContext (arp::Clip&, juce::Random&) const;
    juce::AudioBuffer<float> renderHosted (const arp::Clip& baked, double sr, double tail);
    juce::ValueTree extraState() const;
    void restoreExtraState (const juce::ValueTree&);
    juce::ValueTree hostedState() const;
    void installHosted (std::unique_ptr<juce::AudioPluginInstance>);
    bool lastHostPlaying = true;   // audio thread: rising edge of the host transport re-arms hostStopLatch
    void restoreHosted (const juce::ValueTree&);

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    std::map<juce::String, bool> locks;
    juce::Random rng;

    arp::FxChain fxChain;
    std::atomic<bool> panicRequested { false };
    std::atomic<float> outLevel { 0 };

    std::vector<std::pair<std::atomic<float>*, float arp::SynthParams::*>> synthRaw;
    std::vector<std::pair<std::atomic<float>*, float arp::FxParams::*>> fxRaw;

    // recording
    bool wasRecordingUi = false;
    int recPreviewVersion = 0;
    struct TakeNote { arp::Note note; double onBeat; double strum; };
    std::vector<TakeNote> takeNotes (double nowBeat) const;
    void finishRecording();
    juce::MidiMessageCollector previewCollector;
    juce::MidiBuffer previewMidi;

    std::atomic<bool> regenPending { false };
    std::atomic<juce::uint32> lastKnobChange { 0 };

    JUCE_DECLARE_WEAK_REFERENCEABLE (ArpventchaProcessor)
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ArpventchaProcessor)
};
