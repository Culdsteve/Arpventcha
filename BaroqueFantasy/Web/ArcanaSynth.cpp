#include "ArcanaSynth.h"
#include <cmath>
#include <array>
#include <functional>

namespace arcana
{
namespace
{
constexpr float twoPi = 6.283185307f;

// ---------------------------------------------------------------- tools
struct SineTable
{
    static constexpr int size = 4096;
    std::array<float, size + 1> t;
    SineTable() { for (int i = 0; i <= size; ++i) t[(size_t) i] = std::sin (twoPi * (float) i / (float) size); }
};
inline float sine (float phase)   // phase in cycles
{
    static const SineTable table;
    phase -= std::floor (phase);
    const float x = phase * SineTable::size;
    const int i = (int) x;
    const float f = x - (float) i;
    return table.t[(size_t) i] + f * (table.t[(size_t) i + 1] - table.t[(size_t) i]);
}

struct Noise
{
    uint32_t s = 22222;
    float next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (float) (int32_t) s * (1.0f / 2147483648.0f); }
    float uni() { return 0.5f + 0.5f * next(); }
};

inline float blep (float t, float dt)
{
    if (t < dt) { t /= dt; return t + t - t * t - 1.0f; }
    if (t > 1.0f - dt) { t = (t - 1.0f) / dt; return t * t + t + t + 1.0f; }
    return 0.0f;
}

/** Topology-preserving state-variable filter. */
struct Svf
{
    float ic1 = 0, ic2 = 0, a1 = 0, a2 = 0, a3 = 0, k = 1;
    void set (float fc, float q, float sr)
    {
        fc = juce::jlimit (20.0f, 0.45f * sr, fc);
        const float g = std::tan (juce::MathConstants<float>::pi * fc / sr);
        k = 1.0f / juce::jmax (0.5f, q);
        a1 = 1.0f / (1.0f + g * (g + k));
        a2 = g * a1;
        a3 = g * a2;
    }
    void tick (float x, float& lp, float& bp)
    {
        const float v3 = x - ic2;
        const float v1 = a1 * ic1 + a2 * v3;
        const float v2 = ic2 + a2 * ic1 + a3 * v3;
        ic1 = 2.0f * v1 - ic1;
        ic2 = 2.0f * v2 - ic2;
        lp = v2; bp = v1;
    }
    float lowpass (float x) { float l, b; tick (x, l, b); return l; }
    float bandpass (float x) { float l, b; tick (x, l, b); return b * k; }   // unity gain at the centre
};

/** A Karplus-Strong string with a fractional delay and a one-pole loop filter. */
struct String
{
    std::vector<float> buf;
    int w = 0;
    float n = 100, lp = 0, coef = 0.5f, gain = 0.999f;
    void start (float freq, float sr, float bright, float pos, float vel, float t60, Noise& rnd)
    {
        const float period = sr / juce::jmax (20.0f, freq);
        coef = juce::jlimit (0.12f, 1.0f, 0.18f + 0.82f * bright);
        n = juce::jmax (2.0f, period - (1.0f - coef) / coef);
        const int size = (int) std::ceil (n) + 4;
        if ((int) buf.size() < size) buf.resize ((size_t) size);
        std::fill (buf.begin(), buf.end(), 0.0f);
        // the excitation: filtered noise, combed at the pluck position, without DC
        const int len = juce::jmax (2, (int) n);
        std::vector<float> e ((size_t) len);
        float s = 0, eb = juce::jlimit (0.05f, 1.0f, 0.1f + 0.9f * bright * (0.55f + 0.45f * vel));
        for (auto& x : e) { s += eb * (rnd.next() - s); x = s; }
        const int p = juce::jlimit (1, len - 1, (int) std::round (pos * (float) len));
        float mean = 0, peak = 1.0e-6f;
        std::vector<float> c ((size_t) len);
        for (int i = 0; i < len; ++i) { c[(size_t) i] = e[(size_t) i] - e[(size_t) ((i + p) % len)]; mean += c[(size_t) i]; }
        mean /= (float) len;
        for (auto& x : c) { x -= mean; peak = juce::jmax (peak, std::abs (x)); }
        for (int i = 0; i < len; ++i) buf[(size_t) i] = c[(size_t) i] / peak;
        w = len % (int) buf.size();
        lp = 0;
        setDecay (freq, t60);
    }
    void setDecay (float freq, float t60) { gain = std::pow (10.0f, -3.0f / (juce::jmax (0.01f, t60) * juce::jmax (20.0f, freq))); }
    float tick()
    {
        const int size = (int) buf.size();
        float r = (float) w - n;
        while (r < 0) r += (float) size;
        const int i = (int) r;
        const float f = r - (float) i;
        const float y = buf[(size_t) i] + f * (buf[(size_t) ((i + 1) % size)] - buf[(size_t) i]);
        lp += coef * (y - lp);
        buf[(size_t) w] = lp * gain;
        if (++w >= size) w = 0;
        return y;
    }
};

struct Grain { float phase = 0, inc = 0, amp = 0, decay = 0, panL = 0, panR = 0; };

// ---------------------------------------------------------------- voice
struct Voice
{
    bool active = false, releasing = false;
    int pitch = 60;
    float vel = 0.8f, freq = 261.6f, velGain = 1.0f;
    long age = 0;
    double t = 0;          // seconds since the note began
    // envelopes
    int stage = 0;         // 0 attack, 1 decay / sustain, 2 release
    float env = 0, relCoef = 0.999f;
    // oscillators
    std::array<float, 7> rank {};
    float bowPh = 0, reedPh = 0, carrier = 0, carrier2 = 0, modPh = 0;
    std::array<float, 3> shim {};
    String str, str2;
    Svf filter, f1, f2, chiffBp, body;
    float windLp = 0;
    std::array<Grain, 4> grains;
    float panL = 0.7f, panR = 0.7f;
    float clickEnv = 0, thumpEnv = 0;
};

constexpr float rankMul[7] = { 0.5f, 1.0f, 2.0f, 3.0f, 4.0f, 5.0f, 8.0f };

class Synth
{
public:
    Synth (const Params& params, float sampleRate) : p (params), sr (sampleRate)
    {
        ranks = { p.rSub, p.r8, p.r4, p.r223, p.r2, p.r135, p.r1 };
        float sum = 0;
        for (auto r : ranks) sum += r;
        rankNorm = 1.0f / juce::jmax (1.0f, 0.65f * sum);
        // each model at a similar loudness: plucks and bells have sharp peaks, organ ranks add up
        const float total = p.pluck + p.pipe + p.bow + p.bell;
        const float trim = total > 0 ? (p.pluck * 0.62f + p.pipe * 0.42f + p.bow * 1.25f + p.bell * 0.42f) / total : 1.0f;
        gain = trim * juce::Decibels::decibelsToGain (p.level);
        const int maxDelay = (int) (0.04f * sr) + 4;
        ensL.assign ((size_t) maxDelay, 0.0f);
        ensR.assign ((size_t) maxDelay, 0.0f);
    }

