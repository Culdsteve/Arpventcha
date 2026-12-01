#include "HybridSynth.h"

namespace arp
{
using P = ParamDesc<SynthParams>;

const std::vector<P>& SynthParams::descriptors()
{
    static const juce::StringArray waves { "Sine", "Triangle", "Saw", "Square", "Pulse" };
    static const std::vector<P> d {
        { "s_osc1Wave",  "Osc1 Wave",   0, 4, 2, 0, waves, false, &SynthParams::osc1Wave },
        { "s_osc1Level", "Osc1 Level",  0, 1, 0.7f, 0, {}, false, &SynthParams::osc1Level },
        { "s_osc2Wave",  "Osc2 Wave",   0, 4, 2, 0, waves, false, &SynthParams::osc2Wave },
        { "s_osc2Level", "Osc2 Level",  0, 1, 0.4f, 0, {}, false, &SynthParams::osc2Level },
        { "s_osc2Semi",  "Osc2 Semi",  -24, 24, 0, 0, {}, false, &SynthParams::osc2Semi, " st" },
        { "s_osc2Detune","Osc2 Detune",-50, 50, 7, 0, {}, false, &SynthParams::osc2Detune, " ct" },
        { "s_subLevel",  "Sub Level",   0, 1, 0, 0, {}, false, &SynthParams::subLevel },
        { "s_noise",     "Noise",       0, 1, 0, 0, {}, false, &SynthParams::noiseLevel },
        { "s_uniVoices", "Unison Voices", 1, 7, 3, 0, {}, false, &SynthParams::unisonVoices },
        { "s_uniDetune", "Unison Detune", 0, 50, 12, 0, {}, false, &SynthParams::unisonDetune, " ct" },
        { "s_uniSpread", "Unison Spread", 0, 1, 0.7f, 0, {}, false, &SynthParams::unisonSpread },
        { "s_fmLevel",   "FM Level",    0, 1, 0, 0, {}, false, &SynthParams::fmLevel },
        { "s_fmRatio",   "FM Ratio",    0.5f, 12, 2, 3.0f, {}, false, &SynthParams::fmRatio },
        { "s_fmIndex",   "FM Index",    0, 1, 0.3f, 0, {}, false, &SynthParams::fmIndex },
        { "s_fmDecay",   "FM Decay",    0.02f, 8, 1, 1.0f, {}, false, &SynthParams::fmDecay, " s" },
        { "s_fmFeedback","FM Feedback", 0, 1, 0, 0, {}, false, &SynthParams::fmFeedback },
        { "s_pluckLevel","Pluck Level", 0, 1, 0, 0, {}, false, &SynthParams::pluckLevel },
        { "s_pluckBright","Pluck Bright",0, 1, 0.6f, 0, {}, false, &SynthParams::pluckBright },
        { "s_pluckDecay","Pluck Decay", 0, 1, 0.9f, 0, {}, false, &SynthParams::pluckDecay },
        { "s_pluckBody", "Pluck Bar/Body", 0, 1, 0, 0, {}, false, &SynthParams::pluckBody },
        { "s_choirLevel","Choir Level", 0, 1, 0, 0, {}, false, &SynthParams::choirLevel },
        { "s_choirVowel","Choir Vowel", 0, 1, 0.2f, 0, {}, false, &SynthParams::choirVowel },
        { "s_choirBreath","Choir Breath",0, 1, 0.2f, 0, {}, false, &SynthParams::choirBreath },
        { "s_cutoff",    "Cutoff",      40, 18000, 3000, 1500, {}, false, &SynthParams::cutoff, " Hz" },
        { "s_reso",      "Resonance",   0, 1, 0.2f, 0, {}, false, &SynthParams::resonance },
        { "s_fEnv",      "Filter Env",  -1, 1, 0.3f, 0, {}, false, &SynthParams::filterEnv },
        { "s_keyTrack",  "Key Track",   0, 1, 0.5f, 0, {}, false, &SynthParams::keyTrack },
        { "s_fA",        "Filter Attack",  0.001f, 10, 0.5f, 1.0f, {}, false, &SynthParams::fAttack, " s" },
        { "s_fD",        "Filter Decay",   0.01f, 10, 1.5f, 1.5f, {}, false, &SynthParams::fDecay, " s" },
        { "s_fS",        "Filter Sustain", 0, 1, 0.4f, 0, {}, false, &SynthParams::fSustain },
        { "s_fR",        "Filter Release", 0.01f, 12, 2, 2.0f, {}, false, &SynthParams::fRelease, " s" },
        { "s_aA",        "Attack",      0.001f, 10, 0.8f, 1.0f, {}, false, &SynthParams::aAttack, " s" },
        { "s_aD",        "Decay",       0.01f, 10, 1, 1.5f, {}, false, &SynthParams::aDecay, " s" },
        { "s_aS",        "Sustain",     0, 1, 0.8f, 0, {}, false, &SynthParams::aSustain },
        { "s_aR",        "Release",     0.01f, 15, 3, 2.5f, {}, false, &SynthParams::aRelease, " s" },
        { "s_lfoRate",   "LFO Rate",    0.01f, 12, 0.3f, 1.0f, {}, false, &SynthParams::lfoRate, " Hz" },
        { "s_lfoPitch",  "LFO > Pitch", 0, 50, 3, 0, {}, false, &SynthParams::lfoPitch, " ct" },
        { "s_lfoFilter", "LFO > Filter",0, 1, 0.15f, 0, {}, false, &SynthParams::lfoFilter },
        { "s_lfoAmp",    "LFO > Amp",   0, 1, 0, 0, {}, false, &SynthParams::lfoAmp },
        { "s_velSens",   "Velocity",    0, 1, 0.6f, 0, {}, false, &SynthParams::velSens },
        { "s_level",     "Synth Level", -36, 6, -6, 0, {}, false, &SynthParams::level, " dB" },
    };
    return d;
}

namespace
{
struct SynthSound : juce::SynthesiserSound
{
    bool appliesToNote (int) override { return true; }
    bool appliesToChannel (int) override { return true; }
};

inline float polyBlep (float t, float dt)
{
    if (t < dt)       { t /= dt; return t + t - t * t - 1.0f; }
    if (t > 1.0f - dt){ t = (t - 1.0f) / dt; return t * t + t + t + 1.0f; }
    return 0.0f;
}

inline float osc (int wave, float ph, float dt)
{
    switch (wave)
    {
        case 0: return std::sin (ph * juce::MathConstants<float>::twoPi);
        case 1: return 1.0f - 4.0f * std::abs (ph - 0.5f);
        case 2: return (2.0f * ph - 1.0f) - polyBlep (ph, dt);
        case 3:
        {
            float v = ph < 0.5f ? 1.0f : -1.0f;
            v += polyBlep (ph, dt);
            float p2 = ph + 0.5f; if (p2 >= 1.0f) p2 -= 1.0f;
            return v - polyBlep (p2, dt);
        }
        default:
        {
            float v = ph < 0.25f ? 1.0f : -1.0f;
            v += polyBlep (ph, dt);
            float p2 = ph + 0.75f; if (p2 >= 1.0f) p2 -= 1.0f;
            return v - polyBlep (p2, dt) - 0.5f;
        }
    }
}

struct Svf
{
    float ic1 = 0, ic2 = 0;
    void reset() { ic1 = ic2 = 0; }
    // returns lowpass; bp via out param
    inline float process (float x, float g, float k, float& bp)
    {
        const float a1 = 1.0f / (1.0f + g * (g + k));
        const float v3 = x - ic2;
        const float v1 = a1 * ic1 + g * a1 * v3;
        const float v2 = ic2 + g * v1;
        ic1 = 2.0f * v1 - ic1;
        ic2 = 2.0f * v2 - ic2;
        bp = v1;
        return v2;
    }
};

struct KsString
{
    std::vector<float> buf;
    int write = 0;
    float delay = 100, lp = 0, fb = 0.99f, damp = 0.5f;
    void init (int maxLen) { buf.assign ((size_t) maxLen, 0.0f); }
    void excite (float freq, double sr, float bright, float decaySec, juce::Random& r)
    {
        delay = juce::jlimit (2.0f, (float) buf.size() - 2.0f, (float) (sr / juce::jmax (8.0f, freq)));
        std::fill (buf.begin(), buf.end(), 0.0f);
        float s = 0;
        const int n = (int) delay;
        const float a = 0.15f + bright * 0.85f;
        for (int i = 0; i < n; ++i)
        {
            s += a * ((r.nextFloat() * 2.0f - 1.0f) - s);
            buf[(size_t) ((write - n + i + (int) buf.size() * 2) % (int) buf.size())] = s;
        }
        damp = 0.2f + bright * 0.75f;
        fb = std::pow (0.001f, 1.0f / juce::jmax (1.0f, decaySec * freq));
        lp = 0;
    }
    inline float tick()
    {
        const int size = (int) buf.size();
        float rp = (float) write - delay;
        while (rp < 0) rp += (float) size;
        const int i0 = (int) rp;
        const float fr = rp - (float) i0;
        const float y = buf[(size_t) i0] + fr * (buf[(size_t) ((i0 + 1) % size)] - buf[(size_t) i0]);
        lp += damp * (y - lp);
        buf[(size_t) write] = lp * fb;
        write = (write + 1) % size;
        return y;
    }
};

// Soprano-ish formant table: A, E, I, O, U  (F1, F2, F3 Hz, gains)
const float formants[5][3] = { { 800, 1150, 2900 }, { 400, 1700, 2600 }, { 300, 2100, 2900 }, { 450, 800, 2830 }, { 325, 700, 2530 } };
const float formantGain[5][3] = { { 1.0f, 0.5f, 0.12f }, { 1.0f, 0.3f, 0.12f }, { 1.0f, 0.18f, 0.1f }, { 1.0f, 0.35f, 0.08f }, { 1.0f, 0.25f, 0.05f } };
} // namespace

class HybridVoice : public juce::SynthesiserVoice
{
public:
    explicit HybridVoice (const SynthParams& p) : params (p)
    {
        ksA.init (8192);
        ksB.init (8192);
        rng.setSeedRandomly();
    }

