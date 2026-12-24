#include "DungeonPresets.h"
#include <map>

namespace arp::dungeon
{
namespace
{
const std::map<juce::String, juce::String>& aliases()
{
    static const std::map<juce::String, juce::String> m {
        { "w1", "s_osc1Wave" }, { "l1", "s_osc1Level" }, { "w2", "s_osc2Wave" }, { "l2", "s_osc2Level" },
        { "semi", "s_osc2Semi" }, { "det", "s_osc2Detune" }, { "sub", "s_subLevel" }, { "nz", "s_noise" },
        { "uni", "s_uniVoices" }, { "ud", "s_uniDetune" }, { "us", "s_uniSpread" },
        { "fm", "s_fmLevel" }, { "fr", "s_fmRatio" }, { "fi", "s_fmIndex" }, { "fd", "s_fmDecay" }, { "fb", "s_fmFeedback" },
        { "pk", "s_pluckLevel" }, { "pb", "s_pluckBright" }, { "pd", "s_pluckDecay" }, { "body", "s_pluckBody" },
        { "ch", "s_choirLevel" }, { "vow", "s_choirVowel" }, { "br", "s_choirBreath" },
        { "cut", "s_cutoff" }, { "res", "s_reso" }, { "fe", "s_fEnv" }, { "kt", "s_keyTrack" },
        { "fA", "s_fA" }, { "fD", "s_fD" }, { "fS", "s_fS" }, { "fR", "s_fR" },
        { "aA", "s_aA" }, { "aD", "s_aD" }, { "aS", "s_aS" }, { "aR", "s_aR" },
        { "lr", "s_lfoRate" }, { "lp", "s_lfoPitch" }, { "lf", "s_lfoFilter" }, { "la", "s_lfoAmp" },
        { "vel", "s_velSens" }, { "lvl", "s_level" } };
    return m;
}

// Wave numbers: 0 sine, 1 triangle, 2 saw, 3 square, 4 pulse.
// Shorthands for whole layers, so a preset line reads like its sound.
const char* const PURE   = "l1=0 l2=0 uni=1 ";               // start from silence (no oscillators)
const char* const PLUCK  = "l1=0 l2=0 uni=1 aA=.001 aS=0 fe=0 ";
const char* const SWELL  = "aA=1.6 aD=2 aS=.85 aR=5 ";

struct Def { const char* cat; const char* name; juce::String spec; };

std::vector<Def> defs()
{
    const juce::String P (PURE), K (PLUCK), S (SWELL);
    return {
        // ---------------------------------------------------------------- pads
        { "Dungeon Pads", "Catacomb Haze", S + "w1=2 w2=2 det=9 uni=4 ud=14 cut=900 res=.3 fe=.2 lf=.2 lr=.08" },
        { "Dungeon Pads", "Torchlight Warmth", S + "w1=2 w2=1 det=6 uni=3 cut=1400 res=.15 fe=.15 lp=3" },
        { "Dungeon Pads", "Moss and Stone", S + "w1=1 w2=3 semi=12 l2=.25 uni=3 cut=1100 fe=.1 lf=.15 lr=.12" },
        { "Dungeon Pads", "Halo of the Lich", S + "w1=2 w2=2 semi=7 l2=.3 uni=5 ud=18 cut=2200 ch=.25 vow=.1 lf=.2 lr=.05" },
        { "Dungeon Pads", "Silver Undercroft", S + "w1=3 w2=2 det=11 uni=4 cut=1800 res=.25 fe=.3 fA=3 fD=4 fS=.5" },
        { "Dungeon Pads", "Fantasia Glow", S + "w1=2 l1=.5 w2=0 semi=12 l2=.4 fm=.35 fr=3 fi=.25 fd=5 uni=3 cut=2600 fe=.1" },
        { "Dungeon Pads", "Sweeping Vault", "aA=2 aR=6 w1=2 w2=2 det=10 uni=4 cut=380 res=.6 fe=.75 fA=4 fD=4 fS=.45" },
        { "Dungeon Pads", "Velvet Abyss", S + "w1=1 w2=1 det=5 sub=.3 uni=3 cut=700 fe=.1 lf=.25 lr=.06" },
        { "Dungeon Pads", "Runestone Pad", S + "w1=4 w2=3 det=7 uni=3 cut=1300 res=.35 lf=.4 lr=.15" },
        { "Dungeon Pads", "Frozen Throne Pad", S + "w1=2 w2=0 semi=19 l2=.25 uni=5 ud=20 cut=3200 ch=.15 vow=.6 lf=.1" },
        { "Dungeon Pads", "Amber Chamber", S + "w1=2 w2=3 semi=-12 l2=.3 uni=3 cut=1000 res=.2 fe=.25 fA=1.5" },
        { "Dungeon Pads", "Dreaming Golem", "aA=3 aD=3 aS=.9 aR=6 w1=1 w2=2 semi=7 l2=.3 uni=4 cut=900 lf=.35 lr=.04" },
        { "Dungeon Pads", "Starlit Grotto", S + "w1=0 l1=.5 w2=2 semi=12 l2=.3 fm=.3 fr=2 fi=.2 fd=8 uni=4 cut=3000 fe=0 lp=5 lr=.3" },
        { "Dungeon Pads", "Sorcerer's Bloom", "aA=2.5 aR=5 w1=2 w2=2 det=12 uni=5 cut=500 res=.5 fe=.6 fA=5 fD=5 fS=.6 lf=.15" },
        { "Dungeon Pads", "Soft Cavern Strings", S + "w1=2 w2=2 det=8 semi=12 l2=.2 uni=6 ud=16 cut=2400 fe=.05 lp=6 lr=5" },
        { "Dungeon Pads", "Old World Organ Pad", "aA=.4 aS=1 aR=3 w1=1 w2=0 semi=12 l2=.5 sub=.2 uni=2 ud=6 cut=2500 fe=0 la=.1 lr=5.5" },
        { "Dungeon Pads", "Labyrinth Mist", S + "w1=3 w2=4 det=6 nz=.05 uni=3 cut=850 res=.4 lf=.5 lr=.07" },
        { "Dungeon Pads", "Glass Lantern Pad", S + "w1=0 l1=.6 w2=1 semi=12 l2=.3 fm=.25 fr=4 fi=.2 fd=6 uni=3 cut=4000 fe=0" },
        // ---------------------------------------------------------------- washes
        { "Washes & Echoes", "Echoing Drops", K + "fm=.8 fr=3.5 fi=.45 fd=1.5 aD=3 aR=3 cut=9000 lvl=-12" },
        { "Washes & Echoes", "Watery Bell Wash", K + "fm=.6 fr=2.01 fi=.35 fd=3 pk=.3 pb=.6 pd=.6 aD=5 aR=4 cut=8000" },
        { "Washes & Echoes", "Distant Crystal", "l1=.3 w1=0 l2=0 uni=2 fm=.7 fr=5 fi=.3 fd=2 aA=.01 aD=4 aS=.15 aR=4 cut=9000 fe=0 lvl=-10" },
        { "Washes & Echoes", "Rain on Runes", K + "pk=.7 pb=.75 pd=.45 body=.4 fm=.3 fr=4 fi=.3 fd=.6 aD=3 aR=2.5 cut=8000" },
        { "Washes & Echoes", "Soft Mallet Wash", K + "pk=.8 pb=.35 pd=.5 body=.6 aD=3 aR=2.5 cut=4500" },
        { "Washes & Echoes", "Ghostly Keys", "w1=1 l1=.5 l2=0 uni=2 ud=8 fm=.4 fr=1 fi=.3 fd=1 aA=.005 aD=2.5 aS=.3 aR=3 cut=2500 fe=.3 fD=1 fS=.2 la=.12 lr=4" },
        { "Washes & Echoes", "Moonlit Electric Piano", K + "pk=.7 pb=.5 pd=.4 fm=.45 fr=1 fi=.35 fd=.6 aD=3 aS=.25 aR=1.5 la=.15 lr=4.5 cut=6000" },
        { "Washes & Echoes", "Shimmer Wash", "w1=0 l1=.4 w2=0 semi=12 l2=.35 uni=4 ud=10 aA=.2 aD=2 aS=.6 aR=5 cut=6000 fe=0 lp=4 lr=4" },
        { "Washes & Echoes", "Hollow Glass Wash", "w1=3 l1=.4 w2=0 semi=24 l2=.2 uni=2 fm=.3 fr=3 fi=.25 fd=3 aA=.05 aD=3 aS=.3 aR=4 cut=3000 fe=.2" },
        { "Washes & Echoes", "Underwater Chimes", K + "fm=.75 fr=1.41 fi=.4 fd=2 aD=4 aR=4 cut=2500 lf=.4 lr=.3 lvl=-11" },
        { "Washes & Echoes", "Fading Lute Wash", K + "pk=.85 pb=.4 pd=.55 body=.25 aD=4 aR=3 cut=5000" },
        { "Washes & Echoes", "Vapor Bells", "w1=0 l1=.25 l2=0 uni=3 ud=8 fm=.6 fr=3 fi=.3 fd=4 aA=.3 aD=3 aS=.4 aR=5 cut=7000 fe=0 lvl=-9" },
        // ---------------------------------------------------------------- arps
        { "Cascade Arps", "Celesta of Stars", K + "fm=.8 fr=4 fi=.35 fd=.8 aD=2 aR=1.5 cut=10000 lvl=-12" },
        { "Cascade Arps", "Fairy Harp", K + "pk=.85 pb=.7 pd=.5 body=.15 aD=3 aR=2 cut=8000" },
        { "Cascade Arps", "Music Box of Secrets", K + "fm=.85 fr=5.4 fi=.3 fd=.5 pk=.2 pb=.9 pd=.3 aD=1.6 aR=1.2 cut=11000 lvl=-12" },
        { "Cascade Arps", "Glockenspiel Spark", K + "fm=.8 fr=3.5 fi=.4 fd=.35 aD=1.4 aR=1 cut=12000 lvl=-13" },
        { "Cascade Arps", "Crystal Cascade", K + "fm=.6 fr=7 fi=.3 fd=.4 pk=.4 pb=.85 pd=.35 aD=1.8 aR=1.5 cut=10000 lvl=-11" },
        { "Cascade Arps", "Elven Lyre", K + "pk=.85 pb=.55 pd=.6 body=.3 aD=3.5 aR=2 cut=6500" },
        { "Cascade Arps", "Glass Harp Arp", "w1=0 l1=.5 w2=0 semi=12 l2=.25 uni=1 fm=.4 fr=2 fi=.2 fd=1 aA=.01 aD=1.5 aS=.2 aR=1.5 cut=8000 fe=0" },
        { "Cascade Arps", "Retro Arp Blip", "w1=3 l2=0 uni=1 cut=1400 res=.4 fe=.6 fA=.001 fD=.2 fS=.1 aA=.002 aD=.4 aS=0 aR=.4" },
        { "Cascade Arps", "Square Sparkle", "w1=3 w2=3 semi=12 l2=.3 uni=1 cut=3500 fe=.3 fD=.3 fS=.2 aA=.002 aD=.6 aS=0 aR=.6" },
        { "Cascade Arps", "Marimba Cascade", K + "fm=.8 fr=4 fi=.4 fd=.08 pk=.3 pb=.3 pd=.2 body=.6 aD=.9 aR=.6 cut=8000 lvl=-11" },
        { "Cascade Arps", "Kalimba Runes", K + "fm=.7 fr=6 fi=.35 fd=.12 pk=.5 pb=.5 pd=.3 aD=1.4 aR=1 cut=7000 lvl=-10" },
        { "Cascade Arps", "Harpsichord of Bones", K + "pk=.85 pb=.9 pd=.35 body=.1 w2=2 aD=2 aR=.8 cut=7000" },
        { "Cascade Arps", "Tinkling Treasure", K + "fm=.75 fr=8 fi=.25 fd=.3 aD=1 aR=1.2 cut=12000 lvl=-13" },
        { "Cascade Arps", "Silver Dulcimer", K + "pk=.85 pb=.8 pd=.55 body=.35 aD=3 aR=2 cut=9000" },
        // ---------------------------------------------------------------- choirs
        { "Choirs & Spirits", "Spirit Choir Aah", P + S + "l1=.15 ch=.85 vow=.05 br=.1 uni=3 cut=4000 fe=0 lp=4 lr=4.5" },
        { "Choirs & Spirits", "Monks Below", P + "ch=.85 vow=.85 br=.05 sub=.2 uni=3 aA=1.2 aS=.9 aR=4 cut=2500 fe=0 lp=3 lr=4" },
        { "Choirs & Spirits", "Banshee Ooh", P + S + "ch=.8 vow=.95 br=.25 uni=2 cut=4000 fe=0 lp=12 lr=5.5" },
        { "Choirs & Spirits", "Siren Pool", P + S + "l1=.2 w1=0 ch=.75 vow=.45 br=.15 uni=3 cut=5000 fe=0 lp=7 lr=5" },
        { "Choirs & Spirits", "Ancestral Voices", P + S + "l1=.25 w1=2 ch=.7 vow=.25 br=.1 uni=4 ud=12 cut=2500 fe=.05" },
        { "Choirs & Spirits", "Whispering Shades", P + S + "ch=.5 vow=.6 br=.7 nz=.06 uni=3 cut=3500 fe=0 lf=.3 lr=.2" },
        { "Choirs & Spirits", "Glass Choir", P + S + "l1=.25 w1=0 ch=.7 vow=.1 fm=.25 fr=3 fi=.2 fd=6 uni=3 cut=6000 fe=0" },
        { "Choirs & Spirits", "Cathedral of Night", P + "ch=.85 vow=.15 br=.08 uni=5 ud=10 aA=2.5 aS=.9 aR=6 cut=3500 fe=0" },
        { "Choirs & Spirits", "Ethereal Soprano", P + "l1=.15 w1=0 ch=.8 vow=.5 br=.1 uni=1 aA=.4 aS=.9 aR=3 cut=6000 fe=0 lp=10 lr=5.5" },
        { "Choirs & Spirits", "Wraith Pad", P + S + "l1=.3 w1=2 ch=.5 vow=.7 br=.3 uni=4 cut=1200 res=.4 lf=.4 lr=.09" },
        // ---------------------------------------------------------------- drones and bass
        { "Drones & Bass", "Deep Crypt Bass", "w1=1 l2=0 sub=.6 uni=1 cut=500 fe=0 aA=.4 aS=1 aR=2 lp=0 lvl=-4" },
        { "Drones & Bass", "Rumbling Foundation", "w1=2 w2=3 semi=-12 l2=.4 sub=.5 uni=2 cut=280 res=.3 fe=.1 aA=1 aS=1 aR=3 lf=.2 lr=.08" },
        { "Drones & Bass", "Dragon Sleeping", "w1=2 w2=2 det=14 sub=.4 uni=3 cut=220 res=.5 aA=2 aS=1 aR=4 lf=.45 lr=.05" },
        { "Drones & Bass", "Soft Pillar Bass", "w1=0 l1=.8 l2=0 sub=.4 uni=1 cut=800 fe=0 aA=.08 aS=.9 aR=1.5 lp=0" },
        { "Drones & Bass", "Cavern Organ Bass", "w1=1 w2=0 semi=12 l2=.3 sub=.5 uni=1 cut=1000 fe=0 aA=.1 aS=1 aR=1.5 lp=0" },
        { "Drones & Bass", "Abyssal Drone", "w1=3 w2=2 semi=7 l2=.35 sub=.3 nz=.04 uni=3 cut=450 res=.55 aA=3 aS=1 aR=5 lf=.5 lr=.04" },
        { "Drones & Bass", "Fretless Shadows", "w1=1 l2=0 sub=.2 uni=1 cut=900 fe=.35 fD=.5 fS=.3 aA=.03 aD=1 aS=.7 aR=.8 lp=4 lr=4.5" },
        { "Drones & Bass", "Gong Drone", "w1=0 l1=.4 l2=0 uni=2 fm=.6 fr=1.41 fi=.45 fd=7 fb=.2 aA=1.5 aS=.9 aR=6 cut=1500 fe=0" },
        { "Drones & Bass", "Iron Gate Bass", "w1=2 l2=0 sub=.4 uni=1 cut=300 res=.4 fe=.5 fA=.01 fD=.6 fS=.2 aA=.01 aS=.9 aR=.8 lp=0" },
        { "Drones & Bass", "Tomb Pedal", "w1=1 w2=1 semi=-12 l2=.5 uni=1 cut=600 fe=0 aA=.6 aS=1 aR=3 la=.1 lr=.2 lp=0" },
        // ---------------------------------------------------------------- magic
        { "Magic & Sparkle", "Spellcast Shimmer", "w1=0 l1=.3 w2=0 semi=24 l2=.2 fm=.5 fr=7 fi=.3 fd=3 uni=4 ud=15 aA=.5 aS=.6 aR=5 cut=9000 fe=0 lp=8 lr=6" },
        { "Magic & Sparkle", "Portal Hum", "w1=2 w2=2 semi=7 det=3 uni=5 ud=25 cut=600 res=.7 lf=.8 lr=.25 aA=1.5 aS=1 aR=4" },
        { "Magic & Sparkle", "Wand Sparkles", K + "fm=.7 fr=11 fi=.25 fd=.5 pk=.3 pb=1 pd=.25 aD=1 aR=1.5 cut=14000 lvl=-14" },
        { "Magic & Sparkle", "Enchanted Mirror", "w1=0 l1=.4 l2=0 uni=3 fm=.6 fr=2.76 fi=.35 fd=5 aA=.8 aS=.7 aR=5 cut=8000 fe=0 la=.25 lr=3" },
        { "Magic & Sparkle", "Fairy Dust", K + "fm=.7 fr=9 fi=.3 fd=.25 aD=.8 aR=1 cut=14000 lp=6 lr=7 lvl=-14" },
        { "Magic & Sparkle", "Arcane Bells", K + "fm=.85 fr=3.01 fi=.5 fd=2.5 aD=5 aR=4 cut=10000 lvl=-14" },
        { "Magic & Sparkle", "Rising Magic", "w1=2 w2=2 det=12 uni=4 cut=200 res=.7 fe=.9 fA=6 fD=4 fS=.6 aA=3 aS=.9 aR=5" },
        { "Magic & Sparkle", "Healing Light", S + "w1=0 l1=.5 w2=1 semi=12 l2=.3 ch=.3 vow=.1 uni=4 cut=5000 fe=0 lp=4 lr=3" },
        { "Magic & Sparkle", "Teleport Swirl", "w1=4 w2=3 semi=12 l2=.4 uni=3 cut=1200 res=.6 lf=.9 lr=1.5 aA=.5 aS=.8 aR=3" },
        { "Magic & Sparkle", "Moonstone", K + "fm=.6 fr=1.5 fi=.4 fd=3 pk=.4 pb=.7 pd=.7 aD=5 aR=4 cut=8000" },
        // ---------------------------------------------------------------- retro 90s
        { "Retro 90s Synth", "16-bit Warm Pad", S + "w1=2 w2=3 det=6 uni=2 cut=1600 fe=.1 lp=4 lr=5" },
        { "Retro 90s Synth", "FM Crystal Keys", K + "l1=.2 w1=0 fm=.75 fr=3 fi=.45 fd=.6 aD=2 aS=.15 aR=1 cut=9000 lvl=-10" },
        { "Retro 90s Synth", "Sound Card Strings", "w1=2 w2=2 det=10 uni=3 aA=.3 aS=.9 aR=1.2 cut=2800 fe=.1 lp=5 lr=5.5" },
        { "Retro 90s Synth", "Chip Bell", "w1=3 l1=.4 l2=0 uni=1 fm=.6 fr=4 fi=.4 fd=.4 aA=.001 aD=1 aS=0 aR=.8 cut=6000 fe=0" },
        { "Retro 90s Synth", "OPL Organ", "w1=0 w2=0 semi=12 l2=.5 uni=1 fm=.3 fr=2 fi=.3 fd=8 aA=.02 aS=1 aR=.5 cut=6000 fe=0" },
        { "Retro 90s Synth", "Wavetable Choir 90", P + S + "l1=.3 w1=1 ch=.7 vow=.2 br=.05 uni=2 cut=3000 fe=0 lp=4 lr=5" },
        { "Retro 90s Synth", "Polysynth Brass 90", "w1=2 w2=2 det=8 uni=2 cut=800 fe=.7 fA=.08 fD=.6 fS=.5 aA=.05 aS=.85 aR=.4" },
        { "Retro 90s Synth", "Pan Flute 90", "w1=1 l2=0 nz=.06 uni=1 cut=2200 fe=.2 aA=.08 aS=.85 aR=.5 lp=6 lr=5" },
        { "Retro 90s Synth", "Sampled Harp 90", K + "pk=.85 pb=.6 pd=.5 aD=3 aR=1.5 cut=7000" },
        { "Retro 90s Synth", "Echo Drop 90", K + "fm=.7 fr=2 fi=.5 fd=.3 aD=1.5 aR=2 cut=7000 lvl=-11" },
        { "Retro 90s Synth", "Atmosphere 90", S + "w1=2 l1=.5 l2=0 pk=.4 pb=.5 pd=.6 uni=3 cut=2500 fe=.1" },
        { "Retro 90s Synth", "Goblin Synth", "w1=4 w2=3 semi=7 l2=.35 uni=1 cut=1200 res=.45 fe=.4 fD=.4 fS=.3 aA=.01 aD=.6 aS=.5 aR=.5 lp=8 lr=6" },
        { "Retro 90s Synth", "Polysynth Sweep 90", "w1=2 w2=2 det=9 uni=3 cut=600 res=.45 fe=.6 fA=1 fD=2 fS=.4 aA=.4 aS=.9 aR=2" },
        { "Retro 90s Synth", "Halo Pad 90", P + S + "l1=.45 w1=2 ch=.4 vow=.3 uni=3 cut=2200 fe=.1" },
        // ---------------------------------------------------------------- strings and winds
        { "Strings & Winds", "Dungeon Cello", "w1=2 w2=2 det=4 uni=2 cut=1300 fe=.25 fA=.2 fS=.6 aA=.25 aS=.9 aR=1 lp=7 lr=5.2" },
        { "Strings & Winds", "Tower Violins", "w1=2 w2=2 det=6 semi=12 l2=.2 uni=4 cut=3000 fe=.15 aA=.4 aS=.9 aR=1.5 lp=8 lr=5.5" },
        { "Strings & Winds", "Hollow Ocarina", "w1=0 l1=.8 w2=1 semi=12 l2=.15 nz=.05 uni=1 cut=2500 fe=0 aA=.06 aS=.9 aR=.4 lp=7 lr=5" },
        { "Strings & Winds", "Shadow Clarinet", "w1=3 l2=0 uni=1 cut=1600 res=.2 fe=.2 aA=.05 aS=.9 aR=.4 lp=4 lr=5" },
        { "Strings & Winds", "Cave Flute", "w1=1 l1=.6 l2=0 nz=.08 uni=1 cut=3000 fe=.1 aA=.1 aS=.85 aR=.6 lp=9 lr=5" },
        { "Strings & Winds", "Horn of the Deep", "w1=2 w2=1 semi=-12 l2=.3 uni=2 cut=700 fe=.5 fA=.15 fD=.8 fS=.5 aA=.15 aS=.9 aR=1" },
        { "Strings & Winds", "Pizzicato Rats", K + "pk=.8 pb=.35 pd=.15 body=.2 aD=.6 aR=.3 cut=4000" },
        { "Strings & Winds", "Bowed Glass", S + "w1=0 l1=.5 w2=2 semi=12 l2=.15 fm=.25 fr=2 fi=.2 fd=8 uni=2 cut=3500 fe=0 lp=5 lr=5" },
        // ---------------------------------------------------------------- dark and eerie
        { "Dark & Eerie", "Haunted Music Box", K + "fm=.8 fr=5.4 fi=.3 fd=.5 aD=1.6 aR=1.5 cut=9000 lp=25 lr=.4 lvl=-12" },
        { "Dark & Eerie", "Detuned Dread", S + "w1=2 w2=2 det=35 uni=4 ud=30 cut=900 res=.4 lf=.3 lr=.1" },
        { "Dark & Eerie", "Necromancer Pad", S + "w1=3 w2=2 semi=6 l2=.3 uni=3 cut=700 res=.55 lf=.5 lr=.06 ch=.2 vow=.9" },
        { "Dark & Eerie", "Grave Bells", K + "fm=.8 fr=1.41 fi=.55 fd=3 aD=6 aR=5 cut=4000 lvl=-13" },
        { "Dark & Eerie", "Bat Wings", "w1=4 l2=0 nz=.15 uni=3 cut=1500 res=.7 lf=.9 lr=7 aA=.3 aS=.6 aR=1.5" },
        { "Dark & Eerie", "Cursed Organ", "w1=3 w2=2 semi=6 l2=.4 uni=1 cut=2000 fe=0 aA=.05 aS=1 aR=1 la=.2 lr=6" },
        { "Dark & Eerie", "Creeping Fog", "w1=0 l1=.3 l2=0 nz=.35 uni=3 cut=600 res=.6 lf=.6 lr=.05 aA=3 aS=1 aR=5" },
        { "Dark & Eerie", "Lost Souls", P + S + "ch=.7 vow=.8 br=.4 uni=4 ud=25 cut=2000 fe=0 lp=18 lr=.3" },
    };
}

SynthPreset make (const Def& d)
{
    SynthPreset p;
    p.category = d.cat;
    p.name = d.name;
    p.values = collectValues (defaultsOf (SynthParams::descriptors()), SynthParams::descriptors());
    p.values["s_lfoPitch"] = 2.0f;   // a little drift by default
    for (auto& tok : juce::StringArray::fromTokens (d.spec, " ", ""))
    {
        const int eq = tok.indexOfChar ('=');
        if (eq <= 0) continue;
        const auto key = tok.substring (0, eq);
        auto it = aliases().find (key);
        if (it != aliases().end()) p.values[it->second] = tok.substring (eq + 1).getFloatValue();
    }
    return p;
}
} // namespace

const std::vector<SynthPreset>& presets()
{
    static const std::vector<SynthPreset> all = []
    {
        std::vector<SynthPreset> v;
        for (auto& d : defs()) v.push_back (make (d));
        for (auto p : SynthPresets::factory())   // then Arpventcha's whole library
        {
            p.category = "Arpventcha: " + p.category;
            v.push_back (p);
        }
        return v;
    }();
    return all;
}

static const SynthPreset* find (const juce::String& name, const std::vector<SynthPreset>& user)
{
    for (auto& p : user) if (p.name == name) return &p;
    for (auto& p : presets()) if (p.name == name) return &p;
    return nullptr;
}

SynthParams presetParams (const juce::String& name, const std::vector<SynthPreset>& user)
{
    SynthParams sp = defaultsOf (SynthParams::descriptors());
    if (auto* p = find (name, user)) applyValues (sp, SynthParams::descriptors(), p->values);
    return sp;
}

bool hasPreset (const juce::String& name, const std::vector<SynthPreset>& user) { return find (name, user) != nullptr; }
} // namespace arp::dungeon
