#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace arp;

MagicDungeonProcessor::MagicDungeonProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true))
{
    loadUserPresets();
    core.sampleRate = 44100.0;
    core.init (juce::Random::getSystemRandom().nextInt (0x7fffffff));
}

MagicDungeonProcessor::~MagicDungeonProcessor()
{
    pool.removeAllJobs (true, 5000);
}

juce::File MagicDungeonProcessor::userFolder()
{
    auto d = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("Magic Dungeon");
    d.createDirectory();
    return d;
}

void MagicDungeonProcessor::loadUserPresets()
{
    auto dir = userFolder().getChildFile ("Synth Presets");
    dir.createDirectory();
    for (auto& f : dir.findChildFiles (juce::File::findFiles, false, "*.arsynth"))
        core.importPreset (f.loadFileAsString());
}

bool MagicDungeonProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void MagicDungeonProcessor::prepareToPlay (double sampleRate, int)
{
    const bool rateChanged = std::abs (sampleRate - sr) > 1.0 || current == nullptr;
    sr = sampleRate;
    if (rateChanged) changed();
}

void MagicDungeonProcessor::changed()
{
    // the render works on a copy, so the editor can go on changing the core
    auto snapshot = std::make_shared<dungeon::Core> (core);
    snapshot->sampleRate = sr;
    const int gen = ++generation;
    rendering.store (true);
    pool.addJob ([this, snapshot, gen]
    {
        if (gen != generation.load()) return;
        auto r = std::make_shared<Rendered>();
        r->audio = snapshot->renderLoop();
        r->clip = snapshot->clip;
        r->sampleRate = snapshot->sampleRate;
        if (gen != generation.load()) return;
        {
            const juce::SpinLock::ScopedLockType sl (lock);
            current = r;
        }
        rendering.store (false);
        juce::MessageManager::callAsync ([this] { if (onRendered) onRendered(); });
    });
}

void MagicDungeonProcessor::allNotesOff (juce::MidiBuffer& midi, int at)
{
    for (int ch = 0; ch < 3; ++ch)
        for (int n = 0; n < 128; ++n)
            if (held[(size_t) ch][(size_t) n]) { midi.addEvent (juce::MidiMessage::noteOff (ch + 1, n), at); held[(size_t) ch][(size_t) n] = false; }
}

void MagicDungeonProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    midi.clear();
    buffer.clear();
    {
        const juce::SpinLock::ScopedTryLockType sl (lock);
        if (sl.isLocked() && current != playing) { playing = current; lastPos = -1; allNotesOff (midi, 0); }
    }
    bool hostPlaying = false;
    juce::int64 hostPos = 0;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
            if (pos->getIsPlaying())
            {
                hostPlaying = true;
                hostPos = pos->getTimeInSamples().orFallback (0);
            }
    const bool play = hostPlaying || preview.load();
    if (! play || playing == nullptr || playing->audio.getNumSamples() == 0)
    {
        if (lastPos >= 0) allNotesOff (midi, 0);
        lastPos = -1;
        sounding.store (false);
        return;
    }
    sounding.store (true);
    const auto& r = *playing;
    const int len = r.audio.getNumSamples();
    // the loop was rendered at r.sampleRate; play it at the host's rate (nearest sample when they differ)
    const double ratio = r.sampleRate / sr;
    juce::int64 pos = hostPlaying ? hostPos : previewPos.load();
    const double loopSec = len / r.sampleRate;
    for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
    {
        auto* out = buffer.getWritePointer (ch);
        const auto* in = r.audio.getReadPointer (juce::jmin (ch, r.audio.getNumChannels() - 1));
        for (int i = 0; i < n; ++i)
        {
            const double src = (double) (pos + i) * ratio;
            const juce::int64 k = (juce::int64) src;
            const float frac = (float) (src - (double) k);
            const float a = in[k % len], b = in[(k + 1) % len];
            out[i] = (a + frac * (b - a)) * outputGain;
        }
    }
    // MIDI: the notes whose start / end fall inside this block (in beats, wrapping at the loop end)
    if (sendMidi)
    {
        if (lastPos >= 0 && pos != lastPos) allNotesOff (midi, 0);   // a jump
        const double bps = r.clip.bpm / 60.0, loopBeats = r.clip.lengthBeats;
        const double b0 = std::fmod ((double) pos / sr * bps, loopBeats), b1 = b0 + (double) n / sr * bps;
        auto emit = [&] (const std::vector<Note>& notes, int ch)
        {
            for (auto& note : notes)
                for (double wrap : { 0.0, loopBeats })
                {
                    const double on = note.start + wrap, off = note.end() + wrap;
                    if (on >= b0 && on < b1)
                    {
                        midi.addEvent (juce::MidiMessage::noteOn (ch + 1, note.pitch, note.velocity), juce::jlimit (0, n - 1, (int) ((on - b0) / bps * sr)));
                        held[(size_t) ch][(size_t) note.pitch] = true;
                    }
                    if (off >= b0 && off < b1)
                    {
                        midi.addEvent (juce::MidiMessage::noteOff (ch + 1, note.pitch), juce::jlimit (0, n - 1, (int) ((off - b0) / bps * sr)));
                        held[(size_t) ch][(size_t) note.pitch] = false;
                    }
                }
        };
        if (core.s.washOn) emit (r.clip.notes, 0);
        if (core.s.arpsOn) emit (r.clip.counter, 1);
        if (core.s.padOn) emit (r.clip.bass, 2);
    }
    lastPos = pos + n;
    if (! hostPlaying) previewPos.store (pos + n);
    position.store (std::fmod ((double) (pos + n) / sr, loopSec) / loopSec);
}

void MagicDungeonProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto xml = core.saveState();
    juce::ValueTree v ("MAGICDUNGEON");
    v.setProperty ("state", xml, nullptr);
    v.setProperty ("gain", outputGain, nullptr);
    v.setProperty ("midiOut", sendMidi, nullptr);
    juce::MemoryOutputStream os (dest, false);
    v.writeToStream (os);
}

void MagicDungeonProcessor::setStateInformation (const void* data, int size)
{
    auto v = juce::ValueTree::readFromData (data, (size_t) size);
    if (! v.isValid()) return;
    outputGain = v.getProperty ("gain", 1.0f);
    sendMidi = v.getProperty ("midiOut", true);
    if (core.loadState (v.getProperty ("state").toString())) changed();
    juce::MessageManager::callAsync ([this] { if (onRendered) onRendered(); });
}

juce::AudioProcessorEditor* MagicDungeonProcessor::createEditor() { return new MagicDungeonEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new MagicDungeonProcessor(); }
