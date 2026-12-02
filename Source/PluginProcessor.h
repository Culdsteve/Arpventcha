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
    void rollDice();
    void setGenMode (arp::GenMode m) { genMode = m; }
    arp::GenMode getGenMode() const { return genMode; }
    void setGenStyle (int s) { genStyle = s; }
    int getGenStyle() const { return genStyle; }
    juce::int64 getSeed() const { return seed; }

    // locks: keys like "key", "scale", "density", ... ; true = protected from dice
    bool isLocked (const juce::String& k) const { return locks.count (k) > 0 && locks.at (k); }
    void setLocked (const juce::String& k, bool v) { locks[k] = v; }

    // ---- transport
    std::atomic<bool> playing { false }, recording { false };
    void setPlaying (bool);
    /** Stop pauses; pressing it again while stopped returns to the beginning. */
    void stopPressed();
    void seek (double beat);
    void setRecording (bool);
    void panic() { panicRequested.store (true); }
    double getPlayheadBeat() const { return player.getPlayheadBeat(); }
    /** Audition a note on the instrument without going through the arp (piano-roll keys). */
    void previewNote (int pitch, bool on);
    bool recLoop = false, recOverdub = false;
    /** Notes captured so far in the current take, positioned as they will be committed. */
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

    // ---- export
    bool exportMidi (const juce::File&);
    bool exportAudio (const juce::File&, int passes, double tailSeconds);

    // ---- pattern section
    std::vector<arp::Clip> library;
    std::vector<ChainEntry> chain;
    void saveClipToLibrary();
    void buildChainIntoSequencer();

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
    void unloadHostedPlugin();
    juce::AudioPluginInstance* getHostedPlugin() const { return hosted.get(); }
    juce::File knownPluginsFile() const { return arp::ClipIO::userDir().getChildFile ("KnownPlugins.xml"); }
    void saveKnownPlugins();

    // ---- UI state persisted with the session
    juce::String themeName { "Elven Dusk" };
    float uiScale = 1.0f;

    arp::SynthParams synthParamsSnapshot() const;
    arp::FxParams fxParamsSnapshot() const;

private:
    void timerCallback() override;
    void parameterChanged (const juce::String&, float) override;
    void pushClipToAudio();
    juce::ValueTree extraState() const;
    void restoreExtraState (const juce::ValueTree&);

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    arp::Clip clip;
    std::vector<arp::Clip> history;
    int historyIndex = -1;
    std::vector<std::shared_ptr<const arp::Clip>> retired;   // keeps audio-side clips alive

    arp::GenMode genMode = arp::GenMode::Arp;
    int genStyle = 0;
    juce::int64 seed = 1;
    std::map<juce::String, bool> locks;
    juce::Random rng;

    arp::ArpPlayer player;
    arp::HybridSynth synth;
    arp::FxChain fxChain;
    std::atomic<bool> panicRequested { false };
    std::atomic<float> outLevel { 0 };
    juce::MidiBuffer hostedMidi;

    std::vector<std::pair<std::atomic<float>*, float arp::SynthParams::*>> synthRaw;
    std::vector<std::pair<std::atomic<float>*, float arp::FxParams::*>> fxRaw;

    // recording
    std::vector<arp::RecEvent> recEvents;
    bool wasRecordingUi = false;
    double recStartPos = 0;
    std::vector<arp::Note> recPreview;
    int recPreviewVersion = 0;
    struct TakeNote { arp::Note note; double onBeat; };
    std::vector<TakeNote> takeNotes (double nowBeat) const;
    void finishRecording();
    arp::ArpPlayer::Settings playerSettings (bool transport) const;
    juce::MidiMessageCollector previewCollector;
    juce::MidiBuffer previewMidi;

    std::unique_ptr<juce::AudioPluginInstance> hosted;
    juce::CriticalSection hostedLock;
    juce::MemoryBlock pendingHostedState;
    juce::String pendingHostedDescXml;

    std::atomic<bool> regenPending { false };
    std::atomic<juce::uint32> lastKnobChange { 0 };
    bool renderHosted (juce::AudioBuffer<float>& out, int passes, double tailSeconds);
    juce::AudioBuffer<float> hostBuffer;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ArpventchaProcessor)
};
