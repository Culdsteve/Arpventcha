#include "GrainSynth.h"
#include <cmath>
#include <array>
#include <cstring>
#include <memory>

namespace aether
{
namespace
{
constexpr float pi = 3.14159265f, twoPi = 6.283185307f;

struct SineTable
{
    static constexpr int size = 4096;
    std::array<float, size + 1> t;
    SineTable() { for (int i = 0; i <= size; ++i) t[(size_t) i] = std::sin (twoPi * (float) i / (float) size); }
};
inline float sine (float phase)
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
    uint32_t s = 77777;
    float next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (float) (int32_t) s * (1.0f / 2147483648.0f); }
    float uni() { return 0.5f + 0.5f * next(); }
};

struct Svf
{
    float ic1 = 0, ic2 = 0, a1 = 0, a2 = 0, a3 = 0, k = 1;
    void set (float fc, float q, float sr)
    {
        fc = juce::jlimit (20.0f, 0.45f * sr, fc);
        const float g = std::tan (pi * fc / sr);
        k = 1.0f / juce::jmax (0.5f, q);
        a1 = 1.0f / (1.0f + g * (g + k)); a2 = g * a1; a3 = g * a2;
    }
    void copyCoefs (const Svf& o) { a1 = o.a1; a2 = o.a2; a3 = o.a3; k = o.k; }
    void tick (float x, float& lp, float& bp)
    {
        const float v3 = x - ic2;
        const float v1 = a1 * ic1 + a2 * v3;
        const float v2 = ic2 + a2 * ic1 + a3 * v3;
        ic1 = 2.0f * v1 - ic1; ic2 = 2.0f * v2 - ic2;
        lp = v2; bp = v1;
    }
    float lowpass (float x) { float l, b; tick (x, l, b); return l; }
    float bandpass (float x) { float l, b; tick (x, l, b); return b * k; }
};

// ---------------------------------------------------------------- the grain source
// A single-cycle wave on a half-harmonic grid (index k sounds at k/2 times the note), so an organ's sub-octave
// rank fits too. Mip levels keep every note free of aliasing.
constexpr int tableSize = 2048, maxK = 128, numLevels = 8;

struct Source
{
    arcana::Params key;
    std::array<std::vector<float>, numLevels> table;   // level L holds harmonics k <= maxK >> L
    // bell partials (ratios to the note) and their weights, for the sine grains
    std::vector<float> ratio, weight;
    float wPluck = 0, wPipe = 0, wBow = 0, wBell = 0;   // shares of the models (sum 1)
};

std::array<float, maxK + 1> spectrumOf (const arcana::Params& p, float& wPluck, float& wPipe, float& wBow, float& wBell)
{
    std::array<float, maxK + 1> pl {}, og {}, bw {}, out {};
    // plucked string: 1/n, combed at the pluck position, darker when the string is dull
    for (int n = 1; 2 * n <= maxK; ++n)
    {
        float a = (1.0f / (float) n) * (0.15f + std::abs (std::sin (pi * (float) n * p.plPos)))
                  * std::exp (-(float) (n - 1) * (1.0f - p.plBright) * 0.22f);
        if (n <= 2) a *= 1.0f + 0.6f * p.plBody;
        pl[(size_t) (2 * n)] += a;
        if (p.plOct > 0 && 4 * n <= maxK) pl[(size_t) (4 * n)] += 0.6f * p.plOct * a;
    }
    // organ ranks: sub, 8', 4', 2 2/3', 2', 1 3/5', 1', and a buzzing reed
    const float ranks[7] = { p.rSub, p.r8, p.r4, p.r223, p.r2, p.r135, p.r1 };
    const int rk[7] = { 1, 2, 4, 6, 8, 10, 16 };
    for (int r = 0; r < 7; ++r) og[(size_t) rk[r]] += ranks[r];
    if (p.reed > 0)
        for (int n = 1; 2 * n <= maxK; ++n) og[(size_t) (2 * n)] += p.reed * 0.6f * std::abs (std::sin (pi * (float) n * 0.18f)) / (float) n;
    // bow and reed: a saw blended towards a pulse
    for (int n = 1; 2 * n <= maxK; ++n)
    {
        const float saw = 1.0f / (float) n;
        const float pulse = std::abs (std::sin (pi * (float) n * p.bwWidth)) * 1.27f / (float) n;
        bw[(size_t) (2 * n)] = saw * (1.0f - p.bwPulse) + pulse * p.bwPulse;
    }
    auto rms = [] (const std::array<float, maxK + 1>& s) { float e = 0; for (auto a : s) e += a * a; return std::sqrt (0.5f * e) + 1.0e-9f; };
    const float total = p.pluck + p.pipe + p.bow + p.bell;
    const float t = total > 0 ? total : 1.0f;
    wPluck = p.pluck / t; wPipe = p.pipe / t; wBow = p.bow / t; wBell = p.bell / t;
    if (total <= 0) wPipe = 1.0f;
    const float sPl = wPluck / rms (pl), sOg = wPipe / rms (og), sBw = wBow / rms (bw);
    for (int k = 0; k <= maxK; ++k) out[(size_t) k] = pl[(size_t) k] * sPl + og[(size_t) k] * sOg + bw[(size_t) k] * sBw;
    // a bell's harmonic body (its partials come as their own grains)
    if (wBell > 0) out[2] += wBell * 0.9f;
    return out;
}

