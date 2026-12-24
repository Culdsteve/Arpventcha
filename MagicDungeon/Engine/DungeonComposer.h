// Magic Dungeon's composer: washy fantasy-dungeon loops on a chord progression.
//   Wash  (Clip::notes):   chord tones of each chord's inversion that start and stop at random times with random
//                          lengths, overlapping into an echoing wash; some notes echo softer and later.
//   Arps  (Clip::counter): magical cascading arpeggios through the chord, high up, fading like echoes.
//   Pad   (Clip::bass):    the chord's inversion held low, with the root underneath.
// Every note stays inside its own bar's chord, and every note ends before the loop ends, so the loop (about
// 30 seconds: the tempo and the number of passes through the progression are picked for that) repeats cleanly.
#pragma once
#include "Engine/Clip.h"

namespace arp::dungeon
{
struct ComposeParams
{
    int key = 9, scaleIndex = 1;
    double bpm = 72.0;                  // the wanted tempo (the loop length moves it a little)
    std::vector<int> progression { 0, 1, 2, 3, 0, 4 };
    float pause = 0.5f;                 // beats of silence before each bar line (0 = none)
    float wash = 0.55f;                 // how many wash notes
    float noteLength = 0.55f;           // short (0) .. long, ringing (1) wash notes
    float arps = 0.5f;                  // how often a cascade falls
    int arpStyle = 0;                   // see arpStyleNames()
    float echo = 0.35f;                 // how many wash notes echo
    bool sevenths = false;
    int chordBars = 1;                  // bars per chord (1 or 2)
    bool fitLoop = true;                // pick the tempo / passes for a loop of about 30 seconds
    juce::int64 seed = 1;
};

juce::StringArray arpStyleNames();

/** The tempo and number of passes through the progression for a loop of about 30 seconds. */
void fitLoop (double wantedBpm, int chordsInProgression, int chordBars, double& bpm, int& passes);

Clip compose (const ComposeParams&);

/** A dungeon name for a loop ("Halls of the Drowned King"). */
juce::String dungeonName (juce::Random&);
} // namespace arp::dungeon
