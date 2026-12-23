#include "GrainSynth.h"
#include "Engine/ArpPlayer.h"
#include "Engine/OfflineRenderer.h"
#include <array>
#include <cmath>
#include <map>
#include <memory>

namespace arp
{
namespace
{
constexpr float pi = 3.14159265f, twoPi = 6.283185307f;
constexpr int tableSize = 2048, maxK = 64, numLevels = 7;   // level L holds harmonics up to maxK >> L

struct Noise
{
    uint32_t s = 4242;
    float next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (float) (int32_t) s * (1.0f / 2147483648.0f); }
    float uni() { return 0.5f + 0.5f * next(); }
};

inline float sine (float phase)
{
    static const std::vector<float> t = [] { std::vector<float> v (4097); for (int i = 0; i <= 4096; ++i) v[(size_t) i] = std::sin (twoPi * (float) i / 4096.0f); return v; }();
    phase -= std::floor (phase);
    const float x = phase * 4096.0f;
    const int i = (int) x;
    return t[(size_t) i] + (x - (float) i) * (t[(size_t) i + 1] - t[(size_t) i]);
}

/** A band-limited single-cycle wave with mip levels. The harmonics have the hybrid synth's own amplitudes
    (so the same loudness) and scattered phases (so the grains blend without sharp peaks). */
struct Table
{
    std::array<std::vector<float>, numLevels> level;
    template <typename Amp> static std::shared_ptr<Table> make (Amp amp)
    {
        auto t = std::make_shared<Table>();
        uint32_t h = 999;
        std::array<float, maxK + 1> ph {};
        for (auto& x : ph) { h = h * 1664525u + 1013904223u; x = (float) (h >> 8) / 16777216.0f; }
        for (int L = 0; L < numLevels; ++L)
        {
            auto& v = t->level[(size_t) L];
            v.assign ((size_t) tableSize + 1, 0.0f);
            for (int k = 1; k <= (maxK >> L); ++k)
            {
                const float a = amp (k);
                if (std::abs (a) < 1.0e-5f) continue;
                for (int i = 0; i < tableSize; ++i) v[(size_t) i] += a * sine (ph[(size_t) k] + (float) k * (float) i / (float) tableSize);
            }
            v[(size_t) tableSize] = v[0];
        }
        return t;
    }
    float read (int L, float phase) const
    {
        const auto& v = level[(size_t) L];
        const float x = phase * (float) tableSize;
        const int i = (int) x;
        return v[(size_t) i] + (x - (float) i) * (v[(size_t) i + 1] - v[(size_t) i]);
    }
};

/** The waves of the hybrid synth: Sine, Triangle, Saw, Square, Pulse (25%). */
const Table& waveTable (int wave)
{
    static const std::array<std::shared_ptr<Table>, 5> t {
        Table::make ([] (int k) { return k == 1 ? 1.0f : 0.0f; }),
        Table::make ([] (int k) { return (k % 2) ? 8.0f / (pi * pi * (float) (k * k)) : 0.0f; }),
        Table::make ([] (int k) { return 2.0f / (pi * (float) k); }),
        Table::make ([] (int k) { return (k % 2) ? 4.0f / (pi * (float) k) : 0.0f; }),
        Table::make ([] (int k) { return 4.0f / (pi * (float) k) * std::abs (std::sin (pi * (float) k * 0.25f)); }),
    };
    return *t[(size_t) juce::jlimit (0, 4, wave)];
}

/** A plucked string's spectrum (darker when the string is dull), at the loudness of the hybrid's string. */
const Table& pluckTable (float bright)
{
    static std::map<int, std::shared_ptr<Table>> cache;
    const int key = juce::jlimit (0, 20, (int) std::round (bright * 20.0f));
    auto& t = cache[key];
    if (t == nullptr)
    {
        const float b = (float) key / 20.0f;
        t = Table::make ([b] (int k) { return 0.55f / (float) k * std::exp (-(float) (k - 1) * (1.0f - b) * 0.3f); });
    }
    return *t;
}

// Soprano-ish formants, as in the hybrid synth's choir: A, E, I, O, U (Hz, gains)
const float formants[5][3] = { { 800, 1150, 2900 }, { 400, 1700, 2600 }, { 300, 2100, 2900 }, { 450, 800, 2830 }, { 325, 700, 2530 } };
const float formantGain[5][3] = { { 1.0f, 0.5f, 0.12f }, { 1.0f, 0.3f, 0.12f }, { 1.0f, 0.18f, 0.1f }, { 1.0f, 0.35f, 0.08f }, { 1.0f, 0.25f, 0.05f } };

struct Svf
{
    float ic1 = 0, ic2 = 0;
    float process (float x, float g, float k, float& bp)
    {
        const float a1 = 1.0f / (1.0f + g * (g + k));
        const float v3 = x - ic2;
        const float v1 = a1 * ic1 + g * a1 * v3;
        const float v2 = ic2 + g * v1;
        ic1 = 2.0f * v1 - ic1; ic2 = 2.0f * v2 - ic2;
        bp = v1;
        return v2;
    }
};

enum Src { SrcOsc1, SrcOsc2, SrcSub, SrcFm, SrcPluck, SrcBody, SrcChoir, NumSrc };

struct Grain
{
    bool on = false;
    int src = 0, age = 0, len = 1, atk = 1;
    float phase = 0, inc = 0, amp = 0, gl = 0, gr = 0;
};

constexpr int maxGrains = 64;

struct Voice
{
    bool active = false, held = false;
    int note = 60, level = 0;
    long age = 0;
    float freq = 440, velGain = 1, t = 0, wait = 0, lfoPh = 0, g = 0.1f;
    juce::ADSR amp, flt;
    std::array<Grain, maxGrains> grains;
    Svf filtL, filtR;
    std::array<Svf, 3> choirF;
};

class Synth
{
public:
    Synth (const SynthParams& params, double sampleRate) : p (params), sr ((float) sampleRate)
    {
        nUni = juce::jlimit (1, 7, (int) std::round (p.unisonVoices));
        osc2Ratio = std::pow (2.0f, (p.osc2Semi * 100.0f + p.osc2Detune) / 1200.0f);
        lvl = { p.osc1Level, p.osc2Level, p.subLevel, p.fmLevel, p.pluckLevel * 0.5f, p.pluckLevel * p.pluckBody * 0.3f, p.choirLevel * 1.55f };
        // the cloud: percussive sounds get short grains that open fast, pads long smooth ones
        const bool perc = p.aSustain < 0.25f || (p.pluckLevel + p.fmLevel > p.osc1Level + p.osc2Level + p.choirLevel && p.aSustain < 0.6f);
        percAmt = perc ? 1.0f : 0.0f;
        grainLen = perc ? 0.05f : (p.aAttack > 0.5f ? 0.16f : 0.1f);
        density = perc ? 70.0f : 55.0f;
        const float uni = nUni > 1 ? 1.0f : 0.0f;
        spray = juce::jlimit (0.08f, 1.0f, 0.15f + uni * p.unisonDetune / 50.0f * 0.7f + p.lfoPitch / 50.0f * 0.2f);
        width = juce::jlimit (0.15f, 0.95f, 0.25f + p.unisonSpread * (0.2f + 0.45f * uni));
        shimmer = juce::jlimit (0.0f, 0.6f, 0.07f + (p.aAttack > 0.5f ? 0.12f : 0.0f) + (p.fmLevel > 0.1f ? 0.08f : 0.0f));
        // grains that overlap with scattered phases add up in power: keep the cloud as loud as the oscillators
        const float atkShare = 0.5f - 0.4f * percAmt;
        norm = 1.0f / std::sqrt (juce::jmax (0.3f, density * grainLen * 0.375f * (1.0f - 0.35f * percAmt) * (0.6f + 0.8f * atkShare)));
        master = juce::Decibels::decibelsToGain (p.level) * 0.22f;
        fmDecayCoef = juce::jmax (0.01f, p.fmDecay);
        pluckT60 = 0.6f * (0.3f + p.pluckDecay * 9.0f);   // the string's highs die first: it sounds shorter than its t60
        bodyT60 = 0.6f * (0.2f + p.pluckDecay * 4.0f);
        // the choir's vowel
        const float vowelPos = juce::jlimit (0.0f, 3.999f, p.choirVowel * 4.0f);
        const int v0 = (int) vowelPos;
        const float vf = vowelPos - (float) v0;
        for (int i = 0; i < 3; ++i)
        {
            const float f = formants[v0][i] + vf * (formants[v0 + 1][i] - formants[v0][i]);
            fg[i] = std::tan (pi * juce::jmin (f, sr * 0.45f) / sr);
            fgain[i] = formantGain[v0][i] + vf * (formantGain[v0 + 1][i] - formantGain[v0][i]);
        }
        tables[SrcOsc1] = &waveTable ((int) p.osc1Wave);
        tables[SrcOsc2] = &waveTable ((int) p.osc2Wave);
        tables[SrcSub] = &waveTable (0);
        tables[SrcPluck] = &pluckTable (p.pluckBright);
        tables[SrcChoir] = &waveTable (2);
    }