std::shared_ptr<Source> makeSource (const arcana::Params& p)
{
    auto s = std::make_shared<Source>();
    s->key = p;
    const auto spec = spectrumOf (p, s->wPluck, s->wPipe, s->wBow, s->wBell);
    // fixed scattered phases keep the wave's peaks low
    std::array<float, maxK + 1> ph {};
    uint32_t h = 12345;
    for (auto& x : ph) { h = h * 1664525u + 1013904223u; x = (float) (h >> 8) / 16777216.0f; }
    for (int L = 0; L < numLevels; ++L)
    {
        auto& tb = s->table[(size_t) L];
        tb.assign ((size_t) tableSize + 1, 0.0f);
        const int top = maxK >> L;
        for (int k = 1; k <= top; ++k)
        {
            const float a = spec[(size_t) k];
            if (a <= 1.0e-5f) continue;
            for (int i = 0; i < tableSize; ++i) tb[(size_t) i] += a * sine (ph[(size_t) k] + (float) k * (float) i / (float) tableSize);
        }
        tb[(size_t) tableSize] = tb[0];
    }
    float peak = 1.0e-6f;
    for (int i = 0; i < tableSize; ++i) peak = juce::jmax (peak, std::abs (s->table[0][(size_t) i]));
    for (auto& tb : s->table) for (auto& x : tb) x /= peak;
    // bell partials: the FM pair's sidebands (carrier +- k * ratio), plus the struck-bell minor third partial
    if (s->wBell > 0)
    {
        float fact = 1;
        for (int k = 0; k <= 3; ++k)
        {
            if (k > 0) fact *= (float) k;
            const float a = std::pow (juce::jmax (0.2f, p.blIndex) * 0.5f, (float) k) / fact;
            for (int sgn : { 1, -1 })
            {
                if (k == 0 && sgn < 0) continue;
                const float r = std::abs (1.0f + (float) sgn * (float) k * p.blRatio);
                if (r < 0.2f) continue;
                s->ratio.push_back (r); s->weight.push_back (a);
            }
        }
        s->ratio.push_back (2.76f); s->weight.push_back (0.3f + p.blInharm);
        s->ratio.push_back (2.0f);  s->weight.push_back (0.35f);
        float sum = 0;
        for (auto w : s->weight) sum += w;
        for (auto& w : s->weight) w /= sum;
    }
    return s;
}

/** Sources are cached: a segment renders each track's preset again and again. */
std::shared_ptr<Source> sourceFor (const arcana::Params& p)
{
    static std::vector<std::shared_ptr<Source>> cache;
    for (auto& c : cache) if (std::memcmp (&c->key, &p, sizeof (arcana::Params)) == 0) return c;
    auto s = makeSource (p);
    cache.insert (cache.begin(), s);
    if (cache.size() > 12) cache.pop_back();
    return s;
}

// ---------------------------------------------------------------- voices
struct Grain
{
    bool on = false, partial = false;
    float phase = 0, inc = 0;     // inc in cycles per sample (at the note's pitch, before vibrato)
    int age = 0, len = 1, atk = 1;
    float amp = 1, gl = 0, gr = 0;
};

constexpr int maxGrains = 40;

struct Voice
{
    bool active = false, releasing = false;
    int pitch = 60, level = 0;
    float vel = 0.8f, freq = 261.6f, velGain = 1;
    long age = 0;
    double t = 0;
    int stage = 0;
    float env = 0, relCoef = 0.999f, wait = 0, t60 = 1;
    std::array<Grain, maxGrains> grains;
    Svf fl, fr, f1l, f1r, f2l, f2r, burstBp;
    float burst = 0;
};

