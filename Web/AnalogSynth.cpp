#include "AnalogSynth.h"
#include "Engine/ArpPlayer.h"
#include "Engine/OfflineRenderer.h"
#include <array>
#include <cmath>

namespace arp
{
namespace
{
constexpr float pi = 3.14159265f, twoPi = 6.283185307f;

struct Noise
{
    uint32_t s = 31337;
    float next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (float) (int32_t) s * (1.0f / 2147483648.0f); }
    float uni() { return 0.5f + 0.5f * next(); }
};

inline float blep (float t, float dt)
{
    if (t < dt) { t /= dt; return t + t - t * t - 1.0f; }
    if (t > 1.0f - dt) { t = (t - 1.0f) / dt; return t * t + t + t + 1.0f; }
    return 0.0f;
}

/** One band-limited oscillator step: Sine, Triangle, Saw, Square, Pulse (with its width). */
inline float osc (int wave, float ph, float dt, float width)
{
    switch (wave)
    {
        case 0: return std::sin (twoPi * ph);
        case 1: return 1.0f - 4.0f * std::abs (ph - 0.5f);
        case 2: return 2.0f * ph - 1.0f - blep (ph, dt);
        default:
        {
            float p2 = ph + 1.0f - width; if (p2 >= 1.0f) p2 -= 1.0f;
            // centred so a narrow pulse has no offset
            return (ph < width ? 1.0f : -1.0f) + blep (ph, dt) - blep (p2, dt) - (2.0f * width - 1.0f);
        }
    }
}

/** An RC-style envelope: the attack charges towards an overshoot, decay and release fall exponentially. */
struct Env
{
    int stage = 3;        // 0 attack, 1 decay / sustain, 2 release, 3 off
    float v = 0, aC = 0, dC = 0, rC = 0, s = 0;
    void set (float a, float d, float sus, float r, float sr)
    {
        aC = 1.0f - std::exp (-1.2f / (juce::jmax (0.001f, a) * sr));
        dC = std::exp (-4.6f / (juce::jmax (0.005f, d) * sr));
        rC = std::exp (-6.9f / (juce::jmax (0.005f, r) * sr));
        s = juce::jlimit (0.0f, 1.0f, sus);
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
    bool active() const { return stage != 3; }
};

/** A four-pole transistor-ladder low-pass: four one-pole stages, the feedback saturating like the real one. */
struct Ladder
{
    float s[4] {}, y4 = 0;
    float process (float x, float G, float k)
    {
        float u = std::tanh ((x - k * y4) * 0.9f);
        for (auto& st : s)
        {
            const float v = (u - st) * G;
            const float y = v + st;
            st = y + v;
            u = y;
        }
        y4 = u;
        return u * (1.0f + 0.25f * k);   // the classic ladder loses bass as resonance rises: give some back
    }
};

struct Svf
{
    float ic1 = 0, ic2 = 0;
    float bandpass (float x, float g, float k)
    {
        const float a1 = 1.0f / (1.0f + g * (g + k));
        const float v3 = x - ic2;
        const float v1 = a1 * ic1 + g * a1 * v3;
        const float v2 = ic2 + g * v1;
        ic1 = 2.0f * v1 - ic1; ic2 = 2.0f * v2 - ic2;
        return v1;
    }
};

const float formants[5][3] = { { 800, 1150, 2900 }, { 400, 1700, 2600 }, { 300, 2100, 2900 }, { 450, 800, 2830 }, { 325, 700, 2530 } };
const float formantGain[5][3] = { { 1.0f, 0.5f, 0.12f }, { 1.0f, 0.3f, 0.12f }, { 1.0f, 0.18f, 0.1f }, { 1.0f, 0.35f, 0.08f }, { 1.0f, 0.25f, 0.05f } };

struct Voice
{
    bool active = false, held = false;
    int note = 60;
    long age = 0;
    float freq = 440, vel = 0.8f, velGain = 1, t = 0, lfoPh = 0, pwmPh = 0, G = 0.5f;
    std::array<float, 7> ph1 {}, ph2 {}, detune {}, pl {}, pr {}, drift {}, driftTo {};
    int driftWait = 0;
    float subPh = 0, carPh = 0, modPh = 0, plPh = 0, bodyPh = 0, voxPh = 0, plLp = 0;
    Env amp, flt;
    Ladder ladL, ladR;
    std::array<Svf, 3> vox;
};

class Synth
{
public:
    Synth (const SynthParams& params, double sampleRate) : p (params), sr ((float) sampleRate)
    {
        nUni = juce::jlimit (1, 7, (int) std::round (p.unisonVoices));
        uniNorm = 1.0f / std::sqrt ((float) nUni);
        osc2Ratio = std::pow (2.0f, (p.osc2Semi * 100.0f + p.osc2Detune) / 1200.0f);
        k = juce::jlimit (0.0f, 3.9f, p.resonance * 3.9f);
        master = juce::Decibels::decibelsToGain (p.level) * 0.22f * 1.75f;   // make-up for the steeper four-pole filter
        // the analog's voicing of each layer, level-matched with the hybrid synth
        lOsc = 1.0f; lSub = 0.8f; lRing = 2.8f; lPluck = 0.3f; lVox = 1.8f;
        drive = 1.5f;
        pluckT60 = 0.45f * (0.3f + p.pluckDecay * 9.0f);
        bodyT60 = 0.45f * (0.2f + p.pluckDecay * 4.0f);
        fmT = juce::jmax (0.01f, p.fmDecay);
        const float vowelPos = juce::jlimit (0.0f, 3.999f, p.choirVowel * 4.0f);
        const int v0 = (int) vowelPos;
        const float vf = vowelPos - (float) v0;
        for (int i = 0; i < 3; ++i)
        {
            const float f = formants[v0][i] + vf * (formants[v0 + 1][i] - formants[v0][i]);
            fg[i] = std::tan (pi * juce::jmin (f, sr * 0.45f) / sr);
            fgain[i] = formantGain[v0][i] + vf * (formantGain[v0 + 1][i] - formantGain[v0][i]);
        }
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

    void render (float* L, float* R, int n) { for (auto& v : voices) if (v.active) renderVoice (v, L, R, n); }

private:
    const SynthParams& p;
    float sr;
    int nUni = 1;
    float uniNorm = 1, osc2Ratio = 1, k = 0, master = 1, drive = 1.5f;
    float lOsc = 1, lSub = 1, lRing = 1, lPluck = 1, lVox = 1, pluckT60 = 1, bodyT60 = 1, fmT = 1;
    float fg[3] {}, fgain[3] {};
    std::array<Voice, 24> voices;
    long counter = 0;
    Noise rnd;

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
        for (int i = 0; i < nUni; ++i)
        {
            const float pos = nUni == 1 ? 0.0f : (float) i / (float) (nUni - 1) * 2.0f - 1.0f;
            // every copy a little off, as no two analog oscillators agree
            v.detune[(size_t) i] = std::pow (2.0f, (pos * p.unisonDetune + rnd.next() * 2.5f) / 1200.0f);
            const float pan = 0.5f + 0.5f * pos * p.unisonSpread;
            v.pl[(size_t) i] = std::cos (pan * 0.5f * pi);
            v.pr[(size_t) i] = std::sin (pan * 0.5f * pi);
            if (! retrigger) { v.ph1[(size_t) i] = rnd.uni(); v.ph2[(size_t) i] = rnd.uni(); }   // free-running oscillators
            v.drift[(size_t) i] = rnd.next() * 3.0f;
            v.driftTo[(size_t) i] = rnd.next() * 4.0f;
        }
        v.driftWait = 0;
        v.carPh = v.modPh = v.plPh = v.bodyPh = 0;
        v.plLp = 0;
        if (! retrigger) { v.ladL = Ladder(); v.ladR = Ladder(); for (auto& f : v.vox) f = Svf(); v.amp.v = 0; v.flt.v = 0; }
        v.lfoPh = rnd.uni(); v.pwmPh = rnd.uni();
        v.amp.set (p.aAttack, p.aDecay, p.aSustain, p.aRelease, sr);
        v.flt.set (p.fAttack, p.fDecay, p.fSustain, p.fRelease, sr);
        v.amp.on(); v.flt.on();
    }

