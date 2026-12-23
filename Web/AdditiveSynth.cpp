#include "AdditiveSynth.h"
#include "SynthCommon.h"
#include <algorithm>
#include <array>
#include <vector>

namespace arp
{
namespace
{
using namespace synthcommon;

constexpr int maxPartials = 100;
constexpr int blockLen = 32;

struct Partial
{
    float ratio = 1, base = 0, rate = 0;   // frequency / note, level, natural decay (1/s)
    int fmOrder = -1;                      // >= 0: an FM sideband of this order (its level follows the index)
    float pl = 0.7f, pr = 0.7f, detune = 1;
    float c = 1, s = 0;                    // the rotating phasor
    float cr = 1, si = 0;                  // its step this block
    float aL = 0, aR = 0, dL = 0, dR = 0;  // levels, ramped across the block
};

struct Voice
{
    bool active = false, held = false;
    int note = 60, n = 0;
    long age = 0;
    float freq = 440, velGain = 1, t = 0, lfoPh = 0, combPh = 0;
    // noise (wind, breath) can't be made of partials: it goes through a resonant filter at the same cutoff
    float nz1 = 0, nz2 = 0, nzG = 0.1f, nzA = 0, nzD = 0;
    Env amp, flt;
    std::vector<Partial> parts;
};

/** Bessel function of the first kind J_k(x), by its series (FM sideband levels). */
float besselJ (int k, float x)
{
    float term = 1, sum = 0;
    for (int i = 1; i <= k; ++i) term *= x * 0.5f / (float) i;
    for (int m = 0; m < 14; ++m)
    {
        sum += term;
        term *= -(x * x * 0.25f) / ((float) (m + 1) * (float) (m + 1 + k));
    }
    return sum;
}

/** The Fourier level of harmonic k of the hybrid synth's waves (so the same loudness). */
float waveAmp (int wave, int k)
{
    switch (wave)
    {
        case 0: return k == 1 ? 1.0f : 0.0f;
        case 1: return (k % 2) ? 8.0f / (pi * pi * (float) (k * k)) : 0.0f;
        case 2: return 2.0f / (pi * (float) k);
        case 3: return (k % 2) ? 4.0f / (pi * (float) k) : 0.0f;
        default: return 4.0f / (pi * (float) k) * std::abs (std::sin (pi * (float) k * 0.25f));
    }
}

class Synth
{
public:
    Synth (const SynthParams& params, double sampleRate) : p (params), sr ((float) sampleRate)
    {
        osc2Ratio = std::pow (2.0f, (p.osc2Semi * 100.0f + p.osc2Detune) / 1200.0f);
        Q = 1.0f / (2.0f - 1.95f * p.resonance);
        master = juce::Decibels::decibelsToGain (p.level) * 0.22f * 1.5f;   // level-matched with the hybrid synth
        vowel (p.choirVowel, fF, fG);
        // the phaser comb: deeper on slow pads, gentle on everything else
        combDepth = p.aAttack > 0.5f ? 0.35f : 0.15f;
        pluckT60 = 0.3f + p.pluckDecay * 9.0f;
        fmT = juce::jmax (0.01f, p.fmDecay);
        copies = (int) std::round (p.unisonVoices) > 1 ? 2 : 1;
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
        {
            int done = 0;
            while (done < n && v.active)
            {
                const int len = juce::jmin (n - done, blockLen - v.n);
                renderVoice (v, L + done, R + done, len);
                done += len;
            }
        }
    }

private:
    const SynthParams& p;
    float sr;
    float osc2Ratio = 1, Q = 0.7f, master = 1, combDepth = 0.15f, pluckT60 = 1, fmT = 1;
    int copies = 1;
    float fF[3] {}, fG[3] {};
    std::array<Voice, 24> voices;
    long counter = 0;
    Noise rnd;

    void add (Voice& v, float ratio, float amp, float rate, int fmOrder = -1)
    {
        if (amp < 1.0e-4f || ratio <= 0.0f || ratio * v.freq > 0.45f * sr) return;
        for (int c = 0; c < copies; ++c)
        {
            Partial q;
            q.ratio = ratio; q.base = amp / std::sqrt ((float) copies); q.rate = rate; q.fmOrder = fmOrder;
            // clean unison: every copy of every partial gets its own small detune and place in the stereo field
            const float pos = copies == 1 ? rnd.next() * 0.3f : (c == 0 ? -1.0f : 1.0f) * (0.6f + 0.4f * rnd.uni());
            q.detune = std::pow (2.0f, (pos * p.unisonDetune * 0.5f + rnd.next() * 1.5f) / 1200.0f);
            const float pan = juce::jlimit (-1.0f, 1.0f, pos * (0.25f + 0.6f * p.unisonSpread) + rnd.next() * 0.25f);
            q.pl = std::cos ((pan + 1.0f) * 0.25f * pi);
            q.pr = std::sin ((pan + 1.0f) * 0.25f * pi);
            const float ph = rnd.uni() * twoPi;
            q.c = std::cos (ph); q.s = std::sin (ph);
            v.parts.push_back (q);
        }
    }