    void noteOn (int pitch, float velocity)
    {
        for (auto& v : voices)
            if (v.active && ! v.releasing && v.pitch == pitch) release (v);
        Voice* v = nullptr;
        for (auto& x : voices) if (! x.active) { v = &x; break; }
        if (v == nullptr)
        {
            // steal the quietest releasing voice, else the oldest
            float best = 1.0e9f;
            for (auto& x : voices) if (x.releasing && x.env < best) { best = x.env; v = &x; }
            if (v == nullptr) { long oldest = -1; for (auto& x : voices) if (oldest < 0 || x.age < oldest) { oldest = x.age; v = &x; } }
        }
        start (*v, pitch, velocity);
    }

    void noteOff (int pitch)
    {
        for (auto& v : voices)
            if (v.active && ! v.releasing && v.pitch == pitch) release (v);
    }

    void process (float* outL, float* outR, int n)
    {
        for (int s = 0; s < n; s += 32)
        {
            const int len = juce::jmin (32, n - s);
            for (auto& v : voices) if (v.active) renderVoice (v, outL + s, outR + s, len);
        }
        if (p.ensemble > 0.0f) ensemble (outL, outR, n);
        for (int i = 0; i < n; ++i) { outL[i] *= gain; outR[i] *= gain; }
    }

private:
    const Params& p;
    float sr;
    std::array<float, 7> ranks {};
    float rankNorm = 1, gain = 1;
    std::array<Voice, 16> voices;
    long counter = 0;
    Noise rnd;
    std::vector<float> ensL, ensR;
    int ensW = 0;
    float ensPh = 0;

    float t60For (float freq) const { return p.plDecay * std::sqrt (261.6f / juce::jmax (30.0f, freq)); }

    void start (Voice& v, int pitch, float velocity)
    {
        v.active = true;
        v.releasing = false;
        v.pitch = pitch;
        v.vel = juce::jlimit (0.0f, 1.0f, velocity);
        v.velGain = (1.0f - p.velSens) + p.velSens * v.vel;
        v.freq = 440.0f * std::pow (2.0f, (float) (pitch - 69) / 12.0f);
        v.age = ++counter;
        v.t = 0;
        v.stage = 0;
        v.env = 0;
        v.filter = Svf(); v.f1 = Svf(); v.f2 = Svf(); v.chiffBp = Svf(); v.body = Svf();
        for (auto& r : v.rank) r = rnd.uni();
        v.bowPh = rnd.uni(); v.reedPh = rnd.uni(); v.carrier = 0; v.carrier2 = 0; v.modPh = 0;
        for (auto& x : v.shim) x = rnd.uni();
        for (auto& g : v.grains) g.amp = 0;
        // place the note across the stereo field by pitch, like a keyboard
        const float pan = juce::jlimit (-1.0f, 1.0f, p.spread * (float) (pitch - 64) / 24.0f);
        v.panL = std::cos ((pan + 1.0f) * 0.25f * juce::MathConstants<float>::pi);
        v.panR = std::sin ((pan + 1.0f) * 0.25f * juce::MathConstants<float>::pi);
        if (p.pluck > 0)
        {
            v.str.start (v.freq, sr, p.plBright, p.plPos, v.vel, t60For (v.freq), rnd);
            if (p.plOct > 0) v.str2.start (v.freq * 2.0f, sr, p.plBright, p.plPos * 1.3f, v.vel, t60For (v.freq * 2.0f) * 0.8f, rnd);
            v.clickEnv = p.plClick;
            if (p.plBody > 0) v.body.set (230.0f, 1.6f, sr);
        }
        if (p.bow > 0) { v.f1.set (p.bwF1, p.bwQ, sr); v.f2.set (p.bwF2, p.bwQ, sr); }
        if (p.pipe > 0 && p.chiff > 0) v.chiffBp.set (juce::jlimit (600.0f, 9000.0f, v.freq * 3.0f), 1.8f, sr);
    }

    void release (Voice& v)
    {
        v.releasing = true;
        v.stage = 2;
        v.relCoef = std::exp (-6.9f / (juce::jmax (0.005f, p.release) * sr));
        if (p.pluck > 0)
        {
            v.str.setDecay (v.freq, p.plDamp);
            v.str.coef *= 0.6f;
            if (p.plOct > 0) { v.str2.setDecay (v.freq * 2.0f, p.plDamp * 0.7f); v.str2.coef *= 0.6f; }
            v.thumpEnv = p.plClick * 0.35f;
        }
    }

