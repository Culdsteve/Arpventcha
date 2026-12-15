#include "StyleComposer.h"
#include <map>

namespace fbs
{
namespace
{
const char* const roleIds[] = { "melody", "counter", "accomp", "harmony", "pad", "bass", "timpani", "colour", "drums" };
constexpr int steps = 12;   // grid steps per beat

const char* styleJson =
#include "StyleData.inc"
    ;

float num (const juce::var& v, float fallback) { return v.isVoid() ? fallback : (float) (double) v; }

Style parse (const juce::var& s)
{
    Style st;
    st.name = s["name"].toString();
    st.bpm = num (s["bpm"], 120.0f);
    st.sig = { (int) s["sig"][0], (int) s["sig"][1] };
    st.key = s["key"];
    st.scale = s["scale"];
    st.phraseBars = s["phraseBars"];
    for (auto& x : *s["sections"].getArray())
    {
        SectionProfile p;
        p.label = x["label"].toString();
        for (auto& b : *x["bars"].getArray())
            p.bars.push_back (b.isArray() ? TimeSig { (int) b[0], (int) b[1] } : st.sig);
        for (auto& r : *x["roles"].getArray())
            for (int i = 0; i < NumRoles; ++i) if (r.toString() == roleIds[i]) p.roles |= 1 << i;
        p.intensity = num (x["intensity"], 1.0f);
        p.startDeg = x["startDeg"];
        p.endDeg = x["endDeg"];
        st.sections.push_back (p);
    }
    const auto& h = s["harmony"];
    for (int a = 0; a < 7; ++a)
    {
        st.start[(size_t) a] = num (h["start"][a], 0.0f);
        for (int b = 0; b < 7; ++b) st.trans[(size_t) a][(size_t) b] = num (h["trans"][a][b], 0.0f);
    }
    st.changeRate = num (h["changeRate"], 0.5f);
    st.chordsPerBar = h["perBar"];
    for (int i = 0; i < NumRoles; ++i)
    {
        const auto& r = s["roles"][roleIds[i]];
        if (r.isVoid()) continue;
        auto& p = st.roles[(size_t) i];
        p.present = true;
        p.program = r["program"];
        p.lo = r["lo"]; p.hi = r["hi"]; p.mid = r["mid"];
        if (p.hi - p.lo < 7) { p.lo = p.mid - 5; p.hi = p.mid + 6; }
        p.vel = num (r["vel"], 0.8f);
        p.velSpread = num (r["velSpread"], 0.0f);
        p.poly = num (r["poly"], 1.0f);
        p.lenMedian = num (r["lenMedian"], 0.5f);
        p.perBar = num (r["perBar"], 4.0f);
        p.legato = num (r["legato"], 0.9f);
        p.stepRatio = num (r["stepRatio"], 0.5f);
        p.repeatRatio = num (r["repeatRatio"], 0.1f);
        p.arpUp = num (r["arpUp"], 0.5f);
        p.span = (int) num (r["span"], 12.0f);
        for (auto& g : *r["grid"].getArray()) p.grid.push_back ((float) (double) g);
        if (auto* o = r["intervals"].getDynamicObject())
            for (auto& kv : o->getProperties()) p.intervals.push_back ({ kv.name.toString().getIntValue(), (float) (double) kv.value });
        if (auto* e = r["echo"].getDynamicObject())
        {
            p.echo = true;
            p.echoDelay = num (e->getProperty ("delay"), 0.5f);
            p.echoGain = juce::jlimit (0.3f, 0.95f, num (e->getProperty ("gain"), 0.8f));
        }
        if (auto* k = r["kit"].getDynamicObject())
            for (auto& kv : k->getProperties())
            {
                RoleProfile::Kit kit { kv.name.toString().getIntValue(), {}, num (kv.value["vel"], 0.7f) };
                for (auto& g : *kv.value["grid"].getArray()) kit.grid.push_back ((float) (double) g);
                p.kit.push_back (kit);
            }
    }
    return st;
}

// --------------------------------------------------------------------------- harmony helpers
struct Ctx
{
    const Style& st;
    const arp::ScaleDef& sc;
    int key, root;
    juce::Random r;
    float density, range;