    void start (Voice& v, int note, float vel)
    {
        const bool retrigger = v.active && v.note == note;
        v.active = true; v.held = true;
        v.note = note;
        v.age = ++counter;
        v.freq = (float) juce::MidiMessage::getMidiNoteInHertz (note);
        v.velGain = 1.0f - p.velSens + p.velSens * vel;
        v.t = 0;
        v.lfoPh = rnd.uni(); v.combPh = rnd.uni();
        std::vector<Partial> old;
        if (retrigger) old.swap (v.parts);
        v.parts.clear();
        const int top = juce::jlimit (1, 48, (int) (0.45f * sr / v.freq));
        // the oscillators' harmonics
        for (int k = 1; k <= top; ++k)
        {
            if (p.osc1Level > 0.001f) add (v, (float) k, p.osc1Level * waveAmp ((int) p.osc1Wave, k), 0.0f);
            if (p.osc2Level > 0.001f) add (v, (float) k * osc2Ratio, p.osc2Level * waveAmp ((int) p.osc2Wave, k), 0.0f);
        }
        if (p.subLevel > 0.001f) add (v, 0.5f, p.subLevel, 0.0f);
        // FM: the pair's sidebands (carrier +- k * ratio); their levels follow the decaying index
        if (p.fmLevel > 0.001f)
            for (int k = 0; k <= 4; ++k)
                for (int sgn : { 1, -1 })
                {
                    if (k == 0 && sgn < 0) continue;
                    add (v, std::abs (1.0f + (float) (sgn * k) * p.fmRatio), p.fmLevel * 2.0f, 0.0f, k);
                }
        // the plucked string: harmonics that ring away, the high ones first
        if (p.pluckLevel > 0.001f)
        {
            for (int k = 1; k <= juce::jmin (top, 32); ++k)
            {
                const float a = p.pluckLevel * 0.22f / (float) k * std::exp (-(float) (k - 1) * (1.0f - p.pluckBright) * 0.3f);
                const float rate = 6.9f / pluckT60 * (1.0f + 0.18f * std::pow ((float) (k - 1), 0.9f) * (1.2f - p.pluckBright * 0.6f));
                add (v, (float) k, a, rate);
            }
            if (p.pluckBody > 0.001f)
            {
                const float rate = 6.9f / (0.2f + p.pluckDecay * 4.0f);
                add (v, 2.756f, p.pluckLevel * p.pluckBody * 0.6f, rate);
                add (v, 5.404f, p.pluckLevel * p.pluckBody * 0.25f, rate * 1.6f);
            }
        }
        // the choir: a saw's harmonics shaped by the vowel's formants
        if (p.choirLevel > 0.001f)
            for (int k = 1; k <= top; ++k)
            {
                const float f = v.freq * (float) k;
                float w = 0;
                for (int i = 0; i < 3; ++i)
                {
                    const float bw = 60.0f + 0.08f * fF[i];
                    const float d = (f - fF[i]) / bw;
                    w += fG[i] / std::sqrt (1.0f + d * d);
                }
                add (v, (float) k, p.choirLevel * 3.8f * waveAmp (2, k) * w, 0.0f);
            }
        // keep the strongest partials
        if ((int) v.parts.size() > maxPartials)
        {
            std::nth_element (v.parts.begin(), v.parts.begin() + maxPartials, v.parts.end(),
                              [] (const Partial& a, const Partial& b) { return a.base > b.base; });
            v.parts.resize (maxPartials);
        }
        // a retriggered key carries on from its current levels (no click)
        for (size_t i = 0; i < v.parts.size() && i < old.size(); ++i) { v.parts[i].aL = old[i].aL; v.parts[i].aR = old[i].aR; }
        v.n = 0;
        if (! retrigger) { v.amp.v = 0; v.flt.v = 0; v.nz1 = v.nz2 = v.nzA = v.nzD = 0; }
        v.amp.set (p.aAttack, p.aDecay, p.aSustain, p.aRelease, sr);
        v.flt.set (p.fAttack, p.fDecay, p.fSustain, p.fRelease, sr);
        v.amp.on(); v.flt.on();
    }