    void renderVoice (Voice& v, float* outL, float* outR, int len)
    {
        const float dt = 1.0f / sr;
        // per-block values: vibrato, filter
        const float tv = (float) v.t;
        const float vibAmt = p.vibDepth * juce::jlimit (0.0f, 1.0f, (tv - p.vibDelay) / 0.4f);
        const float vib = vibAmt > 0 ? std::pow (2.0f, vibAmt * sine (tv * p.vibRate) / 1200.0f) : 1.0f;
        const float f = v.freq * vib;
        const float fenv = p.fEnv != 0 ? p.fEnv * std::exp (-tv / juce::jmax (0.01f, p.fDecay)) : 0.0f;
        const float fc = p.cutoff * std::pow (2.0f, p.keyTrack * (float) (v.pitch - 60) / 12.0f + fenv);
        v.filter.set (fc, 0.5f + p.reso * 4.0f, sr);
        const float atkInc = 1.0f / juce::jmax (1.0f, p.attack * sr);
        const float decCoef = std::exp (-6.9f / (juce::jmax (0.005f, p.decay) * sr));
        const float nyq = 0.45f * sr;
        const float bellDecay = p.bell > 0 ? std::exp (-tv / juce::jmax (0.05f, p.blDecay)) : 0.0f;
        const float bellIndex = p.blIndex * std::exp (-tv / juce::jmax (0.01f, p.blIdxDecay)) + 0.15f * p.blIndex;
        const float shimAmp = p.shimmer > 0 ? p.shimmer * 0.22f * juce::jlimit (0.0f, 1.0f, tv / juce::jmax (0.05f, p.shimmerTime)) : 0.0f;
        const float trem = p.tremolo > 0 ? 1.0f - p.tremolo * 0.5f * (1.0f - std::cos (twoPi * p.tremRate * tv)) : 1.0f;
        const float chiffEnv = p.chiff * std::exp (-tv / 0.035f) * juce::jlimit (0.0f, 1.0f, tv / 0.004f + 0.2f);
        float peak = 0;
        for (int i = 0; i < len; ++i)
        {
            // amplitude envelope
            if (v.stage == 0) { v.env += atkInc; if (v.env >= 1.0f) { v.env = 1.0f; v.stage = 1; } }
            else if (v.stage == 1) v.env = p.sustain + (v.env - p.sustain) * decCoef;
            else v.env *= v.relCoef;

            float x = 0;
            if (p.pluck > 0)
            {
                float s = v.str.tick();
                if (p.plOct > 0) s += p.plOct * 0.6f * v.str2.tick();
                if (p.plBody > 0) s += p.plBody * 1.5f * v.body.bandpass (s);
                if (v.clickEnv > 1.0e-4f) { s += v.clickEnv * 0.5f * rnd.next(); v.clickEnv *= 0.985f; }
                if (v.thumpEnv > 1.0e-4f) { s += v.thumpEnv * 0.3f * rnd.next(); v.thumpEnv *= 0.993f; }
                x += p.pluck * s;
            }
            if (p.pipe > 0)
            {
                float s = 0;
                for (int r = 0; r < 7; ++r)
                {
                    if (ranks[(size_t) r] <= 0) continue;
                    const float fr = f * rankMul[r];
                    if (fr > nyq) continue;
                    s += ranks[(size_t) r] * sine (v.rank[(size_t) r]);
                    v.rank[(size_t) r] += fr * dt;
                    if (v.rank[(size_t) r] >= 1.0f) v.rank[(size_t) r] -= 1.0f;
                }
                s *= rankNorm;
                if (p.reed > 0)
                {
                    const float d = f * dt;
                    v.reedPh += d; if (v.reedPh >= 1.0f) v.reedPh -= 1.0f;
                    const float w = 0.18f;
                    float pulse = (v.reedPh < w ? 1.0f : -1.0f) + blep (v.reedPh, d) - blep (std::fmod (v.reedPh + 1.0f - w, 1.0f), d);
                    s += p.reed * 0.45f * pulse;
                }
                if (chiffEnv > 1.0e-4f) s += chiffEnv * v.chiffBp.bandpass (rnd.next());
                if (p.wind > 0) { v.windLp += 0.08f * (rnd.next() - v.windLp); s += p.wind * 2.0f * v.windLp; }
                x += p.pipe * s;
            }
            if (p.bow > 0)
            {
                const float d = f * dt;
                v.bowPh += d; if (v.bowPh >= 1.0f) v.bowPh -= 1.0f;
                const float saw = 2.0f * v.bowPh - 1.0f - blep (v.bowPh, d);
                float o = saw;
                if (p.bwPulse > 0)
                {
                    const float w = p.bwWidth;
                    const float pulse = (v.bowPh < w ? 1.0f : -1.0f) + blep (v.bowPh, d) - blep (std::fmod (v.bowPh + 1.0f - w, 1.0f), d);
                    o = saw * (1.0f - p.bwPulse) + pulse * p.bwPulse;
                }
                o += p.bwNoise * rnd.next();
                const float formant = v.f1.bandpass (o) + 0.7f * v.f2.bandpass (o);
                x += p.bow * 0.6f * (o * (1.0f - p.bwFormant) + formant * p.bwFormant * 1.4f);
            }
            if (p.bell > 0)
            {
                const float fm = f * p.blRatio;
                v.modPh += fm * dt; if (v.modPh >= 1.0f) v.modPh -= 1.0f;
                v.carrier += f * dt; if (v.carrier >= 1.0f) v.carrier -= 1.0f;
                float s = sine (v.carrier + bellIndex * 0.159f * sine (v.modPh));
                if (p.blInharm > 0 && f * 2.76f < nyq)
                {
                    v.carrier2 += f * 2.76f * dt; if (v.carrier2 >= 1.0f) v.carrier2 -= 1.0f;
                    s += p.blInharm * bellDecay * sine (v.carrier2);
                }
                x += p.bell * bellDecay * s;
            }
            if (shimAmp > 0)
            {
                static constexpr float mul[3] = { 2.003f, 2.997f, 4.006f };
                static constexpr float amp[3] = { 1.0f, 0.6f, 0.35f };
                for (int k = 0; k < 3; ++k)
                {
                    const float fr = f * mul[k];
                    if (fr > nyq) continue;
                    v.shim[(size_t) k] += fr * dt; if (v.shim[(size_t) k] >= 1.0f) v.shim[(size_t) k] -= 1.0f;
                    x += shimAmp * amp[k] * sine (v.shim[(size_t) k]);
                }
            }
            x = v.filter.lowpass (x) * v.env * v.velGain * trem;
            outL[i] += x * v.panL;
            outR[i] += x * v.panR;
            peak = juce::jmax (peak, std::abs (x));

            // fairy dust: tiny bright grains on the note's high harmonics, scattered across the stereo field
            if (p.sparkle > 0)
            {
                if (! v.releasing || v.env > 0.05f)
                    if (rnd.uni() < p.sparkle * 10.0f * dt)
                        for (auto& g : v.grains)
                            if (g.amp < 1.0e-4f)
                            {
                                static constexpr float harm[6] = { 3.0f, 4.0f, 5.0f, 6.0f, 8.0f, 10.0f };
                                const float fr = v.freq * harm[(int) (rnd.uni() * 5.99f)];
                                if (fr > nyq) break;
                                g.inc = fr * dt;
                                g.phase = 0;
                                g.amp = p.sparkle * 0.16f * v.velGain * (0.4f + 0.6f * rnd.uni());
                                g.decay = std::exp (-dt / (0.025f + 0.08f * rnd.uni()));
                                const float pan = rnd.next();
                                g.panL = std::cos ((pan + 1.0f) * 0.25f * juce::MathConstants<float>::pi);
                                g.panR = std::sin ((pan + 1.0f) * 0.25f * juce::MathConstants<float>::pi);
                                break;
                            }
                for (auto& g : v.grains)
                {
                    if (g.amp < 1.0e-4f) continue;
                    g.phase += g.inc; if (g.phase >= 1.0f) g.phase -= 1.0f;
                    const float s = g.amp * sine (g.phase);
                    outL[i] += s * g.panL;
                    outR[i] += s * g.panR;
                    g.amp *= g.decay;
                    peak = juce::jmax (peak, g.amp);
                }
            }
        }
        v.t += (double) len / sr;
        // a voice ends when it has died away
        const bool quietEnv = v.stage == 2 && v.env < 1.0e-4f;
        const bool decayed = v.t > 0.3 && peak < 1.0e-5f && (p.sustain <= 0.001f || p.pluck > 0 || p.bell > 0);
        if (quietEnv || decayed) v.active = false;
    }

