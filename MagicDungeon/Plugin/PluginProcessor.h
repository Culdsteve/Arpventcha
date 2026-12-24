// Magic Dungeon plugin: the engine (DungeonCore) behind a VST3 / standalone instrument. Each change renders
// the seamless loop on a background thread; the audio thread plays it (in time with the host's transport, or
// with the Play button when the host is stopped) and sends the loop's notes as MIDI (wash on channel 1,
// arpeggios on 2, pad on 3) for other instruments in the DAW.
#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "DungeonCore.h"

class MagicDungeonProcessor : public juce::AudioProcessor
{
public:
    MagicDungeonProcessor();
    ~MagicDungeonProcessor() override;

    void prepareToPlay (double sampleRate, int blockSize) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Magic Dungeon"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return true; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    // ---- used by the editor (message thread)
    arp::dungeon::Core core;
    /** Call after every change to `core`: re-renders the loop in the background. */
    void changed();
    bool isRendering() const { return rendering.load(); }
    void setPreview (bool on) { preview.store (on); if (! on) previewPos.store (0); }
    bool isPreviewing() const { return preview.load(); }
    bool isSounding() const { return sounding.load(); }
    /** Where the loop is (0..1) while it plays. */
    double loopPosition() const { return position.load(); }
    float outputGain = 1.0f;
    bool sendMidi = true;

    static juce::File userFolder();          // Documents/Magic Dungeon
    void loadUserPresets();
    std::function<void()> onRendered;        // called on the message thread

private:
    struct Rendered
    {
        juce::AudioBuffer<float> audio;
        arp::Clip clip;
        double sampleRate = 44100.0;
    };
    std::shared_ptr<Rendered> current;       // swapped under `lock`
    juce::SpinLock lock;
    juce::ThreadPool pool { 1 };
    std::atomic<int> generation { 0 };
    std::atomic<bool> rendering { false }, preview { false }, sounding { false };
    std::atomic<juce::int64> previewPos { 0 };
    std::atomic<double> position { 0.0 };
    double sr = 44100.0;
    juce::int64 lastPos = -1;
    std::shared_ptr<Rendered> playing;       // audio thread's copy
    std::array<std::array<bool, 128>, 3> held {};
    void allNotesOff (juce::MidiBuffer&, int at);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MagicDungeonProcessor)
};
