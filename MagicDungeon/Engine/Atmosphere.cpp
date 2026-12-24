#include "Atmosphere.h"
#include <cmath>
#include <vector>

namespace arp::dungeon::Atmosphere
{
juce::StringArray names()
{
    return { "None", "Dripping cave", "Howling wind", "Torchlit hall", "Deep rumble", "Underground river",
             "Crypt whispers", "Chains and iron", "Magic sparkles", "Temple chimes", "Dragon's breath",
             "Footsteps in the dark", "Bubbling cauldron" };
}

namespace
{
constexpr float twoPi = 6.283185307f;

struct Noise
{
    uint32_t s;
    explicit Noise (juce::int64 seed) : s ((uint32_t) (seed * 2654435761u) | 1u) {}
    float next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (float) (int32_t) s * (1.0f / 2147483648.0f); }
    float uni() { return 0.5f + 0.5f * next(); }
    float range (float a, float b) { return a + (b - a) * uni(); }
};

/** State-variable filter (Chamberlin, oversampled-safe for the ranges used here). */
struct Svf
{
    float lp = 0, bp = 0, hp = 0;
    void run (float x, float fc, float q, float sr)
    {
        const float f = juce::jmin (1.4f, 2.0f * std::sin (3.14159265f * juce::jmin (fc, sr * 0.2f) / sr));
        hp = x - lp - bp / q;
        bp += f * hp;
        lp += f * bp;
    }
};

struct OnePole
{
    float y = 0;
    float lp (float x, float fc, float sr) { y += (1.0f - std::exp (-twoPi * fc / sr)) * (x - y); return y; }
};

struct Ctx
{
    double sr;
    int len, extra;
    juce::AudioBuffer<float> bed, ev;   // continuous bed (crossfaded at the loop) and events (folded)
    Noise rnd;
    Ctx (double s, int l, juce::int64 seed) : sr (s), len (l), extra ((int) (s * 5.0)), bed (2, l + (int) (s * 5.0)), ev (2, l + (int) (s * 5.0)), rnd (seed)
    {
        bed.clear(); ev.clear();
    }
    int total() const { return len + extra; }
    void addEv (int at, float l, float r) { if (at >= 0 && at < total()) { ev.addSample (0, at, l); ev.addSample (1, at, r); } }
    static void pan (float p, float& l, float& r) { l = std::cos ((p + 1.0f) * 0.25f * 3.14159265f); r = std::sin ((p + 1.0f) * 0.25f * 3.14159265f); }
    /** Random event times over the loop: average gap `mean` seconds. */
    std::vector<double> times (double meanGap, double minGap)
    {
        std::vector<double> t;
        const double secs = len / sr;
        double x = rnd.uni() * meanGap;
        while (x < secs) { t.push_back (x); x += juce::jmax (minGap, -std::log (juce::jmax (1.0e-4f, rnd.uni())) * meanGap); }
        return t;
    }
};

// ---------------------------------------------------------------- events
void drip (Ctx& c, double t)
{
    const float f0 = c.rnd.range (700.0f, 2300.0f), vol = c.rnd.range (0.25f, 0.7f), p = c.rnd.range (-0.9f, 0.9f);
    float pl, pr; Ctx::pan (p, pl, pr);
    const int at = (int) (t * c.sr), n = (int) (0.14 * c.sr);
    float ph = 0;
    for (int i = 0; i < n; ++i)
    {
        const float s = (float) (i / c.sr);
        const float f = f0 * (1.0f + 0.9f * (1.0f - std::exp (-s / 0.025f)));   // the "plink" rises
        ph += twoPi * f / (float) c.sr;
        const float a = vol * std::exp (-s / 0.03f) * juce::jmin (1.0f, s / 0.002f);
        const float x = std::sin (ph) * a;
        c.addEv (at + i, x * pl, x * pr);
    }
    // two cave echoes
    for (int e = 1; e <= 2; ++e)
    {
        const int d = (int) (c.sr * (0.21 * e + 0.05 * p));
        float ph2 = 0;
        for (int i = 0; i < n; ++i)
        {
            const float s = (float) (i / c.sr);
            const float f = f0 * (1.0f + 0.9f * (1.0f - std::exp (-s / 0.025f)));
            ph2 += twoPi * f / (float) c.sr;
            const float x = std::sin (ph2) * vol * 0.3f / (float) e * std::exp (-s / 0.04f);
            c.addEv (at + d + i, x * pr, x * pl);
        }
    }
}

void crackle (Ctx& c, double t, float vol)
{
    const int at = (int) (t * c.sr), n = (int) (c.sr * c.rnd.range (0.002f, 0.012f));
    float pl, pr; Ctx::pan (c.rnd.range (-0.6f, 0.6f), pl, pr);
    Svf f;
    const float fc = c.rnd.range (1500.0f, 5000.0f);
    for (int i = 0; i < n + 200; ++i)
    {
        const float x = i < n ? c.rnd.next() * vol * (1.0f - (float) i / (float) n) : 0.0f;
        f.run (x, fc, 2.0f, (float) c.sr);
        c.addEv (at + i, f.bp * pl, f.bp * pr);
    }
}

void boom (Ctx& c, double t, float vol, float fc, float decay)
{
    const int at = (int) (t * c.sr), n = (int) (c.sr * decay * 4.0);
    OnePole a, b;
    float ph = 0;
    const float f0 = c.rnd.range (38.0f, 60.0f);
    for (int i = 0; i < n; ++i)
    {
        const float s = (float) (i / c.sr);
        const float env = std::exp (-s / decay) * juce::jmin (1.0f, s / 0.03f);
        ph += twoPi * f0 * (1.0f + 0.3f * std::exp (-s / 0.2f)) / (float) c.sr;
        const float x = (a.lp (b.lp (c.rnd.next(), fc, (float) c.sr), fc, (float) c.sr) * 3.0f + std::sin (ph) * 0.6f) * env * vol;
        c.addEv (at + i, x, x);
    }
}

/** A struck metal or bell: inharmonic partials. */
void strike (Ctx& c, double t, float f0, const std::vector<float>& ratios, float decay, float vol, float pan)
{
    const int at = (int) (t * c.sr), n = (int) (c.sr * decay * 5.0);
    float pl, pr; Ctx::pan (pan, pl, pr);
    std::vector<float> ph (ratios.size(), 0.0f), dec (ratios.size()), amp (ratios.size());
    for (size_t k = 0; k < ratios.size(); ++k)
    {
        dec[k] = decay / (1.0f + 0.6f * (float) k) * c.rnd.range (0.8f, 1.2f);
        amp[k] = 1.0f / (1.0f + 0.5f * (float) k);
        ph[k] = c.rnd.uni() * twoPi;
    }
    for (int i = 0; i < n; ++i)
    {
        const float s = (float) (i / c.sr);
        float x = 0;
        for (size_t k = 0; k < ratios.size(); ++k)
        {
            const float f = f0 * ratios[k];
            if (f > c.sr * 0.45) continue;
            ph[k] += twoPi * f / (float) c.sr;
            x += std::sin (ph[k]) * amp[k] * std::exp (-s / dec[k]);
        }
        x *= vol * juce::jmin (1.0f, s / 0.001f);
        c.addEv (at + i, x * pl, x * pr);
    }
}

void chirp (Ctx& c, double t, float f0, float f1, float dur, float vol, float pan)
{
    const int at = (int) (t * c.sr), n = (int) (c.sr * dur);
    float pl, pr; Ctx::pan (pan, pl, pr);
    float ph = 0;
    for (int i = 0; i < n; ++i)
    {
        const float u = (float) i / (float) n;
        ph += twoPi * (f0 + (f1 - f0) * u) / (float) c.sr;
        const float x = std::sin (ph) * vol * std::sin (3.14159265f * u) * (1.0f - u);
        c.addEv (at + i, x * pl, x * pr);
    }
}

void whisper (Ctx& c, double t)
{
    static const float vowels[5][2] = { { 800, 1150 }, { 400, 1700 }, { 300, 2100 }, { 450, 800 }, { 325, 700 } };
    const int v = (int) (c.rnd.uni() * 4.99f);
    const float dur = c.rnd.range (0.8f, 2.4f), vol = c.rnd.range (0.3f, 0.6f), shift = c.rnd.range (0.9f, 1.3f);
    float pl, pr; Ctx::pan (c.rnd.range (-1.0f, 1.0f), pl, pr);
    const int at = (int) (t * c.sr), n = (int) (c.sr * dur);
    Svf a, b, h;
    for (int i = 0; i < n; ++i)
    {
        const float u = (float) i / (float) n;
        const float env = std::pow (std::sin (3.14159265f * u), 2.0f) * (0.7f + 0.3f * std::sin (twoPi * 5.0f * u));
        const float x = c.rnd.next();
        h.run (x, 1800.0f, 0.7f, (float) c.sr);
        a.run (x, vowels[v][0] * shift, 9.0f, (float) c.sr);
        b.run (x, vowels[v][1] * shift, 9.0f, (float) c.sr);
        const float y = (a.bp * 0.6f + b.bp * 0.5f + h.hp * 0.25f) * env * vol;
        c.addEv (at + i, y * pl, y * pr);
    }
}

void footstep (Ctx& c, double t, float vol, float pan)
{
    const int at = (int) (t * c.sr), n = (int) (c.sr * 0.35);
    float pl, pr; Ctx::pan (pan, pl, pr);
    OnePole lp;
    float ph = 0;
    for (int i = 0; i < n; ++i)
    {
        const float s = (float) (i / c.sr);
        ph += twoPi * 95.0f * (1.0f + std::exp (-s / 0.02f)) / (float) c.sr;
        const float x = (std::sin (ph) * std::exp (-s / 0.05f) + lp.lp (c.rnd.next(), 1200.0f, (float) c.sr) * 2.0f * std::exp (-s / 0.015f)) * vol;
        c.addEv (at + i, x * pl, x * pr);
    }
}

// ---------------------------------------------------------------- beds
template <typename F>
void bedLoop (Ctx& c, F&& sampleLR)
{
    for (int i = 0; i < c.total(); ++i)
    {
        float l = 0, r = 0;
        sampleLR (i, (float) (i / c.sr), l, r);
        c.bed.setSample (0, i, l);
        c.bed.setSample (1, i, r);
    }
}

/** A slow random wander 0..1 (smoothed noise). */
struct Wander
{
    float v = 0.5f, target = 0.5f, rate;
    int count = 0;
    explicit Wander (float r) : rate (r) {}
    float next (Noise& n, float sr)
    {
        if (--count <= 0) { target = n.uni(); count = (int) (sr / juce::jmax (0.05f, rate)); }
        v += (target - v) * (rate * 3.0f / sr);
        return v;
    }
};
} // namespace