    void ensemble (float* l, float* r, int n)
    {
        const int size = (int) ensL.size();
        const float base = 0.012f * sr, depth = 0.003f * sr * p.ensemble;
        const float wet = 0.5f * p.ensemble;
        for (int i = 0; i < n; ++i)
        {
            ensL[(size_t) ensW] = l[i];
            ensR[(size_t) ensW] = r[i];
            ensPh += 0.6f / sr; if (ensPh >= 1.0f) ensPh -= 1.0f;
            const float dl = base + depth * sine (ensPh), dr = base + depth * sine (ensPh + 0.31f);
            auto read = [&] (const std::vector<float>& b, float d)
            {
                float x = (float) ensW - d;
                while (x < 0) x += (float) size;
                const int k = (int) x;
                const float fr = x - (float) k;
                return b[(size_t) k] + fr * (b[(size_t) ((k + 1) % size)] - b[(size_t) k]);
            };
            const float yl = read (ensR, dl), yr = read (ensL, dr);   // crossed, for width
            l[i] = l[i] * (1.0f - 0.35f * p.ensemble) + wet * yl;
            r[i] = r[i] * (1.0f - 0.35f * p.ensemble) + wet * yr;
            if (++ensW >= size) ensW = 0;
        }
    }
};

// ---------------------------------------------------------------- presets
std::vector<Preset> makePresets()
{
    std::vector<Preset> v;
    auto add = [&] (const char* cat, const char* name, int gm, auto&& set)
    {
        Params p;
        p.gm = gm;
        set (p);
        v.push_back ({ name, cat, p, {} });
    };
    auto harpsichord = [] (Params& p)
    {
        p.pluck = 1; p.plDecay = 5.0f; p.plBright = 0.86f; p.plPos = 0.09f; p.plClick = 0.32f; p.plOct = 0.45f; p.plDamp = 0.07f;
        p.attack = 0.001f; p.sustain = 1; p.release = 0.09f; p.cutoff = 12000; p.keyTrack = 0.3f; p.velSens = 0.25f; p.spread = 0.6f;
    };
    auto recorder = [] (Params& p)
    {
        p.pipe = 1; p.r8 = 1; p.r4 = 0.06f; p.chiff = 0.5f; p.wind = 0.08f; p.vibDepth = 8; p.vibDelay = 0.3f;
        p.attack = 0.025f; p.release = 0.08f; p.cutoff = 6000; p.velSens = 0.4f;
    };
    auto violin = [] (Params& p)
    {
        p.bow = 1; p.bwF1 = 550; p.bwF2 = 2600; p.bwFormant = 0.6f; p.bwQ = 3; p.bwNoise = 0.04f;
        p.attack = 0.06f; p.decay = 0.35f; p.sustain = 0.85f; p.release = 0.16f; p.cutoff = 6500; p.fEnv = 0.6f; p.fDecay = 0.25f;
        p.vibDepth = 12; p.vibDelay = 0.25f; p.vibRate = 5.6f; p.velSens = 0.55f;
    };
    auto bell = [] (Params& p)
    {
        p.bell = 1; p.blRatio = 3.5f; p.blIndex = 2.0f; p.blDecay = 2.0f; p.blIdxDecay = 0.3f;
        p.attack = 0.001f; p.sustain = 1; p.release = 0.6f; p.cutoff = 14000; p.keyTrack = 0.2f; p.velSens = 0.6f;
    };
    auto harp = [] (Params& p)
    {
        p.pluck = 1; p.plBright = 0.55f; p.plPos = 0.3f; p.plDecay = 4.0f; p.plBody = 0.2f; p.plClick = 0.05f; p.plDamp = 0.6f;
        p.attack = 0.001f; p.release = 0.5f; p.cutoff = 9000; p.velSens = 0.6f; p.spread = 0.5f;
    };

    // Harpsichords & Lutes
    const char* H = "Harpsichords & Lutes";
    add (H, "Grand Harpsichord", 6, [&] (Params& p) { harpsichord (p); });
    add (H, "Single Manual Harpsichord", 6, [&] (Params& p) { harpsichord (p); p.plOct = 0; p.plDecay = 4.0f; p.plBright = 0.8f; });
    add (H, "Lute Stop Harpsichord", 6, [&] (Params& p) { harpsichord (p); p.plOct = 0; p.plBright = 0.35f; p.plDecay = 1.3f; p.plClick = 0.2f; });
    add (H, "Enchanted Harpsichord", 6, [&] (Params& p) { harpsichord (p); p.shimmer = 0.35f; p.shimmerTime = 1.2f; p.sparkle = 0.25f; p.ensemble = 0.3f; });
    add (H, "Clavichord", 7, [&] (Params& p) { harpsichord (p); p.plOct = 0; p.plBright = 0.5f; p.plDecay = 1.8f; p.plClick = 0.08f; p.plDamp = 0.05f; p.velSens = 0.7f; });
    add (H, "Baroque Lute", 24, [&] (Params& p) { p.pluck = 1; p.plBright = 0.5f; p.plPos = 0.2f; p.plDecay = 2.5f; p.plClick = 0.12f; p.plBody = 0.5f; p.plDamp = 0.15f; p.attack = 0.001f; p.release = 0.15f; p.cutoff = 7000; p.velSens = 0.55f; });
    add (H, "Theorbo", 24, [&] (Params& p) { p.pluck = 1; p.plBright = 0.4f; p.plPos = 0.25f; p.plDecay = 5.0f; p.plClick = 0.1f; p.plBody = 0.6f; p.plDamp = 0.3f; p.attack = 0.001f; p.release = 0.3f; p.cutoff = 5000; p.velSens = 0.5f; });
    add (H, "Baroque Guitar", 24, [&] (Params& p) { p.pluck = 1; p.plBright = 0.6f; p.plPos = 0.15f; p.plDecay = 2.0f; p.plOct = 0.25f; p.plBody = 0.35f; p.plClick = 0.1f; p.plDamp = 0.12f; p.attack = 0.001f; p.release = 0.12f; p.cutoff = 8000; });
    add (H, "Triple Harp", 46, [&] (Params& p) { harp (p); });
    add (H, "Psaltery", 15, [&] (Params& p) { p.pluck = 0.8f; p.plBright = 0.8f; p.plPos = 0.12f; p.plDecay = 3.5f; p.plOct = 0.3f; p.plDamp = 1.0f;
                                              p.bell = 0.25f; p.blRatio = 4.0f; p.blIndex = 1.0f; p.blDecay = 1.5f; p.attack = 0.001f; p.release = 0.8f; });
    add (H, "Pizzicato Consort", 45, [&] (Params& p) { p.pluck = 1; p.plBright = 0.45f; p.plPos = 0.2f; p.plDecay = 0.7f; p.plBody = 0.4f; p.plClick = 0.05f; p.plDamp = 0.08f; p.attack = 0.001f; p.release = 0.1f; p.cutoff = 5000; });

    // Organs & Pipes
    const char* O = "Organs & Pipes";
    add (O, "Chamber Organ", 19, [] (Params& p) { p.pipe = 1; p.r8 = 1; p.r4 = 0.45f; p.r2 = 0.2f; p.chiff = 0.25f; p.wind = 0.02f; p.attack = 0.03f; p.release = 0.08f; p.cutoff = 9000; p.velSens = 0.1f; });
    add (O, "Gedackt Flute Stop", 19, [] (Params& p) { p.pipe = 1; p.r8 = 1; p.r4 = 0.1f; p.chiff = 0.35f; p.wind = 0.03f; p.attack = 0.03f; p.release = 0.08f; p.cutoff = 4000; p.velSens = 0.1f; });
    add (O, "Full Plenum", 19, [] (Params& p) { p.pipe = 1; p.rSub = 0.3f; p.r8 = 1; p.r4 = 0.7f; p.r223 = 0.35f; p.r2 = 0.5f; p.r135 = 0.2f; p.r1 = 0.3f; p.chiff = 0.2f; p.attack = 0.025f; p.release = 0.1f; p.cutoff = 11000; p.velSens = 0.05f; });
    add (O, "Cornet Sesquialtera", 19, [] (Params& p) { p.pipe = 1; p.r8 = 1; p.r4 = 0.5f; p.r223 = 0.55f; p.r2 = 0.4f; p.r135 = 0.5f; p.chiff = 0.25f; p.attack = 0.025f; p.release = 0.08f; p.velSens = 0.1f; });
    add (O, "Regal", 20, [] (Params& p) { p.pipe = 1; p.r8 = 0.4f; p.reed = 1; p.chiff = 0.1f; p.attack = 0.02f; p.release = 0.06f; p.cutoff = 4500; p.velSens = 0.1f; });
    add (O, "Organ Pedal 16'", 19, [] (Params& p) { p.pipe = 1; p.rSub = 1; p.r8 = 0.7f; p.r4 = 0.2f; p.chiff = 0.15f; p.wind = 0.02f; p.attack = 0.04f; p.release = 0.12f; p.cutoff = 3000; p.velSens = 0.1f; });
    add (O, "Sylvan Recorder", 74, [&] (Params& p) { recorder (p); });
    add (O, "Alto Recorder", 74, [&] (Params& p) { recorder (p); p.r4 = 0.12f; p.cutoff = 4500; p.vibDepth = 6; });
    add (O, "Traverso Flute", 73, [] (Params& p) { p.pipe = 1; p.r8 = 1; p.r4 = 0.15f; p.r223 = 0.04f; p.wind = 0.12f; p.chiff = 0.25f; p.vibDepth = 10; p.vibDelay = 0.3f; p.attack = 0.04f; p.release = 0.1f; p.cutoff = 6000; p.velSens = 0.45f; });
    add (O, "Celestial Organ", 19, [] (Params& p) { p.pipe = 1; p.r8 = 1; p.r4 = 0.5f; p.r2 = 0.3f; p.chiff = 0.15f; p.shimmer = 0.5f; p.shimmerTime = 1.5f; p.ensemble = 0.45f; p.tremolo = 0.15f; p.sparkle = 0.15f; p.attack = 0.05f; p.release = 0.4f; p.velSens = 0.15f; });
    add (O, "Glass Flute", 73, [] (Params& p) { p.pipe = 1; p.r8 = 1; p.r4 = 0.3f; p.wind = 0.1f; p.chiff = 0.2f; p.shimmer = 0.4f; p.sparkle = 0.2f; p.vibDepth = 7; p.attack = 0.05f; p.release = 0.3f; p.cutoff = 7000; p.velSens = 0.4f; });
    add (O, "Sorcerer's Organ", 19, [] (Params& p) { p.pipe = 1; p.r8 = 1; p.r4 = 0.6f; p.r223 = 0.3f; p.reed = 0.2f; p.tremolo = 0.2f; p.tremRate = 5.5f; p.shimmer = 0.3f; p.ensemble = 0.3f; p.attack = 0.04f; p.release = 0.25f; p.velSens = 0.1f; });

    // Strings
    const char* S = "Strings";
    add (S, "Baroque Violin", 40, [&] (Params& p) { violin (p); });
    add (S, "Violin Consort", 48, [&] (Params& p) { violin (p); p.ensemble = 0.5f; p.attack = 0.1f; p.vibDepth = 8; });
    add (S, "Viola da Gamba", 41, [&] (Params& p) { violin (p); p.bwF1 = 400; p.bwF2 = 1700; p.bwNoise = 0.06f; p.vibDepth = 6; p.cutoff = 4500; });
    add (S, "Continuo Cello", 42, [&] (Params& p) { violin (p); p.bwF1 = 250; p.bwF2 = 1200; p.cutoff = 3500; p.attack = 0.04f; p.vibDepth = 7; });
    add (S, "Violone", 43, [&] (Params& p) { violin (p); p.bwF1 = 180; p.bwF2 = 800; p.cutoff = 2200; p.attack = 0.05f; p.vibDepth = 4; p.sustain = 0.8f; });
    add (S, "Spiccato Strings", 48, [&] (Params& p) { violin (p); p.attack = 0.005f; p.decay = 0.15f; p.sustain = 0.15f; p.release = 0.08f; p.ensemble = 0.35f; p.vibDepth = 0; p.fEnv = 1.0f; p.fDecay = 0.08f; });
    add (S, "Ethereal Strings", 49, [&] (Params& p) { violin (p); p.attack = 0.4f; p.release = 0.8f; p.ensemble = 0.6f; p.shimmer = 0.3f; p.shimmerTime = 2.0f; p.cutoff = 5000; p.fEnv = 0; p.vibDepth = 6; });

    // Winds & Brass
    const char* W = "Winds & Brass";
    add (W, "Baroque Oboe", 68, [] (Params& p) { p.bow = 1; p.bwPulse = 0.7f; p.bwWidth = 0.3f; p.bwF1 = 1100; p.bwF2 = 2900; p.bwFormant = 0.75f; p.bwQ = 5; p.bwNoise = 0.03f; p.attack = 0.03f; p.decay = 0.3f; p.sustain = 0.85f; p.release = 0.08f; p.cutoff = 6000; p.vibDepth = 8; p.velSens = 0.5f; });
    add (W, "Oboe d'Amore", 69, [] (Params& p) { p.bow = 1; p.bwPulse = 0.6f; p.bwWidth = 0.35f; p.bwF1 = 900; p.bwF2 = 2400; p.bwFormant = 0.7f; p.bwQ = 4; p.bwNoise = 0.03f; p.attack = 0.035f; p.sustain = 0.85f; p.release = 0.1f; p.cutoff = 4500; p.vibDepth = 7; p.velSens = 0.5f; });
    add (W, "Bassoon", 70, [] (Params& p) { p.level = 2.5f; p.bow = 1; p.bwPulse = 0.5f; p.bwWidth = 0.35f; p.bwF1 = 450; p.bwF2 = 1100; p.bwFormant = 0.7f; p.bwQ = 4; p.bwNoise = 0.02f; p.attack = 0.03f; p.sustain = 0.85f; p.release = 0.08f; p.cutoff = 2500; p.vibDepth = 4; p.velSens = 0.5f; });
    add (W, "Natural Trumpet", 56, [] (Params& p) { p.level = 2.5f; p.bow = 1; p.bwPulse = 0.2f; p.bwF1 = 1300; p.bwF2 = 3000; p.bwFormant = 0.5f; p.bwQ = 3; p.bwNoise = 0.01f; p.attack = 0.05f; p.decay = 0.4f; p.sustain = 0.8f; p.release = 0.1f; p.cutoff = 3500; p.fEnv = 1.2f; p.fDecay = 0.15f; p.vibDepth = 5; p.velSens = 0.6f; });
    add (W, "Cornett", 56, [] (Params& p) { p.level = 2.5f; p.bow = 1; p.bwPulse = 0.4f; p.bwWidth = 0.4f; p.bwF1 = 800; p.bwF2 = 2000; p.bwFormant = 0.6f; p.bwQ = 3; p.bwNoise = 0.03f; p.attack = 0.04f; p.sustain = 0.85f; p.release = 0.08f; p.cutoff = 3500; p.fEnv = 0.5f; p.vibDepth = 6; });
    add (W, "Sackbut", 57, [] (Params& p) { p.bow = 1; p.bwF1 = 600; p.bwF2 = 1400; p.bwFormant = 0.5f; p.bwQ = 3; p.bwNoise = 0.01f; p.attack = 0.06f; p.sustain = 0.85f; p.release = 0.12f; p.cutoff = 2500; p.fEnv = 0.8f; p.fDecay = 0.2f; p.vibDepth = 3; });
    add (W, "Horn of the Elves", 60, [] (Params& p) { p.bow = 1; p.bwF1 = 500; p.bwF2 = 1300; p.bwFormant = 0.6f; p.bwQ = 2.5f; p.attack = 0.12f; p.sustain = 0.9f; p.release = 0.4f; p.cutoff = 2000; p.shimmer = 0.3f; p.ensemble = 0.35f; p.vibDepth = 4; });

    // Bells & Glass
    const char* B = "Bells & Glass";
    add (B, "Celesta", 8, [&] (Params& p) { bell (p); p.blRatio = 4.0f; p.blIndex = 1.2f; p.blDecay = 1.4f; p.blIdxDecay = 0.1f; });
    add (B, "Glass Armonica", 98, [&] (Params& p) { bell (p); p.blRatio = 1.0f; p.blIndex = 0.3f; p.blInharm = 0.25f; p.blDecay = 6.0f; p.attack = 0.08f; p.release = 0.8f; p.tremolo = 0.1f; p.shimmer = 0.2f; });
    add (B, "Music Box", 10, [&] (Params& p) { bell (p); p.blRatio = 5.0f; p.blIndex = 1.5f; p.blDecay = 1.0f; p.blIdxDecay = 0.05f; p.blInharm = 0.1f; });
    add (B, "Crystal Bells", 98, [&] (Params& p) { bell (p); p.blRatio = 3.5f; p.blIndex = 2.5f; p.blDecay = 2.5f; p.shimmer = 0.2f; });
    add (B, "Carillon", 14, [&] (Params& p) { bell (p); p.blRatio = 2.0f; p.blIndex = 3.0f; p.blInharm = 0.4f; p.blDecay = 3.0f; });
    add (B, "Glockenspiel", 9, [&] (Params& p) { bell (p); p.blRatio = 3.0f; p.blIndex = 1.0f; p.blDecay = 0.9f; p.blIdxDecay = 0.08f; });
    add (B, "Star Chimes", 112, [&] (Params& p) { bell (p); p.blRatio = 7.0f; p.blIndex = 1.0f; p.blDecay = 3.0f; p.sparkle = 0.4f; p.shimmer = 0.3f; });
    add (B, "Moon Dulcimer", 15, [&] (Params& p) { bell (p); p.bell = 0.5f; p.pluck = 0.7f; p.plBright = 0.75f; p.plPos = 0.15f; p.plDecay = 2.5f; p.plDamp = 0.8f; p.blRatio = 4.0f; p.blIndex = 1.0f; p.blDecay = 1.5f; });

    // Magical
    const char* M = "Magical";
    add (M, "Fairy Dust Arp", 98, [&] (Params& p) { p.pluck = 0.5f; p.plBright = 0.9f; p.plDecay = 1.0f; p.plDamp = 0.6f; p.bell = 0.5f; p.blRatio = 4.0f; p.blIndex = 1.0f; p.blDecay = 1.2f; p.blIdxDecay = 0.1f;
                                                  p.sparkle = 0.6f; p.shimmer = 0.4f; p.shimmerTime = 0.4f; p.ensemble = 0.3f; p.attack = 0.001f; p.release = 0.6f; p.cutoff = 12000; });
    add (M, "Wizard's Celesta", 8, [&] (Params& p) { bell (p); p.blRatio = 4.0f; p.blIndex = 1.2f; p.blDecay = 1.8f; p.blIdxDecay = 0.1f; p.shimmer = 0.5f; p.shimmerTime = 0.5f; p.sparkle = 0.35f; p.ensemble = 0.4f; });
    add (M, "Starlight Harp", 46, [&] (Params& p) { harp (p); p.shimmer = 0.5f; p.shimmerTime = 0.6f; p.sparkle = 0.5f; p.ensemble = 0.25f; });
    add (M, "Arcane Glass", 98, [&] (Params& p) { bell (p); p.blRatio = 1.0f; p.blIndex = 0.5f; p.blInharm = 0.3f; p.blDecay = 4.0f; p.attack = 0.02f; p.shimmer = 0.6f; p.shimmerTime = 0.8f; p.tremolo = 0.25f; p.tremRate = 6.0f; p.sparkle = 0.2f; });
    add (M, "Unicorn Lyre", 46, [&] (Params& p) { harp (p); p.plBright = 0.7f; p.plPos = 0.35f; p.plDecay = 3.0f; p.shimmer = 0.45f; p.ensemble = 0.4f; });
    add (M, "Pixie Plucks", 45, [] (Params& p) { p.pluck = 1; p.plBright = 0.95f; p.plPos = 0.2f; p.plDecay = 0.6f; p.plDamp = 0.3f; p.sparkle = 0.4f; p.attack = 0.001f; p.release = 0.3f; p.cutoff = 12000; p.spread = 0.8f; });
    add (M, "Moonbeam Bells", 98, [&] (Params& p) { bell (p); p.blRatio = 2.01f; p.blIndex = 0.8f; p.blDecay = 4.0f; p.shimmer = 0.4f; p.ensemble = 0.5f; });
    add (M, "Dreaming Recorder", 74, [&] (Params& p) { recorder (p); p.shimmer = 0.4f; p.shimmerTime = 1.2f; p.ensemble = 0.3f; p.release = 0.3f; });
    add (M, "Spirit Choir", 52, [] (Params& p) { p.bow = 1; p.bwF1 = 700; p.bwF2 = 1150; p.bwFormant = 0.85f; p.bwQ = 6; p.bwNoise = 0.05f; p.attack = 0.5f; p.sustain = 1; p.release = 1.0f; p.cutoff = 4000; p.ensemble = 0.7f; p.shimmer = 0.3f; p.shimmerTime = 2.0f; p.vibDepth = 6; p.vibDelay = 0.6f; p.velSens = 0.3f; });
    add (M, "Aurora Pad", 89, [] (Params& p) { p.pipe = 1; p.r8 = 1; p.r4 = 0.5f; p.r2 = 0.25f; p.bow = 0.3f; p.bwF1 = 800; p.bwF2 = 2200; p.attack = 0.8f; p.release = 1.5f; p.cutoff = 5000; p.ensemble = 0.7f; p.shimmer = 0.5f; p.shimmerTime = 2.5f; p.velSens = 0.3f; });
    add (M, "Enchanted Harp", 46, [&] (Params& p) { harp (p); p.plBright = 0.65f; p.shimmer = 0.3f; p.sparkle = 0.3f; p.ensemble = 0.35f; p.plDamp = 1.2f; p.release = 1.0f; });
    add (M, "Sylph Bells", 98, [&] (Params& p) { bell (p); p.blRatio = 6.0f; p.blIndex = 0.8f; p.blDecay = 2.2f; p.sparkle = 0.5f; p.shimmer = 0.35f; p.ensemble = 0.35f; p.spread = 0.8f; });
    // more instruments of the period
    add (H, "Archlute", 24, [] (Params& p) { p.pluck = 1; p.plBright = 0.45f; p.plPos = 0.22f; p.plDecay = 4.0f; p.plOct = 0.15f; p.plClick = 0.1f; p.plBody = 0.55f; p.plDamp = 0.25f; p.attack = 0.001f; p.release = 0.25f; p.cutoff = 6000; });
    add (H, "Cittern", 25, [] (Params& p) { p.pluck = 1; p.plBright = 0.85f; p.plPos = 0.1f; p.plDecay = 1.6f; p.plOct = 0.4f; p.plClick = 0.15f; p.plBody = 0.25f; p.plDamp = 0.1f; p.attack = 0.001f; p.release = 0.1f; p.cutoff = 10000; });
    add (H, "Hammered Dulcimer", 15, [] (Params& p) { p.pluck = 0.9f; p.plBright = 0.9f; p.plPos = 0.08f; p.plDecay = 5.0f; p.plOct = 0.2f; p.plClick = 0.2f; p.plDamp = 2.0f;
                                                      p.bell = 0.15f; p.blRatio = 2.0f; p.blIndex = 0.6f; p.blDecay = 1.0f; p.attack = 0.001f; p.release = 1.5f; p.cutoff = 12000; });
    add (H, "Virginal", 6, [] (Params& p) { p.pluck = 1; p.plDecay = 3.0f; p.plBright = 0.75f; p.plPos = 0.18f; p.plClick = 0.25f; p.plDamp = 0.06f; p.attack = 0.001f; p.release = 0.08f; p.cutoff = 9000; p.keyTrack = 0.3f; p.velSens = 0.25f; });
    add (O, "Positive Organ", 19, [] (Params& p) { p.pipe = 1; p.r8 = 0.8f; p.r4 = 0.8f; p.r2 = 0.35f; p.r1 = 0.15f; p.chiff = 0.35f; p.wind = 0.03f; p.attack = 0.02f; p.release = 0.06f; p.cutoff = 10000; p.velSens = 0.1f; });
    add (O, "Tenor Recorder", 74, [] (Params& p) { p.pipe = 1; p.r8 = 1; p.r4 = 0.1f; p.chiff = 0.45f; p.wind = 0.09f; p.vibDepth = 6; p.attack = 0.03f; p.release = 0.08f; p.cutoff = 4000; p.velSens = 0.4f; });
    add (O, "Bass Recorder", 74, [] (Params& p) { p.pipe = 1; p.r8 = 1; p.r4 = 0.15f; p.r223 = 0.05f; p.chiff = 0.4f; p.wind = 0.12f; p.vibDepth = 4; p.attack = 0.04f; p.release = 0.1f; p.cutoff = 2500; p.velSens = 0.4f; });
    add (O, "Gemshorn", 79, [] (Params& p) { p.pipe = 1; p.r8 = 1; p.r4 = 0.25f; p.r2 = 0.05f; p.chiff = 0.2f; p.wind = 0.06f; p.vibDepth = 5; p.attack = 0.05f; p.release = 0.12f; p.cutoff = 3500; p.velSens = 0.4f; });
    add (S, "Baroque Viola", 41, [] (Params& p) { p.bow = 1; p.bwF1 = 450; p.bwF2 = 2100; p.bwFormant = 0.6f; p.bwQ = 3; p.bwNoise = 0.045f; p.attack = 0.06f; p.decay = 0.35f; p.sustain = 0.85f; p.release = 0.16f;
                                                  p.cutoff = 5500; p.fEnv = 0.5f; p.fDecay = 0.25f; p.vibDepth = 10; p.vibDelay = 0.25f; p.velSens = 0.55f; });
    add (S, "Viola d'Amore", 41, [] (Params& p) { p.bow = 1; p.bwF1 = 500; p.bwF2 = 2400; p.bwFormant = 0.55f; p.bwQ = 3; p.bwNoise = 0.03f; p.attack = 0.08f; p.sustain = 0.9f; p.release = 0.3f;
                                                  p.cutoff = 6000; p.vibDepth = 9; p.shimmer = 0.15f; p.shimmerTime = 1.5f; p.ensemble = 0.2f; p.velSens = 0.5f; });
    add (S, "Lirone", 42, [] (Params& p) { p.bow = 1; p.bwF1 = 320; p.bwF2 = 1500; p.bwFormant = 0.65f; p.bwQ = 2.5f; p.bwNoise = 0.05f; p.attack = 0.15f; p.sustain = 0.9f; p.release = 0.4f; p.cutoff = 3500; p.ensemble = 0.35f; p.vibDepth = 3; });
    add (W, "Shawm", 69, [] (Params& p) { p.bow = 1; p.bwPulse = 0.85f; p.bwWidth = 0.25f; p.bwF1 = 1300; p.bwF2 = 3200; p.bwFormant = 0.7f; p.bwQ = 4; p.bwNoise = 0.04f; p.attack = 0.02f; p.sustain = 0.9f; p.release = 0.06f; p.cutoff = 7000; p.vibDepth = 3; p.level = 1.0f; });
    add (W, "Crumhorn", 71, [] (Params& p) { p.bow = 1; p.bwPulse = 1.0f; p.bwWidth = 0.5f; p.bwF1 = 700; p.bwF2 = 1900; p.bwFormant = 0.5f; p.bwQ = 3; p.bwNoise = 0.02f; p.attack = 0.015f; p.sustain = 0.9f; p.release = 0.05f; p.cutoff = 3500; p.level = -1.5f; });
    add (W, "Chalumeau", 71, [] (Params& p) { p.bow = 1; p.bwPulse = 0.9f; p.bwWidth = 0.5f; p.bwF1 = 600; p.bwF2 = 1600; p.bwFormant = 0.45f; p.bwQ = 3; p.bwNoise = 0.04f; p.attack = 0.04f; p.sustain = 0.9f; p.release = 0.1f; p.cutoff = 2500; p.vibDepth = 5; p.level = 2.0f; });
    add (B, "Tubular Bells", 14, [&] (Params& p) { bell (p); p.blRatio = 2.4f; p.blIndex = 2.5f; p.blInharm = 0.3f; p.blDecay = 4.0f; p.blIdxDecay = 0.5f; p.release = 1.5f; });
    add (B, "Vibraphone", 11, [&] (Params& p) { bell (p); p.blRatio = 4.0f; p.blIndex = 0.6f; p.blDecay = 3.0f; p.tremolo = 0.3f; p.tremRate = 5.0f; p.release = 0.8f; });
    add (M, "Phoenix Feather", 98, [&] (Params& p) { harp (p); p.plBright = 0.9f; p.bell = 0.4f; p.blRatio = 3.0f; p.blIndex = 1.2f; p.blDecay = 1.5f; p.shimmer = 0.5f; p.sparkle = 0.35f; p.ensemble = 0.3f; });
    add (M, "Mermaid Song", 52, [] (Params& p) { p.bow = 1; p.bwF1 = 400; p.bwF2 = 2200; p.bwFormant = 0.85f; p.bwQ = 6; p.bwNoise = 0.03f; p.attack = 0.3f; p.release = 0.9f; p.cutoff = 3800; p.ensemble = 0.6f; p.shimmer = 0.4f; p.vibDepth = 10; p.vibDelay = 0.4f; p.velSens = 0.3f; });
    add (M, "Dragon Glass", 98, [&] (Params& p) { bell (p); p.blRatio = 1.41f; p.blIndex = 2.0f; p.blInharm = 0.35f; p.blDecay = 3.0f; p.shimmer = 0.4f; p.tremolo = 0.15f; p.ensemble = 0.35f; });
    add (M, "Will-o'-Wisp Flute", 73, [&] (Params& p) { recorder (p); p.r4 = 0.25f; p.shimmer = 0.5f; p.sparkle = 0.4f; p.ensemble = 0.4f; p.tremolo = 0.1f; p.release = 0.4f; });
    return v;
}
} // namespace