    void noteOn (int note, float vel)
    {
        Voice* v = nullptr;
        for (auto& x : voices) if (x.active && x.note == note) { v = &x; break; }   // retrigger the same key
        if (v == nullptr) for (auto& x : voices) if (! x.active) { v = &x; break; }
        if (v == nullptr) { long oldest = -1; for (auto& x : voices) if (oldest < 0 || x.age < oldest) { oldest = x.age; v = &x; } }
        start (*v, note, vel);
    }

    void noteOff (int note)
    {
        for (auto& v : voices)
            if (v.active && v.held && v.note == note) { v.held = false; v.amp.noteOff(); v.flt.noteOff(); }
    }

    void render (float* L, float* R, int n) { for (auto& v : voices) if (v.active) renderVoice (v, L, R, n); }

private:
    const SynthParams& p;
    float sr;
    int nUni = 1;
    float osc2Ratio = 1, percAmt = 0, grainLen = 0.1f, density = 55, spray = 0.2f, width = 0.5f, shimmer = 0.1f;
    float norm = 1, master = 1, fmDecayCoef = 1, pluckT60 = 1, bodyT60 = 1;
    std::array<float, NumSrc> lvl {};
    std::array<const Table*, NumSrc> tables {};
    float fg[3] {}, fgain[3] {};
    std::array<Voice, 24> voices;
    long counter = 0;
    Noise rnd;