juce::AudioBuffer<float> render (int type, double seconds, double sr, juce::int64 seed)
{
    const int len = juce::jmax (1, (int) (seconds * sr));
    juce::AudioBuffer<float> out (2, len);
    out.clear();
    if (type <= 0) return out;
    Ctx c (sr, len, seed + type * 7919);
    const float fsr = (float) sr;
    switch (type)
    {
        case 1:   // dripping cave
        {
            OnePole a, b;
            bedLoop (c, [&] (int, float, float& l, float& r) { const float x = a.lp (c.rnd.next(), 180.0f, fsr) * 0.5f; l = x; r = b.lp (x + c.rnd.next() * 0.02f, 300.0f, fsr); });
            for (auto t : c.times (1.1, 0.15)) drip (c, t);
            break;
        }
        case 2:   // howling wind
        {
            Svf f1, f2; OnePole pk1, pk2; Wander w1 (0.15f), w2 (0.11f), g (0.08f);
            bedLoop (c, [&] (int, float, float& l, float& r)
            {
                const float gust = 0.25f + 0.75f * std::pow (g.next (c.rnd, fsr), 1.5f);
                const float x = pk1.lp (c.rnd.next(), 3000.0f, fsr), y = pk2.lp (c.rnd.next(), 3000.0f, fsr);
                f1.run (x, 250.0f + 750.0f * w1.next (c.rnd, fsr), 5.0f, fsr);
                f2.run (y, 300.0f + 800.0f * w2.next (c.rnd, fsr), 5.0f, fsr);
                l = f1.bp * gust * 0.9f; r = f2.bp * gust * 0.9f;
            });
            break;
        }
        case 3:   // torchlit hall
        {
            OnePole a, b, fl; Wander flick (4.0f);
            bedLoop (c, [&] (int, float, float& l, float& r)
            {
                const float f = 0.5f + 0.5f * flick.next (c.rnd, fsr);
                const float x = a.lp (c.rnd.next(), 600.0f, fsr) * f * 0.5f + b.lp (c.rnd.next(), 90.0f, fsr) * 0.5f;
                l = x; r = fl.lp (x, 2000.0f, fsr);
            });
            for (auto t : c.times (0.18, 0.02)) crackle (c, t, c.rnd.range (0.1f, 0.6f));
            break;
        }
        case 4:   // deep rumble
        {
            OnePole a, b, d; Wander sw (0.1f);
            bedLoop (c, [&] (int, float, float& l, float& r)
            {
                const float x = a.lp (b.lp (c.rnd.next(), 70.0f, fsr), 70.0f, fsr) * (2.0f + 2.0f * sw.next (c.rnd, fsr));
                l = x; r = d.lp (x, 120.0f, fsr);
            });
            for (auto t : c.times (7.0, 3.0)) boom (c, t, c.rnd.range (0.3f, 0.7f), 150.0f, c.rnd.range (0.6f, 1.5f));
            break;
        }
        case 5:   // underground river
        {
            Svf f1, f2, f3, f4; Wander b1 (25.0f), b2 (31.0f), b3 (18.0f);
            bedLoop (c, [&] (int, float, float& l, float& r)
            {
                const float x = c.rnd.next(), y = c.rnd.next();
                f1.run (x, 450.0f, 1.5f, fsr); f2.run (x, 1300.0f, 3.0f, fsr);
                f3.run (y, 500.0f, 1.5f, fsr); f4.run (y, 2600.0f, 3.0f, fsr);
                const float m1 = b1.next (c.rnd, fsr), m2 = b2.next (c.rnd, fsr), m3 = b3.next (c.rnd, fsr);
                l = f1.bp * 0.35f + f2.bp * 0.3f * m1 + f4.bp * 0.12f * m3;
                r = f3.bp * 0.35f + f2.bp * 0.25f * m2 + f4.bp * 0.12f * m1;
            });
            for (auto t : c.times (0.5, 0.05)) chirp (c, t, c.rnd.range (250.0f, 500.0f), c.rnd.range (700.0f, 1400.0f), c.rnd.range (0.02f, 0.06f), c.rnd.range (0.05f, 0.18f), c.rnd.range (-0.7f, 0.7f));
            break;
        }
        case 6:   // crypt whispers
        {
            float ph1 = 0, ph2 = 0;
            bedLoop (c, [&] (int, float s, float& l, float& r)
            {
                ph1 += twoPi * 55.0f / fsr; ph2 += twoPi * 55.4f / fsr;
                const float sw = 0.5f + 0.5f * std::sin (twoPi * s / 11.0f);
                l = std::sin (ph1) * 0.12f * sw; r = std::sin (ph2) * 0.12f * sw;
            });
            for (auto t : c.times (2.2, 0.6)) whisper (c, t);
            break;
        }
        case 7:   // chains and iron
        {
            Svf f; OnePole pk;
            bedLoop (c, [&] (int, float s, float& l, float& r)
            {
                f.run (pk.lp (c.rnd.next(), 2000.0f, fsr), 400.0f + 200.0f * std::sin (twoPi * s / 13.0f), 3.0f, fsr);
                l = f.bp * 0.25f; r = f.bp * 0.22f;
            });
            for (auto t : c.times (4.0, 1.5))
            {
                const int clinks = 1 + (int) (c.rnd.uni() * 3.99f);
                const float pan = c.rnd.range (-0.8f, 0.8f);
                for (int k = 0; k < clinks; ++k)
                    strike (c, t + k * c.rnd.range (0.08f, 0.22f), c.rnd.range (320.0f, 760.0f), { 1.0f, 2.76f, 5.4f, 8.93f, 13.3f }, 0.35f, c.rnd.range (0.12f, 0.3f), pan);
            }
            break;
        }
        case 8:   // magic sparkles
        {
            Svf hp;
            bedLoop (c, [&] (int, float s, float& l, float& r)
            {
                hp.run (c.rnd.next(), 6000.0f, 0.7f, fsr);
                const float sw = 0.6f + 0.4f * std::sin (twoPi * s / 7.0f);
                l = hp.hp * 0.05f * sw; r = hp.hp * 0.05f * (1.6f - sw);
            });
            for (auto t : c.times (1.4, 0.3))
            {
                const int n = 3 + (int) (c.rnd.uni() * 8.0f);
                const float base = c.rnd.range (2000.0f, 3500.0f);
                for (int k = 0; k < n; ++k)
                    strike (c, t + k * c.rnd.range (0.03f, 0.09f), base * std::pow (2.0f, c.rnd.range (0.0f, 1.2f)), { 1.0f, 2.0f }, 0.25f, c.rnd.range (0.04f, 0.1f), c.rnd.range (-1.0f, 1.0f));
            }
            break;
        }
        case 9:   // temple chimes
        {
            OnePole a;
            bedLoop (c, [&] (int, float, float& l, float& r) { const float x = a.lp (c.rnd.next(), 250.0f, fsr) * 0.25f; l = x; r = x; });
            static const float bell[] = { 0.56f, 0.92f, 1.19f, 1.71f, 2.0f, 2.74f, 3.0f, 3.76f };
            for (auto t : c.times (6.0, 3.0))
                strike (c, t, c.rnd.range (300.0f, 620.0f), std::vector<float> (std::begin (bell), std::end (bell)), 2.2f, c.rnd.range (0.08f, 0.16f), c.rnd.range (-0.6f, 0.6f));
            break;
        }
        case 10:  // dragon's breath
        {
            OnePole a, b, d; float ph = 0;
            const double period = juce::jmax (6.0, seconds / std::round (seconds / 9.0));   // whole breaths per loop
            bedLoop (c, [&] (int, float s, float& l, float& r)
            {
                const float u = (float) std::fmod (s / period, 1.0);
                const float breath = std::pow (std::sin (3.14159265f * juce::jmin (1.0f, u * 1.6f)), 2.0f);
                ph += twoPi * (28.0f + 6.0f * breath) / fsr;
                const float growl = 0.6f + 0.4f * std::sin (ph);
                const float x = a.lp (b.lp (c.rnd.next(), 200.0f + 500.0f * breath, fsr), 300.0f + 600.0f * breath, fsr) * (0.4f + 3.0f * breath) * growl;
                l = x; r = d.lp (x, 900.0f, fsr);
            });
            break;
        }
        case 11:  // footsteps in the dark
        {
            OnePole a;
            bedLoop (c, [&] (int, float, float& l, float& r) { const float x = a.lp (c.rnd.next(), 120.0f, fsr) * 0.4f; l = x; r = x; });
            for (auto t : c.times (9.0, 5.0))
            {
                const int steps = 4 + (int) (c.rnd.uni() * 6.0f);
                float pan = c.rnd.range (-1.0f, 1.0f);
                const float dir = pan > 0 ? -0.15f : 0.15f, gap = c.rnd.range (0.5f, 0.7f);
                for (int k = 0; k < steps; ++k, pan += dir)
                    footstep (c, t + k * gap, c.rnd.range (0.25f, 0.4f) * (1.0f - 0.05f * (float) k), juce::jlimit (-1.0f, 1.0f, pan));
            }
            break;
        }
        case 12:  // bubbling cauldron
        {
            OnePole a, b;
            bedLoop (c, [&] (int, float, float& l, float& r) { const float x = a.lp (c.rnd.next(), 300.0f, fsr) * 0.6f; l = x; r = b.lp (x, 500.0f, fsr); });
            for (auto t : c.times (0.12, 0.02)) chirp (c, t, c.rnd.range (150.0f, 400.0f), c.rnd.range (500.0f, 1100.0f), c.rnd.range (0.03f, 0.09f), c.rnd.range (0.08f, 0.3f), c.rnd.range (-0.5f, 0.5f));
            break;
        }
        default: break;
    }
    // the loop: the bed's end crossfades into its start (equal power), the events' tails wrap around
    const int fade = juce::jmin ((int) (sr * 3.0), len / 3);
    for (int ch = 0; ch < 2; ++ch)
    {
        auto* o = out.getWritePointer (ch);
        const auto* b = c.bed.getReadPointer (ch);
        const auto* e = c.ev.getReadPointer (ch);
        for (int i = 0; i < len; ++i) o[i] = b[i] + e[i];
        for (int i = 0; i < fade; ++i)
        {
            const float u = (float) i / (float) fade;
            o[i] = b[i] * std::sin (u * 1.5707963f) + b[len + i] * std::cos (u * 1.5707963f) + e[i];
        }
        for (int i = len; i < c.total(); ++i) o[i - len] += e[i];
    }
    // to about -20 dB peak
    const float peak = out.getMagnitude (0, len);
    if (peak > 0) out.applyGain (0.1f / peak);
    return out;
}
} // namespace arp::dungeon::Atmosphere