class Synth
{
public:
    Synth (const arcana::Params& params, float sampleRate) : p (params), sr (sampleRate)
    {
        src = sourceFor (p);
        c = cloudOf (p);
        grainLen = c.grainMs * 0.001f;
        // percussive sounds open their grains fast and let them ring away
        perc = juce::jlimit (0.0f, 1.0f, src->wPluck + src->wBell);
        // overlapping grains add up: keep the cloud about as loud as one oscillator
        norm = 1.0f / std::sqrt (juce::jmax (1.0f, c.density * grainLen * (0.5f - 0.2f * perc)));
        const float trim = src->wPluck * 0.28f + src->wPipe * 0.74f + src->wBow * 1.27f + src->wBell * 0.56f;
        gain = 0.85f * trim * norm * juce::Decibels::decibelsToGain (p.level);
        formant = src->wBow * p.bwFormant;
    }

    void noteOn (int pitch, float velocity)
    {
        for (auto& v : voices) if (v.active && ! v.releasing && v.pitch == pitch) release (v);
        Voice* v = nullptr;
        for (auto& x : voices) if (! x.active) { v = &x; break; }
        if (v == nullptr)
        {
            float best = 1.0e9f;
            for (auto& x : voices) if (x.releasing && x.env < best) { best = x.env; v = &x; }
            if (v == nullptr) { long oldest = -1; for (auto& x : voices) if (oldest < 0 || x.age < oldest) { oldest = x.age; v = &x; } }
        }
        start (*v, pitch, velocity);
    }

    void noteOff (int pitch) { for (auto& v : voices) if (v.active && ! v.releasing && v.pitch == pitch) release (v); }

    void process (float* outL, float* outR, int n)
    {
        for (int s = 0; s < n; s += 32)
        {
            const int len = juce::jmin (32, n - s);
            for (auto& v : voices) if (v.active) renderVoice (v, outL + s, outR + s, len);
        }
        for (int i = 0; i < n; ++i) { outL[i] *= gain; outR[i] *= gain; }
    }

private:
    const arcana::Params& p;
    float sr;
    std::shared_ptr<Source> src;
    Cloud c;
    float grainLen = 0.08f, perc = 0, norm = 1, gain = 1, formant = 0;
    std::array<Voice, 16> voices;
    long counter = 0;
    Noise rnd;

    void start (Voice& v, int pitch, float velocity)
    {
        v.active = true; v.releasing = false;
        v.pitch = pitch;
        v.vel = juce::jlimit (0.0f, 1.0f, velocity);
        v.velGain = (1.0f - p.velSens) + p.velSens * v.vel;
        v.freq = 440.0f * std::pow (2.0f, (float) (pitch - 69) / 12.0f);
        v.age = ++counter;
        v.t = 0; v.stage = 0; v.env = 0;
        v.fl = v.fr = v.f1l = v.f1r = v.f2l = v.f2r = v.burstBp = Svf();
        for (auto& g : v.grains) g.on = false;
        // the mip level: the highest harmonics that stay below Nyquist (index k sounds at k/2 x the note)
        const float allowed = 0.45f * sr / (0.5f * v.freq * 1.5f);   // 1.5: room for shimmer and spray
        v.level = 0;
        while (v.level < numLevels - 1 && (float) (maxK >> v.level) > allowed) ++v.level;
        v.t60 = p.plDecay * std::sqrt (261.6f / juce::jmax (30.0f, v.freq));
        if (formant > 0) { v.f1l.set (p.bwF1, p.bwQ, sr); v.f1r.copyCoefs (v.f1l); v.f2l.set (p.bwF2, p.bwQ, sr); v.f2r.copyCoefs (v.f2l); }
        // the onset: a quill's click or a pipe's chiff, as a short burst of tuned noise
        v.burst = src->wPluck * p.plClick * 0.6f + src->wPipe * p.chiff * 0.7f + src->wBow * p.bwNoise * 3.0f;
        v.burstBp.set (juce::jlimit (500.0f, 9000.0f, v.freq * 3.0f), 1.6f, sr);
        // the first grains start at once (a percussive one already open), so the note speaks on time
        spawn (v, true);
        if (c.density * grainLen > 1.5f) spawn (v, false);
        v.wait = sr / c.density * (0.5f + 0.5f * rnd.uni());
    }

    void release (Voice& v)
    {
        v.releasing = true; v.stage = 2;
        float rel = juce::jmax (0.005f, p.release);
        if (src->wPluck > 0) rel = rel * (1.0f - src->wPluck) + src->wPluck * juce::jmin (rel, juce::jmax (0.06f, p.plDamp * 2.5f));
        v.relCoef = std::exp (-6.9f / (rel * sr));
    }