    /** Every partial's level ramp and phasor step for the next block: the envelope, the instrument's own
        decay, FM sideband levels, the resonant filter and the phaser comb, all applied to each partial. */
    void newBlock (Voice& v)
    {
        const float dt = (float) blockLen / sr;
        const float lfo = std::sin (twoPi * v.lfoPh);
        v.lfoPh += p.lfoRate * dt; if (v.lfoPh >= 1.0f) v.lfoPh -= 1.0f;
        v.combPh += (0.05f + 0.3f * p.lfoRate) * dt; if (v.combPh >= 1.0f) v.combPh -= 1.0f;
        const float pitchMul = p.lfoPitch > 0 ? std::pow (2.0f, lfo * p.lfoPitch / 1200.0f) : 1.0f;
        const float envEnd = v.amp.skip (blockLen);
        const float fe = v.flt.skip (blockLen);
        const float keyMul = std::pow (v.freq / 261.6f, p.keyTrack);
        const float fc = juce::jlimit (30.0f, sr * 0.45f, p.cutoff * keyMul * std::pow (2.0f, p.filterEnv * fe * 6.0f) * std::pow (2.0f, lfo * p.lfoFilter * 2.0f));
        const float gain = master * v.velGain * envEnd * (1.0f - p.lfoAmp * 0.5f * (1.0f + lfo));
        float fmJ[5] {};
        if (p.fmLevel > 0.001f)
        {
            const float idx = p.fmIndex * 6.0f * std::exp (-6.9f * v.t / fmT);   // as the hybrid: 1/1000 after the decay time
            for (int k = 0; k <= 4; ++k) fmJ[k] = std::abs (besselJ (k, idx));
        }
        const float inv = 1.0f / (float) blockLen;
        const float noise = p.noiseLevel * 0.5f + p.choirLevel * p.choirBreath * 0.3f;
        if (noise > 0.001f)
        {
            v.nzG = std::tan (pi * fc / sr);
            v.nzD = (noise * gain - v.nzA) * inv;
        }
        for (auto& q : v.parts)
        {
            const float f = v.freq * q.ratio * q.detune * pitchMul;
            float a = q.base * gain;
            if (q.rate > 0) a *= std::exp (-q.rate * v.t);
            if (q.fmOrder >= 0) a *= fmJ[q.fmOrder];
            // the resonant low-pass, evaluated at this partial's frequency
            const float x = f / fc;
            a /= std::sqrt ((1.0f - x * x) * (1.0f - x * x) + (x / Q) * (x / Q));
            // the phaser comb, moving slowly up and down the spectrum
            a *= 1.0f - combDepth * 0.5f * (1.0f + std::cos (twoPi * (std::log2 (f / 55.0f) * 1.5f + v.combPh)));
            if (f > 0.45f * sr) a = 0;
            q.dL = (a * q.pl - q.aL) * inv;
            q.dR = (a * q.pr - q.aR) * inv;
            const float w = twoPi * f / sr;
            q.cr = std::cos (w); q.si = std::sin (w);
            // keep the phasor on the unit circle
            const float g = 1.5f - 0.5f * (q.c * q.c + q.s * q.s);
            q.c *= g; q.s *= g;
        }
    }

    void renderVoice (Voice& v, float* L, float* R, int len)
    {
        if (v.n == 0) newBlock (v);
        for (auto& q : v.parts)
        {
            if (std::abs (q.aL) + std::abs (q.dL) * blockLen < 1.0e-7f && std::abs (q.aR) + std::abs (q.dR) * blockLen < 1.0e-7f)
            {
                continue;   // silent (filtered out or rung away): its phase doesn't matter
            }
            float c = q.c, s = q.s, aL = q.aL, aR = q.aR;
            const float cr = q.cr, si = q.si, dL = q.dL, dR = q.dR;
            for (int i = 0; i < len; ++i)
            {
                const float c2 = c * cr - s * si;
                s = c * si + s * cr;
                c = c2;
                L[i] += s * aL; R[i] += s * aR;
                aL += dL; aR += dR;
            }
            q.c = c; q.s = s; q.aL = aL; q.aR = aR;
        }
        if (std::abs (v.nzA) + std::abs (v.nzD) > 1.0e-7f)
        {
            const float k = 1.0f / Q, g = v.nzG, a1 = 1.0f / (1.0f + g * (g + k));
            for (int i = 0; i < len; ++i)
            {
                const float v3 = rnd.next() - v.nz2;
                const float v1 = a1 * v.nz1 + g * a1 * v3;
                const float v2 = v.nz2 + g * v1;
                v.nz1 = 2.0f * v1 - v.nz1; v.nz2 = 2.0f * v2 - v.nz2;
                L[i] += v2 * v.nzA; R[i] += v2 * v.nzA;
                v.nzA += v.nzD;
            }
        }
        v.n += len;
        if (v.n >= blockLen) v.n = 0;
        v.t += (float) len / sr;
        if (v.n == 0 && ! v.amp.active()) v.active = false;
    }
};
} // namespace

juce::AudioBuffer<float> AdditiveSynth::renderDry (const Clip& baked, const SynthParams& sp, double sr, double tail)
{
    Synth synth (sp, sr);
    return renderWith (synth, baked, sr, tail);
}
} // namespace arp