/** Nine variants of every instrument: six magical ones, and three that suit the way it sounds. */
std::vector<Preset> withVariants (const std::vector<Preset>& bases)
{
    struct Mod { const char* word; std::function<void (Params&)> apply; };
    const std::vector<Mod> magical {
        { "Enchanted", [] (Params& p) { p.shimmer = juce::jmax (p.shimmer, 0.4f); p.shimmerTime = 0.9f; p.sparkle = juce::jmax (p.sparkle, 0.25f); } },
        { "Starlit",   [] (Params& p) { p.sparkle = juce::jmax (p.sparkle, 0.55f); p.shimmer = juce::jmax (p.shimmer, 0.2f); p.cutoff *= 1.2f; } },
        { "Moonlit",   [] (Params& p) { p.cutoff *= 0.6f; p.shimmer = juce::jmax (p.shimmer, 0.35f); p.shimmerTime = 1.6f; p.ensemble = juce::jmax (p.ensemble, 0.4f); p.release *= 1.5f; } },
        { "Fae",       [] (Params& p) { p.ensemble = juce::jmax (p.ensemble, 0.55f); p.tremolo = juce::jmax (p.tremolo, 0.12f); p.tremRate = 4.0f; p.shimmer = juce::jmax (p.shimmer, 0.3f); } },
        { "Arcane",    [] (Params& p) { p.tremolo = juce::jmax (p.tremolo, 0.25f); p.tremRate = 6.5f; p.shimmer = juce::jmax (p.shimmer, 0.5f); p.shimmerTime = 0.5f; p.reso = juce::jmax (p.reso, 0.3f); } },
        { "Crystal",   [] (Params& p) { if (p.bell < 0.3f) { p.bell = 0.35f; p.blRatio = 4.0f; p.blIndex = 1.0f; p.blDecay = 1.5f; p.blIdxDecay = 0.15f; } else { p.blInharm = juce::jmax (p.blInharm, 0.3f); } p.cutoff = juce::jmax (p.cutoff, 9000.0f); } },
    };
    const std::vector<Mod> pluck {
        { "Bright", [] (Params& p) { p.plBright = juce::jmin (1.0f, p.plBright + 0.15f); p.cutoff *= 1.5f; p.plPos *= 0.8f; } },
        { "Muted",  [] (Params& p) { p.plDecay *= 0.35f; p.plBright = juce::jmax (0.2f, p.plBright - 0.2f); p.cutoff *= 0.7f; p.level += 3.0f; } },
        { "Royal",  [] (Params& p) { p.plOct = juce::jmax (p.plOct, 0.5f); p.plDecay *= 1.3f; p.ensemble = juce::jmax (p.ensemble, 0.2f); } },
    };
    const std::vector<Mod> pipe {
        { "Bright",     [] (Params& p) { p.r4 += 0.3f; p.r2 += 0.25f; p.r223 += 0.1f; p.cutoff *= 1.4f; } },
        { "Soft",       [] (Params& p) { p.cutoff *= 0.5f; p.chiff *= 0.5f; p.r2 *= 0.3f; p.r223 *= 0.3f; p.r135 *= 0.3f; p.r1 *= 0.3f; p.level -= 1.0f; } },
        { "Tremulant",  [] (Params& p) { p.tremolo = juce::jmax (p.tremolo, 0.22f); p.tremRate = 5.5f; p.vibDepth = juce::jmax (p.vibDepth, 5.0f); p.vibRate = 5.5f; } },
    };
    const std::vector<Mod> bow {
        { "Con Sordino", [] (Params& p) { p.cutoff *= 0.5f; p.bwFormant = juce::jmin (1.0f, p.bwFormant + 0.1f); p.vibDepth *= 0.7f; p.attack *= 1.5f; } },
        { "Spirited",    [] (Params& p) { p.attack *= 0.5f; p.fEnv += 0.5f; p.fDecay = 0.15f; p.vibDepth += 4; p.velSens = juce::jmin (1.0f, p.velSens + 0.2f); } },
        { "Consort",     [] (Params& p) { p.ensemble = juce::jmax (p.ensemble, 0.55f); p.attack *= 1.3f; p.vibDepth *= 0.8f; } },
    };
    const std::vector<Mod> bell {
        { "Bright", [] (Params& p) { p.blIndex *= 1.5f; p.cutoff *= 1.3f; } },
        { "Soft",   [] (Params& p) { p.blIndex *= 0.5f; p.cutoff *= 0.6f; p.level -= 1.0f; } },
        { "Long",   [] (Params& p) { p.blDecay *= 2.0f; p.release *= 2.0f; p.plDecay *= 1.5f; } },
    };
    std::vector<Preset> out;
    juce::StringArray names;
    for (auto& b : bases) names.add (b.name);
    for (auto& b : bases)
    {
        const auto& p = b.p;
        const float m = juce::jmax (p.pluck, p.pipe, juce::jmax (p.bow, p.bell));
        const auto& own = m == p.pluck ? pluck : m == p.pipe ? pipe : m == p.bow ? bow : bell;
        Preset base = b;
        base.group = b.category + " · " + b.name;
        out.push_back (base);
        std::vector<const Mod*> mods;
        for (auto& x : magical) mods.push_back (&x);
        for (auto& x : own) mods.push_back (&x);
        for (auto* mod : mods)
        {
            Preset v = base;
            juce::String word (mod->word);
            v.name = b.name.containsWholeWord (word) || b.name.startsWith ("Enchanted") || b.name.startsWith ("Starlight")
                       ? b.name + " (" + word + ")" : word + " " + b.name;
            if (names.contains (v.name)) v.name = b.name + " (" + word + ")";
            names.add (v.name);
            mod->apply (v.p);
            out.push_back (v);
        }
    }
    return out;
}