    void spawn (Voice& v, bool first)
    {
        Grain* g = nullptr;
        for (auto& x : v.grains) if (! x.on) { g = &x; break; }
        if (g == nullptr) return;
        const bool partial = src->wBell > 0 && ! src->ratio.empty() && rnd.uni() < src->wBell * 0.85f;
        float semis = rnd.next() * c.spray * 0.35f;   // up to +-35 cents
        const float pick = rnd.uni();
        if (pick < c.shimmer * 0.45f) semis += 12.0f;
        else if (pick < c.shimmer * 0.7f) semis += 19.0f;
        else if (pick < c.shimmer * 0.78f) semis -= 12.0f;
        float mul = std::pow (2.0f, semis / 12.0f);
        float amp = 1.0f;
        if (partial)
        {
            // a bell partial, chosen by its weight
            float r = rnd.uni(), acc = 0;
            size_t k = 0;
            for (; k + 1 < src->weight.size(); ++k) { acc += src->weight[k]; if (r <= acc) break; }
            mul *= src->ratio[k];
            if (v.freq * mul > 0.45f * sr) return;
            amp = 1.3f;
        }
        g->on = true;
        g->partial = partial;
        // table grains run on the half-harmonic grid
        g->inc = v.freq * mul / sr * (partial ? 1.0f : 0.5f);
        g->phase = rnd.uni();
        const float lenS = grainLen * (partial ? 1.8f : 1.0f) * (1.0f + rnd.next() * c.spray * 0.4f);
        g->len = juce::jmax (16, (int) (lenS * sr));
        g->atk = juce::jmax (4, (int) ((float) g->len * (0.5f - 0.42f * perc)));
        g->age = first ? g->atk : 0;   // the first grain is already open: the envelope shapes the onset
        g->amp = amp * (0.75f + 0.25f * rnd.uni());
        const float pan = juce::jlimit (-1.0f, 1.0f, p.spread * (float) (v.pitch - 64) / 24.0f + rnd.next() * c.width);
        g->gl = std::cos ((pan + 1.0f) * 0.25f * pi);
        g->gr = std::sin ((pan + 1.0f) * 0.25f * pi);
    }

