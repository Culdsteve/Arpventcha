// The composer of Baroque Fantasy: baroque forms (dances, preludes, inventions, a chaconne, a concerto...)
// built from the harmonic schemata of the period, with four tracks: a melody, magical arpeggios, the
// continuo chords and the bass.
#pragma once
#include "Engine/Clip.h"
#include <array>

namespace bq
{
using arp::Note;

enum Track { Melody = 0, Magic, Continuo, Bass, NumTracks };
juce::String trackName (int t);
juce::String trackId (int t);

struct Bar { double start = 0, beats = 4; int num = 4, den = 4; };
struct Section { juce::String label; int firstBar = 0, numBars = 0; float intensity = 0.7f; };

/** A chord in time, with the scale it lives in (its local key, the leading tone raised where the chord needs it). */
struct Harmony
{
    double start = 0, length = 4;
    int root = 0;                    // pitch class
    std::vector<int> tones;          // pitch classes: root, third, fifth (, seventh)
    int bass = 0;                    // pitch class in the bass (inversions)
    std::array<int, 7> scale {};     // pitch classes of the local scale, by degree from the local tonic
    int localKey = 0;
    int degree = 0;                  // in the local key
    bool pedal = false;              // the bass holds a pedal note here
    int pedalPc = 0;
    juce::String name;
};

struct Piece
{
    std::vector<Bar> bars;
    std::vector<Section> sections;
    std::vector<Harmony> chords;
    std::array<std::vector<Note>, NumTracks> parts;
    double lengthBeats = 0;
};

struct FormDef
{
    const char* name;
    const char* description;
    int num, den;          // time signature
    double bpm;
    int defaultMagic;
    const char* melodySound;
    const char* magicSound;
    const char* continuoSound;
    const char* bassSound;
};
const std::vector<FormDef>& forms();

struct MagicDef { const char* name; const char* description; };
const std::vector<MagicDef>& magicStyles();

/** The scales offered (seven-note scales of the Arpventcha list), as indices into arp::Theory::scales(). */
const std::vector<int>& scaleChoices();

struct Params
{
    int form = 0, magic = 0;
    int key = 0, scale = 0;         // scale: index into arp::Theory::scales()
    juce::int64 seed = 1, melodySeed = 1;
    float density = 0.6f, range = 0.5f, rest = 0.0f;
    int onlySection = -1;           // -1: the whole movement
};

/** The sections of a form for a seed (the same plan compose() uses). */
std::vector<Section> sectionsOf (const Params&);
Piece compose (const Params&);
} // namespace bq
