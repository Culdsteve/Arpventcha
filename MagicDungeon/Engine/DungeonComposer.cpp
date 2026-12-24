#include "DungeonComposer.h"
#include <algorithm>
#include <cmath>

namespace arp::dungeon
{
juce::StringArray arpStyleNames()
{
    return { "Cascade down", "Cascade up", "Rise and fall", "Sparkle", "Rolling harp", "Mixed" };
}

void fitLoop (double wanted, int chords, int chordBars, double& bpm, int& passes)
{
    wanted = juce::jlimit (40.0, 160.0, wanted);
    chords = juce::jmax (1, chords);
    double bestCost = 1.0e9;
    bpm = wanted; passes = 1;
    for (int k = 1; k <= 16; ++k)
    {
        const int bars = k * chords * juce::jmax (1, chordBars);
        for (int b = (int) std::floor (wanted * 0.8); b <= (int) std::ceil (wanted * 1.25); ++b)
        {
            const double len = bars * 240.0 / b;
            if (len < 22.0 || len > 40.0) continue;
            // anything within 3 s of 30 s is fine: then the tempo nearest the wanted one wins
            const double off = std::abs (len - 30.0);
            const double cost = 2.5 * juce::jmax (0.0, off - 3.0) / 30.0 + 0.15 * off / 30.0 + std::abs (b - wanted) / wanted;
            if (cost < bestCost) { bestCost = cost; bpm = b; passes = k; }
        }
    }
    if (bestCost > 1.0e8)   // nothing near 30 s: the closest length at the wanted tempo
    {
        const double barSec = 240.0 / wanted;
        passes = juce::jmax (1, (int) std::round (30.0 / (barSec * chords * juce::jmax (1, chordBars))));
        bpm = std::round (wanted);
    }
}

namespace
{
struct Rng
{
    juce::Random r;
    explicit Rng (juce::int64 s) : r (s) {}
    float f() { return r.nextFloat(); }
    int i (int n) { return n <= 1 ? 0 : r.nextInt (n); }
    float range (float a, float b) { return a + (b - a) * f(); }
};

double snap (double beat, double grid) { return std::round (beat / grid) * grid; }

/** The chord's inversion nearest the previous one (with a little randomness): ascending pitches around `centre`. */
std::vector<int> voiceChord (const std::vector<int>& tones, int root, int centre, double prevMean, Rng& rng)
{
    const int n = (int) tones.size();
    std::vector<int> best;
    double bestCost = 1.0e9;
    for (int inv = 0; inv < n; ++inv)
        for (int oct = -1; oct <= 1; ++oct)
        {
            std::vector<int> v;
            int last = -1000;
            for (int k = 0; k < n; ++k)
            {
                int p = root + tones[(size_t) ((inv + k) % n)] + 12 * oct;
                while (p <= last) p += 12;
                v.push_back (p);
                last = p;
            }
            double mean = 0;
            for (auto p : v) mean += p;
            mean /= n;
            const double cost = std::abs (mean - (prevMean > 0 ? prevMean : centre)) + std::abs (mean - centre) * 0.5 + rng.f() * 2.0;
            if (cost < bestCost) { bestCost = cost; best = v; }
        }
    return best;
}

void addNote (std::vector<Note>& v, int pitch, double start, double len, float vel)
{
    Note n;
    n.pitch = juce::jlimit (0, 127, pitch);
    n.start = start;
    n.length = juce::jmax (0.05, len);
    n.velocity = juce::jlimit (0.05f, 1.0f, vel);
    v.push_back (n);
}
} // namespace

Clip compose (const ComposeParams& p)
{
    Rng rng (p.seed);
    Clip c;
    c.key = p.key;
    c.scaleIndex = juce::jlimit (0, (int) Theory::scales().size() - 1, p.scaleIndex);
    c.sig = { 4, 4 };
    c.progression = p.progression.empty() ? std::vector<int> { 0 } : p.progression;
    c.grid = 0.25;
    c.rootOctave = 4;
    const int chords = (int) c.progression.size();
    const int chordBars = juce::jlimit (1, 2, p.chordBars);
    int passes = 1;
    double bpm = p.bpm;
    if (p.fitLoop) fitLoop (p.bpm, chords, chordBars, bpm, passes);
    else passes = juce::jmax (1, (int) std::round (30.0 / (240.0 / bpm * chords * chordBars)));
    c.bpm = bpm;
    const int bars = passes * chords * chordBars;
    c.lengthBeats = bars * 4.0;
    // Clip's chord lane is one chord per bar: spell the progression out bar by bar
    std::vector<int> perBar;
    for (int b = 0; b < bars; ++b) perBar.push_back (c.progression[(size_t) ((b / chordBars) % chords)]);
    c.progression = perBar;

    const auto& scale = c.scale();
    const int keyRoot = 48 + c.key;   // C3..B3
    double prevWash = 0, prevPad = 0;
    const float pause = juce::jlimit (0.0f, 1.5f, p.pause);
    std::vector<int> styles;
    for (int b = 0; b < bars; ++b)
    {
        const int deg = perBar[(size_t) b];
        auto tones = Theory::diatonicChord (scale, deg, p.sevenths);
        for (auto& t : tones) t = ((t % 12) + 12) % 12;
        // drop doubled pitch classes (pentatonic stacks can double)
        std::vector<int> pcs;
        for (auto t : tones) if (std::find (pcs.begin(), pcs.end(), t) == pcs.end()) pcs.push_back (t);
        const int chordRootPc = pcs.front();
        // the chord is held over chordBars bars; the pause comes before the next chord
        const bool lastBarOfChord = (b % chordBars) == chordBars - 1;
        const double bar0 = b * 4.0;
        const double end = bar0 + 4.0 - (lastBarOfChord ? pause : 0.0);
        const double chordStart = bar0 - (b % chordBars) * 4.0;
        const double chordEnd = chordStart + chordBars * 4.0 - pause;

        auto washV = voiceChord (pcs, keyRoot + 12, keyRoot + 19, prevWash, rng);   // around G4..
        double m = 0; for (auto x : washV) m += x; prevWash = m / (double) washV.size();
        std::vector<int> pool = washV;
        for (auto x : washV) if (x + 12 <= 91) pool.push_back (x + 12);

        // ---- pad: the inversion an octave lower plus the root below, once per chord
        if (b % chordBars == 0)
        {
            auto padV = voiceChord (pcs, keyRoot, keyRoot + 7, prevPad, rng);
            double pm = 0; for (auto x : padV) pm += x; prevPad = pm / (double) padV.size();
            const double len = chordEnd - chordStart;
            for (auto x : padV) addNote (c.bass, x, chordStart, len, 0.55f + rng.f() * 0.1f);
            int bass = keyRoot - 12 + chordRootPc - c.key;
            while (bass < 33) bass += 12;
            while (bass > 47) bass -= 12;
            addNote (c.bass, bass, chordStart, len, 0.6f);
        }

        // ---- wash: random chord tones starting and stopping at random times
        const int count = juce::jmax (1, (int) std::round ((1.5f + p.wash * 9.0f) * rng.range (0.75f, 1.25f)));
        int lastPitch = -1;
        std::vector<Note> barNotes;
        for (int k = 0; k < count; ++k)
        {
            double start = k == 0 && rng.f() < 0.7f ? bar0 : snap (bar0 + rng.f() * (end - bar0 - 0.5), 0.25);
            if (start >= end - 0.25) continue;
            int pitch = 0;
            for (int tries = 0; tries < 8; ++tries)
            {
                pitch = pool[(size_t) rng.i ((int) pool.size())];
                bool clash = pitch == lastPitch;
                for (auto& o : barNotes) if (o.pitch == pitch && o.start <= start && o.end() > start) clash = true;
                if (! clash) break;
            }
            lastPitch = pitch;
            const double room = end - start;
            const double wantLen = 0.5 + std::pow (rng.f(), 1.4f - p.noteLength) * (1.0 + p.noteLength * 5.0);
            const double len = juce::jmax (0.25, juce::jmin (room, snap (wantLen, 0.25)));
            const float vel = rng.range (0.42f, 0.82f);
            addNote (barNotes, pitch, start, len, vel);
            // an echo: the same note later and softer (still inside the chord)
            if (rng.f() < p.echo)
            {
                double at = start + (rng.f() < 0.5f ? 0.75 : 1.5);
                float v = vel * 0.6f;
                for (int e = 0; e < 2 && at < end - 0.25; ++e)
                {
                    addNote (barNotes, pitch, at, juce::jmin (len, end - at), v);
                    at += 0.75; v *= 0.6f;
                    if (rng.f() < 0.5f) break;
                }
            }
        }
        for (auto& n : barNotes) c.notes.push_back (n);

        // ---- arps: magical cascades through the chord, high up
        std::vector<int> arpPool;
        for (int o = 0; o < 4; ++o)
            for (auto x : washV)
            {
                const int q = x + 12 * o;
                if (q >= 64 && q <= 98) arpPool.push_back (q);
            }
        std::sort (arpPool.begin(), arpPool.end());
        arpPool.erase (std::unique (arpPool.begin(), arpPool.end()), arpPool.end());
        if (arpPool.size() < 3) continue;
        int cascades = rng.f() < p.arps ? 1 : 0;
        if (p.arps > 0.6f && rng.f() < (p.arps - 0.6f) * 1.5f) ++cascades;
        double at = bar0 + (rng.f() < 0.5f ? 0.0 : (double) rng.i (3));
        for (int cIdx = 0; cIdx < cascades && at < end - 1.0; ++cIdx)
        {
            int style = p.arpStyle >= 5 ? rng.i (5) : p.arpStyle;
            const double steps[] = { 1.0 / 6.0, 0.25, 1.0 / 3.0 };
            const double step = style == 4 ? (rng.f() < 0.5f ? 0.25 : 1.0 / 3.0) : steps[rng.i (style == 3 ? 3 : 2)];
            const int n = (int) arpPool.size();
            int len = 6 + rng.i (juce::jmin (11, n + 4));
            std::vector<int> seq;
            if (style == 0 || style == 1)
            {
                const int span = juce::jmin (n, len);
                const int top = n - 1 - rng.i (juce::jmax (1, n - span + 1));
                for (int k = 0; k < span; ++k) seq.push_back (arpPool[(size_t) (top - k)]);
                if (style == 1) std::reverse (seq.begin(), seq.end());
            }
            else if (style == 2)
            {
                const int half = juce::jmin (n, juce::jmax (3, len / 2));
                const int lo = rng.i (juce::jmax (1, n - half + 1));
                for (int k = 0; k < half; ++k) seq.push_back (arpPool[(size_t) (lo + k)]);
                for (int k = half - 2; k >= 0; --k) seq.push_back (arpPool[(size_t) (lo + k)]);
            }
            else if (style == 3)
            {
                int last = -1;
                for (int k = 0; k < len; ++k)
                {
                    int q;
                    do q = arpPool[(size_t) rng.i (n)]; while (q == last && n > 1);
                    seq.push_back (last = q);
                }
            }
            else   // rolling harp: little up-rolls rising through the chord
            {
                const int group = juce::jmin (n, 4);
                int base = rng.i (juce::jmax (1, n - group));
                while ((int) seq.size() < len)
                {
                    for (int k = 0; k < group && base + k < n; ++k) seq.push_back (arpPool[(size_t) (base + k)]);
                    base = juce::jmin (n - group, base + 1 + rng.i (2));
                    if (base < 0) break;
                }
            }
            const float v0 = rng.range (0.62f, 0.85f);
            double t = at;
            for (size_t k = 0; k < seq.size() && t < end - step * 0.5; ++k)
            {
                const float fade = 1.0f - 0.55f * (float) k / (float) juce::jmax<size_t> (1, seq.size() - 1);
                const double l = juce::jmin (step * 2.5, end - t);
                addNote (c.counter, seq[k], t, l, v0 * fade);
                t += step;
            }
            at = snap (t + 0.5 + rng.f() * 1.0, 0.5);
        }
    }
    c.sortNotes();
    return c;
}

juce::String dungeonName (juce::Random& r)
{
    static const char* adj[] = { "Drowned", "Forgotten", "Sunken", "Crystal", "Whispering", "Silent", "Moonlit", "Shattered",
        "Haunted", "Gilded", "Ashen", "Frozen", "Hollow", "Ancient", "Veiled", "Starless", "Emerald", "Obsidian", "Lost",
        "Enchanted", "Mournful", "Glimmering", "Cursed", "Twilight", "Runic", "Sleeping", "Fallen", "Azure", "Iron", "Amber" };
    static const char* place[] = { "Halls", "Crypt", "Catacombs", "Undercroft", "Vaults", "Grotto", "Labyrinth", "Sanctum",
        "Caverns", "Depths", "Archive", "Mines", "Temple", "Ossuary", "Cistern", "Keep", "Passage", "Chapel", "Lair", "Spire",
        "Barrow", "Tunnels", "Reliquary", "Abyss", "Stair", "Well", "Gallery", "Throne Room", "Library", "Forge" };
    static const char* who[] = { "King", "Lich", "Oracle", "Dragon", "Witch Queen", "Wizard", "Paladin", "Dwarf Lords",
        "Elves", "Moon", "Serpent", "Archmage", "Gnome Kings", "Bard", "Necromancer", "Giants", "Seer", "Golem", "Saint", "Wyrm" };
    const auto A = [&] { return juce::String (adj[r.nextInt ((int) std::size (adj))]); };
    const auto P = [&] { return juce::String (place[r.nextInt ((int) std::size (place))]); };
    const auto W = [&] { return juce::String (who[r.nextInt ((int) std::size (who))]); };
    switch (r.nextInt (5))
    {
        case 0:  return P() + " of the " + A() + " " + W();
        case 1:  return "The " + A() + " " + P();
        case 2:  return A() + " " + P() + " of the " + W();
        case 3:  return "Beneath the " + A() + " " + P();
        default: { const auto w = W(); return "The " + w + (w.endsWith ("s") ? "' " : "'s ") + A() + " " + P(); }
    }
}
} // namespace arp::dungeon