    void renderVoice (Voice& v, float* outL, float* outR, int len)
    {
        const float tv = (float) v.t;
        const float vibAmt = p.vibDepth * juce::jlimit (0.0f, 1.0f, (tv - p.vibDelay) / 0.4f);
        const float vib = vibAmt > 0 ? std::pow (2.0f, vibAmt * sine (tv * p.vibRate) / 1200.0f) : 1.0f;
        const float fenv = p.fEnv != 0 ? p.fEnv * std::exp (-tv / juce::jmax (0.01f, p.fDecay)) : 0.0f;
        const float fc = p.cutoff * std::pow (2.0f, p.keyTrack * (float) (v.pitch - 60) / 12.0f + fenv);
        v.fl.set (fc, 0.5f + p.reso * 4.0f, sr); v.fr.copyCoefs (v.fl);
        const float atkInc = 1.0f / juce::jmax (1.0f, p.attack * sr);
        const float decCoef = std::exp (-6.9f / (juce::jmax (0.005f, p.decay) * sr));
        // the instrument's own fade: strings and bells ring away, pipes and bows hold
        const float nat = src->wPluck * std::exp (-6.9f * tv / juce::jmax (0.05f, v.t60))
                        + src->wBell * std::exp (-tv / juce::jmax (0.05f, p.blDecay))
                        + src->wPipe + src->wBow;
        const float trem = p.tremolo > 0 ? 1.0f - p.tremolo * 0.5f * (1.0f - std::cos (twoPi * p.tremRate * tv)) : 1.0f;
        const auto& tb = src->table[(size_t) v.level];
        const float spawnEvery = sr / c.density;
        float peak = 0;
        for (int i = 0; i < len; ++i)
        {
            if (v.stage == 0) { v.env += atkInc; if (v.env >= 1.0f) { v.env = 1.0f; v.stage = 1; } }
            else if (v.stage == 1) v.env = p.sustain + (v.env - p.sustain) * decCoef;
            else v.env *= v.relCoef;

            if (--v.wait <= 0)
            {
                spawn (v, false);
                v.wait += spawnEvery * (1.0f + rnd.next() * c.spray * 0.8f);
                // fairy dust: bright short partial grains
                if (p.sparkle > 0 && rnd.uni() < p.sparkle * 0.5f)
                    if (auto* g = freeGrain (v))
                    {
                        static constexpr float harm[6] = { 3.0f, 4.0f, 5.0f, 6.0f, 8.0f, 10.0f };
                        const float fr = v.freq * harm[(int) (rnd.uni() * 5.99f)];
                        if (fr < 0.45f * sr)
                        {
                            g->on = true; g->partial = true; g->inc = fr / sr; g->phase = 0;
                            g->len = juce::jmax (16, (int) ((0.02f + 0.05f * rnd.uni()) * sr)); g->atk = 4; g->age = 0;
                            g->amp = p.sparkle * 1.4f * (0.4f + 0.6f * rnd.uni());
                            const float pan = rnd.next();
                            g->gl = std::cos ((pan + 1.0f) * 0.25f * pi); g->gr = std::sin ((pan + 1.0f) * 0.25f * pi);
                        }
                    }
            }
            float l = 0, r = 0;
            for (auto& g : v.grains)
            {
                if (! g.on) continue;
                float w;
                if (g.age < g.atk) { w = std::sin (0.5f * pi * (float) g.age / (float) g.atk); }
                else { w = std::cos (0.5f * pi * (float) (g.age - g.atk) / (float) juce::jmax (1, g.len - g.atk)); }
                w *= w;
                float s;
                if (g.partial) s = sine (g.phase);
                else
                {
                    const float x = g.phase * (float) tableSize;
                    const int k = (int) x;
                    s = tb[(size_t) k] + (x - (float) k) * (tb[(size_t) k + 1] - tb[(size_t) k]);
                }
                s *= w * g.amp;
                l += s * g.gl; r += s * g.gr;
                g.phase += g.inc * vib; if (g.phase >= 1.0f) g.phase -= 1.0f;
                if (++g.age >= g.len) g.on = false;
            }
            if (v.burst > 1.0e-4f)
            {
                const float b = v.burst * v.burstBp.bandpass (rnd.next()) / juce::jmax (0.2f, norm);
                l += b; r += b;
                v.burst *= 0.9985f - 0.0015f * perc;
            }
            if (formant > 0)
            {
                l = l * (1.0f - formant) + formant * 1.4f * (v.f1l.bandpass (l) + 0.7f * v.f2l.bandpass (l));
                r = r * (1.0f - formant) + formant * 1.4f * (v.f1r.bandpass (r) + 0.7f * v.f2r.bandpass (r));
            }
            const float a = v.env * v.velGain * trem * nat;
            l = v.fl.lowpass (l) * a;
            r = v.fr.lowpass (r) * a;
            outL[i] += l; outR[i] += r;
            peak = juce::jmax (peak, a);
        }
        v.t += (double) len / sr;
        const bool quietEnv = v.stage == 2 && v.env < 1.0e-4f;
        const bool decayed = v.t > 0.3 && peak < 1.0e-4f;
        if (quietEnv || decayed) v.active = false;
    }

    Grain* freeGrain (Voice& v) { for (auto& g : v.grains) if (! g.on) return &g; return nullptr; }
};
} // namespace

Cloud cloudOf (const arcana::Params& p)
{
    const float total = p.pluck + p.pipe + p.bow + p.bell;
    const float t = total > 0 ? total : 1.0f;
    const float wP = p.pluck / t, wO = total > 0 ? p.pipe / t : 1.0f, wB = p.bow / t, wL = p.bell / t;
    Cloud c;
    c.grainMs = wP * 55 + wO * 120 + wB * 95 + wL * 140;
    c.density = wP * 75 + wO * 60 + wB * 60 + wL * 45;
    // the magic layer becomes the cloud's character: ensemble scatters it, shimmer lifts it, vibrato loosens it
    c.spray = juce::jlimit (0.05f, 1.0f, 0.18f + 0.6f * p.ensemble + 0.15f * p.sparkle + (p.vibDepth > 0 ? 0.06f : 0.0f));
    c.shimmer = juce::jlimit (0.0f, 0.9f, 0.04f + 1.1f * p.shimmer + 0.2f * p.sparkle);
    c.width = juce::jlimit (0.15f, 0.9f, 0.3f + 0.5f * p.ensemble + 0.3f * p.spread);
    // long, slow sounds get longer, smoother grains
    if (p.attack > 0.2f) { c.grainMs *= 1.6f; c.density *= 0.85f; }
    return c;
}

juce::AudioBuffer<float> render (const std::vector<arcana::Event>& events, const arcana::Params& p, double sampleRate, int total)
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
} // namespace aether