    void start (Voice& v, int note, float vel)
    {
        v.active = true; v.held = true;
        v.note = note;
        v.age = ++counter;
        v.freq = (float) juce::MidiMessage::getMidiNoteInHertz (note);
        v.velGain = 1.0f - p.velSens + p.velSens * vel;
        v.t = 0;
        v.lfoPh = rnd.uni();
        v.filtL = v.filtR = Svf();
        for (auto& f : v.choirF) f = Svf();
        for (auto& g : v.grains) g.on = false;
        // the mip level: harmonics stay below Nyquist even on shimmer grains a twelfth up
        const float allowed = 0.45f * sr / (v.freq * 3.2f);
        v.level = 0;
        while (v.level < numLevels - 1 && (float) (maxK >> v.level) > allowed) ++v.level;
        v.amp.setSampleRate (sr); v.flt.setSampleRate (sr);
        v.amp.setParameters ({ p.aAttack, p.aDecay, p.aSustain, p.aRelease });
        v.flt.setParameters ({ p.fAttack, p.fDecay, p.fSustain, p.fRelease });
        v.amp.noteOn(); v.flt.noteOn();
        spawnAll (v, true);
        v.wait = sr / density * (0.5f + 0.5f * rnd.uni());
    }

    /** One grain from every source the preset uses. */
    void spawnAll (Voice& v, bool first)
    {
        for (int s = 0; s < NumSrc; ++s) if (lvl[(size_t) s] > 0.001f) spawn (v, s, first);
    }

    void spawn (Voice& v, int src, bool first)
    {
        Grain* g = nullptr;
        for (auto& x : v.grains) if (! x.on) { g = &x; break; }
        if (g == nullptr) return;
        float ratio = 1.0f, amp = lvl[(size_t) src];
        switch (src)
        {
            case SrcOsc2: ratio = osc2Ratio; break;
            case SrcSub:  ratio = 0.5f; break;
            case SrcBody: ratio = 2.756f; amp *= std::exp (-6.9f * v.t / bodyT60); break;
            case SrcPluck: amp *= std::exp (-6.9f * v.t / pluckT60); break;
            case SrcFm:
            {
                // a sideband of the FM pair (carrier +- k * ratio), chosen by its share of the power;
                // the index dies away as the hybrid's does, so bells mellow as they ring
                const float idx = juce::jmax (0.05f, p.fmIndex * 6.0f * std::exp (-6.9f * v.t / fmDecayCoef));
                float w[7], sum = 0;
                float fact = 1;
                for (int k = 0; k <= 3; ++k)
                {
                    if (k > 0) fact *= (float) k;
                    const float a = std::pow (idx * 0.5f, (float) k) / fact;
                    w[k == 0 ? 0 : 2 * k - 1] = a * a;
                    if (k > 0) w[2 * k] = a * a;
                }
                for (auto x : w) sum += x;
                float r = rnd.uni() * sum, acc = 0;
                int pick = 0;
                for (; pick < 6; ++pick) { acc += w[pick]; if (r <= acc) break; }
                const int k = (pick + 1) / 2;
                const float sgn = pick == 0 ? 0.0f : (pick % 2 ? 1.0f : -1.0f);
                ratio = std::abs (1.0f + sgn * (float) k * p.fmRatio);
                if (ratio < 0.1f) ratio = 1.0f;
                break;
            }
            default: break;
        }
        if (amp < 1.0e-4f) return;
        // spray: a little detune (and unison's), and shimmer: some grains an octave or a twelfth up
        float semis = rnd.next() * spray * 0.3f;
        if (src != SrcSub && src != SrcBody)
        {
            const float pick = rnd.uni();
            if (pick < shimmer * 0.55f) semis += 12.0f;
            else if (pick < shimmer * 0.8f) semis += 19.0f;
        }
        const float f = v.freq * ratio * std::pow (2.0f, semis / 12.0f);
        if (f > 0.45f * sr) return;
        g->on = true;
        g->src = src;
        g->inc = f / sr;
        g->phase = rnd.uni();
        g->len = juce::jmax (16, (int) (grainLen * (src == SrcFm ? 1.6f : 1.0f) * (1.0f + rnd.next() * spray * 0.4f) * sr));
        g->atk = juce::jmax (4, (int) ((float) g->len * (0.5f - 0.4f * percAmt)));
        g->age = first ? g->atk : 0;   // the first grain is already open: the note speaks on time
        g->amp = amp * norm * (0.8f + 0.2f * rnd.uni());
        const float pan = juce::jlimit (-1.0f, 1.0f, rnd.next() * width);
        g->gl = std::cos ((pan + 1.0f) * 0.25f * pi);
        g->gr = std::sin ((pan + 1.0f) * 0.25f * pi);
    }

