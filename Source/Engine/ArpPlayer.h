#pragma once
#include "Clip.h"
#include <atomic>
#include <memory>
#include <bitset>

namespace arp
{
struct RecEvent
{
    int pitch = 60;
    float velocity = 0;   // 0 => note-off
    double beat = 0;      // beats since recording started
};

/** Lock-free single-producer (audio) / single-consumer (message) recording FIFO. */
class RecordFifo
{
public:
    RecordFifo() : fifo (4096) { events.resize (4096); }
    void push (const RecEvent& e)
    {
        int s1, n1, s2, n2;
        fifo.prepareToWrite (1, s1, n1, s2, n2);
        if (n1 > 0) events[(size_t) s1] = e;
        else if (n2 > 0) events[(size_t) s2] = e;
        fifo.finishedWrite (n1 + n2);
    }
    template <typename Fn> void drain (Fn&& fn)
    {
        int s1, n1, s2, n2;
        fifo.prepareToRead (fifo.getNumReady(), s1, n1, s2, n2);
        for (int i = 0; i < n1; ++i) fn (events[(size_t) (s1 + i)]);
        for (int i = 0; i < n2; ++i) fn (events[(size_t) (s2 + i)]);
        fifo.finishedRead (n1 + n2);
    }
private:
    juce::AbstractFifo fifo;
    std::vector<RecEvent> events;
};

/** Real-time clip player: loop / single playback, chord-play mode (held keys expand every
    sequencer note into a chord), MIDI thru, and capture of everything heard for recording. */
class ArpPlayer
{
public:
    struct Settings
    {
        bool transportPlaying = false;  // Play button or host transport
        bool loop = true;
        bool chordMode = false;
        int chordType = 1;              // index into Theory::chordTypes(); used when one key is held
        double speed = 1.0;
        bool recording = false;
        int outChannel = 1;
    };

    void prepare (double sampleRate);
    void setClip (std::shared_ptr<const Clip> c) { std::atomic_store (&clip, std::move (c)); }
    std::shared_ptr<const Clip> getClip() const { return std::atomic_load (&clip); }

    /** Consumes `midi` (live input) and replaces it with the output stream. */
    void process (juce::MidiBuffer& midi, int numSamples, double bpm, const Settings&);
    void allNotesOff (juce::MidiBuffer& out, int sampleOffset);

    void resetPosition() { resetRequested.store (true); }
    double getPlayheadBeat() const { return playhead.load(); }
    bool isSounding() const { return running.load(); }
    bool consumeSinglePassFinished() { return singleFinished.exchange (false); }
    std::array<bool, 128> getActiveOut() const;
    int getHeldCount() const { return heldCount.load(); }

    RecordFifo recordFifo;

private:
    struct Active { int pitch; double samplesLeft; };

    std::shared_ptr<const Clip> clip;
    double sr = 44100;
    double clipPos = 0, recBeat = 0;
    bool wasRecording = false, wasPlaying = false, prevKeysDown = false, singleDone = false;
    std::array<int, 128> held {};      // velocity (0 = up)
    std::vector<Active> active;
    juce::MidiBuffer outBuf;
    std::atomic<double> playhead { 0 };
    std::atomic<bool> running { false }, resetRequested { false }, singleFinished { false };
    std::atomic<int> heldCount { 0 };
    std::array<std::atomic<bool>, 128> activeFlags {};

    void noteOn (juce::MidiBuffer& out, int pitch, float vel, double lenSamples, int offset, const Settings&, double beatAtOffset);
    void advance (juce::MidiBuffer& out, int s0, int s1, double beatsPerSample, const Settings&);
    void emitDueOffs (juce::MidiBuffer& out, int s0, int s1, const Settings&, double beatsPerSample);
    std::vector<int> currentShape (const Settings&, int& transpose) const;
};
} // namespace arp
