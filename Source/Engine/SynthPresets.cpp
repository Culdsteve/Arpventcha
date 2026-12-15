#include "SynthPresets.h"
#include "Clip.h"

namespace arp::SynthPresets
{
namespace
{
    using KV = std::initializer_list<std::pair<const char*, float>>;

    SynthPreset make (const char* cat, const char* name, KV kv)
    {
        SynthPreset p;
        p.category = cat;
        p.name = name;
        p.values = collectValues (defaultsOf (SynthParams::descriptors()), SynthParams::descriptors());
        for (auto& e : kv) p.values[e.first] = e.second;
        return p;
    }

    // shorthands for layers that start from silence
    #define NO_OSC { "s_osc1Level", 0.0f }, { "s_osc2Level", 0.0f }
}

juce::StringArray categories()
{
    return { "Pad", "Fantasy Pad", "Bell", "Dreamy Piano", "Choir", "Ambience", "Harp & Pluck",
             "Guitar", "Mallet & Music Box", "Flute & Lead", "Woodwind & Brass", "Strings", "Bass", "Drone & Bass", "World" };
}

static std::vector<SynthPreset> sortedByCategory (std::vector<SynthPreset> v)
{
    const auto cats = categories();
    std::stable_sort (v.begin(), v.end(), [&cats] (const SynthPreset& a, const SynthPreset& b)
                      { return cats.indexOf (a.category) < cats.indexOf (b.category); });
    return v;
}

const std::vector<SynthPreset>& factory()
{
    static const std::vector<SynthPreset> p = sortedByCategory ({
        // ---------------- Pads
        make ("Pad", "Warm Hearth Pad", { { "s_uniVoices", 5 }, { "s_uniDetune", 14 }, { "s_cutoff", 1400 }, { "s_aA", 1.2f }, { "s_aR", 4 }, { "s_fEnv", 0.25f } }),
        make ("Pad", "Velvet Dusk", { { "s_osc1Wave", 1 }, { "s_osc2Wave", 2 }, { "s_osc2Semi", 12 }, { "s_osc2Level", 0.25f }, { "s_cutoff", 900 }, { "s_aA", 2 }, { "s_aR", 5 }, { "s_lfoFilter", 0.3f } }),
        make ("Pad", "Glass Horizon", { { "s_osc1Wave", 4 }, { "s_osc2Wave", 0 }, { "s_osc2Semi", 19 }, { "s_cutoff", 2600 }, { "s_reso", 0.45f }, { "s_aA", 1.6f }, { "s_aR", 5 }, { "s_uniVoices", 4 } }),
        make ("Pad", "Slow Tide", { { "s_uniVoices", 7 }, { "s_uniDetune", 22 }, { "s_cutoff", 700 }, { "s_fEnv", 0.6f }, { "s_fA", 4 }, { "s_aA", 3.5f }, { "s_aR", 7 }, { "s_lfoRate", 0.08f } }),
        make ("Pad", "Soft Square Haze", { { "s_osc1Wave", 3 }, { "s_osc2Wave", 3 }, { "s_osc2Detune", -9 }, { "s_cutoff", 1100 }, { "s_aA", 1.0f }, { "s_aR", 4 }, { "s_noise", 0.05f } }),
        // ---------------- Fantasy pads
        make ("Fantasy Pad", "Elven Aurora", { { "s_uniVoices", 7 }, { "s_uniDetune", 18 }, { "s_osc2Semi", 7 }, { "s_cutoff", 2200 }, { "s_reso", 0.35f }, { "s_aA", 2.5f }, { "s_aR", 6 }, { "s_fmLevel", 0.15f }, { "s_fmRatio", 4 }, { "s_fmIndex", 0.2f }, { "s_fmDecay", 4 } }),
        make ("Fantasy Pad", "Fae Shimmer", { { "s_osc1Wave", 0 }, { "s_osc2Wave", 2 }, { "s_osc2Semi", 24 }, { "s_osc2Level", 0.2f }, { "s_fmLevel", 0.35f }, { "s_fmRatio", 7 }, { "s_fmIndex", 0.25f }, { "s_fmDecay", 6 }, { "s_aA", 1.5f }, { "s_aR", 6 }, { "s_lfoPitch", 6 }, { "s_cutoff", 6000 } }),
        make ("Fantasy Pad", "Dragon's Breath", { { "s_osc2Semi", -12 }, { "s_subLevel", 0.4f }, { "s_noise", 0.12f }, { "s_cutoff", 500 }, { "s_reso", 0.55f }, { "s_fEnv", 0.7f }, { "s_fA", 3 }, { "s_aA", 2 }, { "s_aR", 5 } }),
        make ("Fantasy Pad", "Crystal Cavern", { { "s_osc1Wave", 1 }, { "s_osc2Wave", 4 }, { "s_osc2Semi", 12 }, { "s_choirLevel", 0.25f }, { "s_choirVowel", 0.5f }, { "s_cutoff", 3500 }, { "s_aA", 2 }, { "s_aR", 7 }, { "s_lfoAmp", 0.15f }, { "s_lfoRate", 0.2f } }),
        make ("Fantasy Pad", "Wizard Tower", { { "s_uniVoices", 5 }, { "s_osc2Semi", 5 }, { "s_cutoff", 1800 }, { "s_reso", 0.5f }, { "s_lfoFilter", 0.5f }, { "s_lfoRate", 0.15f }, { "s_aA", 1.8f }, { "s_aR", 5 } }),
        make ("Fantasy Pad", "Moonwell", { { "s_osc1Wave", 0 }, { "s_osc2Wave", 1 }, { "s_osc2Semi", 12 }, { "s_choirLevel", 0.35f }, { "s_choirVowel", 0.85f }, { "s_aA", 2.5f }, { "s_aR", 8 }, { "s_cutoff", 2500 }, { "s_lfoPitch", 4 } }),
        // ---------------- Bells
        make ("Bell", "Temple Bell", { NO_OSC, { "s_fmLevel", 0.9f }, { "s_fmRatio", 3.5f }, { "s_fmIndex", 0.6f }, { "s_fmDecay", 3 }, { "s_aA", 0.002f }, { "s_aD", 6 }, { "s_aS", 0 }, { "s_aR", 6 }, { "s_cutoff", 12000 }, { "s_fEnv", 0 }, { "s_uniVoices", 1 }, { "s_level", -20 } }),
        make ("Bell", "Crystal Chime", { NO_OSC, { "s_fmLevel", 0.8f }, { "s_fmRatio", 7 }, { "s_fmIndex", 0.4f }, { "s_fmDecay", 1.2f }, { "s_aA", 0.001f }, { "s_aD", 3 }, { "s_aS", 0 }, { "s_aR", 4 }, { "s_cutoff", 15000 }, { "s_fEnv", 0 }, { "s_level", -20 } }),
        make ("Bell", "Starlight Bells", { NO_OSC, { "s_fmLevel", 0.7f }, { "s_fmRatio", 5.19f }, { "s_fmIndex", 0.5f }, { "s_fmDecay", 2 }, { "s_pluckLevel", 0.3f }, { "s_pluckBody", 0.8f }, { "s_aA", 0.001f }, { "s_aD", 5 }, { "s_aS", 0.0f }, { "s_aR", 5 }, { "s_cutoff", 14000 }, { "s_fEnv", 0 }, { "s_level", -20 } }),
        make ("Bell", "Frozen Tines", { NO_OSC, { "s_fmLevel", 0.8f }, { "s_fmRatio", 11.0f }, { "s_fmIndex", 0.3f }, { "s_fmDecay", 0.5f }, { "s_aA", 0.001f }, { "s_aD", 2.5f }, { "s_aS", 0.1f }, { "s_aR", 3 }, { "s_cutoff", 9000 }, { "s_fEnv", 0 }, { "s_level", -20 } }),
        make ("Bell", "Cathedral Toll", { NO_OSC, { "s_fmLevel", 0.9f }, { "s_fmRatio", 1.41f }, { "s_fmIndex", 0.8f }, { "s_fmDecay", 5 }, { "s_subLevel", 0.2f }, { "s_aA", 0.003f }, { "s_aD", 8 }, { "s_aS", 0 }, { "s_aR", 8 }, { "s_cutoff", 7000 }, { "s_fEnv", 0 }, { "s_level", -20 } }),
        // ---------------- Dreamy piano
        make ("Dreamy Piano", "Dream Keys", { NO_OSC, { "s_fmLevel", 0.8f }, { "s_fmRatio", 1 }, { "s_fmIndex", 0.35f }, { "s_fmDecay", 1.0f }, { "s_pluckLevel", 0.35f }, { "s_pluckBright", 0.5f }, { "s_aA", 0.003f }, { "s_aD", 4 }, { "s_aS", 0.15f }, { "s_aR", 2.5f }, { "s_cutoff", 5000 }, { "s_fEnv", 0.2f }, { "s_fA", 0.001f }, { "s_fD", 2 }, { "s_fS", 0.2f } }),
        make ("Dreamy Piano", "Felt Lullaby Piano", { NO_OSC, { "s_pluckLevel", 0.7f }, { "s_pluckBright", 0.3f }, { "s_pluckDecay", 0.6f }, { "s_fmLevel", 0.4f }, { "s_fmRatio", 2 }, { "s_fmIndex", 0.1f }, { "s_aA", 0.004f }, { "s_aD", 3 }, { "s_aS", 0.1f }, { "s_aR", 1.5f }, { "s_cutoff", 2200 }, { "s_fEnv", 0 } }),
        make ("Dreamy Piano", "Rhodes of Rivendale", { NO_OSC, { "s_fmLevel", 0.9f }, { "s_fmRatio", 1 }, { "s_fmIndex", 0.5f }, { "s_fmDecay", 0.6f }, { "s_aA", 0.002f }, { "s_aD", 3 }, { "s_aS", 0.3f }, { "s_aR", 1.5f }, { "s_lfoAmp", 0.25f }, { "s_lfoRate", 4.5f }, { "s_cutoff", 6000 }, { "s_fEnv", 0 } }),
        make ("Dreamy Piano", "Memory Piano", { NO_OSC, { "s_pluckLevel", 0.6f }, { "s_pluckBright", 0.55f }, { "s_pluckBody", 0.25f }, { "s_osc1Level", 0.15f }, { "s_osc1Wave", 1 }, { "s_aA", 0.003f }, { "s_aD", 5 }, { "s_aS", 0.0f }, { "s_aR", 3 }, { "s_lfoPitch", 5 }, { "s_lfoRate", 0.4f }, { "s_cutoff", 4000 }, { "s_fEnv", 0 } }),
        // ---------------- Choir
        make ("Choir", "Monastery Ahh", { NO_OSC, { "s_choirLevel", 0.9f }, { "s_choirVowel", 0.0f }, { "s_choirBreath", 0.15f }, { "s_uniVoices", 1 }, { "s_aA", 1.2f }, { "s_aR", 3 }, { "s_cutoff", 6000 }, { "s_lfoPitch", 8 }, { "s_lfoRate", 5 } }),
        make ("Choir", "Angelic Ooh", { NO_OSC, { "s_choirLevel", 0.9f }, { "s_choirVowel", 1.0f }, { "s_choirBreath", 0.25f }, { "s_aA", 1.5f }, { "s_aR", 4 }, { "s_cutoff", 5000 }, { "s_lfoPitch", 6 }, { "s_lfoRate", 4.5f } }),
        make ("Choir", "Spirit Choir", { { "s_osc1Level", 0.15f }, { "s_osc2Level", 0 }, { "s_uniVoices", 5 }, { "s_choirLevel", 0.8f }, { "s_choirVowel", 0.75f }, { "s_choirBreath", 0.35f }, { "s_aA", 2.0f }, { "s_aR", 5 }, { "s_cutoff", 3500 } }),
        make ("Choir", "Eeh Seraphs", { NO_OSC, { "s_choirLevel", 0.85f }, { "s_choirVowel", 0.5f }, { "s_choirBreath", 0.1f }, { "s_aA", 1.0f }, { "s_aR", 4 }, { "s_cutoff", 8000 }, { "s_lfoPitch", 7 }, { "s_lfoRate", 5.5f } }),
        // ---------------- Ambience
        make ("Ambience", "Wind Over Ruins", { NO_OSC, { "s_noise", 0.8f }, { "s_cutoff", 900 }, { "s_reso", 0.75f }, { "s_lfoFilter", 0.8f }, { "s_lfoRate", 0.07f }, { "s_aA", 3 }, { "s_aR", 6 }, { "s_keyTrack", 1 } }),
        make ("Ambience", "Enchanted Forest Air", { { "s_osc1Wave", 0 }, { "s_osc1Level", 0.3f }, { "s_osc2Level", 0 }, { "s_noise", 0.3f }, { "s_choirLevel", 0.3f }, { "s_choirVowel", 0.3f }, { "s_cutoff", 2000 }, { "s_lfoFilter", 0.6f }, { "s_lfoRate", 0.12f }, { "s_aA", 4 }, { "s_aR", 8 } }),
        make ("Ambience", "Underwater Temple", { { "s_osc1Wave", 1 }, { "s_osc2Wave", 0 }, { "s_osc2Semi", -12 }, { "s_cutoff", 500 }, { "s_reso", 0.6f }, { "s_lfoFilter", 0.7f }, { "s_lfoRate", 0.1f }, { "s_lfoPitch", 12 }, { "s_aA", 4 }, { "s_aR", 9 } }),
        make ("Ambience", "Starfield Drift", { { "s_uniVoices", 7 }, { "s_uniDetune", 35 }, { "s_osc1Wave", 0 }, { "s_osc2Wave", 1 }, { "s_osc2Semi", 19 }, { "s_fmLevel", 0.2f }, { "s_fmRatio", 9 }, { "s_fmIndex", 0.15f }, { "s_fmDecay", 8 }, { "s_aA", 5 }, { "s_aR", 10 }, { "s_cutoff", 4000 } }),
        // ---------------- Harp & pluck
        make ("Harp & Pluck", "Elven Harp", { NO_OSC, { "s_pluckLevel", 0.9f }, { "s_pluckBright", 0.65f }, { "s_pluckDecay", 0.75f }, { "s_aA", 0.001f }, { "s_aD", 5 }, { "s_aS", 0.6f }, { "s_aR", 3 }, { "s_cutoff", 9000 }, { "s_fEnv", 0 }, { "s_level", -15 } }),
        make ("Harp & Pluck", "Lute of the Bard", { NO_OSC, { "s_pluckLevel", 0.9f }, { "s_pluckBright", 0.45f }, { "s_pluckDecay", 0.45f }, { "s_pluckBody", 0.15f }, { "s_aA", 0.001f }, { "s_aD", 3 }, { "s_aS", 0.5f }, { "s_aR", 1 }, { "s_cutoff", 5000 }, { "s_fEnv", 0 }, { "s_level", -15 } }),
        make ("Harp & Pluck", "Silver Dulcimer", { NO_OSC, { "s_pluckLevel", 0.8f }, { "s_pluckBright", 0.85f }, { "s_pluckDecay", 0.65f }, { "s_uniVoices", 1 }, { "s_fmLevel", 0.2f }, { "s_fmRatio", 3 }, { "s_fmIndex", 0.25f }, { "s_fmDecay", 0.4f }, { "s_aA", 0.001f }, { "s_aD", 4 }, { "s_aS", 0.4f }, { "s_aR", 2 }, { "s_cutoff", 12000 }, { "s_fEnv", 0 }, { "s_level", -15 } }),
        make ("Harp & Pluck", "Koto Mist", { NO_OSC, { "s_pluckLevel", 0.9f }, { "s_pluckBright", 0.75f }, { "s_pluckDecay", 0.5f }, { "s_lfoPitch", 10 }, { "s_lfoRate", 5 }, { "s_aA", 0.001f }, { "s_aD", 3 }, { "s_aS", 0.3f }, { "s_aR", 1.5f }, { "s_cutoff", 7000 }, { "s_fEnv", 0 }, { "s_level", -15 } }),
        // ---------------- Mallet & music box
        make ("Mallet & Music Box", "Music Box", { NO_OSC, { "s_fmLevel", 0.8f }, { "s_fmRatio", 5 }, { "s_fmIndex", 0.25f }, { "s_fmDecay", 0.3f }, { "s_pluckLevel", 0.3f }, { "s_pluckBody", 1 }, { "s_pluckBright", 0.9f }, { "s_aA", 0.001f }, { "s_aD", 2.5f }, { "s_aS", 0 }, { "s_aR", 2.5f }, { "s_cutoff", 14000 }, { "s_fEnv", 0 } }),
        make ("Mallet & Music Box", "Celesta of Dreams", { NO_OSC, { "s_fmLevel", 0.85f }, { "s_fmRatio", 4 }, { "s_fmIndex", 0.2f }, { "s_fmDecay", 0.5f }, { "s_aA", 0.001f }, { "s_aD", 2 }, { "s_aS", 0.05f }, { "s_aR", 2 }, { "s_cutoff", 12000 }, { "s_fEnv", 0 } }),
        make ("Mallet & Music Box", "Woodland Marimba", { NO_OSC, { "s_pluckLevel", 0.9f }, { "s_pluckBody", 0.9f }, { "s_pluckBright", 0.35f }, { "s_pluckDecay", 0.25f }, { "s_aA", 0.001f }, { "s_aD", 1.2f }, { "s_aS", 0.0f }, { "s_aR", 1 }, { "s_cutoff", 4000 }, { "s_fEnv", 0 } }),
        make ("Mallet & Music Box", "Glass Vibes", { NO_OSC, { "s_fmLevel", 0.7f }, { "s_fmRatio", 4 }, { "s_fmIndex", 0.15f }, { "s_fmDecay", 1 }, { "s_lfoAmp", 0.4f }, { "s_lfoRate", 5 }, { "s_aA", 0.002f }, { "s_aD", 4 }, { "s_aS", 0.2f }, { "s_aR", 3 }, { "s_cutoff", 10000 }, { "s_fEnv", 0 } }),
        // ---------------- Flute & lead
        make ("Flute & Lead", "Shepherd Flute", { { "s_osc1Wave", 0 }, { "s_osc1Level", 0.8f }, { "s_osc2Wave", 1 }, { "s_osc2Level", 0.2f }, { "s_osc2Semi", 12 }, { "s_uniVoices", 1 }, { "s_noise", 0.12f }, { "s_cutoff", 3000 }, { "s_aA", 0.12f }, { "s_aS", 0.9f }, { "s_aR", 0.6f }, { "s_lfoPitch", 9 }, { "s_lfoRate", 5 }, { "s_fEnv", 0.1f } }),
        make ("Flute & Lead", "Ocarina Glade", { { "s_osc1Wave", 0 }, { "s_osc1Level", 0.9f }, { "s_osc2Level", 0 }, { "s_uniVoices", 1 }, { "s_noise", 0.05f }, { "s_aA", 0.05f }, { "s_aS", 0.85f }, { "s_aR", 0.4f }, { "s_lfoPitch", 6 }, { "s_lfoRate", 5.5f }, { "s_cutoff", 5000 } }),
        make ("Flute & Lead", "Hero's Horn", { { "s_osc1Wave", 2 }, { "s_osc2Wave", 2 }, { "s_osc2Detune", 5 }, { "s_uniVoices", 2 }, { "s_cutoff", 600 }, { "s_fEnv", 0.55f }, { "s_fA", 0.2f }, { "s_fD", 1 }, { "s_fS", 0.5f }, { "s_aA", 0.15f }, { "s_aR", 1 } }),
        // ---------------- Strings
        make ("Strings", "Ancient Strings", { { "s_uniVoices", 6 }, { "s_uniDetune", 10 }, { "s_cutoff", 2500 }, { "s_aA", 0.7f }, { "s_aR", 2.5f }, { "s_lfoPitch", 7 }, { "s_lfoRate", 5 }, { "s_fEnv", 0.1f } }),
        make ("Strings", "Faerie Violins", { { "s_uniVoices", 4 }, { "s_osc2Semi", 12 }, { "s_osc2Level", 0.3f }, { "s_cutoff", 4500 }, { "s_aA", 0.4f }, { "s_aR", 2 }, { "s_lfoPitch", 10 }, { "s_lfoRate", 5.5f } }),
        make ("Strings", "Cello of Sorrows", { { "s_uniVoices", 3 }, { "s_osc2Semi", -12 }, { "s_cutoff", 1200 }, { "s_reso", 0.3f }, { "s_aA", 0.5f }, { "s_aR", 2.5f }, { "s_lfoPitch", 8 }, { "s_lfoRate", 4.8f } }),
        // ---------------- Drone & bass
        make ("Drone & Bass", "Mountain Drone", { { "s_osc2Semi", -12 }, { "s_subLevel", 0.6f }, { "s_cutoff", 400 }, { "s_lfoFilter", 0.4f }, { "s_lfoRate", 0.05f }, { "s_aA", 3 }, { "s_aR", 6 } }),
        make ("Drone & Bass", "Deep Cavern Bass", { { "s_osc1Wave", 1 }, { "s_osc2Level", 0 }, { "s_subLevel", 0.8f }, { "s_uniVoices", 1 }, { "s_cutoff", 300 }, { "s_aA", 0.05f }, { "s_aR", 1.5f } }),
        make ("Drone & Bass", "Titan's Hum", { { "s_osc1Wave", 3 }, { "s_osc2Wave", 2 }, { "s_osc2Semi", 7 }, { "s_subLevel", 0.5f }, { "s_uniVoices", 4 }, { "s_cutoff", 350 }, { "s_reso", 0.5f }, { "s_lfoFilter", 0.6f }, { "s_lfoRate", 0.1f }, { "s_aA", 4 }, { "s_aR", 8 } }),
        // ---------------- Guitar (soft: plucked layers are loud, so they sit at -15 dB)
        make ("Guitar", "Nylon Guitar", { NO_OSC, { "s_pluckLevel", 0.85f }, { "s_pluckBright", 0.4f }, { "s_pluckDecay", 0.6f }, { "s_pluckBody", 0.2f }, { "s_aA", 0.001f }, { "s_aD", 3 }, { "s_aS", 0.4f }, { "s_aR", 1.2f }, { "s_cutoff", 4200 }, { "s_fEnv", 0 }, { "s_uniVoices", 1 }, { "s_level", -15 } }),
        make ("Guitar", "Steel Guitar", { NO_OSC, { "s_pluckLevel", 0.8f }, { "s_pluckBright", 0.75f }, { "s_pluckDecay", 0.7f }, { "s_pluckBody", 0.1f }, { "s_aA", 0.001f }, { "s_aD", 4 }, { "s_aS", 0.4f }, { "s_aR", 1.5f }, { "s_cutoff", 8000 }, { "s_fEnv", 0 }, { "s_uniVoices", 1 }, { "s_level", -16 } }),
        make ("Guitar", "Mandolin Tremolo", { NO_OSC, { "s_pluckLevel", 0.8f }, { "s_pluckBright", 0.8f }, { "s_pluckDecay", 0.4f }, { "s_lfoAmp", 0.6f }, { "s_lfoRate", 9 }, { "s_aA", 0.001f }, { "s_aD", 2 }, { "s_aS", 0.6f }, { "s_aR", 0.8f }, { "s_cutoff", 7000 }, { "s_fEnv", 0 }, { "s_uniVoices", 1 }, { "s_level", -16 } }),
        make ("Guitar", "Campfire Twelve-String", { NO_OSC, { "s_pluckLevel", 0.75f }, { "s_pluckBright", 0.6f }, { "s_pluckDecay", 0.7f }, { "s_uniVoices", 2 }, { "s_uniDetune", 8 }, { "s_fmLevel", 0.1f }, { "s_fmRatio", 2 }, { "s_fmIndex", 0.1f }, { "s_fmDecay", 0.3f }, { "s_aA", 0.001f }, { "s_aD", 4 }, { "s_aS", 0.4f }, { "s_aR", 1.5f }, { "s_cutoff", 6500 }, { "s_fEnv", 0 }, { "s_level", -17 } }),
        // ---------------- More harp, pluck and mallets
        make ("Harp & Pluck", "Celtic Harp", { NO_OSC, { "s_pluckLevel", 0.85f }, { "s_pluckBright", 0.55f }, { "s_pluckDecay", 0.85f }, { "s_fmLevel", 0.12f }, { "s_fmRatio", 2 }, { "s_fmIndex", 0.1f }, { "s_fmDecay", 1 }, { "s_aA", 0.001f }, { "s_aD", 6 }, { "s_aS", 0.5f }, { "s_aR", 3.5f }, { "s_cutoff", 7500 }, { "s_fEnv", 0 }, { "s_uniVoices", 1 }, { "s_level", -15 } }),
        make ("Harp & Pluck", "Kalimba", { NO_OSC, { "s_pluckLevel", 0.7f }, { "s_pluckBody", 0.85f }, { "s_pluckBright", 0.5f }, { "s_pluckDecay", 0.35f }, { "s_fmLevel", 0.3f }, { "s_fmRatio", 5.4f }, { "s_fmIndex", 0.15f }, { "s_fmDecay", 0.25f }, { "s_aA", 0.001f }, { "s_aD", 1.8f }, { "s_aS", 0 }, { "s_aR", 1.5f }, { "s_cutoff", 6000 }, { "s_fEnv", 0 }, { "s_uniVoices", 1 }, { "s_level", -15 } }),
        make ("Mallet & Music Box", "Glass Harmonica", { NO_OSC, { "s_fmLevel", 0.6f }, { "s_fmRatio", 2 }, { "s_fmIndex", 0.08f }, { "s_fmDecay", 6 }, { "s_osc1Wave", 0 }, { "s_osc1Level", 0.4f }, { "s_aA", 0.35f }, { "s_aD", 3 }, { "s_aS", 0.7f }, { "s_aR", 3 }, { "s_lfoAmp", 0.2f }, { "s_lfoRate", 3.5f }, { "s_cutoff", 9000 }, { "s_fEnv", 0 }, { "s_uniVoices", 1 } }),
        // ---------------- Woodwind & brass
        make ("Woodwind & Brass", "Warm Brass", { { "s_osc1Wave", 2 }, { "s_osc2Wave", 2 }, { "s_osc2Detune", 6 }, { "s_uniVoices", 3 }, { "s_uniDetune", 8 }, { "s_cutoff", 700 }, { "s_reso", 0.15f }, { "s_fEnv", 0.5f }, { "s_fA", 0.12f }, { "s_fD", 0.8f }, { "s_fS", 0.55f }, { "s_aA", 0.1f }, { "s_aS", 0.85f }, { "s_aR", 0.8f }, { "s_lfoPitch", 4 }, { "s_lfoRate", 5 } }),
        make ("Woodwind & Brass", "Low Whistle", { { "s_osc1Wave", 0 }, { "s_osc1Level", 0.85f }, { "s_osc2Level", 0 }, { "s_uniVoices", 1 }, { "s_noise", 0.18f }, { "s_cutoff", 2400 }, { "s_aA", 0.08f }, { "s_aS", 0.9f }, { "s_aR", 0.5f }, { "s_lfoPitch", 12 }, { "s_lfoRate", 5.2f }, { "s_fEnv", 0 } }),
        make ("Woodwind & Brass", "Clarinet Shadow", { { "s_osc1Wave", 3 }, { "s_osc1Level", 0.7f }, { "s_osc2Level", 0 }, { "s_uniVoices", 1 }, { "s_noise", 0.04f }, { "s_cutoff", 1600 }, { "s_reso", 0.2f }, { "s_fEnv", 0.15f }, { "s_aA", 0.06f }, { "s_aS", 0.85f }, { "s_aR", 0.5f }, { "s_lfoPitch", 5 }, { "s_lfoRate", 4.8f } }),
        make ("Woodwind & Brass", "Oboe Lament", { { "s_osc1Wave", 2 }, { "s_osc1Level", 0.6f }, { "s_osc2Wave", 3 }, { "s_osc2Level", 0.25f }, { "s_osc2Semi", 12 }, { "s_uniVoices", 1 }, { "s_cutoff", 2200 }, { "s_reso", 0.45f }, { "s_fEnv", 0.1f }, { "s_aA", 0.05f }, { "s_aS", 0.85f }, { "s_aR", 0.4f }, { "s_lfoPitch", 7 }, { "s_lfoRate", 5.5f } }),
        make ("Woodwind & Brass", "French Horn Call", { { "s_osc1Wave", 2 }, { "s_osc2Wave", 1 }, { "s_osc2Level", 0.3f }, { "s_uniVoices", 2 }, { "s_uniDetune", 5 }, { "s_cutoff", 520 }, { "s_fEnv", 0.4f }, { "s_fA", 0.25f }, { "s_fD", 1.2f }, { "s_fS", 0.6f }, { "s_aA", 0.18f }, { "s_aS", 0.85f }, { "s_aR", 1.2f } }),
        // ---------------- More strings
        make ("Strings", "Solo Cello", { { "s_osc1Wave", 2 }, { "s_osc2Wave", 2 }, { "s_osc2Detune", 4 }, { "s_osc2Level", 0.3f }, { "s_uniVoices", 1 }, { "s_cutoff", 1500 }, { "s_reso", 0.25f }, { "s_fEnv", 0.15f }, { "s_aA", 0.18f }, { "s_aS", 0.85f }, { "s_aR", 1.2f }, { "s_lfoPitch", 9 }, { "s_lfoRate", 5 }, { "s_level", -8 } }),
        make ("Strings", "Viola Song", { { "s_osc1Wave", 2 }, { "s_osc2Wave", 2 }, { "s_osc2Detune", -5 }, { "s_osc2Level", 0.3f }, { "s_uniVoices", 2 }, { "s_uniDetune", 6 }, { "s_cutoff", 2000 }, { "s_reso", 0.2f }, { "s_aA", 0.15f }, { "s_aS", 0.85f }, { "s_aR", 1.2f }, { "s_lfoPitch", 10 }, { "s_lfoRate", 5.3f }, { "s_level", -8 } }),
        make ("Strings", "String Ensemble", { { "s_uniVoices", 7 }, { "s_uniDetune", 16 }, { "s_osc2Semi", -12 }, { "s_osc2Level", 0.25f }, { "s_cutoff", 2800 }, { "s_aA", 0.6f }, { "s_aS", 0.9f }, { "s_aR", 2.5f }, { "s_lfoPitch", 5 }, { "s_lfoRate", 5 }, { "s_fEnv", 0.05f }, { "s_level", -9 } }),
        make ("Strings", "Pizzicato Strings", { { "s_uniVoices", 3 }, { "s_uniDetune", 8 }, { "s_pluckLevel", 0.4f }, { "s_pluckBright", 0.4f }, { "s_pluckDecay", 0.3f }, { "s_cutoff", 2400 }, { "s_fEnv", 0.3f }, { "s_fA", 0.001f }, { "s_fD", 0.3f }, { "s_fS", 0 }, { "s_aA", 0.002f }, { "s_aD", 0.5f }, { "s_aS", 0 }, { "s_aR", 0.4f }, { "s_level", -13 } }),
        // ---------------- More choir
        make ("Choir", "Choir Pad Ahh", { { "s_osc1Level", 0.12f }, { "s_osc2Level", 0 }, { "s_uniVoices", 7 }, { "s_uniDetune", 14 }, { "s_choirLevel", 0.85f }, { "s_choirVowel", 0.05f }, { "s_choirBreath", 0.2f }, { "s_aA", 1.8f }, { "s_aR", 5 }, { "s_cutoff", 4500 } }),
        make ("Choir", "Ethereal Voice", { NO_OSC, { "s_choirLevel", 0.9f }, { "s_choirVowel", 0.9f }, { "s_choirBreath", 0.4f }, { "s_uniVoices", 1 }, { "s_aA", 0.6f }, { "s_aR", 3 }, { "s_cutoff", 7000 }, { "s_lfoPitch", 14 }, { "s_lfoRate", 5.2f } }),
        // ---------------- Bass (for the Bass part)
        make ("Bass", "Double Bass (pizz.)", { { "s_osc1Wave", 1 }, { "s_osc1Level", 0.35f }, { "s_osc2Level", 0 }, { "s_subLevel", 0.35f }, { "s_pluckLevel", 0.6f }, { "s_pluckBright", 0.25f }, { "s_pluckDecay", 0.55f }, { "s_pluckBody", 0.3f }, { "s_uniVoices", 1 }, { "s_cutoff", 900 }, { "s_fEnv", 0.2f }, { "s_fA", 0.001f }, { "s_fD", 0.4f }, { "s_fS", 0.1f }, { "s_aA", 0.003f }, { "s_aD", 1.2f }, { "s_aS", 0.0f }, { "s_aR", 0.6f }, { "s_level", -9 } }),
        make ("Bass", "Bowed Double Bass", { { "s_osc1Wave", 2 }, { "s_osc2Wave", 2 }, { "s_osc2Detune", 5 }, { "s_osc2Level", 0.3f }, { "s_subLevel", 0.3f }, { "s_uniVoices", 2 }, { "s_uniDetune", 6 }, { "s_cutoff", 700 }, { "s_reso", 0.2f }, { "s_fEnv", 0.15f }, { "s_aA", 0.2f }, { "s_aS", 0.85f }, { "s_aR", 1.0f }, { "s_lfoPitch", 6 }, { "s_lfoRate", 4.6f }, { "s_level", -8 } }),
        make ("Bass", "Low Strings", { { "s_osc1Wave", 2 }, { "s_osc2Wave", 2 }, { "s_osc2Semi", -12 }, { "s_osc2Level", 0.35f }, { "s_uniVoices", 5 }, { "s_uniDetune", 12 }, { "s_cutoff", 1000 }, { "s_aA", 0.35f }, { "s_aS", 0.9f }, { "s_aR", 1.8f }, { "s_lfoPitch", 5 }, { "s_lfoRate", 5 }, { "s_fEnv", 0.1f }, { "s_level", -9 } }),
        make ("Bass", "Cello Section", { { "s_osc1Wave", 2 }, { "s_osc2Wave", 2 }, { "s_osc2Detune", -6 }, { "s_osc2Level", 0.3f }, { "s_uniVoices", 4 }, { "s_uniDetune", 10 }, { "s_cutoff", 1300 }, { "s_reso", 0.2f }, { "s_aA", 0.25f }, { "s_aS", 0.85f }, { "s_aR", 1.5f }, { "s_lfoPitch", 7 }, { "s_lfoRate", 4.9f }, { "s_level", -9 } }),
        make ("Bass", "Warm Sub Bass", { { "s_osc1Wave", 0 }, { "s_osc1Level", 0.6f }, { "s_osc2Level", 0 }, { "s_subLevel", 0.7f }, { "s_uniVoices", 1 }, { "s_cutoff", 400 }, { "s_fEnv", 0 }, { "s_aA", 0.01f }, { "s_aS", 0.9f }, { "s_aR", 0.6f }, { "s_lfoPitch", 0 }, { "s_level", -8 } }),
        make ("Bass", "Tuba & Low Brass", { { "s_osc1Wave", 2 }, { "s_osc2Wave", 2 }, { "s_osc2Semi", -12 }, { "s_osc2Level", 0.4f }, { "s_subLevel", 0.2f }, { "s_uniVoices", 2 }, { "s_uniDetune", 5 }, { "s_cutoff", 380 }, { "s_fEnv", 0.45f }, { "s_fA", 0.08f }, { "s_fD", 0.6f }, { "s_fS", 0.5f }, { "s_aA", 0.06f }, { "s_aS", 0.85f }, { "s_aR", 0.6f }, { "s_level", -8 } }),
        make ("Bass", "Bass Harp", { NO_OSC, { "s_pluckLevel", 0.85f }, { "s_pluckBright", 0.3f }, { "s_pluckDecay", 0.8f }, { "s_subLevel", 0.25f }, { "s_uniVoices", 1 }, { "s_aA", 0.001f }, { "s_aD", 4 }, { "s_aS", 0.4f }, { "s_aR", 2 }, { "s_cutoff", 2500 }, { "s_fEnv", 0 }, { "s_level", -14 } }),
        make ("Bass", "Fretless Bass", { { "s_osc1Wave", 1 }, { "s_osc1Level", 0.6f }, { "s_osc2Wave", 0 }, { "s_osc2Level", 0.3f }, { "s_osc2Detune", 0 }, { "s_subLevel", 0.3f }, { "s_uniVoices", 1 }, { "s_cutoff", 650 }, { "s_reso", 0.3f }, { "s_fEnv", 0.3f }, { "s_fA", 0.02f }, { "s_fD", 0.6f }, { "s_fS", 0.3f }, { "s_aA", 0.02f }, { "s_aD", 1.5f }, { "s_aS", 0.6f }, { "s_aR", 0.5f }, { "s_lfoPitch", 0 }, { "s_level", -8 } }),
        // ---------------- World
        make ("World", "Sitar Dream", { NO_OSC, { "s_pluckLevel", 0.8f }, { "s_pluckBright", 0.9f }, { "s_pluckDecay", 0.8f }, { "s_fmLevel", 0.25f }, { "s_fmRatio", 3 }, { "s_fmIndex", 0.35f }, { "s_fmDecay", 2 }, { "s_lfoPitch", 8 }, { "s_lfoRate", 0.5f }, { "s_aA", 0.001f }, { "s_aD", 5 }, { "s_aS", 0.5f }, { "s_aR", 2 }, { "s_cutoff", 9000 }, { "s_reso", 0.4f }, { "s_fEnv", 0 }, { "s_uniVoices", 1 }, { "s_level", -16 } }),
        make ("World", "Pan Flute Valley", { { "s_osc1Wave", 0 }, { "s_osc1Level", 0.75f }, { "s_osc2Level", 0 }, { "s_uniVoices", 1 }, { "s_noise", 0.3f }, { "s_cutoff", 2800 }, { "s_keyTrack", 1 }, { "s_aA", 0.06f }, { "s_aS", 0.8f }, { "s_aR", 0.7f }, { "s_lfoPitch", 6 }, { "s_lfoRate", 5 }, { "s_fEnv", 0 } }),
        make ("World", "Hang Drum", { NO_OSC, { "s_fmLevel", 0.7f }, { "s_fmRatio", 2.0f }, { "s_fmIndex", 0.2f }, { "s_fmDecay", 0.6f }, { "s_pluckLevel", 0.35f }, { "s_pluckBody", 1 }, { "s_pluckBright", 0.3f }, { "s_aA", 0.001f }, { "s_aD", 3 }, { "s_aS", 0 }, { "s_aR", 3 }, { "s_cutoff", 5000 }, { "s_fEnv", 0 }, { "s_uniVoices", 1 }, { "s_level", -11 } }),
        make ("World", "Erhu Mist", { { "s_osc1Wave", 2 }, { "s_osc1Level", 0.6f }, { "s_osc2Level", 0 }, { "s_uniVoices", 1 }, { "s_noise", 0.05f }, { "s_cutoff", 2600 }, { "s_reso", 0.5f }, { "s_aA", 0.12f }, { "s_aS", 0.85f }, { "s_aR", 0.7f }, { "s_lfoPitch", 18 }, { "s_lfoRate", 5.5f }, { "s_level", -8 } }),
        // ================ 1.12: twice as many presets in every category
        // ---------------- Pads
        make ("Pad", "Amber Lantern", { { "s_osc1Wave", 1 }, { "s_osc2Wave", 2 }, { "s_osc2Detune", 9 }, { "s_osc2Level", 0.3f }, { "s_uniVoices", 4 }, { "s_uniDetune", 10 }, { "s_cutoff", 1200 }, { "s_fEnv", 0.2f }, { "s_aA", 1.4f }, { "s_aR", 4.5f }, { "s_lfoFilter", 0.2f }, { "s_lfoRate", 0.2f } }),
        make ("Pad", "Snowfield Calm", { { "s_osc1Wave", 0 }, { "s_osc2Wave", 1 }, { "s_osc2Semi", 12 }, { "s_osc2Level", 0.3f }, { "s_uniVoices", 6 }, { "s_uniDetune", 16 }, { "s_noise", 0.03f }, { "s_cutoff", 2400 }, { "s_aA", 2.2f }, { "s_aR", 6 } }),
        make ("Pad", "Hearthside Strings Pad", { { "s_uniVoices", 6 }, { "s_uniDetune", 12 }, { "s_osc2Semi", -12 }, { "s_osc2Level", 0.3f }, { "s_cutoff", 1600 }, { "s_reso", 0.15f }, { "s_aA", 1.1f }, { "s_aR", 4 }, { "s_lfoPitch", 4 }, { "s_lfoRate", 4.8f } }),
        make ("Pad", "Dusky Pulse Pad", { { "s_osc1Wave", 4 }, { "s_osc2Wave", 3 }, { "s_osc2Detune", -6 }, { "s_uniVoices", 3 }, { "s_cutoff", 900 }, { "s_reso", 0.3f }, { "s_fEnv", 0.35f }, { "s_fA", 1.5f }, { "s_aA", 1.3f }, { "s_aR", 4 }, { "s_lfoFilter", 0.35f }, { "s_lfoRate", 0.12f } }),
        make ("Pad", "Morning Mist", { { "s_osc1Wave", 1 }, { "s_osc2Wave", 0 }, { "s_osc2Semi", 7 }, { "s_osc2Level", 0.35f }, { "s_uniVoices", 5 }, { "s_uniDetune", 20 }, { "s_noise", 0.06f }, { "s_cutoff", 1900 }, { "s_aA", 3 }, { "s_aR", 7 }, { "s_lfoAmp", 0.1f }, { "s_lfoRate", 0.25f } }),
        // ---------------- Fantasy pads
        make ("Fantasy Pad", "Sylvan Dawn", { { "s_uniVoices", 6 }, { "s_uniDetune", 15 }, { "s_osc2Semi", 12 }, { "s_osc2Level", 0.3f }, { "s_choirLevel", 0.2f }, { "s_choirVowel", 0.7f }, { "s_cutoff", 2600 }, { "s_aA", 2.2f }, { "s_aR", 6 }, { "s_lfoPitch", 5 }, { "s_lfoRate", 0.3f } }),
        make ("Fantasy Pad", "Phoenix Ember", { { "s_osc1Wave", 2 }, { "s_osc2Wave", 4 }, { "s_osc2Semi", 7 }, { "s_uniVoices", 5 }, { "s_uniDetune", 14 }, { "s_cutoff", 900 }, { "s_reso", 0.45f }, { "s_fEnv", 0.65f }, { "s_fA", 2.5f }, { "s_fD", 3 }, { "s_aA", 1.6f }, { "s_aR", 5 } }),
        make ("Fantasy Pad", "Rune Glow", { { "s_osc1Wave", 1 }, { "s_osc2Wave", 1 }, { "s_osc2Semi", 19 }, { "s_osc2Level", 0.25f }, { "s_fmLevel", 0.25f }, { "s_fmRatio", 3 }, { "s_fmIndex", 0.2f }, { "s_fmDecay", 5 }, { "s_cutoff", 3200 }, { "s_aA", 1.8f }, { "s_aR", 6 }, { "s_lfoAmp", 0.12f }, { "s_lfoRate", 0.3f } }),
        make ("Fantasy Pad", "Unicorn Meadow", { { "s_osc1Wave", 0 }, { "s_osc2Wave", 2 }, { "s_osc2Semi", 12 }, { "s_osc2Level", 0.25f }, { "s_uniVoices", 7 }, { "s_uniDetune", 12 }, { "s_fmLevel", 0.2f }, { "s_fmRatio", 6 }, { "s_fmIndex", 0.15f }, { "s_fmDecay", 3 }, { "s_cutoff", 4500 }, { "s_aA", 1.5f }, { "s_aR", 5 } }),
        make ("Fantasy Pad", "Shadow Realm", { { "s_osc1Wave", 2 }, { "s_osc2Wave", 2 }, { "s_osc2Semi", -12 }, { "s_osc2Detune", 11 }, { "s_noise", 0.08f }, { "s_uniVoices", 5 }, { "s_cutoff", 650 }, { "s_reso", 0.5f }, { "s_lfoFilter", 0.45f }, { "s_lfoRate", 0.08f }, { "s_aA", 2.5f }, { "s_aR", 6 } }),
        make ("Fantasy Pad", "Starlit Sanctum", { { "s_osc1Wave", 0 }, { "s_osc2Wave", 1 }, { "s_osc2Semi", 24 }, { "s_osc2Level", 0.15f }, { "s_choirLevel", 0.3f }, { "s_choirVowel", 0.95f }, { "s_fmLevel", 0.15f }, { "s_fmRatio", 8 }, { "s_fmIndex", 0.15f }, { "s_fmDecay", 7 }, { "s_cutoff", 3800 }, { "s_aA", 2.8f }, { "s_aR", 8 } }),
        // ---------------- Bells (gentle: bells are bright, so they sit at -20 dB)
        make ("Bell", "Silver Sleigh Bells", { NO_OSC, { "s_fmLevel", 0.8f }, { "s_fmRatio", 6.2f }, { "s_fmIndex", 0.35f }, { "s_fmDecay", 0.6f }, { "s_aA", 0.001f }, { "s_aD", 1.8f }, { "s_aS", 0 }, { "s_aR", 2.5f }, { "s_cutoff", 13000 }, { "s_fEnv", 0 }, { "s_uniVoices", 2 }, { "s_uniDetune", 6 }, { "s_level", -20 } }),
        make ("Bell", "Monastery Bell", { NO_OSC, { "s_fmLevel", 0.9f }, { "s_fmRatio", 2.76f }, { "s_fmIndex", 0.55f }, { "s_fmDecay", 4 }, { "s_aA", 0.002f }, { "s_aD", 7 }, { "s_aS", 0 }, { "s_aR", 7 }, { "s_cutoff", 8000 }, { "s_fEnv", 0 }, { "s_uniVoices", 1 }, { "s_level", -20 } }),
        make ("Bell", "Fairy Wind Chimes", { NO_OSC, { "s_fmLevel", 0.75f }, { "s_fmRatio", 9.3f }, { "s_fmIndex", 0.3f }, { "s_fmDecay", 1.5f }, { "s_aA", 0.001f }, { "s_aD", 4 }, { "s_aS", 0 }, { "s_aR", 5 }, { "s_lfoPitch", 4 }, { "s_lfoRate", 0.6f }, { "s_cutoff", 15000 }, { "s_fEnv", 0 }, { "s_level", -20 } }),
        make ("Bell", "Glass Orb", { NO_OSC, { "s_fmLevel", 0.6f }, { "s_fmRatio", 2 }, { "s_fmIndex", 0.2f }, { "s_fmDecay", 3 }, { "s_osc1Wave", 0 }, { "s_osc1Level", 0.3f }, { "s_aA", 0.002f }, { "s_aD", 5 }, { "s_aS", 0.1f }, { "s_aR", 5 }, { "s_lfoAmp", 0.15f }, { "s_lfoRate", 2.5f }, { "s_cutoff", 9000 }, { "s_fEnv", 0 }, { "s_uniVoices", 1 }, { "s_level", -20 } }),
        make ("Bell", "Distant Carillon", { NO_OSC, { "s_fmLevel", 0.85f }, { "s_fmRatio", 3.01f }, { "s_fmIndex", 0.45f }, { "s_fmDecay", 2.5f }, { "s_aA", 0.004f }, { "s_aD", 6 }, { "s_aS", 0 }, { "s_aR", 6 }, { "s_cutoff", 4500 }, { "s_fEnv", 0 }, { "s_uniVoices", 2 }, { "s_uniDetune", 4 }, { "s_level", -20 } }),
        // ---------------- Dreamy piano
        make ("Dreamy Piano", "Moonlit Grand", { NO_OSC, { "s_pluckLevel", 0.6f }, { "s_pluckBright", 0.45f }, { "s_pluckDecay", 0.75f }, { "s_fmLevel", 0.5f }, { "s_fmRatio", 1 }, { "s_fmIndex", 0.25f }, { "s_fmDecay", 1.5f }, { "s_aA", 0.003f }, { "s_aD", 5 }, { "s_aS", 0.1f }, { "s_aR", 2.5f }, { "s_cutoff", 4500 }, { "s_fEnv", 0 }, { "s_level", -10 } }),
        make ("Dreamy Piano", "Toy Piano Dream", { NO_OSC, { "s_fmLevel", 0.8f }, { "s_fmRatio", 3.5f }, { "s_fmIndex", 0.3f }, { "s_fmDecay", 0.4f }, { "s_pluckLevel", 0.3f }, { "s_pluckBody", 0.6f }, { "s_aA", 0.001f }, { "s_aD", 1.5f }, { "s_aS", 0 }, { "s_aR", 1.5f }, { "s_cutoff", 9000 }, { "s_fEnv", 0 }, { "s_level", -12 } }),
        make ("Dreamy Piano", "Velvet Electric Piano", { NO_OSC, { "s_fmLevel", 0.85f }, { "s_fmRatio", 1 }, { "s_fmIndex", 0.3f }, { "s_fmDecay", 1.2f }, { "s_osc1Wave", 0 }, { "s_osc1Level", 0.2f }, { "s_aA", 0.003f }, { "s_aD", 3.5f }, { "s_aS", 0.35f }, { "s_aR", 1.8f }, { "s_lfoAmp", 0.15f }, { "s_lfoRate", 3.5f }, { "s_cutoff", 3500 }, { "s_fEnv", 0 } }),
        make ("Dreamy Piano", "Faded Music Hall", { NO_OSC, { "s_pluckLevel", 0.6f }, { "s_pluckBright", 0.4f }, { "s_pluckBody", 0.35f }, { "s_osc1Wave", 1 }, { "s_osc1Level", 0.12f }, { "s_uniVoices", 2 }, { "s_uniDetune", 9 }, { "s_aA", 0.003f }, { "s_aD", 4 }, { "s_aS", 0 }, { "s_aR", 2.5f }, { "s_lfoPitch", 4 }, { "s_lfoRate", 0.3f }, { "s_cutoff", 3200 }, { "s_fEnv", 0 }, { "s_level", -5 } }),
        // ---------------- Choir
        make ("Choir", "Cloister Mmm", { NO_OSC, { "s_choirLevel", 0.85f }, { "s_choirVowel", 0.35f }, { "s_choirBreath", 0.05f }, { "s_uniVoices", 3 }, { "s_uniDetune", 8 }, { "s_aA", 1.4f }, { "s_aR", 4 }, { "s_cutoff", 2200 }, { "s_lfoPitch", 6 }, { "s_lfoRate", 4.8f } }),
        make ("Choir", "Children of the Glade", { NO_OSC, { "s_choirLevel", 0.85f }, { "s_choirVowel", 0.9f }, { "s_choirBreath", 0.3f }, { "s_uniVoices", 5 }, { "s_uniDetune", 10 }, { "s_aA", 0.8f }, { "s_aR", 3 }, { "s_cutoff", 9000 }, { "s_lfoPitch", 9 }, { "s_lfoRate", 5.6f } }),
        make ("Choir", "Deep Chant", { { "s_osc1Wave", 2 }, { "s_osc1Level", 0.1f }, { "s_osc2Level", 0 }, { "s_subLevel", 0.15f }, { "s_choirLevel", 0.9f }, { "s_choirVowel", 0.0f }, { "s_choirBreath", 0.1f }, { "s_uniVoices", 4 }, { "s_aA", 1.5f }, { "s_aR", 4 }, { "s_cutoff", 1800 } }),
        make ("Choir", "Whispered Prayer", { NO_OSC, { "s_choirLevel", 0.75f }, { "s_choirVowel", 0.6f }, { "s_choirBreath", 0.7f }, { "s_noise", 0.05f }, { "s_aA", 1.2f }, { "s_aR", 4 }, { "s_cutoff", 6000 }, { "s_lfoPitch", 5 }, { "s_lfoRate", 4.5f } }),
        make ("Choir", "Valkyrie Hall", { { "s_osc1Wave", 2 }, { "s_osc1Level", 0.15f }, { "s_osc2Level", 0 }, { "s_uniVoices", 7 }, { "s_uniDetune", 18 }, { "s_choirLevel", 0.85f }, { "s_choirVowel", 0.2f }, { "s_choirBreath", 0.25f }, { "s_aA", 1.2f }, { "s_aR", 5 }, { "s_cutoff", 5000 }, { "s_lfoPitch", 8 }, { "s_lfoRate", 5.2f } }),
        make ("Choir", "Siren Song", { NO_OSC, { "s_choirLevel", 0.9f }, { "s_choirVowel", 0.75f }, { "s_choirBreath", 0.2f }, { "s_uniVoices", 2 }, { "s_uniDetune", 6 }, { "s_aA", 0.9f }, { "s_aR", 5 }, { "s_cutoff", 7500 }, { "s_lfoPitch", 18 }, { "s_lfoRate", 4.2f } }),
        // ---------------- Ambience
        make ("Ambience", "Rain on the Temple", { { "s_osc1Wave", 0 }, { "s_osc1Level", 0.25f }, { "s_osc2Level", 0 }, { "s_noise", 0.55f }, { "s_cutoff", 3500 }, { "s_reso", 0.3f }, { "s_lfoFilter", 0.3f }, { "s_lfoRate", 0.2f }, { "s_aA", 3 }, { "s_aR", 7 } }),
        make ("Ambience", "Northern Lights", { { "s_uniVoices", 7 }, { "s_uniDetune", 40 }, { "s_osc1Wave", 0 }, { "s_osc2Wave", 0 }, { "s_osc2Semi", 12 }, { "s_choirLevel", 0.15f }, { "s_choirVowel", 0.9f }, { "s_cutoff", 3000 }, { "s_lfoAmp", 0.25f }, { "s_lfoRate", 0.07f }, { "s_aA", 6 }, { "s_aR", 10 } }),
        make ("Ambience", "Haunted Crypt", { { "s_osc1Wave", 1 }, { "s_osc2Wave", 2 }, { "s_osc2Semi", 1 }, { "s_osc2Level", 0.2f }, { "s_noise", 0.25f }, { "s_cutoff", 600 }, { "s_reso", 0.7f }, { "s_lfoFilter", 0.6f }, { "s_lfoRate", 0.05f }, { "s_lfoPitch", 20 }, { "s_aA", 4 }, { "s_aR", 8 } }),
        make ("Ambience", "Ocean Cave", { { "s_osc1Wave", 0 }, { "s_osc1Level", 0.3f }, { "s_osc2Wave", 0 }, { "s_osc2Semi", -12 }, { "s_osc2Level", 0.3f }, { "s_noise", 0.45f }, { "s_cutoff", 800 }, { "s_reso", 0.4f }, { "s_lfoFilter", 0.75f }, { "s_lfoRate", 0.09f }, { "s_aA", 4 }, { "s_aR", 9 } }),
        // ---------------- Harp & pluck (soft: -15 dB)
        make ("Harp & Pluck", "Moonlight Lyre", { NO_OSC, { "s_pluckLevel", 0.85f }, { "s_pluckBright", 0.5f }, { "s_pluckDecay", 0.8f }, { "s_fmLevel", 0.1f }, { "s_fmRatio", 3 }, { "s_fmIndex", 0.1f }, { "s_fmDecay", 1 }, { "s_aA", 0.001f }, { "s_aD", 5 }, { "s_aS", 0.5f }, { "s_aR", 3 }, { "s_cutoff", 6500 }, { "s_fEnv", 0 }, { "s_uniVoices", 1 }, { "s_level", -15 } }),
        make ("Harp & Pluck", "Zither of the Pass", { NO_OSC, { "s_pluckLevel", 0.8f }, { "s_pluckBright", 0.8f }, { "s_pluckDecay", 0.7f }, { "s_uniVoices", 2 }, { "s_uniDetune", 5 }, { "s_aA", 0.001f }, { "s_aD", 4 }, { "s_aS", 0.4f }, { "s_aR", 2 }, { "s_cutoff", 10000 }, { "s_fEnv", 0 }, { "s_level", -15 } }),
        make ("Harp & Pluck", "Fairy Pizzicato", { NO_OSC, { "s_pluckLevel", 0.8f }, { "s_pluckBright", 0.7f }, { "s_pluckDecay", 0.3f }, { "s_fmLevel", 0.2f }, { "s_fmRatio", 4 }, { "s_fmIndex", 0.15f }, { "s_fmDecay", 0.3f }, { "s_aA", 0.001f }, { "s_aD", 1.5f }, { "s_aS", 0 }, { "s_aR", 1.2f }, { "s_cutoff", 9000 }, { "s_fEnv", 0 }, { "s_uniVoices", 1 }, { "s_level", -15 } }),
        make ("Harp & Pluck", "Ancient Psaltery", { NO_OSC, { "s_pluckLevel", 0.85f }, { "s_pluckBright", 0.6f }, { "s_pluckDecay", 0.75f }, { "s_pluckBody", 0.2f }, { "s_aA", 0.001f }, { "s_aD", 4 }, { "s_aS", 0.4f }, { "s_aR", 2.5f }, { "s_lfoPitch", 3 }, { "s_lfoRate", 0.5f }, { "s_cutoff", 7000 }, { "s_fEnv", 0 }, { "s_uniVoices", 1 }, { "s_level", -15 } }),
        make ("Harp & Pluck", "Dew Drop Pluck", { NO_OSC, { "s_pluckLevel", 0.7f }, { "s_pluckBright", 0.9f }, { "s_pluckDecay", 0.25f }, { "s_pluckBody", 0.5f }, { "s_aA", 0.001f }, { "s_aD", 1 }, { "s_aS", 0 }, { "s_aR", 1 }, { "s_cutoff", 12000 }, { "s_fEnv", 0 }, { "s_uniVoices", 1 }, { "s_level", -15 } }),
        make ("Harp & Pluck", "Golden Harp Glissando", { NO_OSC, { "s_pluckLevel", 0.85f }, { "s_pluckBright", 0.6f }, { "s_pluckDecay", 0.9f }, { "s_uniVoices", 2 }, { "s_uniDetune", 3 }, { "s_aA", 0.001f }, { "s_aD", 6 }, { "s_aS", 0.5f }, { "s_aR", 4 }, { "s_cutoff", 8000 }, { "s_fEnv", 0 }, { "s_level", -15 } }),
        // ---------------- Guitar (soft: -15 dB)
        make ("Guitar", "Fingerpicked Folk", { NO_OSC, { "s_pluckLevel", 0.85f }, { "s_pluckBright", 0.55f }, { "s_pluckDecay", 0.65f }, { "s_pluckBody", 0.25f }, { "s_aA", 0.001f }, { "s_aD", 3.5f }, { "s_aS", 0.4f }, { "s_aR", 1.3f }, { "s_cutoff", 6000 }, { "s_fEnv", 0 }, { "s_uniVoices", 1 }, { "s_level", -15 } }),
        make ("Guitar", "Spanish Romance", { NO_OSC, { "s_pluckLevel", 0.85f }, { "s_pluckBright", 0.35f }, { "s_pluckDecay", 0.7f }, { "s_pluckBody", 0.3f }, { "s_aA", 0.001f }, { "s_aD", 3.5f }, { "s_aS", 0.4f }, { "s_aR", 1.5f }, { "s_lfoPitch", 4 }, { "s_lfoRate", 5 }, { "s_cutoff", 3800 }, { "s_fEnv", 0 }, { "s_uniVoices", 1 }, { "s_level", -15 } }),
        make ("Guitar", "Clean Electric Shimmer", { NO_OSC, { "s_pluckLevel", 0.8f }, { "s_pluckBright", 0.65f }, { "s_pluckDecay", 0.75f }, { "s_uniVoices", 2 }, { "s_uniDetune", 7 }, { "s_lfoAmp", 0.2f }, { "s_lfoRate", 4.5f }, { "s_aA", 0.001f }, { "s_aD", 4 }, { "s_aS", 0.5f }, { "s_aR", 1.8f }, { "s_cutoff", 5500 }, { "s_fEnv", 0 }, { "s_level", -16 } }),
        make ("Guitar", "Bard's Baroque Guitar", { NO_OSC, { "s_pluckLevel", 0.85f }, { "s_pluckBright", 0.45f }, { "s_pluckDecay", 0.5f }, { "s_pluckBody", 0.2f }, { "s_uniVoices", 2 }, { "s_uniDetune", 4 }, { "s_aA", 0.001f }, { "s_aD", 2.5f }, { "s_aS", 0.3f }, { "s_aR", 1 }, { "s_cutoff", 4800 }, { "s_fEnv", 0 }, { "s_level", -16 } }),
        // ---------------- Mallet & music box
        make ("Mallet & Music Box", "Lullaby Music Box", { NO_OSC, { "s_fmLevel", 0.75f }, { "s_fmRatio", 4 }, { "s_fmIndex", 0.2f }, { "s_fmDecay", 0.4f }, { "s_pluckLevel", 0.25f }, { "s_pluckBody", 1 }, { "s_pluckBright", 0.7f }, { "s_aA", 0.001f }, { "s_aD", 3 }, { "s_aS", 0 }, { "s_aR", 3 }, { "s_lfoPitch", 3 }, { "s_lfoRate", 0.4f }, { "s_cutoff", 11000 }, { "s_fEnv", 0 } }),
        make ("Mallet & Music Box", "Rosewood Xylophone", { NO_OSC, { "s_pluckLevel", 0.85f }, { "s_pluckBody", 0.95f }, { "s_pluckBright", 0.6f }, { "s_pluckDecay", 0.15f }, { "s_aA", 0.001f }, { "s_aD", 0.8f }, { "s_aS", 0 }, { "s_aR", 0.6f }, { "s_cutoff", 7000 }, { "s_fEnv", 0 }, { "s_uniVoices", 1 } }),
        make ("Mallet & Music Box", "Soft Vibraphone", { NO_OSC, { "s_fmLevel", 0.7f }, { "s_fmRatio", 4 }, { "s_fmIndex", 0.1f }, { "s_fmDecay", 1.5f }, { "s_osc1Wave", 0 }, { "s_osc1Level", 0.25f }, { "s_lfoAmp", 0.35f }, { "s_lfoRate", 4 }, { "s_aA", 0.002f }, { "s_aD", 4 }, { "s_aS", 0.2f }, { "s_aR", 3 }, { "s_cutoff", 7000 }, { "s_fEnv", 0 }, { "s_uniVoices", 1 } }),
        make ("Mallet & Music Box", "Steel Glockenspiel", { NO_OSC, { "s_fmLevel", 0.8f }, { "s_fmRatio", 5.5f }, { "s_fmIndex", 0.25f }, { "s_fmDecay", 0.8f }, { "s_aA", 0.001f }, { "s_aD", 2.5f }, { "s_aS", 0 }, { "s_aR", 2.5f }, { "s_cutoff", 13000 }, { "s_fEnv", 0 }, { "s_uniVoices", 1 }, { "s_level", -12 } }),
        make ("Mallet & Music Box", "Forest Kalimba Box", { NO_OSC, { "s_pluckLevel", 0.6f }, { "s_pluckBody", 0.9f }, { "s_pluckBright", 0.4f }, { "s_pluckDecay", 0.4f }, { "s_fmLevel", 0.25f }, { "s_fmRatio", 6 }, { "s_fmIndex", 0.12f }, { "s_fmDecay", 0.3f }, { "s_aA", 0.001f }, { "s_aD", 2 }, { "s_aS", 0 }, { "s_aR", 1.5f }, { "s_cutoff", 6000 }, { "s_fEnv", 0 }, { "s_uniVoices", 1 }, { "s_level", -12 } }),
        // ---------------- Flute & lead
        make ("Flute & Lead", "Silver Flute", { { "s_osc1Wave", 0 }, { "s_osc1Level", 0.85f }, { "s_osc2Wave", 0 }, { "s_osc2Level", 0.15f }, { "s_osc2Semi", 12 }, { "s_uniVoices", 1 }, { "s_noise", 0.08f }, { "s_cutoff", 4000 }, { "s_aA", 0.08f }, { "s_aS", 0.9f }, { "s_aR", 0.5f }, { "s_lfoPitch", 7 }, { "s_lfoRate", 5.2f }, { "s_fEnv", 0 } }),
        make ("Flute & Lead", "Glass Lead", { { "s_osc1Wave", 1 }, { "s_osc2Wave", 4 }, { "s_osc2Level", 0.2f }, { "s_osc2Detune", 6 }, { "s_uniVoices", 2 }, { "s_uniDetune", 6 }, { "s_cutoff", 3000 }, { "s_reso", 0.3f }, { "s_fEnv", 0.2f }, { "s_aA", 0.03f }, { "s_aS", 0.8f }, { "s_aR", 0.8f }, { "s_lfoPitch", 6 }, { "s_lfoRate", 5.5f } }),
        make ("Flute & Lead", "Questing Lead", { { "s_osc1Wave", 3 }, { "s_osc2Wave", 2 }, { "s_osc2Detune", 8 }, { "s_osc2Level", 0.35f }, { "s_uniVoices", 3 }, { "s_uniDetune", 9 }, { "s_cutoff", 1500 }, { "s_reso", 0.3f }, { "s_fEnv", 0.4f }, { "s_fA", 0.05f }, { "s_fD", 0.6f }, { "s_fS", 0.5f }, { "s_aA", 0.03f }, { "s_aS", 0.85f }, { "s_aR", 0.7f }, { "s_lfoPitch", 5 }, { "s_lfoRate", 5.5f } }),
        // ---------------- Woodwind & brass
        make ("Woodwind & Brass", "Bassoon Grumble", { { "s_osc1Wave", 4 }, { "s_osc1Level", 0.7f }, { "s_osc2Wave", 2 }, { "s_osc2Level", 0.2f }, { "s_uniVoices", 1 }, { "s_noise", 0.03f }, { "s_cutoff", 900 }, { "s_reso", 0.35f }, { "s_fEnv", 0.2f }, { "s_aA", 0.06f }, { "s_aS", 0.85f }, { "s_aR", 0.5f }, { "s_lfoPitch", 4 }, { "s_lfoRate", 4.8f } }),
        make ("Woodwind & Brass", "Royal Trumpets", { { "s_osc1Wave", 2 }, { "s_osc2Wave", 2 }, { "s_osc2Detune", 7 }, { "s_uniVoices", 3 }, { "s_uniDetune", 7 }, { "s_cutoff", 1100 }, { "s_reso", 0.2f }, { "s_fEnv", 0.55f }, { "s_fA", 0.06f }, { "s_fD", 0.5f }, { "s_fS", 0.6f }, { "s_aA", 0.05f }, { "s_aS", 0.85f }, { "s_aR", 0.6f }, { "s_lfoPitch", 5 }, { "s_lfoRate", 5.5f } }),
        make ("Woodwind & Brass", "Alto Sax Twilight", { { "s_osc1Wave", 2 }, { "s_osc1Level", 0.6f }, { "s_osc2Wave", 4 }, { "s_osc2Level", 0.3f }, { "s_uniVoices", 1 }, { "s_noise", 0.08f }, { "s_cutoff", 1800 }, { "s_reso", 0.4f }, { "s_fEnv", 0.3f }, { "s_fA", 0.05f }, { "s_fD", 0.8f }, { "s_fS", 0.5f }, { "s_aA", 0.05f }, { "s_aS", 0.85f }, { "s_aR", 0.5f }, { "s_lfoPitch", 9 }, { "s_lfoRate", 5 } }),
        make ("Woodwind & Brass", "Recorder Lesson", { { "s_osc1Wave", 1 }, { "s_osc1Level", 0.8f }, { "s_osc2Level", 0 }, { "s_uniVoices", 1 }, { "s_noise", 0.1f }, { "s_cutoff", 3500 }, { "s_aA", 0.04f }, { "s_aS", 0.9f }, { "s_aR", 0.3f }, { "s_lfoPitch", 4 }, { "s_lfoRate", 5 }, { "s_fEnv", 0 } }),
        make ("Woodwind & Brass", "Mellow Flugelhorn", { { "s_osc1Wave", 1 }, { "s_osc2Wave", 2 }, { "s_osc2Level", 0.3f }, { "s_osc2Detune", 4 }, { "s_uniVoices", 2 }, { "s_uniDetune", 4 }, { "s_cutoff", 800 }, { "s_fEnv", 0.35f }, { "s_fA", 0.15f }, { "s_fD", 1 }, { "s_fS", 0.6f }, { "s_aA", 0.12f }, { "s_aS", 0.85f }, { "s_aR", 0.9f }, { "s_lfoPitch", 4 }, { "s_lfoRate", 4.8f } }),
        // ---------------- Strings
        make ("Strings", "Elven Violin", { { "s_osc1Wave", 2 }, { "s_osc2Wave", 2 }, { "s_osc2Detune", 5 }, { "s_osc2Level", 0.25f }, { "s_uniVoices", 1 }, { "s_cutoff", 3200 }, { "s_reso", 0.25f }, { "s_fEnv", 0.1f }, { "s_aA", 0.12f }, { "s_aS", 0.85f }, { "s_aR", 1 }, { "s_lfoPitch", 12 }, { "s_lfoRate", 5.6f }, { "s_level", -9 } }),
        make ("Strings", "Chamber Quartet", { { "s_osc1Wave", 2 }, { "s_osc2Wave", 2 }, { "s_osc2Semi", -12 }, { "s_osc2Level", 0.3f }, { "s_uniVoices", 4 }, { "s_uniDetune", 9 }, { "s_cutoff", 2400 }, { "s_reso", 0.2f }, { "s_aA", 0.3f }, { "s_aS", 0.85f }, { "s_aR", 1.5f }, { "s_lfoPitch", 7 }, { "s_lfoRate", 5.2f }, { "s_level", -9 } }),
        make ("Strings", "Tremolo Strings", { { "s_uniVoices", 5 }, { "s_uniDetune", 12 }, { "s_cutoff", 2600 }, { "s_lfoAmp", 0.55f }, { "s_lfoRate", 8 }, { "s_aA", 0.2f }, { "s_aS", 0.9f }, { "s_aR", 1.5f }, { "s_level", -9 } }),
        make ("Strings", "Epic Film Strings", { { "s_uniVoices", 7 }, { "s_uniDetune", 18 }, { "s_osc2Semi", -12 }, { "s_osc2Level", 0.35f }, { "s_subLevel", 0.15f }, { "s_cutoff", 2000 }, { "s_fEnv", 0.2f }, { "s_fA", 1 }, { "s_aA", 0.8f }, { "s_aS", 0.9f }, { "s_aR", 3 }, { "s_lfoPitch", 5 }, { "s_lfoRate", 5 }, { "s_level", -9 } }),
        make ("Strings", "Harmonics Glass Strings", { { "s_osc1Wave", 1 }, { "s_osc2Wave", 0 }, { "s_osc2Semi", 12 }, { "s_osc2Level", 0.4f }, { "s_uniVoices", 4 }, { "s_uniDetune", 8 }, { "s_cutoff", 5000 }, { "s_aA", 0.5f }, { "s_aS", 0.85f }, { "s_aR", 2.5f }, { "s_lfoPitch", 6 }, { "s_lfoRate", 5 }, { "s_level", -9 } }),
        make ("Strings", "Spiccato Bows", { { "s_uniVoices", 4 }, { "s_uniDetune", 10 }, { "s_cutoff", 2200 }, { "s_fEnv", 0.35f }, { "s_fA", 0.001f }, { "s_fD", 0.2f }, { "s_fS", 0.2f }, { "s_aA", 0.005f }, { "s_aD", 0.35f }, { "s_aS", 0 }, { "s_aR", 0.3f }, { "s_level", -8 } }),
        make ("Strings", "Lonely Viola d'Amore", { { "s_osc1Wave", 2 }, { "s_osc2Wave", 2 }, { "s_osc2Semi", 12 }, { "s_osc2Level", 0.15f }, { "s_osc2Detune", 8 }, { "s_uniVoices", 2 }, { "s_uniDetune", 5 }, { "s_cutoff", 1900 }, { "s_reso", 0.3f }, { "s_aA", 0.2f }, { "s_aS", 0.85f }, { "s_aR", 1.5f }, { "s_lfoPitch", 10 }, { "s_lfoRate", 5 }, { "s_level", -9 } }),
        // ---------------- Bass
        make ("Bass", "Round Upright Bass", { { "s_osc1Wave", 0 }, { "s_osc1Level", 0.4f }, { "s_osc2Level", 0 }, { "s_subLevel", 0.3f }, { "s_pluckLevel", 0.55f }, { "s_pluckBright", 0.2f }, { "s_pluckDecay", 0.6f }, { "s_pluckBody", 0.4f }, { "s_uniVoices", 1 }, { "s_cutoff", 800 }, { "s_fEnv", 0 }, { "s_aA", 0.003f }, { "s_aD", 1.5f }, { "s_aS", 0 }, { "s_aR", 0.5f }, { "s_level", -9 } }),
        make ("Bass", "Synth Bass Glow", { { "s_osc1Wave", 2 }, { "s_osc2Wave", 3 }, { "s_osc2Detune", -6 }, { "s_osc2Level", 0.4f }, { "s_subLevel", 0.4f }, { "s_uniVoices", 1 }, { "s_cutoff", 500 }, { "s_reso", 0.35f }, { "s_fEnv", 0.4f }, { "s_fA", 0.005f }, { "s_fD", 0.4f }, { "s_fS", 0.3f }, { "s_aA", 0.005f }, { "s_aS", 0.85f }, { "s_aR", 0.4f }, { "s_lfoPitch", 0 }, { "s_level", -9 } }),
        make ("Bass", "Moog-ish Warmth", { { "s_osc1Wave", 2 }, { "s_osc2Wave", 2 }, { "s_osc2Semi", -12 }, { "s_osc2Level", 0.5f }, { "s_uniVoices", 1 }, { "s_cutoff", 350 }, { "s_reso", 0.4f }, { "s_fEnv", 0.3f }, { "s_fA", 0.01f }, { "s_fD", 0.5f }, { "s_fS", 0.4f }, { "s_aA", 0.01f }, { "s_aS", 0.9f }, { "s_aR", 0.3f }, { "s_lfoPitch", 0 }, { "s_level", -9 } }),
        make ("Bass", "Bowed Contrabass Section", { { "s_osc1Wave", 2 }, { "s_osc2Wave", 2 }, { "s_osc2Semi", -12 }, { "s_osc2Level", 0.3f }, { "s_subLevel", 0.25f }, { "s_uniVoices", 5 }, { "s_uniDetune", 10 }, { "s_cutoff", 600 }, { "s_aA", 0.3f }, { "s_aS", 0.9f }, { "s_aR", 1.5f }, { "s_lfoPitch", 5 }, { "s_lfoRate", 4.8f }, { "s_level", -9 } }),
        make ("Bass", "Lute Bass", { NO_OSC, { "s_pluckLevel", 0.85f }, { "s_pluckBright", 0.35f }, { "s_pluckDecay", 0.6f }, { "s_pluckBody", 0.2f }, { "s_subLevel", 0.2f }, { "s_uniVoices", 1 }, { "s_aA", 0.001f }, { "s_aD", 3 }, { "s_aS", 0.3f }, { "s_aR", 1.2f }, { "s_cutoff", 2000 }, { "s_fEnv", 0 }, { "s_level", -10 } }),
        make ("Bass", "Sub Sine", { { "s_osc1Wave", 0 }, { "s_osc1Level", 0.8f }, { "s_osc2Level", 0 }, { "s_subLevel", 0.3f }, { "s_uniVoices", 1 }, { "s_cutoff", 300 }, { "s_fEnv", 0 }, { "s_aA", 0.01f }, { "s_aS", 0.95f }, { "s_aR", 0.4f }, { "s_lfoPitch", 0 }, { "s_level", -8 } }),
        make ("Bass", "Bassoon Bass", { { "s_osc1Wave", 4 }, { "s_osc1Level", 0.65f }, { "s_osc2Wave", 2 }, { "s_osc2Level", 0.2f }, { "s_osc2Semi", -12 }, { "s_uniVoices", 1 }, { "s_cutoff", 600 }, { "s_reso", 0.3f }, { "s_fEnv", 0.2f }, { "s_aA", 0.05f }, { "s_aS", 0.85f }, { "s_aR", 0.4f }, { "s_lfoPitch", 3 }, { "s_lfoRate", 4.8f }, { "s_level", -9 } }),
        make ("Bass", "Timpani Roots", { NO_OSC, { "s_fmLevel", 0.8f }, { "s_fmRatio", 1.5f }, { "s_fmIndex", 0.4f }, { "s_fmDecay", 0.4f }, { "s_subLevel", 0.4f }, { "s_noise", 0.05f }, { "s_uniVoices", 1 }, { "s_cutoff", 900 }, { "s_fEnv", 0 }, { "s_aA", 0.002f }, { "s_aD", 1.5f }, { "s_aS", 0 }, { "s_aR", 1.2f }, { "s_level", -10 } }),
        // ---------------- Drone & bass
        make ("Drone & Bass", "Ancient Organ Drone", { { "s_osc1Wave", 3 }, { "s_osc2Wave", 0 }, { "s_osc2Semi", 12 }, { "s_osc2Level", 0.35f }, { "s_subLevel", 0.4f }, { "s_uniVoices", 2 }, { "s_uniDetune", 5 }, { "s_cutoff", 700 }, { "s_aA", 1.5f }, { "s_aR", 4 }, { "s_lfoAmp", 0.1f }, { "s_lfoRate", 0.15f } }),
        make ("Drone & Bass", "Throat Song Drone", { { "s_osc1Wave", 2 }, { "s_osc1Level", 0.3f }, { "s_osc2Level", 0 }, { "s_subLevel", 0.5f }, { "s_choirLevel", 0.6f }, { "s_choirVowel", 0.1f }, { "s_choirBreath", 0.2f }, { "s_uniVoices", 2 }, { "s_cutoff", 900 }, { "s_aA", 2 }, { "s_aR", 5 }, { "s_lfoFilter", 0.3f }, { "s_lfoRate", 0.1f } }),
        make ("Drone & Bass", "Abyssal Rumble", { { "s_osc1Wave", 2 }, { "s_osc2Wave", 2 }, { "s_osc2Semi", -12 }, { "s_osc2Detune", 13 }, { "s_subLevel", 0.6f }, { "s_noise", 0.1f }, { "s_uniVoices", 3 }, { "s_cutoff", 250 }, { "s_reso", 0.55f }, { "s_lfoFilter", 0.5f }, { "s_lfoRate", 0.06f }, { "s_aA", 3 }, { "s_aR", 7 } }),
        // ---------------- World
        make ("World", "Koto Garden", { NO_OSC, { "s_pluckLevel", 0.85f }, { "s_pluckBright", 0.7f }, { "s_pluckDecay", 0.55f }, { "s_lfoPitch", 14 }, { "s_lfoRate", 4.5f }, { "s_aA", 0.001f }, { "s_aD", 3 }, { "s_aS", 0.3f }, { "s_aR", 1.5f }, { "s_cutoff", 8000 }, { "s_fEnv", 0 }, { "s_uniVoices", 1 }, { "s_level", -10 } }),
        make ("World", "Duduk Lament", { { "s_osc1Wave", 2 }, { "s_osc1Level", 0.55f }, { "s_osc2Wave", 0 }, { "s_osc2Level", 0.3f }, { "s_uniVoices", 1 }, { "s_noise", 0.1f }, { "s_cutoff", 1300 }, { "s_reso", 0.45f }, { "s_aA", 0.12f }, { "s_aS", 0.85f }, { "s_aR", 0.8f }, { "s_lfoPitch", 10 }, { "s_lfoRate", 4.5f }, { "s_level", -8 } }),
        make ("World", "Shakuhachi Wind", { { "s_osc1Wave", 0 }, { "s_osc1Level", 0.7f }, { "s_osc2Level", 0 }, { "s_uniVoices", 1 }, { "s_noise", 0.4f }, { "s_cutoff", 2200 }, { "s_keyTrack", 1 }, { "s_aA", 0.15f }, { "s_aS", 0.8f }, { "s_aR", 0.9f }, { "s_lfoPitch", 16 }, { "s_lfoRate", 4 }, { "s_fEnv", 0 } }),
        make ("World", "Santoor Rain", { NO_OSC, { "s_pluckLevel", 0.75f }, { "s_pluckBright", 0.85f }, { "s_pluckDecay", 0.6f }, { "s_pluckBody", 0.4f }, { "s_uniVoices", 2 }, { "s_uniDetune", 6 }, { "s_aA", 0.001f }, { "s_aD", 3 }, { "s_aS", 0.2f }, { "s_aR", 2 }, { "s_cutoff", 11000 }, { "s_fEnv", 0 }, { "s_level", -11 } }),
    });
    return p;
}

juce::File userFolder() { return ClipIO::userSubDir ("Synth Presets"); }

juce::ValueTree toValueTree (const SynthPreset& p)
{
    juce::ValueTree v ("SYNTHPRESET");
    v.setProperty ("name", p.name, nullptr);
    v.setProperty ("category", p.category, nullptr);
    for (auto& kv : p.values) v.setProperty (kv.first, kv.second, nullptr);
    return v;
}

SynthPreset fromValueTree (const juce::ValueTree& v)
{
    SynthPreset p;
    p.factory = false;
    p.name = v.getProperty ("name", "User").toString();
    p.category = v.getProperty ("category", "User").toString();
    p.values = collectValues (defaultsOf (SynthParams::descriptors()), SynthParams::descriptors());
    for (auto& d : SynthParams::descriptors())
        if (v.hasProperty (d.id)) p.values[d.id] = (float) (double) v.getProperty (d.id);
    return p;
}

bool saveUser (const SynthPreset& p)
{
    auto xml = toValueTree (p).createXml();
    return xml != nullptr && xml->writeTo (userFolder().getChildFile (ClipIO::safeFileName (p.name) + ".arsynth"));
}

std::vector<SynthPreset> all()
{
    auto v = factory();
    for (auto& f : userFolder().findChildFiles (juce::File::findFiles, false, "*.arsynth"))
        if (auto xml = juce::XmlDocument::parse (f))
        {
            auto p = fromValueTree (juce::ValueTree::fromXml (*xml));
            p.category = "User";
            v.push_back (p);
        }
    return v;
}

SynthPreset randomIntelligent (juce::Random& r, const juce::String& category)
{
    const auto& f = factory();
    std::vector<const SynthPreset*> pool;
    for (auto& p : f) if (category.isEmpty() || p.category == category) pool.push_back (&p);
    if (pool.empty()) for (auto& p : f) pool.push_back (&p);
    SynthPreset out = *pool[(size_t) r.nextInt ((int) pool.size())];

    // Optionally blend in a second archetype's layer for hybrid colour.
    const SynthPreset& other = f[(size_t) r.nextInt ((int) f.size())];

    auto jitter = [&] (const char* id, float amt)
    {
        for (auto& d : SynthParams::descriptors())
            if (d.id == id)
            {
                auto& v = out.values[d.id];
                const float span = d.maxV - d.minV;
                if (d.centre > 0) v = d.clamp (v * std::pow (2.0f, (r.nextFloat() * 2.0f - 1.0f) * amt * 2.0f));
                else v = d.clamp (v + (r.nextFloat() * 2.0f - 1.0f) * span * amt);
            }
    };
    for (auto id : { "s_osc2Detune", "s_uniDetune", "s_uniSpread", "s_fmIndex", "s_reso", "s_choirVowel", "s_pluckBright", "s_lfoFilter", "s_fEnv" })
        jitter (id, 0.15f);
    for (auto id : { "s_cutoff", "s_aA", "s_aR", "s_fmDecay", "s_lfoRate", "s_fD" })
        jitter (id, 0.25f);

    if (r.nextFloat() < 0.5f)
    {
        static const char* layers[] = { "s_fmLevel", "s_pluckLevel", "s_choirLevel" };
        const char* lay = layers[r.nextInt (3)];
        if (out.values[lay] < 0.05f && other.values.at (lay) > 0.05f)
        {
            out.values[lay] = other.values.at (lay) * (0.2f + r.nextFloat() * 0.3f);
            if (juce::String (lay) == "s_fmLevel") { out.values["s_fmRatio"] = other.values.at ("s_fmRatio"); out.values["s_fmDecay"] = other.values.at ("s_fmDecay"); }
        }
    }
    if (r.nextFloat() < 0.35f) out.values["s_osc2Semi"] = (float) (std::array<int, 5> { 0, 7, 12, -12, 19 })[(size_t) r.nextInt (5)];

    static const juce::StringArray prefix { "Mystic", "Lost", "Ember", "Frost", "Moon", "Sun", "Rune", "Fey", "Shadow", "Dawn", "Storm", "Willow" };
    out.name = prefix[r.nextInt (prefix.size())] + " " + out.name.fromFirstOccurrenceOf (" ", false, false);
    if (out.name.trim().isEmpty()) out.name = "Random " + out.category;
    out.factory = false;
    return out;
}
} // namespace arp::SynthPresets
