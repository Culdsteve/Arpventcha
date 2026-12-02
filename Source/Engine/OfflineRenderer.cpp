#include "OfflineRenderer.h"
#include "Mp3Writer.h"
#include <juce_audio_formats/juce_audio_formats.h>

namespace arp::OfflineRenderer
{
juce::AudioBuffer<float> render (const Clip& clip, const SynthParams& sp, const FxParams& fp, const RenderOptions& o)
{
    constexpr int block = 512;
    const double sr = o.sampleRate;
    const double clipSeconds = clip.lengthBeats * 60.0 / juce::jmax (1.0, clip.bpm) / juce::jmax (0.0625, o.speed);
    const int total = (int) ((clipSeconds * juce::jmax (1, o.passes) + o.tailSeconds) * sr);

    HybridSynth synth;
    synth.prepare (sr, block);
    synth.setParams (sp);
    FxChain fx;
    fx.prepare (sr, block);
    ArpPlayer player;
    player.prepare (sr);
    player.setClip (std::make_shared<Clip> (clip));

    juce::AudioBuffer<float> out (2, total);
    out.clear();
    juce::AudioBuffer<float> tmp (2, block);
    juce::MidiBuffer midi;

    ArpPlayer::Settings st;
    st.loop = o.passes > 1;
    st.speed = o.speed;
    st.transportPlaying = true;
    st.chordMode = o.chordType >= 0;
    st.chordType = juce::jmax (0, o.chordType);
    st.octave = o.octave;
    st.strumType = o.strumType;
    st.strumMs = o.strumMs;
    st.strumVary = o.strumVary;
    std::vector<int> keys = o.heldKeys;
    if (keys.empty() && st.chordMode) keys.push_back (clip.rootMidi());

    const int playSamples = (int) (clipSeconds * juce::jmax (1, o.passes) * sr);
    bool keyDown = false;
    for (int pos = 0; pos < total; pos += block)
    {
        const int n = juce::jmin (block, total - pos);
        midi.clear();
        if (! keys.empty())
        {
            if (! keyDown && pos == 0) { for (auto k : keys) midi.addEvent (juce::MidiMessage::noteOn (1, k, 0.9f), 0); keyDown = true; }
            if (keyDown && pos + n >= playSamples)
            {
                for (auto k : keys) midi.addEvent (juce::MidiMessage::noteOff (1, k), juce::jmax (0, playSamples - pos - 1));
                keyDown = false;
            }
        }
        if (pos >= playSamples) st.transportPlaying = false;
        player.process (midi, n, clip.bpm, st);
        tmp.setSize (2, n, false, false, true);
        tmp.clear();
        synth.renderNextBlock (tmp, midi, 0, n);
        fx.process (tmp, fp, clip.bpm, o.fxEnabled);
        for (int c = 0; c < 2; ++c) out.copyFrom (c, pos, tmp, c, 0, n);
    }
    return out;
}

void normalise (juce::AudioBuffer<float>& b, float peakDb)
{
    const float mag = b.getMagnitude (0, b.getNumSamples());
    if (mag > 1.0e-6f) b.applyGain (juce::Decibels::decibelsToGain (peakDb) / mag);
}

bool writeAudioFile (const juce::AudioBuffer<float>& b, double sr, const juce::File& f)
{
    if (f.hasFileExtension ("mp3")) return Mp3Writer::write (b, sr, f);

    f.deleteFile();
    juce::WavAudioFormat wav;
    std::unique_ptr<juce::OutputStream> os (f.createOutputStream());
    if (os == nullptr) return false;
    std::unique_ptr<juce::AudioFormatWriter> w (wav.createWriterFor (os.get(), sr, (unsigned int) b.getNumChannels(), 24, {}, 0));
    if (w == nullptr) return false;
    os.release();
    return w->writeFromAudioSampleBuffer (b, 0, b.getNumSamples());
}
} // namespace arp::OfflineRenderer