    bool canPlaySound (juce::SynthesiserSound*) override { return true; }

    void setSampleRate (double sr)
    {
        setCurrentPlaybackSampleRate (sr);
        const int len = (int) juce::jmax (8192.0, sr / 8.0);
        ksA.init (len);
        ksB.init (len);
    }

    void startNote (int note, float vel, juce::SynthesiserSound*, int) override
    {
        const auto& p = params;
        const double sr = getSampleRate();
        freq = (float) juce::MidiMessage::getMidiNoteInHertz (note);
        noteNum = note;
        velGain = 1.0f - p.velSens + p.velSens * vel;
        nUni = juce::jlimit (1, 7, (int) std::round (p.unisonVoices));
        for (int i = 0; i < nUni; ++i)
        {
            const float pos = nUni == 1 ? 0.0f : (float) i / (float) (nUni - 1) * 2.0f - 1.0f;
            uniDetune[(size_t) i] = std::pow (2.0f, pos * p.unisonDetune / 1200.0f);
            const float pan = 0.5f + 0.5f * pos * p.unisonSpread;
            panL[(size_t) i] = std::cos (pan * juce::MathConstants<float>::halfPi);
            panR[(size_t) i] = std::sin (pan * juce::MathConstants<float>::halfPi);
            ph1[(size_t) i] = rng.nextFloat();
            ph2[(size_t) i] = rng.nextFloat();
        }
        subPh = 0; carPh = 0; modPh = 0; fbPrev = 0; choirPh = 0;
        fmEnv = 1.0f;
        fmEnvMul = std::pow (0.001f, 1.0f / (float) (juce::jmax (0.01f, p.fmDecay) * sr));
        lfoPh = rng.nextFloat();
        filtL.reset(); filtR.reset();
        for (auto& f : choirF) f.reset();
        if (p.pluckLevel > 0.001f)
        {
            ksA.excite (freq, sr, p.pluckBright, 0.3f + p.pluckDecay * 9.0f, rng);
            if (p.pluckBody > 0.001f) ksB.excite (freq * 2.756f, sr, p.pluckBright, 0.2f + p.pluckDecay * 4.0f, rng);
        }
        amp.setSampleRate (sr);
        flt.setSampleRate (sr);
        amp.setParameters ({ p.aAttack, p.aDecay, p.aSustain, p.aRelease });
        flt.setParameters ({ p.fAttack, p.fDecay, p.fSustain, p.fRelease });
        amp.noteOn();
        flt.noteOn();
    }

