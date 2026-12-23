// Shared pieces of Arpventcha Web's extra synths (additive and FM): noise, an RC-style envelope, and the
// offline driver that plays a baked clip through a synth class.
#pragma once
#include "Engine/ArpPlayer.h"
#include "Engine/OfflineRenderer.h"
#include <cmath>

namespace arp::synthcommon
{
constexpr float pi = 3.14159265f, twoPi = 6.283185307f;

struct Noise
{
    uint32_t s = 24680;
    float next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (float) (int32_t) s * (1.0f / 2147483648.0f); }
    float uni() { return 0.5f + 0.5f * next(); }
};

/** An RC-style envelope: the attack charges towards an overshoot, decay and release fall exponentially. */
struct Env
{
    int stage = 3;
    float v = 0, aC = 0, dC = 0, rC = 0, s = 0;
    void set (float a, float d, float sus, float r, float sr)
    {
        aC = 1.0f - std::exp (-1.2f / (std::max (0.001f, a) * sr));
        dC = std::exp (-4.6f / (std::max (0.005f, d) * sr));
        rC = std::exp (-6.9f / (std::max (0.005f, r) * sr));
        s = std::min (1.0f, std::max (0.0f, sus));
    }
    void on() { stage = 0; }
    void off() { if (stage < 2) stage = 2; }
    float next()
    {
        switch (stage)
        {
            case 0: v += (1.3f - v) * aC; if (v >= 1.0f) { v = 1.0f; stage = 1; } break;
            case 1: v = s + (v - s) * dC; break;
            case 2: v *= rC; if (v < 1.0e-5f) { v = 0; stage = 3; } break;
            default: v = 0; break;
        }
        return v;
    }
    /** Advances n samples at once (for per-block envelopes). */
    float skip (int n) { float x = v; for (int i = 0; i < n; ++i) x = next(); return x; }
    bool active() const { return stage != 3; }
};

/** Plays a baked clip through `synth` (noteOn / noteOff / render (L, R, n)), like OfflineRenderer::renderDry. */
template <typename SynthT>
juce::AudioBuffer<float> renderWith (SynthT& synth, const Clip& baked, double sr, double tail)
{
    constexpr int block = 512;
    double lastBeat = baked.lengthBeats;
    for (auto& n : baked.notes) lastBeat = juce::jmax (lastBeat, n.start + n.playedLength());
    const int total = (int) ((lastBeat * 60.0 / juce::jmax (1.0, baked.bpm) + tail) * sr);
    ArpPlayer player;
    player.prepare (sr);
    auto c = baked;
    c.lengthBeats = lastBeat + 1.0;
    player.setClip (std::make_shared<Clip> (c));
    ArpPlayer::Settings st;
    st.transportPlaying = true;
    st.loop = false;
    juce::AudioBuffer<float> out (2, juce::jmax (1, total));
    out.clear();
    juce::MidiBuffer midi;
    auto* L = out.getWritePointer (0);
    auto* R = out.getWritePointer (1);
    for (int pos = 0; pos < total; pos += block)
    {
        const int n = juce::jmin (block, total - pos);
        midi.clear();
        player.process (midi, n, baked.bpm, st);
        int at = 0;
        for (const auto meta : midi)
        {
            const int when = juce::jlimit (0, n, meta.samplePosition);
            if (when > at) { synth.render (L + pos + at, R + pos + at, when - at); at = when; }
            const auto m = meta.getMessage();
            if (m.isNoteOn()) synth.noteOn (m.getNoteNumber(), m.getFloatVelocity());
            else if (m.isNoteOff()) synth.noteOff (m.getNoteNumber());
            else if (m.isAllNotesOff() || m.isAllSoundOff()) for (int k = 0; k < 128; ++k) synth.noteOff (k);
        }
        if (n > at) synth.render (L + pos + at, R + pos + at, n - at);
        if ((pos / block) % 32 == 0) OfflineRenderer::Progress::update ((float) pos / (float) juce::jmax (1, total));
    }
    return out;
}

const float formants[5][3] = { { 800, 1150, 2900 }, { 400, 1700, 2600 }, { 300, 2100, 2900 }, { 450, 800, 2830 }, { 325, 700, 2530 } };
const float formantGain[5][3] = { { 1.0f, 0.5f, 0.12f }, { 1.0f, 0.3f, 0.12f }, { 1.0f, 0.18f, 0.1f }, { 1.0f, 0.35f, 0.08f }, { 1.0f, 0.25f, 0.05f } };

/** The vowel's three formants (Hz and gain) at a choir-vowel setting 0..1, as in the hybrid synth. */
inline void vowel (float choirVowel, float f[3], float g[3])
{
    const float pos = std::min (3.999f, std::max (0.0f, choirVowel * 4.0f));
    const int v0 = (int) pos;
    const float vf = pos - (float) v0;
    for (int i = 0; i < 3; ++i)
    {
        f[i] = formants[v0][i] + vf * (formants[v0 + 1][i] - formants[v0][i]);
        g[i] = formantGain[v0][i] + vf * (formantGain[v0 + 1][i] - formantGain[v0][i]);
    }
}
} // namespace arp::synthcommon