const std::vector<Preset>& presets()
{
    static const std::vector<Preset> list = withVariants (makePresets());
    return list;
}

const Preset& find (const juce::String& name)
{
    for (auto& p : presets()) if (p.name == name) return p;
    return presets().front();
}

juce::StringArray categories()
{
    juce::StringArray c;
    for (auto& p : presets()) c.addIfNotAlreadyThere (p.category);
    return c;
}

juce::AudioBuffer<float> render (const std::vector<Event>& events, const Params& p, double sampleRate, int total)
{
    juce::AudioBuffer<float> out (2, juce::jmax (1, total));
    out.clear();
    Synth synth (p, (float) sampleRate);
    auto* l = out.getWritePointer (0);
    auto* r = out.getWritePointer (1);
    size_t e = 0;
    int pos = 0;
    while (pos < total)
    {
        while (e < events.size() && events[e].sample <= pos)
        {
            const auto& ev = events[e++];
            if (ev.on) synth.noteOn (ev.pitch, ev.velocity); else synth.noteOff (ev.pitch);
        }
        const int next = e < events.size() ? juce::jmin (total, events[e].sample) : total;
        const int n = juce::jmax (1, next - pos);
        synth.process (l + pos, r + pos, juce::jmin (n, total - pos));
        pos += n;
    }
    return out;
}
} // namespace arcana