    int deg (int d) const { return arp::Theory::degreeToPitch (root, sc, d); }
    int pc (int d) const { return ((deg (d) % 12) + 12) % 12; }
    bool chordTone (int pitch, int d) const
    {
        const int p = ((pitch % 12) + 12) % 12;
        return p == pc (d) || p == pc (d + 2) || p == pc (d + 4);
    }
    int snap (int p) const { return arp::Theory::snapToScale (p, key, sc); }
    /** The chord tone of degree d nearest to `pitch`, inside [lo, hi] when possible. */
    int nearestChordTone (int pitch, int d, int lo = 0, int hi = 127) const
    {
        int best = pitch, bd = 1000;
        for (int p = juce::jmax (0, pitch - 12); p <= juce::jmin (127, pitch + 12); ++p)
            if (chordTone (p, d))
            {
                const int dist = std::abs (p - pitch) + (p < lo || p > hi ? 24 : 0);
                if (dist < bd) { bd = dist; best = p; }
            }
        return best;
    }
    int rootNear (int d, int target) const
    {
        int p = pc (d);
        int best = p, bd = 1000;
        for (int o = 0; o < 11; ++o)
            if (std::abs (p + o * 12 - target) < bd) { bd = std::abs (p + o * 12 - target); best = p + o * 12; }
        return best;
    }
    std::vector<int> chordTonesIn (int d, int lo, int hi) const
    {
        std::vector<int> v;
        for (int p = lo; p <= hi; ++p) if (chordTone (p, d)) v.push_back (p);
        return v;
    }
    int pick (const std::array<float, 7>& w)
    {
        float sum = 0;
        for (auto x : w) sum += x;
        if (sum <= 0) return 0;
        float x = r.nextFloat() * sum;
        for (int i = 0; i < 7; ++i) { x -= w[(size_t) i]; if (x <= 0) return i; }
        return 6;
    }
};

float gridAt (const RoleProfile& p, int step)
{
    if (p.grid.empty()) return 0.0f;
    return p.grid[(size_t) (step % (int) p.grid.size())];
}

/** Onset steps of one bar from a grid: dependable figures (values near 1) always, the rest by chance. */
std::vector<int> barOnsets (Ctx& c, const std::vector<float>& grid, int barSteps, float densityScale, bool needFirst)
{
    std::vector<int> on;
    for (int s = 0; s < barSteps; ++s)
    {
        const float g = grid.empty() ? 0.0f : grid[(size_t) (s % (int) grid.size())];
        const float p = juce::jlimit (0.0f, 0.97f, g * densityScale);
        if (g >= 0.85f || c.r.nextFloat() < p) on.push_back (s);
    }
    if (needFirst && (on.empty() || on.front() != 0)) on.insert (on.begin(), 0);
    return on;
}

int sampleInterval (Ctx& c, const RoleProfile& p)
{
    if (p.intervals.empty()) return c.r.nextInt (5) - 2;
    float sum = 0;
    std::vector<float> w;
    for (auto& [i, f] : p.intervals)
    {
        float x = f;
        if (std::abs (i) > 4) x *= 0.5f + c.range;
        w.push_back (x);
        sum += x;
    }
    float x = c.r.nextFloat() * sum;
    for (size_t k = 0; k < w.size(); ++k) { x -= w[k]; if (x <= 0) return p.intervals[k].first; }
    return p.intervals.back().first;
}

// --------------------------------------------------------------------------- one section's material
struct Slot { double start, len; int degree; };

struct Material
{
    std::vector<Slot> slots;                       // chord slots, beats from the section start
    std::array<std::vector<Note>, NumRoles> parts; // pitched roles (timpani and drums are made per instance)
};

int degreeAt (const std::vector<Slot>& slots, double t)
{
    int d = slots.empty() ? 0 : slots.front().degree;
    for (auto& s : slots) if (s.start <= t + 1e-6) d = s.degree;
    return d;
}

std::vector<Slot> makeChords (Ctx& c, const SectionProfile& sec, const std::vector<Bar>& bars, bool final)
{
    const auto& st = c.st;
    std::vector<Slot> slots;
    for (auto& b : bars)
    {
        const bool main = b.sig.num == st.sig.num && b.sig.den == st.sig.den;
        const int n = (main && st.chordsPerBar == 2 && b.beats >= 4.0) ? 2 : 1;
        for (int k = 0; k < n; ++k) slots.push_back ({ b.start + k * b.beats / n, b.beats / n, 0 });
    }
    std::array<float, 7> startW = st.start;
    for (auto& x : startW) x += 0.15f;
    int d = c.r.nextFloat() < 0.8f ? sec.startDeg : c.pick (startW);
    for (size_t i = 0; i < slots.size(); ++i)
    {
        if (i > 0 && c.r.nextFloat() < juce::jlimit (0.2f, 0.95f, st.changeRate))
        {
            auto w = st.trans[(size_t) d];
            for (auto& x : w) x += 0.2f;
            w[(size_t) d] = 0.0f;
            d = c.pick (w);
        }
        slots[i].degree = d;
    }
    if (slots.size() > 1 && c.r.nextFloat() < 0.85f) slots.back().degree = sec.endDeg;
    if (final) slots.back().degree = 0;
    return slots;
}

/** Rhythm of `bars` bars for a line: a motif of one or two bars, repeated in phrases (a a' b a''). */
std::vector<std::vector<int>> phraseRhythm (Ctx& c, const RoleProfile& p, const std::vector<Bar>& bars)
{
    const float dens = 0.55f + 0.9f * c.density;
    std::map<int, std::vector<std::vector<int>>> motifs;   // by bar length in steps: [a, b]
    std::vector<std::vector<int>> out;
    const int n = (int) bars.size();
    for (int i = 0; i < n; ++i)
    {
        const int bs = (int) std::round (bars[(size_t) i].beats * steps);
        auto& m = motifs[bs];
        if (m.empty())
            for (int k = 0; k < 2; ++k) m.push_back (barOnsets (c, p.grid, bs, dens, true));
        // phrase position: bars 0,1 = a ; 2 = b ; 3 = a (in 4-bar groups)
        const int pos = i % 4;
        const bool contrast = pos == 2 || (pos == 1 && c.r.nextFloat() < 0.3f);
        auto bar = m[contrast ? 1 : 0];
        if (c.r.nextFloat() < 0.18f)           // small variation
        {
            auto extra = barOnsets (c, p.grid, bs, dens * 0.6f, false);
            for (auto s : extra) if (std::find (bar.begin(), bar.end(), s) == bar.end()) { bar.push_back (s); break; }
            std::sort (bar.begin(), bar.end());
        }
        out.push_back (bar);
    }
    // cadence: the section's last bar holds a long note from its first onset
    if (! out.empty() && n >= 2) out.back() = { 0 };
    return out;
}

void addEcho (std::vector<Note>& v, const RoleProfile& p)
{
    if (! p.echo) return;
    const auto n = v.size();
    for (size_t i = 0; i < n; ++i)
    {
        Note e = v[i];
        e.start += p.echoDelay;
        e.velocity *= p.echoGain;
        v.push_back (e);
    }
}

std::vector<Note> makeMelodyLine (Ctx& c, const RoleProfile& p, const std::vector<Bar>& bars,
                                  const std::vector<Slot>& slots, double length)
{
    std::vector<Note> out;
    const auto rhythm = phraseRhythm (c, p, bars);
    struct On { double t; bool strong; };
    std::vector<On> ons;
    for (size_t b = 0; b < bars.size(); ++b)
        for (auto s : rhythm[b])
        {
            const double t = bars[b].start + s / (double) steps;
            const bool strong = s == 0 || (bars[b].beats >= 4 && std::abs (s / (double) steps - bars[b].beats / 2) < 1e-6);
            ons.push_back ({ t, strong });
        }
    // a motif's intervals come back when its rhythm does: remember them per bar position
    std::map<int, std::vector<int>> motifIntervals;
    int pitch = c.nearestChordTone (p.mid, degreeAt (slots, 0.0), p.lo, p.hi);
    int barIdx = -1, inBar = 0;
    std::vector<int> current;
    for (size_t i = 0; i < ons.size(); ++i)
    {
        const double t = ons[i].t;
        int b = 0;
        while (b + 1 < (int) bars.size() && bars[(size_t) b + 1].start <= t + 1e-6) ++b;
        if (b != barIdx) { barIdx = b; inBar = 0; }
        const int deg = degreeAt (slots, t);
        if (i > 0)
        {
            const int phrasePos = b % 4;
            auto& mem = motifIntervals[phrasePos == 3 ? 0 : phrasePos];
            int iv;
            if (phrasePos == 3 && inBar < (int) mem.size() && c.r.nextFloat() < 0.75f) iv = mem[(size_t) inBar];
            else if (phrasePos == 1 && ! motifIntervals[0].empty() && inBar < (int) motifIntervals[0].size() && c.r.nextFloat() < 0.6f)
                iv = motifIntervals[0][(size_t) inBar];
            else iv = sampleInterval (c, p);
            if (phrasePos != 3 && (int) mem.size() == inBar) mem.push_back (iv);
            int next = pitch + iv;
            if (next > p.hi) next = pitch - std::abs (iv);
            if (next < p.lo) next = pitch + std::abs (iv);
            next = juce::jlimit (p.lo - 2, p.hi + 2, next);
            pitch = c.snap (next);
        }
        if (ons[i].strong || i + 1 == ons.size()) pitch = c.nearestChordTone (pitch, deg, p.lo - 2, p.hi + 2);
        if (i + 1 == ons.size()) pitch = c.rootNear (deg, pitch) - (c.rootNear (deg, pitch) - pitch > 6 ? 12 : 0);
        const double next = i + 1 < ons.size() ? ons[i + 1].t : length;
        Note n;
        n.start = t;
        n.pitch = juce::jlimit (0, 127, pitch);
        const double gap = next - t;
        n.length = juce::jmax (1.0 / steps, i + 1 == ons.size() ? gap : gap * juce::jlimit (0.3f, 1.0f, p.legato));
        n.velocity = juce::jlimit (0.15f, 1.0f, p.vel + (ons[i].strong ? 0.05f : -0.02f) + (c.r.nextFloat() - 0.5f) * (p.velSpread + 0.04f));
        out.push_back (n);
        ++inBar;
    }
    // doubled lines (brass and string melodies in thirds / sixths)
    if (p.poly >= 1.45f)
    {
        const auto n = out.size();
        for (size_t i = 0; i < n; ++i)
        {
            Note d = out[i];
            const int deg = degreeAt (slots, d.start);
            int below = c.snap (d.pitch - 3);
            if (! c.chordTone (below, deg)) below = c.nearestChordTone (d.pitch - 4, deg);
            if (below >= d.pitch) below = d.pitch - 12;
            d.pitch = below;
            d.velocity *= 0.85f;
            out.push_back (d);
        }
    }
    addEcho (out, p);
    return out;
}

/** The counter melody: on its own grid, answering the melody in contrary motion, below or above it. */
std::vector<Note> makeCounter (Ctx& c, const RoleProfile& p, const std::vector<Bar>& bars,
                               const std::vector<Slot>& slots, const std::vector<Note>& melody, double length)
{
    std::vector<Note> out;
    auto melodyAt = [&melody] (double t)
    {
        int best = -1;
        for (auto& n : melody) if (n.start <= t + 1e-6 && n.start + n.length > t + 1e-6) best = juce::jmax (best, n.pitch);
        return best;
    };
    const auto rhythm = phraseRhythm (c, p, bars);
    int prev = c.nearestChordTone (p.mid, degreeAt (slots, 0.0), p.lo, p.hi);
    std::vector<double> ons;
    for (size_t b = 0; b < bars.size(); ++b)
        for (auto s : rhythm[b]) ons.push_back (bars[b].start + s / (double) steps);
    for (size_t i = 0; i < ons.size(); ++i)
    {
        const double t = ons[i];
        const int deg = degreeAt (slots, t);
        const bool strong = std::abs (std::fmod (t, 1.0)) < 1e-6;
        const int mNow = melodyAt (t), mBefore = melodyAt (juce::jmax (0.0, t - 1.0));
        const int want = (mNow >= 0 && mBefore >= 0 && mNow != mBefore) ? (mNow > mBefore ? -1 : 1) : (prev > p.mid ? -1 : 1);
        int best = prev;
        float bestScore = 1e9f;
        for (int q = p.lo; q <= p.hi; ++q)
        {
            if (c.snap (q) != q) continue;
            if (strong && ! c.chordTone (q, deg)) continue;
            float s = (float) std::abs (q - prev);
            if (std::abs (q - prev) > 7) s += 4;
            if ((q - prev) * want < 0) s += 3;
            if (q == prev) s += 1.5f + p.repeatRatio * -2.0f;
            if (mNow >= 0)
            {
                if ((q % 12) == (mNow % 12)) s += 5;
                if (std::abs (q - mNow) < 3) s += 6;
            }
            s += c.r.nextFloat() * 1.5f;
            if (s < bestScore) { bestScore = s; best = q; }
        }
        const double next = i + 1 < ons.size() ? ons[i + 1] : length;
        Note n;
        n.start = t;
        n.pitch = best;
        n.length = juce::jmax (1.0 / steps, (next - t) * juce::jlimit (0.3f, 1.0f, p.legato));
        n.velocity = juce::jlimit (0.15f, 1.0f, p.vel * 0.95f + (strong ? 0.04f : -0.02f));
        out.push_back (n);
        prev = best;
    }
    if (p.poly >= 1.45f)
    {
        const auto n = out.size();
        for (size_t i = 0; i < n; ++i)
        {
            Note d = out[i];
            d.pitch = c.nearestChordTone (d.pitch - 4, degreeAt (slots, d.start));
            if (d.pitch >= out[i].pitch) d.pitch -= 12;
            d.velocity *= 0.85f;
            out.push_back (d);
        }
    }
    addEcho (out, p);
    return out;
}

/** Ostinato / arpeggio / scale-run figure, the same pattern in every bar, following the chords. */
std::vector<Note> makeAccomp (Ctx& c, const RoleProfile& p, const std::vector<Bar>& bars, const std::vector<Slot>& slots)
{
    std::vector<Note> out;
    std::map<int, std::vector<int>> pattern;
    const bool repeat = p.repeatRatio >= 0.5f;
    const bool scalar = ! repeat && p.stepRatio >= 0.6f;
    const int lo = juce::jlimit (24, 100, p.lo), hi = juce::jmax (lo + 7, juce::jmin (lo + p.span, p.hi + 2));
    for (auto& b : bars)
    {
        const int bs = (int) std::round (b.beats * steps);
        auto& pat = pattern[bs];
        if (pat.empty()) pat = barOnsets (c, p.grid, bs, 0.4f + 0.9f * c.density, true);
        int idx = 0, dir = p.arpUp >= 0.4f ? 1 : -1;
        int lastDeg = -99;
        int runPitch = lo;
        for (size_t k = 0; k < pat.size(); ++k)
        {
            const double t = b.start + pat[k] / (double) steps;
            const double next = k + 1 < pat.size() ? b.start + pat[k + 1] / (double) steps : b.start + b.beats;
            const int deg = degreeAt (slots, t);
            auto tones = c.chordTonesIn (deg, lo, hi);
            if (tones.empty()) tones.push_back (c.rootNear (deg, (lo + hi) / 2));
            if (deg != lastDeg) { idx = dir > 0 ? 0 : (int) tones.size() - 1; lastDeg = deg; runPitch = tones[(size_t) idx]; }
            int pitch;
            if (repeat)
                pitch = c.nearestChordTone (p.mid, deg, lo, hi);
            else if (scalar)
            {
                pitch = runPitch;
                const bool strong = pat[k] % steps == 0;
                if (strong) pitch = c.nearestChordTone (pitch, deg, lo, hi);
                int nx = c.snap (pitch + (dir > 0 ? 2 : -2));
                if (nx == pitch) nx = c.snap (pitch + (dir > 0 ? 1 : -1));
                if (nx > hi || nx < lo) { dir = -dir; nx = c.snap (pitch + (dir > 0 ? 2 : -2)); if (p.arpUp > 0.65f && dir < 0) { nx = tones.front(); dir = 1; } }
                runPitch = nx;
            }
            else
            {
                pitch = tones[(size_t) juce::jlimit (0, (int) tones.size() - 1, idx)];
                idx += dir;
                if (idx >= (int) tones.size() || idx < 0)
                {
                    if (p.arpUp >= 0.65f) idx = 0;
                    else if (p.arpUp <= 0.35f) idx = (int) tones.size() - 1;
                    else { dir = -dir; idx += 2 * dir; idx = juce::jlimit (0, (int) tones.size() - 1, idx); }
                }
            }
            Note n;
            n.start = t;
            n.pitch = pitch;
            n.length = juce::jmax (1.0 / steps, (next - t) * juce::jlimit (0.25f, 1.2f, p.legato));
            n.velocity = juce::jlimit (0.15f, 1.0f, p.vel * (pat[k] % steps == 0 ? 1.0f : 0.9f));
            out.push_back (n);
            if (p.poly >= 1.5f)
            {
                Note d = n;
                d.pitch = c.nearestChordTone (pitch - 4, deg, lo - 12, hi);
                if (d.pitch < pitch) out.push_back (d);
            }
        }
    }
    return out;
}

/** Chord voicings on a rhythm: harmony (rhythmic chords) and pads (held chords). */
std::vector<Note> makeChordPart (Ctx& c, const RoleProfile& p, const std::vector<Bar>& bars, const std::vector<Slot>& slots, bool pad)
{
    std::vector<Note> out;
    std::map<int, std::vector<int>> pattern;
    const int voices = juce::jlimit (2, 4, (int) std::round (p.poly) + (pad ? 1 : 0));
    for (auto& b : bars)
    {
        const int bs = (int) std::round (b.beats * steps);
        auto& pat = pattern[bs];
        if (pat.empty())
        {
            pat = barOnsets (c, p.grid, bs, 0.5f + 0.8f * c.density, true);
            if (pad) pat.erase (std::remove_if (pat.begin(), pat.end(), [] (int s) { return s % (steps * 2) != 0; }), pat.end());
            if (pat.empty()) pat.push_back (0);
        }
        // a chord change inside the bar is always struck
        std::vector<int> on = pat;
        for (auto& s : slots)
            if (s.start > b.start + 1e-6 && s.start < b.start + b.beats - 1e-6)
            {
                const int st = (int) std::round ((s.start - b.start) * steps);
                if (std::find (on.begin(), on.end(), st) == on.end()) on.push_back (st);
            }
        std::sort (on.begin(), on.end());
        for (size_t k = 0; k < on.size(); ++k)
        {
            const double t = b.start + on[k] / (double) steps;
            const double next = k + 1 < on.size() ? b.start + on[k + 1] / (double) steps : b.start + b.beats;
            const int deg = degreeAt (slots, t);
            auto tones = c.chordTonesIn (deg, juce::jmin (p.lo, p.mid - 7), juce::jmax (p.hi, p.mid + 7));
            std::sort (tones.begin(), tones.end(), [&] (int a, int z) { return std::abs (a - p.mid) < std::abs (z - p.mid); });
            tones.resize (juce::jmin ((size_t) voices, tones.size()));
            for (auto q : tones)
            {
                Note n;
                n.start = t;
                n.pitch = q;
                n.length = juce::jmax (1.0 / steps, (next - t) * (pad ? 1.0f : juce::jlimit (0.3f, 1.0f, p.legato)));
                n.velocity = juce::jlimit (0.15f, 1.0f, p.vel * (on[k] == 0 ? 1.0f : 0.9f));
                out.push_back (n);
            }
        }
    }
    return out;
}

std::vector<Note> makeBass (Ctx& c, const RoleProfile& p, const std::vector<Bar>& bars, const std::vector<Slot>& slots)
{
    std::vector<Note> out;
    std::map<int, std::vector<int>> pattern;
    const int centre = juce::jlimit (28, 55, p.mid);
    for (auto& b : bars)
    {
        const int bs = (int) std::round (b.beats * steps);
        auto& pat = pattern[bs];
        if (pat.empty()) pat = barOnsets (c, p.grid, bs, 0.5f + 0.8f * c.density, true);
        for (size_t k = 0; k < pat.size(); ++k)
        {
            const double t = b.start + pat[k] / (double) steps;
            const double next = k + 1 < pat.size() ? b.start + pat[k + 1] / (double) steps : b.start + b.beats;
            const int deg = degreeAt (slots, t);
            const int root = c.rootNear (deg, centre);
            int pitch = root;
            const bool chordStart = std::any_of (slots.begin(), slots.end(), [t] (const Slot& s) { return std::abs (s.start - t) < 1e-6; });
            if (! chordStart && p.repeatRatio < 0.5f)
            {
                const float x = c.r.nextFloat();
                if (p.stepRatio >= 0.35f && k + 1 == pat.size())
                {
                    const int nextRoot = c.rootNear (degreeAt (slots, b.start + b.beats + 0.01), centre);
                    pitch = c.snap (nextRoot + (nextRoot > root ? -2 : 2));
                }
                else if (x < 0.4f) pitch = c.nearestChordTone (root + 7, deg, root, root + 12);
                else if (x < 0.6f) pitch = root + 12 <= p.hi + 5 ? root + 12 : root;
            }
            Note n;
            n.start = t;
            n.pitch = pitch;
            n.length = juce::jmax (1.0 / steps, (next - t) * juce::jlimit (0.3f, 1.0f, p.legato));
            n.velocity = juce::jlimit (0.15f, 1.0f, p.vel * (pat[k] == 0 ? 1.0f : 0.88f));
            out.push_back (n);
            if (p.poly >= 1.5f) { Note o = n; o.pitch += 12; o.velocity *= 0.8f; out.push_back (o); }
        }
    }
    return out;
}

std::vector<Note> makeColour (Ctx& c, const RoleProfile& p, const std::vector<Bar>& bars, const std::vector<Slot>& slots)
{
    std::vector<Note> out;
    for (auto& b : bars)
    {
        const int bs = (int) std::round (b.beats * steps);
        for (auto s : barOnsets (c, p.grid, bs, 0.5f + 0.6f * c.density, false))
        {
            const double t = b.start + s / (double) steps;
            Note n;
            n.start = t;
            n.pitch = c.nearestChordTone (p.mid + c.r.nextInt (7) - 3, degreeAt (slots, t), p.lo, p.hi);
            n.length = juce::jmax (0.25, (double) p.lenMedian);
            n.velocity = juce::jlimit (0.15f, 1.0f, p.vel * 0.9f);
            out.push_back (n);
        }
    }
    return out;
}

/** Timpani on tonic and dominant, with a crescendo roll into a louder section. */
std::vector<Note> makeTimpani (Ctx& c, const RoleProfile& p, const std::vector<Bar>& bars, const std::vector<Slot>& slots, bool roll)
{
    std::vector<Note> out;
    const int tonic = c.rootNear (0, juce::jlimit (36, 52, p.mid));
    const int dominant = c.rootNear (4, tonic + 5);
    for (auto& b : bars)
    {
        const int bs = (int) std::round (b.beats * steps);
        for (auto s : barOnsets (c, p.grid, bs, 0.5f + 0.7f * c.density, false))
        {
            const double t = b.start + s / (double) steps;
            const int deg = degreeAt (slots, t);
            Note n;
            n.start = t;
            n.pitch = (deg == 4 || deg == 6) ? dominant : tonic;
            n.length = 0.25;
            n.velocity = juce::jlimit (0.15f, 1.0f, p.vel * (s == 0 ? 1.0f : 0.82f));
            out.push_back (n);
        }
    }
    if (roll && ! bars.empty())
    {
        auto& b = bars.back();
        const double from = b.start + juce::jmax (0.0, b.beats - 2.0), to = b.start + b.beats;
        out.erase (std::remove_if (out.begin(), out.end(), [from] (const Note& n) { return n.start >= from - 1e-6; }), out.end());
        for (double t = from; t < to - 1e-6; t += 1.0 / 6.0)
        {
            Note n;
            n.start = t;
            n.pitch = dominant;
            n.length = 1.0 / 6.0;
            n.velocity = juce::jlimit (0.2f, 1.0f, 0.35f + 0.6f * (float) ((t - from) / (to - from)));
            out.push_back (n);
        }
    }
    return out;
}

std::vector<Note> makeDrums (Ctx& c, const RoleProfile& p, const std::vector<Bar>& bars, float intensity, bool fill)
{
    std::vector<Note> out;
    for (auto& kit : p.kit)
    {
        const auto [key, level] = drumKey (kit.key);
        if (key <= 0) continue;
        for (auto& b : bars)
        {
            const int bs = (int) std::round (b.beats * steps);
            for (auto s : barOnsets (c, kit.grid, bs, 0.6f + 0.4f * intensity + 0.3f * (c.density - 0.5f), false))
            {
                Note n;
                n.start = b.start + s / (double) steps;
                n.pitch = key;
                n.length = 0.1;
                n.velocity = juce::jlimit (0.1f, 1.0f, kit.vel * level * (0.75f + 0.25f * intensity) * (0.9f + 0.2f * c.r.nextFloat()));
                out.push_back (n);
            }
        }
    }
    if (fill && ! bars.empty())
    {
        auto& b = bars.back();
        for (double t = b.start + b.beats - 1.0; t < b.start + b.beats - 1e-6; t += 0.25)
        {
            Note n;
            n.start = t;
            n.pitch = 38;
            n.length = 0.1;
            n.velocity = juce::jlimit (0.2f, 1.0f, 0.45f + 0.5f * (float) ((t - (b.start + b.beats - 1.0))));
            out.push_back (n);
        }
    }
    return out;
}
} // namespace

const char* roleId (int r) { return roleIds[juce::jlimit (0, NumRoles - 1, r)]; }

juce::String roleName (int r)
{
    static const char* names[] = { "Melody", "Counter", "Accompaniment", "Harmony", "Pad", "Bass", "Timpani", "Bells", "Drums" };
    return names[juce::jlimit (0, NumRoles - 1, r)];
}

juce::String Style::formText() const
{
    juce::StringArray a;
    for (auto& s : sections) a.add (s.label);
    return a.joinIntoString (" ");
}

const std::vector<Style>& styles()
{
    static const std::vector<Style> list = []
    {
        std::vector<Style> v;
        const auto json = juce::JSON::parse (juce::String::fromUTF8 (styleJson));
        if (auto* a = json.getArray())
            for (auto& s : *a) v.push_back (parse (s));
        return v;
    }();
    return list;
}

std::pair<int, float> drumKey (int gm)
{
    switch (gm)
    {
        case 35: case 36: return { 36, 1.0f };
        case 37: case 39: return { 38, 0.6f };
        case 38: return { 38, 1.0f };
        case 40: return { 40, 1.0f };
        case 41: case 43: return { gm, 1.0f };
        case 45: case 47: case 48: return { gm, 1.0f };
        case 50: return { 48, 1.0f };
        case 42: case 44: case 46: case 51: case 53: case 59: return { 38, 0.35f };
        case 49: case 55: case 57: return { 49, 0.9f };
        case 52: return { 52, 0.9f };
        case 54: case 80: case 81: return { 56, 0.45f };
        case 56: return { 54, 0.6f };
        case 69: case 70: case 82: return { 38, 0.25f };
        default: return { 0, 0.0f };
    }
}

Song compose (const ComposeParams& in)
{
    const auto& all = styles();
    const auto& st = all[(size_t) juce::jlimit (0, (int) all.size() - 1, in.style)];
    Ctx c { st, arp::Theory::scales()[(size_t) juce::jlimit (0, (int) arp::Theory::scales().size() - 1, in.scale)],
            in.key, 60 + in.key, juce::Random (in.seed), in.density, in.range };
    Song song;
    std::vector<int> order;
    if (in.onlySection >= 0) order.push_back (juce::jlimit (0, (int) st.sections.size() - 1, in.onlySection));
    else for (int i = 0; i < (int) st.sections.size(); ++i) order.push_back (i);

    std::map<juce::String, Material> cache;
    double at = 0.0;
    for (size_t oi = 0; oi < order.size(); ++oi)
    {
        const auto& sec = st.sections[(size_t) order[oi]];
        const bool last = in.onlySection < 0 && oi + 1 == order.size();
        // bars of this section, from 0
        std::vector<Bar> bars;
        double len = 0.0;
        for (auto& sg : sec.bars)
        {
            const double beats = arp::Theory::beatsPerBar (sg);
            bars.push_back ({ len, beats, sg });
            len += beats;
        }
        const juce::String cacheKey = sec.label + "/" + juce::String ((int) sec.bars.size()) + (last ? "/end" : "");
        auto it = cache.find (cacheKey);
        if (it == cache.end())
        {
            Ctx lc { st, c.sc, c.key, c.root, juce::Random (in.seed * 7919 + cacheKey.hashCode()), c.density, c.range };
            Material m;
            m.slots = makeChords (lc, sec, bars, last);
            const auto& R = st.roles;
            if (R[Melody].present)  m.parts[Melody] = makeMelodyLine (lc, R[Melody], bars, m.slots, len);
            if (R[Counter].present) m.parts[Counter] = makeCounter (lc, R[Counter], bars, m.slots, m.parts[Melody], len);
            if (R[Accomp].present)  m.parts[Accomp] = makeAccomp (lc, R[Accomp], bars, m.slots);
            if (R[Harmony].present) m.parts[Harmony] = makeChordPart (lc, R[Harmony], bars, m.slots, false);
            if (R[Pad].present)     m.parts[Pad] = makeChordPart (lc, R[Pad], bars, m.slots, true);
            if (R[Bass].present)    m.parts[Bass] = makeBass (lc, R[Bass], bars, m.slots);
            if (R[Colour].present)  m.parts[Colour] = makeColour (lc, R[Colour], bars, m.slots);
            // the rests knob thins the melody (never its first or last note)
            if (in.rest > 0.0f && m.parts[Melody].size() > 2)
            {
                juce::Random rr (in.seed + 31);
                auto& v = m.parts[Melody];
                for (size_t k = v.size() - 2; k >= 1; --k) if (rr.nextFloat() < in.rest * 0.6f) v.erase (v.begin() + (long) k);
            }
            it = cache.emplace (cacheKey, std::move (m)).first;
        }
        const auto& m = it->second;
        // timpani and drums are played afresh each time (fills and rolls change)
        Ctx pc { st, c.sc, c.key, c.root, juce::Random (in.seed * 131 + (juce::int64) oi * 977), c.density, c.range };
        const bool nextLouder = oi + 1 < order.size() && st.sections[(size_t) order[oi + 1]].intensity > sec.intensity + 0.1f;
        std::array<std::vector<Note>, NumRoles> parts = m.parts;
        if (st.roles[Timpani].present) parts[Timpani] = makeTimpani (pc, st.roles[Timpani], bars, m.slots, nextLouder || (last && sec.intensity > 0.6f));
        if (st.roles[Drums].present)   parts[Drums] = makeDrums (pc, st.roles[Drums], bars, sec.intensity, oi + 1 < order.size() && (nextLouder || pc.r.nextFloat() < 0.35f));

        const int mask = in.onlySection >= 0 ? (sec.roles | (1 << Melody)) : sec.roles;
        const float gain = 0.72f + 0.28f * juce::jlimit (0.0f, 1.0f, sec.intensity);
        for (int r = 0; r < NumRoles; ++r)
        {
            if (! (mask & (1 << r))) continue;
            for (auto n : parts[(size_t) r])
            {
                if (n.start >= len - 1e-6) continue;
                n.start += at;
                n.velocity = juce::jlimit (0.05f, 1.0f, n.velocity * gain);
                song.parts[(size_t) r].push_back (n);
            }
        }
        song.sections.push_back ({ sec.label, (int) song.bars.size(), (int) bars.size() });
        for (auto b : bars) { b.start += at; song.bars.push_back (b); }
        for (auto s : m.slots) song.chords.push_back ({ s.start + at, s.degree });
        at += len;
    }
    song.lengthBeats = at;
    // the final chord rings: the last notes of every part reach the end
    if (in.onlySection < 0)
        for (auto& p : song.parts)
        {
            double lastStart = -1;
            for (auto& n : p) lastStart = juce::jmax (lastStart, n.start);
            for (auto& n : p) if (n.start >= lastStart - 1e-6 && &p != &song.parts[Drums]) n.length = juce::jmax (n.length, at - n.start);
        }
    for (auto& p : song.parts)
        std::sort (p.begin(), p.end(), [] (const Note& a, const Note& b) { return a.start < b.start || (a.start == b.start && a.pitch < b.pitch); });
    return song;
}
}
