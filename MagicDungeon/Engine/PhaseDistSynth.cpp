#include "PhaseDistSynth.h"
#include "SynthCommon.h"
#include <array>
#include <vector>

namespace arp
{
namespace
{
using namespace synthcommon;

inline float fcos (float phase)   // phase in cycles
{
    static const std::vector<float> t = [] { std::vector<float> v (4097); for (int i = 0; i <= 4096; ++i) v[(size_t) i] = std::cos (twoPi * (float) i / 4096.0f); return v; }();
    phase -= std::floor (phase);
    const float x = phase * 4096.0f;
    const int i = (int) x;
    return t[(size_t) i] + (x - (float) i) * (t[(size_t) i + 1] - t[(size_t) i]);
}

enum Shape { pdSine, pdTri, pdSaw, pdSquare, pdPulse, pdReso, pdFormant };

/** The phase-distorted wave: phase 0..1, bend 0 (a sine) .. 1 (fully bent). */
inline float pdWave (int shape, float ph, float bend, float ratio)
{
    switch (shape)
    {
        case pdTri:
        case pdSaw:
        {
            const float d = 0.5f - (shape == pdTri ? 0.25f : 0.49f) * bend;   // the knee: 0.5 = a plain cosine
            const float q = ph < d ? ph * 0.5f / d : 0.5f + (ph - d) * 0.5f / (1.0f - d);
            return -fcos (q);
        }
        case pdSquare:
        {
            const float half = ph < 0.5f ? 0.0f : 0.5f;
            const float u = juce::jmin (1.0f, (ph - half) * 2.0f / (1.0f - bend * 0.92f));
            return -fcos (half + u * 0.5f);
        }
        case pdPulse:
        {
            const float u = juce::jmin (1.0f, ph / (1.0f - bend * 0.85f));
            return -fcos (u) * 0.9f + 0.1f;
        }
        case pdReso:      // a cosine at `ratio` times the pitch, windowed by a falling saw
        case pdFormant:
            return (1.0f - ph) * (1.0f - fcos (ph * ratio)) - 0.5f;
        default:
            return -fcos (ph);
    }
}

struct Layer
{
    int shape = pdSine;
    float ratio = 1, detune = 1, level = 0, pl = 0.7f, pr = 0.7f, phase = 0;
    float bend = 0.5f, bendEnv = 0.5f;   // the bend and how far the filter envelope moves it
    float bendT = 0;                     // > 0: the bend relaxes over this time (pluck, bell)
    float ampT = 0;
    float resoLo = 1, resoHi = 8;        // resonant waves: the ratio moves between these
};

struct Voice
{
    bool active = false, held = false;
    int note = 60;
    long age = 0;
    float freq = 440, vel = 0.8f, velGain = 1, t = 0, lfoPh = 0, lpL = 0, lpR = 0;
    Env amp, flt;
    std::vector<Layer> layers;
};

class Synth
{
public:
    Synth (const SynthParams& params, double sampleRate) : p (params), sr ((float) sampleRate)
    {
        osc2Ratio = std::pow (2.0f, (p.osc2Semi * 100.0f + p.osc2Detune) / 1200.0f);
        master = juce::Decibels::decibelsToGain (p.level) * 0.22f * 1.5f;   // level-matched with the hybrid synth
        copies = juce::jlimit (1, 3, (int) std::round (p.unisonVoices));
        vowel (p.choirVowel, fF, fG);
    }

    void noteOn (int note, float vel)
    {
        Voice* v = nullptr;
        for (auto& x : voices) if (x.active && x.note == note) { v = &x; break; }
        if (v == nullptr) for (auto& x : voices) if (! x.active) { v = &x; break; }
        if (v == nullptr) { long oldest = -1; for (auto& x : voices) if (oldest < 0 || x.age < oldest) { oldest = x.age; v = &x; } }
        start (*v, note, vel);
    }

    void noteOff (int note)
    {
        for (auto& v : voices) if (v.active && v.held && v.note == note) { v.held = false; v.amp.off(); v.flt.off(); }
    }

    void render (float* L, float* R, int n)
    {
        for (auto& v : voices)
            for (int s = 0; s < n && v.active; s += 16) renderVoice (v, L + s, R + s, juce::jmin (16, n - s));
    }

private:
    const SynthParams& p;
    float sr, osc2Ratio = 1, master = 1;
    int copies = 1;
    float fF[3] {}, fG[3] {};
    std::array<Voice, 24> voices;
    long counter = 0;
    Noise rnd;

