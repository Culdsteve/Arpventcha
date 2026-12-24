#include "WavetableSynth.h"
#include "SynthCommon.h"
#include <juce_dsp/juce_dsp.h>
#include <array>
#include <memory>
#include <vector>

namespace arp
{
namespace
{
using namespace synthcommon;

constexpr int tableOrder = 11, tableSize = 1 << tableOrder, numFrames = 8, numLevels = 10;

/** One family: numFrames frames, each with numLevels band limits (level k keeps harmonics up to 512 >> k... ). */
struct Family
{
    std::vector<float> data;   // [frame][level][tableSize + 1]
    const float* table (int frame, int level) const { return data.data() + ((size_t) frame * numLevels + (size_t) level) * (tableSize + 1); }
};

enum FamilyId { famSine, famOrgan, famSaw, famSquare, famPulse, famBell, famPluck, famVocal, numFamilies };

/** Harmonic amplitude of harmonic h (1-based) in frame f (0..1) of a family. */
float harmonic (int fam, int h, float f)
{
    const float hf = (float) h;
    auto formant = [hf] (float base, float centre, float width) { const float x = (hf * base - centre) / width; return std::exp (-x * x); };
    switch (fam)
    {
        case famSine:    // sine, gaining glassy upper partials (3rd, 5th, octaves)
            return h == 1 ? 1.0f : (h == 2 || h == 4 || h == 8 ? f * 0.5f / std::sqrt (hf) : (h == 3 || h == 5 ? f * f * 0.35f / hf : 0.0f));
        case famOrgan:   // a soft flute growing into drawbar organ
        {
            static const float bars[] = { 1, 0.8f, 0.6f, 0.7f, 0, 0.5f, 0, 0.55f, 0, 0, 0, 0.35f, 0, 0, 0, 0.3f };
            if (h > 16) return 0.0f;
            return h == 1 ? 1.0f : bars[h - 1] * f + (h == 2 ? 0.2f : 0.0f);
        }
        case famSaw:     // a dark, rolled-off saw brightening to a full saw, then a hollow, vowel-like saw
        {
            const float saw = 1.0f / hf;
            if (f < 0.5f) return saw * std::exp (-hf * (0.5f - f) * 0.3f);
            const float u = (f - 0.5f) * 2.0f;
            return saw * (1.0f - 0.7f * u + 1.6f * u * formant (1.0f, 5.0f + 9.0f * u, 2.5f + 2.0f * u));
        }
        case famSquare:  // a soft square becoming a metallic, bell-like spectrum (odd partials, then stretched ones)
            if (h % 2 == 1) return (1.0f / hf) * std::exp (-hf * (1.0f - f) * 0.08f);
            return f * f * 0.4f / hf * (h % 4 == 0 ? 1.0f : 0.3f);
        case famPulse:   // pulse width sweeping from 50% to 10%
        {
            const float w = 0.5f - 0.4f * f;
            return std::abs (std::sin (3.14159265f * hf * w)) * 2.0f / (3.14159265f * hf) * 1.4f;
        }
        case famBell:    // bright, bell-like harmonic clusters at frame 1 down to a pure tone at 0
        {
            if (h == 1) return 1.0f;
            const float cl = formant (1.0f, 3.5f, 0.8f) + 0.7f * formant (1.0f, 7.0f, 1.0f) + 0.4f * formant (1.0f, 11.0f, 1.2f);
            return cl * f * 0.8f;
        }
        case famPluck:   // a string from bright pick (1) to soft (0)
            return (1.0f / hf) * std::exp (-hf / (1.5f + 20.0f * f * f)) * (1.0f + 0.4f * std::sin (hf * 1.7f));
        case famVocal:   // vowels A E I O U across the frames, on a 130 Hz voice
        {
            float fr[3], g[3];
            vowel (f, fr, g);
            const float base = 130.0f;
            float a = 0.06f / std::sqrt (hf);
            for (int i = 0; i < 3; ++i) { const float x = (hf * base - fr[i]) / (fr[i] * 0.12f + 40.0f); a += g[i] * std::exp (-x * x); }
            return a / std::sqrt (hf) * 1.5f;
        }
        default: return h == 1 ? 1.0f : 0.0f;
    }
}

const Family& family (int fam)
{
    static std::array<std::unique_ptr<Family>, numFamilies> cache;
    auto& slot = cache[(size_t) fam];
    if (slot) return *slot;
    slot = std::make_unique<Family>();
    slot->data.assign ((size_t) numFrames * numLevels * (tableSize + 1), 0.0f);
    juce::dsp::FFT fft (tableOrder);
    std::vector<float> buf ((size_t) tableSize * 2);
    for (int fr = 0; fr < numFrames; ++fr)
    {
        const float f = (float) fr / (float) (numFrames - 1);
        float norm = 0;
        for (int lv = 0; lv < numLevels; ++lv)
        {
            const int maxH = juce::jmax (1, (tableSize / 2 - 1) >> lv);   // level 0: 1023 harmonics ... level 9: 1
            std::fill (buf.begin(), buf.end(), 0.0f);
            for (int h = 1; h <= maxH; ++h)
            {
                const float a = harmonic (fam, h, f);
                // sine phase: X[h] = -i * a * N / 2
                buf[(size_t) h * 2 + 1] = -a * 0.5f;
                buf[(size_t) (tableSize - h) * 2 + 1] = a * 0.5f;
            }
            fft.performRealOnlyInverseTransform (buf.data());
            auto* t = slot->data.data() + ((size_t) fr * numLevels + (size_t) lv) * (tableSize + 1);
            for (int i = 0; i < tableSize; ++i) t[i] = buf[(size_t) i];
            t[tableSize] = t[0];
            if (lv == 0) { for (int i = 0; i < tableSize; ++i) norm = juce::jmax (norm, std::abs (t[i])); }
            const float g = norm > 0 ? 1.0f / norm : 1.0f;
            for (int i = 0; i <= tableSize; ++i) t[i] *= g;
        }
    }
    return *slot;
}

inline float readTable (const float* t, float ph)
{
    const float x = ph * (float) tableSize;
    const int i = (int) x;
    return t[i] + (x - (float) i) * (t[i + 1] - t[i]);
}

/** One wavetable oscillator layer. */
struct Layer
{
    const Family* fam = nullptr;
    float ratio = 1, detune = 1, level = 0, pl = 0.7f, pr = 0.7f, phase = 0;
    float posBase = 0.3f, posEnv = 0.5f;   // frame position and how far the filter envelope / LFO move it
    float posT = 0;                        // > 0: the position falls to posBase over this time (bell, pluck)
    float ampT = 0;                        // > 0: the layer rings away (t60)
    bool filtered = true;
};

struct Voice
{
    bool active = false, held = false;
    int note = 60;
    long age = 0;
    float freq = 440, vel = 0.8f, velGain = 1, t = 0, lfoPh = 0;
    Env amp, flt;
    std::vector<Layer> layers;
    float ic1L = 0, ic2L = 0, ic1R = 0, ic2R = 0;   // the low-pass
    float nz1 = 0, nz2 = 0;
};

class Synth
{
public:
    Synth (const SynthParams& params, double sampleRate) : p (params), sr ((float) sampleRate)
    {
        osc2Ratio = std::pow (2.0f, (p.osc2Semi * 100.0f + p.osc2Detune) / 1200.0f);
        master = juce::Decibels::decibelsToGain (p.level) * 0.22f * 1.4f;   // level-matched with the hybrid synth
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
            for (int s = 0; s < n && v.active; s += 32) renderVoice (v, L + s, R + s, juce::jmin (32, n - s));
    }

private:
    const SynthParams& p;
    float sr, osc2Ratio = 1, master = 1;
    int copies = 1;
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
        static const int fams[5] = { famSine, famOrgan, famSaw, famSquare, famPulse };
        static const float gain[5] = { 1.0f, 0.85f, 0.95f, 0.9f, 0.9f };
        for (int c = 0; c < copies; ++c)
        {
            Layer q;
            q.fam = &family (fams[juce::jlimit (0, 4, wave)]);
            q.ratio = ratio;
            q.level = level * gain[juce::jlimit (0, 4, wave)] / std::sqrt ((float) copies);
            const float pos = copies == 1 ? 0.0f : (float) c / (float) (copies - 1) * 2.0f - 1.0f;
            q.detune = std::pow (2.0f, (pos * p.unisonDetune + rnd.next() * 1.5f) / 1200.0f);
            // the cutoff sets where on the table the sound sits: dark presets use the early frames
            q.posBase = juce::jlimit (0.0f, 1.0f, std::log2 (juce::jmax (60.0f, p.cutoff) / 150.0f) / 7.0f);
            q.posEnv = 0.5f;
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
        if (p.subLevel > 0.001f) { Layer q; q.fam = &family (famSine); q.ratio = 0.5f; q.level = p.subLevel; q.posBase = 0; q.posEnv = 0; q.filtered = false; place (q, 0); v.layers.push_back (q); }
        if (p.fmLevel > 0.001f)
        {
            Layer q; q.fam = &family (famBell);
            q.ratio = 1.0f; q.level = p.fmLevel * 2.6f;
            q.posBase = 0.05f; q.posEnv = juce::jlimit (0.1f, 1.0f, p.fmIndex * 1.6f); q.posT = juce::jmax (0.02f, p.fmDecay);
            q.filtered = false; place (q, 0); v.layers.push_back (q);
            if (p.fmRatio > 1.5f)   // the bell's own overtone at the FM ratio
            {
                Layer o = q; o.fam = &family (famSine); o.ratio = std::round (p.fmRatio * 2.0f) * 0.5f; o.level = p.fmLevel * p.fmIndex * 0.8f;
                o.posBase = 0; o.posEnv = 0; o.ampT = juce::jmax (0.05f, p.fmDecay); place (o, 0.3f); v.layers.push_back (o);
            }
        }
        if (p.pluckLevel > 0.001f)
        {
            const float t60 = 0.3f + p.pluckDecay * 9.0f;
            Layer q; q.fam = &family (famPluck);
            q.level = p.pluckLevel * 0.35f;
            q.posBase = 0.05f; q.posEnv = 0.3f + 0.7f * p.pluckBright; q.posT = t60 * 0.15f; q.ampT = t60 * 0.6f;
            q.filtered = false; place (q, 0); v.layers.push_back (q);
            if (p.pluckBody > 0.001f)
            {
                Layer b = q; b.fam = &family (famSine); b.ratio = 2.756f; b.level = p.pluckLevel * p.pluckBody * 0.4f;
                b.posBase = 0; b.posEnv = 0; b.posT = 0; b.ampT = 0.2f + p.pluckDecay * 3.0f; v.layers.push_back (b);
            }
        }
        if (p.choirLevel > 0.001f)
        {
            for (int c = 0; c < juce::jmax (1, copies); ++c)
            {
                Layer q; q.fam = &family (famVocal);
                q.level = p.choirLevel * 2.8f / std::sqrt ((float) juce::jmax (1, copies));
                q.posBase = p.choirVowel; q.posEnv = 0; q.filtered = false;
                q.detune = std::pow (2.0f, ((float) c - 1.0f) * 6.0f / 1200.0f);
                place (q, ((float) c - 1.0f) * 0.5f);
                v.layers.push_back (q);
            }
        }
        for (auto& q : v.layers) q.phase = rnd.uni();
        if (! retrigger) { v.amp.v = 0; v.flt.v = 0; v.ic1L = v.ic2L = v.ic1R = v.ic2R = 0; }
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
        // TPT state-variable low-pass (the hybrid synth's damping)
        const float g = std::tan (pi * fc / sr), k = 2.0f - 1.95f * p.resonance;
        const float a1 = 1.0f / (1.0f + g * (g + k)), a2 = g * a1, a3 = g * a2;
        const float trem = 1.0f - p.lfoAmp * 0.5f * (1.0f + lfo);
        // mip level: the highest harmonic must stay under Nyquist
        struct Read { const float* t0; const float* t1; float mix, inc, lvl0, lvl1; };
        std::vector<Read> reads (v.layers.size());
        for (size_t i = 0; i < v.layers.size(); ++i)
        {
            auto& q = v.layers[i];
            const float f = v.freq * q.ratio * q.detune * pitchMul;
            const float maxH = sr * 0.5f / juce::jmax (1.0f, f);
            int level = 0;
            while (level < numLevels - 1 && (float) ((tableSize / 2 - 1) >> level) > maxH) ++level;
            float pos = q.posBase;
            if (q.posT > 0) pos += q.posEnv * std::exp (-v.t / q.posT);
            else pos += q.posEnv * (p.filterEnv * fe * 0.8f + lfo * p.lfoFilter * 0.5f);
            pos = juce::jlimit (0.0f, 0.9999f, pos) * (float) (numFrames - 1);
            const int fr = (int) pos;
            float lvl = q.level * trem;
            if (q.ampT > 0) lvl *= std::exp (-6.9f * v.t / q.ampT);
            reads[i] = { q.fam->table (fr, level), q.fam->table (juce::jmin (numFrames - 1, fr + 1), level), pos - (float) fr, f / sr, lvl, lvl };
        }
        const float gain = master * v.velGain;
        const bool noise = p.noiseLevel > 0.001f || p.choirBreath * p.choirLevel > 0.001f;
        const float nzLevel = p.noiseLevel * 0.3f + p.choirLevel * p.choirBreath * 0.15f;
        for (int s = 0; s < n; ++s)
        {
            const float a = v.amp.next() * gain;
            float fl = 0, fr = 0, dl = 0, dr = 0;
            for (size_t i = 0; i < v.layers.size(); ++i)
            {
                auto& q = v.layers[i];
                auto& r = reads[i];
                const float x0 = readTable (r.t0, q.phase), x1 = readTable (r.t1, q.phase);
                const float x = (x0 + r.mix * (x1 - x0)) * r.lvl0;
                q.phase += r.inc; if (q.phase >= 1.0f) q.phase -= 1.0f;
                if (q.filtered) { fl += x * q.pl; fr += x * q.pr; }
                else { dl += x * q.pl; dr += x * q.pr; }
            }
            if (noise) { const float z = rnd.next() * nzLevel; fl += z; fr += z; }
            // filter the oscillators (the bell, pluck, sub and choir tables carry their own brightness)
            auto svf = [&] (float x, float& ic1, float& ic2)
            {
                const float v3 = x - ic2, v1 = a1 * ic1 + a2 * v3, v2 = ic2 + a2 * ic1 + a3 * v3;
                ic1 = 2.0f * v1 - ic1; ic2 = 2.0f * v2 - ic2;
                return v2;
            };
            const float yl = svf (fl, v.ic1L, v.ic2L), yr = svf (fr, v.ic1R, v.ic2R);
            L[s] += (yl + dl) * a;
            R[s] += (yr + dr) * a;
        }
        v.t += dt;
        if (! v.amp.active()) v.active = false;
    }
};
} // namespace

juce::AudioBuffer<float> WavetableSynth::renderDry (const Clip& baked, const SynthParams& sp, double sr, double tail)
{
    Synth synth (sp, sr);
    return renderWith (synth, baked, sr, tail);
}
} // namespace arp