    void renderVoice (Voice& v, float* L, float* R, int n)
    {
        const float keyMul = std::pow (v.freq / 261.6f, p.keyTrack);
        const float velCut = std::pow (2.0f, (v.vel - 0.7f) * 0.6f);   // harder notes open the filter a little
        const float a0 = master * v.velGain;
        const int w1 = (int) p.osc1Wave, w2 = (int) p.osc2Wave;
        const bool oscOn = p.osc1Level > 0.001f || p.osc2Level > 0.001f;
        for (int s = 0; s < n; ++s)
        {
            const float lfo = std::sin (twoPi * v.lfoPh);
            v.lfoPh += p.lfoRate / sr; if (v.lfoPh >= 1.0f) v.lfoPh -= 1.0f;
            v.pwmPh += 0.55f / sr; if (v.pwmPh >= 1.0f) v.pwmPh -= 1.0f;
            const float pwm = 0.1f * std::sin (twoPi * v.pwmPh);
            if ((s & 15) == 0)
            {
                // drift: each oscillator wanders slowly around its pitch
                if (--v.driftWait <= 0)
                {
                    v.driftWait = (int) (sr * 0.25f / 16.0f);
                    for (int i = 0; i < nUni; ++i) v.driftTo[(size_t) i] = rnd.next() * 4.0f;
                }
                for (int i = 0; i < nUni; ++i) v.drift[(size_t) i] += (v.driftTo[(size_t) i] - v.drift[(size_t) i]) * 0.004f;
            }
            const float f0 = v.freq * (p.lfoPitch > 0 ? std::pow (2.0f, lfo * p.lfoPitch / 1200.0f) : 1.0f);
            float l = 0, r = 0;
            if (oscOn)
            {
                for (int u = 0; u < nUni; ++u)
                {
                    const float d = v.detune[(size_t) u] * (1.0f + v.drift[(size_t) u] * 0.000578f);   // cents -> ratio
                    const float dt1 = juce::jmin (0.45f, f0 * d / sr), dt2 = juce::jmin (0.45f, dt1 * osc2Ratio);
                    const float x = (p.osc1Level * osc (w1, v.ph1[(size_t) u], dt1, w1 == 3 ? 0.5f + pwm : 0.25f + pwm)
                                   + p.osc2Level * osc (w2, v.ph2[(size_t) u], dt2, w2 == 3 ? 0.5f - pwm : 0.25f - pwm)) * uniNorm * lOsc;
                    v.ph1[(size_t) u] += dt1; if (v.ph1[(size_t) u] >= 1.0f) v.ph1[(size_t) u] -= 1.0f;
                    v.ph2[(size_t) u] += dt2; if (v.ph2[(size_t) u] >= 1.0f) v.ph2[(size_t) u] -= 1.0f;
                    l += x * v.pl[(size_t) u]; r += x * v.pr[(size_t) u];
                }
            }
            float mono = 0;
            if (p.subLevel > 0.001f)
            {
                const float dt = f0 * 0.5f / sr;
                mono += p.subLevel * lSub * 0.7f * osc (3, v.subPh, dt, 0.5f);
                v.subPh += dt; if (v.subPh >= 1.0f) v.subPh -= 1.0f;
            }
            if (p.noiseLevel > 0.001f) mono += p.noiseLevel * 0.1f * rnd.next();
            if (p.fmLevel > 0.001f)
            {
                // a ring modulator: the carrier times a sine at the FM ratio, fading back to the pure carrier
                const float m = juce::jlimit (0.0f, 1.0f, p.fmIndex * 1.8f * std::exp (-v.t / fmT));
                const float c = std::sin (twoPi * v.carPh), mod = std::sin (twoPi * v.modPh);
                mono += p.fmLevel * lRing * (c * (1.0f - m) + 1.4f * c * mod * m);
                v.carPh += f0 / sr; if (v.carPh >= 1.0f) v.carPh -= 1.0f;
                v.modPh += f0 * p.fmRatio / sr; if (v.modPh >= 1.0f) v.modPh -= 1.0f;
            }
            if (p.pluckLevel > 0.001f)
            {
                // the pluck: a saw that rings away, its brightness closing faster than its level
                const float dt = juce::jmin (0.45f, f0 / sr);
                const float env = std::exp (-6.9f * v.t / pluckT60);
                const float raw = osc (2, v.plPh, dt, 0.5f);
                v.plPh += dt; if (v.plPh >= 1.0f) v.plPh -= 1.0f;
                const float fc = juce::jmin (0.45f * sr, f0 * (1.5f + p.pluckBright * 24.0f * env * env));
                v.plLp += (1.0f - std::exp (-twoPi * fc / sr)) * (raw - v.plLp);
                float x = v.plLp * env;
                if (p.pluckBody > 0.001f)
                {
                    x += p.pluckBody * 0.6f * std::sin (twoPi * v.bodyPh) * std::exp (-6.9f * v.t / bodyT60);
                    v.bodyPh += f0 * 2.756f / sr; if (v.bodyPh >= 1.0f) v.bodyPh -= 1.0f;
                }
                mono += p.pluckLevel * lPluck * x;
            }
            if (p.choirLevel > 0.001f)
            {
                // a string machine's vox: a narrow pulse and breath through the vowel's formants
                const float dt = juce::jmin (0.45f, f0 / sr);
                float src = osc (4, v.voxPh, dt, 0.3f + pwm * 0.5f) + p.choirBreath * rnd.next();
                v.voxPh += dt; if (v.voxPh >= 1.0f) v.voxPh -= 1.0f;
                float sum = 0;
                for (int i = 0; i < 3; ++i) sum += v.vox[(size_t) i].bandpass (src, fg[i], 0.12f) * fgain[i];
                mono += p.choirLevel * lVox * sum;
            }
            l += mono; r += mono;
            // gentle saturation, then the ladder
            l = std::tanh (l * 0.5f * drive) / drive * 1.12f;
            r = std::tanh (r * 0.5f * drive) / drive * 1.12f;
            const float fe = v.flt.next();
            if ((s & 15) == 0)
            {
                const float env = std::pow (2.0f, p.filterEnv * fe * 6.0f);
                const float lfoF = std::pow (2.0f, lfo * p.lfoFilter * 2.0f);
                const float fc = juce::jlimit (30.0f, sr * 0.42f, p.cutoff * keyMul * env * lfoF * velCut);
                const float g = std::tan (pi * fc / sr);
                v.G = g / (1.0f + g);
            }
            l = v.ladL.process (l, v.G, k);
            r = v.ladR.process (r, v.G, k);
            const float a = v.amp.next() * (1.0f - p.lfoAmp * 0.5f * (1.0f + lfo)) * a0 * 2.0f;   // back up after the saturation
            L[s] += l * a;
            R[s] += r * a;
            if (! v.amp.active()) { v.active = false; break; }
        }
        v.t += (float) n / sr;
    }
};
} // namespace

juce::AudioBuffer<float> AnalogSynth::renderDry (const Clip& baked, const SynthParams& sp, double sr, double tail)
{
    constexpr int block = 512;
    double lastBeat = baked.lengthBeats;
    for (auto& n : baked.notes) lastBeat = juce::jmax (lastBeat, n.start + n.playedLength());
    const int total = (int) ((lastBeat * 60.0 / juce::jmax (1.0, baked.bpm) + tail) * sr);
    Synth synth (sp, sr);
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
} // namespace arp
