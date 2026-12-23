#include "FmSynth.h"
#include "SynthCommon.h"
#include <array>
#include <vector>

namespace arp
{
namespace
{
using namespace synthcommon;

inline float fsin (float phase)   // phase in cycles
{
    static const std::vector<float> t = [] { std::vector<float> v (4097); for (int i = 0; i <= 4096; ++i) v[(size_t) i] = std::sin (twoPi * (float) i / 4096.0f); return v; }();
    phase -= std::floor (phase);
    const float x = phase * 4096.0f;
    const int i = (int) x;
    return t[(size_t) i] + (x - (float) i) * (t[(size_t) i + 1] - t[(size_t) i]);
}

/** A carrier and its modulator (with feedback). */
struct Pair
{
    float cRatio = 1, mRatio = 1, index = 0, fb = 0, level = 0;
    float idxT = 0;      // > 0: the index dies away over this time (s)
    float ampT = 0;      // > 0: the pair rings away (t60, s)
    bool bright = true;  // follows the filter's brightness
    float detune = 1, pl = 0.7f, pr = 0.7f;
    float cPh = 0, mPh = 0, prev = 0;
};

struct Voice
{
    bool active = false, held = false;
    int note = 60;
    long age = 0;
    float freq = 440, vel = 0.8f, velGain = 1, t = 0, lfoPh = 0;
    float bright = 1, lpCoef = 1, lpL = 0, lpR = 0;
    Env amp, flt;
    std::vector<Pair> pairs;
    std::vector<float> lv, dlv, idx;   // per pair, per block
};

class Synth
{
public:
    Synth (const SynthParams& params, double sampleRate) : p (params), sr ((float) sampleRate)
    {
        osc2Ratio = std::pow (2.0f, (p.osc2Semi * 100.0f + p.osc2Detune) / 1200.0f);
        master = juce::Decibels::decibelsToGain (p.level) * 0.22f * 1.45f;   // level-matched with the hybrid synth
        vowel (p.choirVowel, fF, fG);
        copies = juce::jlimit (1, 3, (int) std::round (p.unisonVoices));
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
    float sr;
    float osc2Ratio = 1, master = 1;
    int copies = 1;
    float fF[3] {}, fG[3] {};
    std::array<Voice, 24> voices;
    long counter = 0;
    Noise rnd;

    /** An oscillator as FM: feedback makes a saw, a 2:1 modulator a square, 3:1 a pulse. */
    void addWave (Voice& v, int wave, float ratio, float level)
    {
        static const float mR[5]  = { 1.0f, 1.0f, 1.0f, 2.0f, 3.0f };
        static const float ix[5]  = { 0.0f, 0.35f, 0.9f, 1.1f, 1.3f };
        static const float fb[5]  = { 0.0f, 0.0f, 0.75f, 0.0f, 0.2f };
        static const float gn[5]  = { 1.0f, 0.82f, 0.82f, 1.3f, 1.15f };   // the hybrid wave's loudness
        const int w = juce::jlimit (0, 4, wave);
        for (int c = 0; c < copies; ++c)
        {
            Pair q;
            q.cRatio = ratio; q.mRatio = mR[w]; q.index = ix[w]; q.fb = fb[w];
            q.level = level * gn[w] / std::sqrt ((float) copies);
            const float pos = copies == 1 ? 0.0f : (float) c / (float) (copies - 1) * 2.0f - 1.0f;
            q.detune = std::pow (2.0f, (pos * p.unisonDetune + rnd.next() * 1.0f) / 1200.0f);
            place (q, pos * p.unisonSpread);
            v.pairs.push_back (q);
        }
    }

    void place (Pair& q, float pan)
    {
        pan = juce::jlimit (-1.0f, 1.0f, pan + rnd.next() * 0.1f);
        q.pl = std::cos ((pan + 1.0f) * 0.25f * pi);
        q.pr = std::sin ((pan + 1.0f) * 0.25f * pi);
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
        v.pairs.clear();
        if (p.osc1Level > 0.001f) addWave (v, (int) p.osc1Wave, 1.0f, p.osc1Level);
        if (p.osc2Level > 0.001f) addWave (v, (int) p.osc2Wave, osc2Ratio, p.osc2Level);
        if (p.subLevel > 0.001f) { Pair q; q.cRatio = 0.5f; q.level = p.subLevel; q.bright = false; place (q, 0); v.pairs.push_back (q); }
        if (p.fmLevel > 0.001f)
        {
            Pair q;
            q.mRatio = p.fmRatio; q.index = p.fmIndex * 6.0f; q.fb = p.fmFeedback * 0.8f;
            q.idxT = juce::jmax (0.01f, p.fmDecay) / 6.9f; q.level = p.fmLevel * 2.2f; q.bright = false;   // the index decays as the hybrid's
            place (q, 0);
            v.pairs.push_back (q);
        }
        if (p.pluckLevel > 0.001f)
        {
            // an electric-piano style tine: a 1:1 pair whose index falls fast, and a bright 14:1 "tine" ping
            const float t60 = 0.3f + p.pluckDecay * 9.0f;
            Pair a; a.mRatio = 1.0f; a.index = 0.6f + 2.2f * p.pluckBright; a.idxT = 0.08f + 0.5f * p.pluckDecay;
            a.ampT = t60 * 0.6f; a.level = p.pluckLevel * 0.3f; a.bright = false; place (a, 0); v.pairs.push_back (a);
            Pair b; b.mRatio = 14.0f; b.index = 0.5f * p.pluckBright; b.idxT = 0.03f;
            b.ampT = 0.25f; b.level = p.pluckLevel * 0.14f * p.pluckBright; b.bright = false; place (b, 0); v.pairs.push_back (b);
            if (p.pluckBody > 0.001f)
            {
                Pair c; c.cRatio = 2.756f; c.mRatio = 1.0f; c.index = 0.3f; c.idxT = 0.2f;
                c.ampT = 0.2f + p.pluckDecay * 4.0f; c.level = p.pluckLevel * p.pluckBody * 0.5f; c.bright = false; place (c, 0); v.pairs.push_back (c);
            }
        }
        if (p.choirLevel > 0.001f)
        {
            // FM formants: carriers on the harmonics nearest the vowel's formants, all driven by the fundamental
            for (int i = 0; i < 3; ++i)
            {
                Pair q;
                q.cRatio = juce::jmax (1.0f, std::round (fF[i] / v.freq));
                if (q.cRatio * v.freq > 0.4f * sr) continue;
                q.mRatio = 1.0f; q.index = 0.9f; q.level = p.choirLevel * fG[i] * 1.6f; q.bright = false;
                place (q, (float) (i - 1) * 0.3f);
                v.pairs.push_back (q);
            }
        }
        // drop pairs whose carrier is above Nyquist; start the phases
        std::vector<Pair> keep;
        for (auto& q : v.pairs) if (q.cRatio * v.freq < 0.45f * sr) { q.cPh = rnd.uni(); q.mPh = rnd.uni(); keep.push_back (q); }
        v.pairs.swap (keep);
        v.lv.assign (v.pairs.size(), 0.0f);
        v.dlv.assign (v.pairs.size(), 0.0f);
        v.idx.assign (v.pairs.size(), 0.0f);
        if (! retrigger) { v.amp.v = 0; v.flt.v = 0; v.lpL = v.lpR = 0; }
        v.amp.set (p.aAttack, p.aDecay, p.aSustain, p.aRelease, sr);
        v.flt.set (p.fAttack, p.fDecay, p.fSustain, p.fRelease, sr);
        v.amp.on(); v.flt.on();
    }

    void renderVoice (Voice& v, float* L, float* R, int n)
    {
        const float dt = (float) n / sr;
        const float lfo = fsin (v.lfoPh);
        v.lfoPh += p.lfoRate * dt; if (v.lfoPh >= 1.0f) v.lfoPh -= 1.0f;
        const float pitchMul = p.lfoPitch > 0 ? std::pow (2.0f, lfo * p.lfoPitch / 1200.0f) : 1.0f;
        const float fe = v.flt.skip (n);
        const float keyMul = std::pow (v.freq / 261.6f, p.keyTrack);
        const float fc = juce::jlimit (30.0f, sr * 0.45f, p.cutoff * keyMul * std::pow (2.0f, p.filterEnv * fe * 6.0f) * std::pow (2.0f, lfo * p.lfoFilter * 2.0f));
        // the filter becomes brightness: how far the modulators reach (and a gentle low-pass after)
        const float bright = std::pow (juce::jlimit (0.12f, 1.6f, fc / (v.freq * 6.0f)), 0.7f) * (0.65f + 0.5f * v.vel);
        v.lpCoef = 1.0f - std::exp (-twoPi * juce::jmin (0.45f * sr, fc * 1.8f) / sr);
        const float trem = 1.0f - p.lfoAmp * 0.5f * (1.0f + lfo);
        for (size_t k = 0; k < v.pairs.size(); ++k)
        {
            auto& q = v.pairs[k];
            float lvl = q.level * trem;
            if (q.ampT > 0) lvl *= std::exp (-6.9f * v.t / q.ampT);
            v.dlv[k] = (lvl - v.lv[k]) / (float) n;
            float ix = q.index * (q.bright ? bright : (0.75f + 0.35f * v.vel));
            if (q.idxT > 0) ix *= std::exp (-v.t / q.idxT) * 0.85f + 0.15f;
            v.idx[k] = ix * (1.0f / twoPi);
        }
        const float g = master * v.velGain;
        for (int i = 0; i < n; ++i)
        {
            const float a = v.amp.next() * g;
            float l = 0, r = 0;
            for (size_t k = 0; k < v.pairs.size(); ++k)
            {
                auto& q = v.pairs[k];
                const float f = v.freq * q.detune * pitchMul;
                float out;
                if (v.idx[k] > 1.0e-5f)
                {
                    const float m = fsin (q.mPh + q.fb * q.prev * 0.25f);
                    q.prev = m;
                    out = fsin (q.cPh + v.idx[k] * twoPi * m);
                    q.mPh += f * q.mRatio / sr; if (q.mPh >= 1.0f) q.mPh -= 1.0f;
                }
                else out = fsin (q.cPh);
                q.cPh += f * q.cRatio / sr; if (q.cPh >= 1.0f) q.cPh -= 1.0f;
                out *= v.lv[k];
                v.lv[k] += v.dlv[k];
                l += out * q.pl; r += out * q.pr;
            }
            if (p.noiseLevel > 0.001f) { const float nz = p.noiseLevel * 0.35f * rnd.next(); l += nz; r += nz; }
            v.lpL += v.lpCoef * (l - v.lpL);
            v.lpR += v.lpCoef * (r - v.lpR);
            L[i] += v.lpL * a;
            R[i] += v.lpR * a;
        }
        v.t += dt;
        if (! v.amp.active()) v.active = false;
    }
};
} // namespace

juce::AudioBuffer<float> FmSynth::renderDry (const Clip& baked, const SynthParams& sp, double sr, double tail)
{
    Synth synth (sp, sr);
    return renderWith (synth, baked, sr, tail);
}
} // namespace arp