    void place (Layer& q, float pan)
    {
        pan = juce::jlimit (-1.0f, 1.0f, pan + rnd.next() * 0.1f);
        q.pl = std::cos ((pan + 1.0f) * 0.25f * pi);
        q.pr = std::sin ((pan + 1.0f) * 0.25f * pi);
    }

    void addOsc (Voice& v, int wave, float ratio, float level)
    {
        static const int shapes[5] = { pdSine, pdTri, pdSaw, pdSquare, pdPulse };
        static const float gain[5] = { 1.0f, 0.9f, 0.8f, 0.8f, 0.85f };
        const int w = juce::jlimit (0, 4, wave);
        const bool reso = p.resonance > 0.5f && w >= 2;   // resonant presets: the resonant waves
        for (int c = 0; c < copies; ++c)
        {
            Layer q;
            q.shape = reso ? pdReso : shapes[w];
            q.ratio = ratio;
            q.level = level * (reso ? 0.9f : gain[w]) / std::sqrt ((float) copies);
            const float pos = copies == 1 ? 0.0f : (float) c / (float) (copies - 1) * 2.0f - 1.0f;
            q.detune = std::pow (2.0f, (pos * p.unisonDetune + rnd.next() * 1.5f) / 1200.0f);
            q.resoLo = 1.0f; q.resoHi = 2.0f + 10.0f * p.resonance;
            place (q, pos * p.unisonSpread);
            v.layers.push_back (q);
        }
    }

    void start (Voice& v, int note, float vel)
    {
        const bool retrigger = v.active && v.note == note;
        v.active = true; v.held = true;
        v.note = note;
        v.age = ++counter;
        v.freq = (float) juce::MidiMessage::getMidiNoteInHertz (note);
        v.vel = vel;
        v.velGain = 1.0f - p.velSens + p.velSens * vel;
        v.t = 0;
        v.lfoPh = rnd.uni();
        v.layers.clear();
        if (p.osc1Level > 0.001f) addOsc (v, (int) p.osc1Wave, 1.0f, p.osc1Level);
        if (p.osc2Level > 0.001f) addOsc (v, (int) p.osc2Wave, osc2Ratio, p.osc2Level);
        if (p.subLevel > 0.001f) { Layer q; q.ratio = 0.5f; q.level = p.subLevel; q.bend = 0; q.bendEnv = 0; place (q, 0); v.layers.push_back (q); }
        if (p.fmLevel > 0.001f)
        {
            // a ringing resonant wave whose resonance falls back like an FM bell's index
            Layer q; q.shape = pdReso; q.level = p.fmLevel * 2.5f;
            q.resoLo = 1.0f; q.resoHi = 1.0f + p.fmRatio * (1.0f + 3.0f * p.fmIndex);
            q.bend = 0; q.bendEnv = 1; q.bendT = juce::jmax (0.02f, p.fmDecay) * 0.4f;
            place (q, 0); v.layers.push_back (q);
            Layer s; s.level = p.fmLevel * 0.85f; s.bend = 0; s.bendEnv = 0; place (s, 0); v.layers.push_back (s);
        }
        if (p.pluckLevel > 0.001f)
        {
            const float t60 = 0.3f + p.pluckDecay * 9.0f;
            Layer q; q.shape = pdSaw; q.level = p.pluckLevel * 0.36f;
            q.bend = 0.05f; q.bendEnv = 0.4f + 0.55f * p.pluckBright; q.bendT = t60 * 0.12f; q.ampT = t60 * 0.6f;
            place (q, 0); v.layers.push_back (q);
            if (p.pluckBody > 0.001f)
            {
                Layer b; b.ratio = 2.756f; b.level = p.pluckLevel * p.pluckBody * 0.4f; b.bend = 0; b.bendEnv = 0;
                b.ampT = 0.2f + p.pluckDecay * 3.0f; place (b, 0); v.layers.push_back (b);
            }
        }
        if (p.choirLevel > 0.001f)
        {
            // three windowed cosines on the vowel's formants
            for (int i = 0; i < 3; ++i)
            {
                Layer q; q.shape = pdFormant;
                q.resoLo = q.resoHi = juce::jmax (1.0f, fF[i] / v.freq);
                q.level = p.choirLevel * fG[i] * 2.2f;
                q.bend = 0; q.bendEnv = 0;
                q.detune = std::pow (2.0f, ((float) i - 1.0f) * 3.0f / 1200.0f);
                place (q, ((float) i - 1.0f) * 0.35f);
                v.layers.push_back (q);
            }
        }
        for (auto& q : v.layers) q.phase = rnd.uni();
        if (! retrigger) { v.amp.v = 0; v.flt.v = 0; v.lpL = v.lpR = 0; }
        v.amp.set (p.aAttack, p.aDecay, p.aSustain, p.aRelease, sr);
        v.flt.set (p.fAttack, p.fDecay, p.fSustain, p.fRelease, sr);
        v.amp.on(); v.flt.on();
    }