    void renderVoice (Voice& v, float* L, float* R, int n)
    {
        const float k = 2.0f - 1.95f * p.resonance;
        const float keyMul = std::pow (v.freq / 261.6f, p.keyTrack);
        const float spawnEvery = sr / density;
        const float a0 = master * v.velGain;
        for (int s = 0; s < n; ++s)
        {
            const float lfo = sine (v.lfoPh);
            v.lfoPh += p.lfoRate / sr; if (v.lfoPh >= 1.0f) v.lfoPh -= 1.0f;
            const float pitchMul = p.lfoPitch > 0 ? std::pow (2.0f, lfo * p.lfoPitch / 1200.0f) : 1.0f;
            if (--v.wait <= 0)
            {
                spawnAll (v, false);
                v.wait += spawnEvery * (1.0f + rnd.next() * spray * 0.8f);
            }
            float l = 0, r = 0, cl = 0, cr = 0;
            for (auto& g : v.grains)
            {
                if (! g.on) continue;
                float w = g.age < g.atk ? std::sin (0.5f * pi * (float) g.age / (float) g.atk)
                                        : std::cos (0.5f * pi * (float) (g.age - g.atk) / (float) juce::jmax (1, g.len - g.atk));
                w *= w;
                const float x = (g.src == SrcFm || g.src == SrcBody ? sine (g.phase) : tables[(size_t) g.src]->read (v.level, g.phase)) * w * g.amp;
                if (g.src == SrcChoir) { cl += x * g.gl; cr += x * g.gr; }
                else { l += x * g.gl; r += x * g.gr; }
                g.phase += g.inc * pitchMul; if (g.phase >= 1.0f) g.phase -= 1.0f;
                if (++g.age >= g.len) g.on = false;
            }
            float mono = 0;
            if (p.noiseLevel > 0.001f) mono += p.noiseLevel * 0.5f * rnd.next();
            if (lvl[SrcChoir] > 0.001f)
            {
                // the cloud and a breath through the vowel's formants
                const float src = 0.5f * (cl + cr) + lvl[SrcChoir] * p.choirBreath * rnd.next();
                float sum = 0;
                for (int i = 0; i < 3; ++i) { float bp; v.choirF[(size_t) i].process (src, fg[i], 0.12f, bp); sum += bp * fgain[i]; }
                const float side = 0.5f * (cl - cr);
                l += sum + side * 0.5f; r += sum - side * 0.5f;
            }
            l += mono; r += mono;
            const float fe = v.flt.getNextSample();
            if ((s & 15) == 0)
            {
                const float env = std::pow (2.0f, p.filterEnv * fe * 6.0f);
                const float lfoF = std::pow (2.0f, lfo * p.lfoFilter * 2.0f);
                v.g = std::tan (pi * juce::jlimit (30.0f, sr * 0.45f, p.cutoff * keyMul * env * lfoF) / sr);
            }
            float bp;
            l = v.filtL.process (l, v.g, k, bp);
            r = v.filtR.process (r, v.g, k, bp);
            const float a = v.amp.getNextSample() * (1.0f - p.lfoAmp * 0.5f * (1.0f + lfo)) * a0;
            L[s] += l * a;
            R[s] += r * a;
            if (! v.amp.isActive()) { v.active = false; break; }
        }
        v.t += (float) n / sr;
        // a plucked or struck sound that has rung away ends its voice
        if (v.active && v.t > 0.5f && p.aSustain < 0.001f && ! v.amp.isActive()) v.active = false;
    }
};
} // namespace

juce::AudioBuffer<float> GrainSynth::renderDry (const Clip& baked, const SynthParams& sp, double sr, double tail)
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
