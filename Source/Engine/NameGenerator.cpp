#include "NameGenerator.h"

namespace arp::NameGenerator
{
namespace
{
    const juce::StringArray brightAdj { "Moonlit", "Silver", "Dawnlit", "Starlit", "Gilded", "Radiant", "Crystal",
        "Sunveil", "Opaline", "Whispering", "Azure", "Feywild", "Blooming", "Celestial", "Gleaming", "Lucent",
        "Shimmering", "Pearl", "Morning", "Halcyon" };
    const juce::StringArray darkAdj { "Ashen", "Shadowed", "Hollow", "Forsaken", "Obsidian", "Grim", "Cinder",
        "Withered", "Drowned", "Sunken", "Ravenwing", "Bleak", "Cursed", "Bloodmoon", "Frozen", "Ruined",
        "Nightbound", "Duskforged", "Sorrowful", "Iron" };
    const juce::StringArray mysticAdj { "Arcane", "Veiled", "Eldritch", "Runic", "Dreaming", "Twilight", "Misty",
        "Wandering", "Forgotten", "Ancient", "Hidden", "Elder", "Spectral", "Fabled", "Lost", "Distant",
        "Enchanted", "Hallowed", "Quiet", "Wayfarer's" };

    const juce::StringArray brightPlace { "Elderglade", "Starfall", "Lumenvale", "Sylvan Spire", "Aerie", "Willowmere",
        "Glimmerbrook", "Highmeadow", "Faewood", "Sunhollow", "Skyharbor", "Crystal Falls", "Moonwell", "Brightwater" };
    const juce::StringArray darkPlace { "Throne", "Barrow", "Catacombs", "Blackmire", "Grimhold", "Ashfall",
        "Wraithmoor", "Deepkeep", "Ruins", "Cinderpeak", "Frostfang Pass", "Gravewood", "Sunken Abbey", "Dread Citadel" };
    const juce::StringArray mysticPlace { "Mistvale", "Rune Circle", "Old Library", "Oracle's Grotto", "Silent Lake",
        "Wyrm Shrine", "Tower of Stars", "Hollow Hills", "Feyrealm", "Lantern Road", "Sanctum", "Driftwood Shore",
        "Mossy Crossing", "Wanderer's Inn" };

    const juce::StringArray arpNoun { "Cascade", "Spiral", "Shimmer", "Weave", "Spindrift", "Ripple", "Glissade",
        "Lattice", "Fountain", "Sparks", "Wheel", "Current", "Stair", "Lights", "Drizzle", "Chime", "Loom", "Orbit" };
    const juce::StringArray motifCalm { "Lullaby", "Hymn", "Reverie", "Prayer", "Ballad", "Nocturne", "Pastorale",
        "Elegy", "Daydream", "Serenade", "Song", "Memory", "Vigil" };
    const juce::StringArray motifDark { "Lament", "Procession", "Requiem", "Omen", "Dirge", "March", "Rite",
        "Oath", "Elegy", "Warning", "Chant", "Prophecy" };
    const juce::StringArray motifFast { "Call", "Flight", "Chase", "Quest", "Gallop", "Overture", "Fanfare",
        "Escape", "Dance", "Reel", "Pursuit", "Voyage" };

    const juce::StringArray grooveNoun { "Stomp", "Strut", "Shuffle", "Bounce", "Swagger", "Stride", "Jig", "Drive",
        "Shimmy", "Prance", "Groove", "Sway" };

    const juce::String& pick (const juce::StringArray& a, juce::Random& r) { return a.getReference (r.nextInt (a.size())); }
}

juce::String generate (const Clip& clip, juce::Random& rng)
{
    const float b = clip.scale().brightness + (rng.nextFloat() - 0.5f) * 0.5f;
    const bool fast = clip.bpm >= 115.0 || (clip.mode == GenMode::Arp && clip.notes.size() > (size_t) (clip.lengthBeats * 3));

    const auto& adj   = b > 0.3f ? brightAdj   : (b < -0.3f ? darkAdj   : mysticAdj);
    const auto& place = b > 0.3f ? brightPlace : (b < -0.3f ? darkPlace : mysticPlace);

    juce::String noun;
    if (clip.mode == GenMode::Arp)          noun = pick (arpNoun, rng);
    else if (clip.mode == GenMode::Groove)  noun = pick (grooveNoun, rng);
    else if (fast)                          noun = pick (motifFast, rng);
    else                                    noun = pick (b < -0.2f ? motifDark : motifCalm, rng);

    switch (rng.nextInt (4))
    {
        case 0:  return pick (adj, rng) + " " + pick (place, rng) + " " + noun;
        case 1:  return noun + " of the " + pick (adj, rng) + " " + pick (place, rng);
        case 2:  return pick (adj, rng) + " " + noun;
        default: return pick (place, rng) + " " + noun;
    }
}
} // namespace arp::NameGenerator
