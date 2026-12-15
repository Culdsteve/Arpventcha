#pragma once
// Final Battle Story: the styles (statistics of the 13 examples, Web/styles.json) and the composer that
// writes new music from them, in the example's form, metres, instruments and manner.
#include "Engine/Clip.h"
#include <array>

namespace fbs
{
using arp::Note;
using arp::TimeSig;

enum Role { Melody = 0, Counter, Accomp, Harmony, Pad, Bass, Timpani, Colour, Drums, NumRoles };
const char* roleId (int role);          // "melody", "counter", ... (as in styles.json)
juce::String roleName (int role);       // "Melody", "Counter melody", ...

struct RoleProfile
{
    bool present = false;
    int program = 0;                      // General MIDI program of the example's instrument (-1 = drums)
    int lo = 48, hi = 72, mid = 60;       // register
    float vel = 0.8f, velSpread = 0.0f, poly = 1.0f, lenMedian = 0.5f, perBar = 4.0f, legato = 0.9f;
    float stepRatio = 0.5f, repeatRatio = 0.1f, arpUp = 0.5f;
    int span = 12;
    std::vector<float> grid;              // onset probability per step of a bar (12 steps per beat)
    std::vector<std::pair<int, float>> intervals;
    bool echo = false;
    double echoDelay = 0.5;
    float echoGain = 0.8f;
    struct Kit { int key; std::vector<float> grid; float vel; };
    std::vector<Kit> kit;                 // drums: each drum's own grid
};

struct SectionProfile
{
    juce::String label;                   // Intro, A, B ... Ending
    std::vector<TimeSig> bars;            // metre of each bar
    int roles = 0;                        // bits (1 << Role) of the roles playing
    float intensity = 1.0f;
    int startDeg = 0, endDeg = 0;
};

struct Style
{
    juce::String name;
    double bpm = 120.0;
    TimeSig sig;
    int key = 0, scale = 0, phraseBars = 4;
    std::vector<SectionProfile> sections;
    std::array<std::array<float, 7>, 7> trans {};
    std::array<float, 7> start {};
    float changeRate = 0.5f;
    int chordsPerBar = 1;
    std::array<RoleProfile, NumRoles> roles;
    juce::String formText() const;        // "Intro A A B ... Ending"
};

const std::vector<Style>& styles();

struct Bar { double start, beats; TimeSig sig; };
struct ChordAt { double start; int degree; };
struct SectionOut { juce::String label; int firstBar, numBars; };

struct Song
{
    std::vector<Bar> bars;
    std::vector<SectionOut> sections;
    std::vector<ChordAt> chords;
    double lengthBeats = 0.0;
    std::array<std::vector<Note>, NumRoles> parts;
};

struct ComposeParams
{
    int style = 0;
    int key = 0, scale = 0;
    juce::int64 seed = 1;
    float density = 0.6f, range = 0.4f, rest = 0.0f;
    int onlySection = -1;                 // -1: the whole form (Song); else one section of it, as a loop
};

Song compose (const ComposeParams&);

/** General MIDI drum key -> Bardbarian battle-drum kit key and a level factor. */
std::pair<int, float> drumKey (int gmKey);
}
