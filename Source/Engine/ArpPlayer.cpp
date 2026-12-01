#include "ArpPlayer.h"

namespace arp
{
void ArpPlayer::prepare (double sampleRate)
{
    sr = sampleRate;
    active.clear();
    active.reserve (512);
    outBuf.ensureSize (8192);
    held.fill (0);
    clipPos = 0;
}

std::array<bool, 128> ArpPlayer::getActiveOut() const
{
    std::array<bool, 128> a {};
    for (size_t i = 0; i < 128; ++i) a[i] = activeFlags[i].load (std::memory_order_relaxed);
    return a;
}

void ArpPlayer::allNotesOff (juce::MidiBuffer& out, int offset)
{
    for (auto& a : active)
    {
        out.addEvent (juce::MidiMessage::noteOff (1, a.pitch), offset);
        activeFlags[(size_t) a.pitch].store (false);
    }
    active.clear();
    for (auto& f : activeFlags) f.store (false);
    for (int ch = 1; ch <= 16; ++ch)
    {
        out.addEvent (juce::MidiMessage::allNotesOff (ch), offset);
        out.addEvent (juce::MidiMessage::allSoundOff (ch), offset);
    }
    held.fill (0);
    heldCount.store (0);
}

std::vector<int> ArpPlayer::currentShape (const Settings& s, int& transpose) const
{
    std::vector<int> keys;
    for (int i = 0; i < 128; ++i) if (held[(size_t) i] > 0) keys.push_back (i);
    auto c = std::atomic_load (&clip);
    const int root = c ? c->rootMidi() : 60;
    if (keys.empty()) { transpose = 0; return { 0 }; }
    transpose = keys.front() - root;
    if (keys.size() == 1)
    {
        const auto& types = Theory::chordTypes();
        return types[(size_t) juce::jlimit (0, (int) types.size() - 1, s.chordType)].intervals;
    }
    std::vector<int> shape;
    for (auto k : keys) shape.push_back (k - keys.front());
    return shape;
}

void ArpPlayer::noteOn (juce::MidiBuffer& out, int pitch, float vel, double lenSamples, int offset, const Settings& s, double beatAtOffset)
{
    if (pitch < 0 || pitch > 127) return;
    for (auto it = active.begin(); it != active.end(); ++it)
        if (it->pitch == pitch)
        {
            out.addEvent (juce::MidiMessage::noteOff (s.outChannel, pitch), offset);
            if (s.recording) recordFifo.push ({ pitch, 0.0f, beatAtOffset });
            active.erase (it);
            break;
        }
    out.addEvent (juce::MidiMessage::noteOn (s.outChannel, pitch, juce::jlimit (0.01f, 1.0f, vel)), offset);
    if (s.recording) recordFifo.push ({ pitch, vel, beatAtOffset });
    active.push_back ({ pitch, juce::jmax (1.0, lenSamples) + offset });
    activeFlags[(size_t) pitch].store (true, std::memory_order_relaxed);
}

void ArpPlayer::emitDueOffs (juce::MidiBuffer& out, int s0, int s1, const Settings& s, double beatsPerSample)
{
    // samplesLeft is measured from the start of the current block.
    for (auto it = active.begin(); it != active.end();)
    {
        if (it->samplesLeft < (double) s1)
        {
            const int off = juce::jlimit (s0, s1 - 1, (int) it->samplesLeft);
            out.addEvent (juce::MidiMessage::noteOff (s.outChannel, it->pitch), off);
            if (s.recording) recordFifo.push ({ it->pitch, 0.0f, recBeat + (off - s0) * beatsPerSample });
            activeFlags[(size_t) it->pitch].store (false, std::memory_order_relaxed);
            it = active.erase (it);
        }
        else ++it;
    }
}

void ArpPlayer::advance (juce::MidiBuffer& out, int s0, int s1, double beatsPerSample, const Settings& s)
{
    if (s1 <= s0) return;
    auto c = std::atomic_load (&clip);
    const int seg = s1 - s0;

    emitDueOffs (out, s0, s1, s, beatsPerSample);

    const bool keysDown = heldCount.load() > 0;
    const bool clipRuns = s.chordMode ? keysDown : s.transportPlaying;

    if (c != nullptr && clipRuns && ! singleDone && c->lengthBeats > 0)
    {
        const double rate = beatsPerSample * juce::jlimit (0.0625, 8.0, s.speed); // clip beats per sample
        double p0 = clipPos;
        double remaining = seg * rate;
        int sampleCursor = s0;
        int transpose = 0;
        auto shape = s.chordMode ? currentShape (s, transpose) : std::vector<int> { 0 };

        while (remaining > 1.0e-12)
        {
            const double p1 = juce::jmin (c->lengthBeats, p0 + remaining);
            for (auto& n : c->notes)
            {
                if (n.start >= p0 - 1.0e-9 && n.start < p1 - 1.0e-9)
                {
                    const int off = juce::jlimit (s0, s1 - 1, sampleCursor + (int) ((n.start - p0) / rate));
                    const double lenSamples = n.length / rate;
                    const double beatAt = recBeat + (off - s0) * beatsPerSample;
                    for (auto iv : shape)
                        noteOn (out, n.pitch + transpose + iv, n.velocity, lenSamples, off, s, beatAt);
                }
            }
            const double consumed = p1 - p0;
            remaining -= consumed;
            sampleCursor += (int) std::round (consumed / rate);
            p0 = p1;
            if (p0 >= c->lengthBeats - 1.0e-9)
            {
                if (s.loop) p0 = 0.0;
                else { singleDone = true; singleFinished.store (true); remaining = 0; p0 = c->lengthBeats; }
            }
        }
        clipPos = p0;
        running.store (true);
    }
    else running.store (false);

    playhead.store (clipPos);
    recBeat += seg * beatsPerSample;
}

void ArpPlayer::process (juce::MidiBuffer& midi, int numSamples, double bpm, const Settings& s)
{
    auto& out = outBuf;
    out.clear();
    const double beatsPerSample = (juce::jmax (1.0, bpm) / 60.0) / sr;

    if (resetRequested.exchange (false)) { clipPos = 0; singleDone = false; }

    if (s.recording && ! wasRecording) recBeat = 0;
    wasRecording = s.recording;

    if (! s.chordMode)
    {
        if (s.transportPlaying && ! wasPlaying) { clipPos = 0; singleDone = false; }
        if (! s.transportPlaying && wasPlaying)
        {
            for (auto& a : active)
            {
                out.addEvent (juce::MidiMessage::noteOff (s.outChannel, a.pitch), 0);
                if (s.recording) recordFifo.push ({ a.pitch, 0.0f, recBeat });
                activeFlags[(size_t) a.pitch].store (false);
            }
            active.clear();
        }
    }
    wasPlaying = s.transportPlaying;

    int cursor = 0;
    for (const auto meta : midi)
    {
        const auto m = meta.getMessage();
        const int pos = juce::jlimit (0, juce::jmax (0, numSamples - 1), meta.samplePosition);
        advance (out, cursor, pos, beatsPerSample, s);
        cursor = juce::jmax (cursor, pos);

        if (m.isNoteOn())
        {
            const bool first = heldCount.load() == 0;
            if (held[(size_t) m.getNoteNumber()] == 0) heldCount.store (heldCount.load() + 1);
            held[(size_t) m.getNoteNumber()] = juce::jmax (1, (int) m.getVelocity());
            if (s.chordMode)
            {
                if (first && ! s.transportPlaying) { clipPos = 0; }
                if (first) singleDone = false;
            }
            else
            {
                out.addEvent (m, pos);
                if (s.recording) recordFifo.push ({ m.getNoteNumber(), m.getFloatVelocity(), recBeat });
            }
        }
        else if (m.isNoteOff())
        {
            if (held[(size_t) m.getNoteNumber()] > 0)
            {
                held[(size_t) m.getNoteNumber()] = 0;
                heldCount.store (juce::jmax (0, heldCount.load() - 1));
            }
            if (s.chordMode)
            {
                if (heldCount.load() == 0)
                {
                    // Chords follow the sequencer only while keys are held.
                    for (auto& a : active)
                    {
                        out.addEvent (juce::MidiMessage::noteOff (s.outChannel, a.pitch), pos);
                        if (s.recording) recordFifo.push ({ a.pitch, 0.0f, recBeat });
                        activeFlags[(size_t) a.pitch].store (false);
                    }
                    active.clear();
                }
            }
            else
            {
                out.addEvent (m, pos);
                if (s.recording) recordFifo.push ({ m.getNoteNumber(), 0.0f, recBeat });
            }
        }
        else if (m.isAllNotesOff() || m.isAllSoundOff())
        {
            allNotesOff (out, pos);
        }
        else
        {
            out.addEvent (m, pos); // CC, pitch-bend, etc. pass through
        }
    }
    advance (out, cursor, numSamples, beatsPerSample, s);

    // Re-base pending note-off times to the next block.
    for (auto& a : active) a.samplesLeft -= numSamples;
    midi.swapWith (out);
}
} // namespace arp