    void stopNote (float, bool allowTailOff) override
    {
        if (allowTailOff) { amp.noteOff(); flt.noteOff(); }
        else { amp.reset(); clearCurrentNote(); }
    }

    void pitchWheelMoved (int) override {}
    void controllerMoved (int, int) override {}

    void renderNextBlock (juce::AudioBuffer<float>& out, int start, int num) override
    {
        if (! isVoiceActive()) return;
        const auto& p = params;
        const float sr = (float) getSampleRate();
        const int w1 = (int) p.osc1Wave, w2 = (int) p.osc2Wave;
        const float osc2Ratio = std::pow (2.0f, (p.osc2Semi * 100.0f + p.osc2Detune) / 1200.0f);
        const float k = 2.0f - 1.95f * p.resonance;
        const float master = juce::Decibels::decibelsToGain (p.level) * velGain * 0.22f;
        const float uniNorm = 1.0f / std::sqrt ((float) nUni);
        const float keyMul = std::pow (freq / 261.6f, p.keyTrack);
        float* L = out.getWritePointer (0);
        float* R = out.getNumChannels() > 1 ? out.getWritePointer (1) : nullptr;

        const float vowelPos = juce::jlimit (0.0f, 3.999f, p.choirVowel * 4.0f);
        const int v0 = (int) vowelPos;
        const float vf = vowelPos - (float) v0;
        float fg[3], fgain[3];
        for (int i = 0; i < 3; ++i)
        {
            const float f = formants[v0][i] + vf * (formants[v0 + 1][i] - formants[v0][i]);
            fg[i] = std::tan (juce::MathConstants<float>::pi * juce::jmin (f, sr * 0.45f) / sr);
            fgain[i] = formantGain[v0][i] + vf * (formantGain[v0 + 1][i] - formantGain[v0][i]);
        }

        float g = 0.1f;
        for (int s = 0; s < num; ++s)
        {
            const float lfo = std::sin (lfoPh * juce::MathConstants<float>::twoPi);
            lfoPh += p.lfoRate / sr;
            if (lfoPh >= 1.0f) lfoPh -= 1.0f;
            const float pitchMul = std::pow (2.0f, lfo * p.lfoPitch / 1200.0f);
            const float f0 = freq * pitchMul;

            float l = 0, r = 0;
            // ---- subtractive with unison
            if (p.osc1Level > 0.001f || p.osc2Level > 0.001f)
            {
                for (int u = 0; u < nUni; ++u)
                {
                    const float dt1 = f0 * uniDetune[(size_t) u] / sr;
                    const float dt2 = dt1 * osc2Ratio;
                    const float v = (p.osc1Level * osc (w1, ph1[(size_t) u], dt1) + p.osc2Level * osc (w2, ph2[(size_t) u], dt2)) * uniNorm;
                    ph1[(size_t) u] += dt1; if (ph1[(size_t) u] >= 1.0f) ph1[(size_t) u] -= 1.0f;
                    ph2[(size_t) u] += dt2; if (ph2[(size_t) u] >= 1.0f) ph2[(size_t) u] -= 1.0f;
                    l += v * panL[(size_t) u];
                    r += v * panR[(size_t) u];
                }
            }
            float mono = 0;
            if (p.subLevel > 0.001f)
            {
                mono += p.subLevel * std::sin (subPh * juce::MathConstants<float>::twoPi);
                subPh += f0 * 0.5f / sr; if (subPh >= 1.0f) subPh -= 1.0f;
            }
            if (p.noiseLevel > 0.001f) mono += p.noiseLevel * 0.5f * (rng.nextFloat() * 2.0f - 1.0f);

            // ---- FM (2-op with feedback)
            if (p.fmLevel > 0.001f)
            {
                const float mod = std::sin ((modPh + fbPrev * p.fmFeedback * 0.3f) * juce::MathConstants<float>::twoPi);
                fbPrev = mod;
                const float idx = p.fmIndex * 6.0f * fmEnv;
                mono += p.fmLevel * std::sin ((carPh + idx * mod / juce::MathConstants<float>::twoPi) * juce::MathConstants<float>::twoPi);
                fmEnv *= fmEnvMul;
                carPh += f0 / sr; if (carPh >= 1.0f) carPh -= 1.0f;
                modPh += f0 * p.fmRatio / sr; if (modPh >= 1.0f) modPh -= 1.0f;
            }

            // ---- physical model
            if (p.pluckLevel > 0.001f)
            {
                float y = ksA.tick();
                if (p.pluckBody > 0.001f) y += p.pluckBody * 0.6f * ksB.tick();
                mono += p.pluckLevel * y * 1.6f;
            }

            // ---- formant choir
            if (p.choirLevel > 0.001f)
            {
                const float dt = f0 / sr;
                float src = (2.0f * choirPh - 1.0f) - polyBlep (choirPh, dt);
                choirPh += dt; if (choirPh >= 1.0f) choirPh -= 1.0f;
                src += p.choirBreath * (rng.nextFloat() * 2.0f - 1.0f);
                float sum = 0;
                for (int i = 0; i < 3; ++i)
                {
                    float bp;
                    choirF[(size_t) i].process (src, fg[i], 0.12f, bp);
                    sum += bp * fgain[i];
                }
                mono += p.choirLevel * sum * 0.9f;
            }

            l += mono; r += mono;

            // ---- filter
            const float fe = flt.getNextSample();
            if ((s & 15) == 0)
            {
                const float env = std::pow (2.0f, p.filterEnv * fe * 6.0f);
                const float lfoF = std::pow (2.0f, lfo * p.lfoFilter * 2.0f);
                const float fc = juce::jlimit (30.0f, sr * 0.45f, p.cutoff * keyMul * env * lfoF);
                g = std::tan (juce::MathConstants<float>::pi * fc / sr);
            }
            float bp;
            l = filtL.process (l, g, k, bp);
            r = filtR.process (r, g, k, bp);

            const float a = amp.getNextSample() * (1.0f - p.lfoAmp * 0.5f * (1.0f + lfo)) * master;
            L[start + s] += l * a;
            if (R != nullptr) R[start + s] += r * a;

            if (! amp.isActive()) { clearCurrentNote(); break; }
        }
    }

private:
    const SynthParams& params;
    juce::Random rng;
    float freq = 440, velGain = 1;
    int noteNum = 60, nUni = 1;
    std::array<float, 7> ph1 {}, ph2 {}, uniDetune {}, panL {}, panR {};
    float subPh = 0, carPh = 0, modPh = 0, fbPrev = 0, fmEnv = 1, fmEnvMul = 1, lfoPh = 0, choirPh = 0;
    Svf filtL, filtR;
    std::array<Svf, 3> choirF;
    KsString ksA, ksB;
    juce::ADSR amp, flt;
};

HybridSynth::HybridSynth()
{
    params = defaultsOf (SynthParams::descriptors());
    for (int i = 0; i < 24; ++i) addVoice (new HybridVoice (params));
    addSound (new SynthSound());
    setNoteStealingEnabled (true);
}

void HybridSynth::prepare (double sr, int)
{
    setCurrentPlaybackSampleRate (sr);
    for (int i = 0; i < getNumVoices(); ++i)
        if (auto* v = dynamic_cast<HybridVoice*> (getVoice (i))) v->setSampleRate (sr);
}

void HybridSynth::panic()
{
    allNotesOff (0, false);
}
} // namespace arp