    void renderVoice (Voice& v, float* L, float* R, int n)
    {
        const float dt = (float) n / sr;
        const float lfo = std::sin (twoPi * v.lfoPh);
        v.lfoPh += p.lfoRate * dt; if (v.lfoPh >= 1.0f) v.lfoPh -= 1.0f;
        const float pitchMul = p.lfoPitch > 0 ? std::pow (2.0f, lfo * p.lfoPitch / 1200.0f) : 1.0f;
        const float fe = v.flt.skip (n);
        const float keyMul = std::pow (v.freq / 261.6f, p.keyTrack);
        const float fc = juce::jlimit (30.0f, sr * 0.45f, p.cutoff * keyMul * std::pow (2.0f, p.filterEnv * fe * 6.0f) * std::pow (2.0f, lfo * p.lfoFilter * 2.0f));
        // the filter becomes the bend: a cutoff far above the note bends fully; the velocity adds a little
        const float base = juce::jlimit (0.0f, 1.0f, std::log2 (juce::jmax (1.0f, fc / v.freq)) / 5.0f) * (0.75f + 0.35f * v.vel);
        const float lpC = 1.0f - std::exp (-twoPi * juce::jmin (0.45f * sr, juce::jmax (fc * 2.0f, v.freq * 3.0f)) / sr);
        const float trem = 1.0f - p.lfoAmp * 0.5f * (1.0f + lfo);
        struct Run { float bend, ratio, inc, lvl, dlvl; };
        std::vector<Run> runs (v.layers.size());
        for (size_t i = 0; i < v.layers.size(); ++i)
        {
            auto& q = v.layers[i];
            float bend;
            if (q.bendT > 0) bend = q.bend + q.bendEnv * std::exp (-v.t / q.bendT);
            else if (q.bendEnv > 0) bend = base * q.bendEnv * 2.0f;
            else bend = q.bend;
            bend = juce::jlimit (0.0f, 1.0f, bend);
            float ratio = q.resoLo + (q.resoHi - q.resoLo) * bend;
            const float f = v.freq * q.ratio * q.detune * pitchMul;
            // keep the resonant / formant waves under Nyquist
            if (q.shape == pdReso || q.shape == pdFormant) ratio = juce::jmin (ratio, 0.45f * sr / juce::jmax (1.0f, f));
            else bend = juce::jmin (bend, juce::jmax (0.0f, 1.0f - f / (0.12f * sr)));   // fewer sharp corners up high
            float lvl = q.level * trem;
            if (q.ampT > 0) lvl *= std::exp (-6.9f * v.t / q.ampT);
            runs[i] = { bend, ratio, f / sr, lvl, 0 };
        }
        const float g = master * v.velGain;
        const float nz = p.noiseLevel * 0.3f + p.choirLevel * p.choirBreath * 0.12f;
        for (int s = 0; s < n; ++s)
        {
            const float a = v.amp.next() * g;
            float l = 0, r = 0;
            for (size_t i = 0; i < v.layers.size(); ++i)
            {
                auto& q = v.layers[i];
                auto& u = runs[i];
                const float x = pdWave (q.shape, q.phase, u.bend, u.ratio) * u.lvl;
                q.phase += u.inc; if (q.phase >= 1.0f) q.phase -= 1.0f;
                l += x * q.pl; r += x * q.pr;
            }
            if (nz > 0.0005f) { const float z = rnd.next() * nz; l += z; r += z; }
            v.lpL += lpC * (l - v.lpL);
            v.lpR += lpC * (r - v.lpR);
            L[s] += v.lpL * a;
            R[s] += v.lpR * a;
        }
        v.t += dt;
        if (! v.amp.active()) v.active = false;
    }
};
} // namespace

juce::AudioBuffer<float> PhaseDistSynth::renderDry (const Clip& baked, const SynthParams& sp, double sr, double tail)
{
    Synth synth (sp, sr);
    return renderWith (synth, baked, sr, tail);
}
} // namespace arp
