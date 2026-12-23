# Baroque Fantasy

**Open it: https://culdsteve.github.io/Arpventcha/baroque-fantasy/** (iPhone: *Share → Add to Home Screen*)

Baroque music with a touch of fantasy. It works like Arpventcha Web (generate, dice, vary, undo, edit, play,
export, share, keep) with its own composer and two synths of its own (Arcana, modelled, and Aether, granular). `PROMPT.md` is the specification.

## Forms

| Form | Metre | Tempo | Sections |
|---|---|---|---|
| Prelude | 4/4 | 72 | Opening · Sequence · Return · Pedal · Close |
| Invention | 4/4 | 84 | Subject · Episode · Answer · Episode 2 · Subject home |
| Minuet | 3/4 | 132 | A · A · B · B |
| Gavotte | 4/4 | 112 | A · A · B · B |
| Bourrée | 4/4 | 138 | A · A · B · B |
| Sarabande | 3/4 | 60 | A · A · B · B |
| Gigue | 6/8 | 150 | A · A · B · B |
| Chaconne | 3/4 | 76 | Var 1 … Var 8 over a ground (lament, La Folia, Pachelbel or a stepping line) |
| Air | 4/4 | 66 | A · A · B · B |
| Toccata | 4/4 | 100 | Flourish · Fugato · Episode · Pedal · Close |
| Concerto | 4/4 | 116 | Ritornello · Solo 1 · Ritornello (V) · Solo 2 · Ritornello |
| Courante | 3/4 | 120 | A · A · B · B |

Phrases are built from the period's harmonic patterns: openings (I-V-I, I-IV-V-I, the Romanesca), sequences
(round the circle of fifths, Monte, Fonte, falling thirds), cadences (perfect with a trilled approach, half,
deceptive, Phrygian), applied dominants, a move to the dominant or the relative major in the middle and a
return home, pedal points, and often a major chord to end a minor piece (a Picardy third).
*Length* plays the whole movement or one section as a loop.

## Four tracks

1. **Melody**: a motif that follows the harmony in sequence, chord tones on the strong beats, mordents,
   appoggiaturas and a trill before each perfect cadence. In an Invention the bass answers its subject.
2. **Magic Arpeggios**, in every piece, in 81 styles from 16 families: Ripples, Rising, Falling, Cascades,
   Spirals, Broken Chords, Sweeps, Shimmers, Pendulums, Echoes (of the melody), Octave Leaps, Zigzags,
   Sparkles, Chimes, Rolled Chords and Pedal Points. Each family comes in several rhythms (8th notes to
   very fast 32nds, triplets), spans (one to three octaves), chord colours (added ninth, sixth, seventh),
   timings (every beat, every other beat, each bar, each chord) and registers.
3. **Continuo**: the chords, voiced smoothly, in the rhythm of the dance.
4. **Bass**: a basso continuo that holds, walks, dances or keeps the ground.

## Arcana, the synth

Each voice mixes four models and a magic layer:

* **Pluck**: Karplus-Strong strings (pluck position, brightness, decay, the quill's click and the damper,
  a second 4' string, a wooden body): harpsichords, clavichord, lute, theorbo, guitar, harp, psaltery.
* **Pipe**: additive organ ranks (16' to 1') with chiff, wind and a reed rank: organs, recorders, traverso.
* **Bow / reed**: band-limited saw and pulse through two formants with bow or breath noise: violin, gamba,
  cello, violone, oboe, oboe d'amore, bassoon, natural trumpet, cornett, sackbut.
* **Bell**: two-operator FM: celesta, glass armonica, music box, carillon, glockenspiel.
* **Magic**: a shimmer of octave and fifth partials that blooms over the note, fairy-dust sparkles,
  a stereo ensemble and tremolo.

770 instruments: 77 instruments in six families (Harpsichords & Lutes, Organs & Pipes, Strings, Winds & Brass,
Bells & Glass, Magical), each with nine variants: six magical ones (Enchanted, Starlit, Moonlit, Fae, Arcane,
Crystal) and three that suit how it sounds (plucked: Bright, Muted, Royal; pipes: Bright, Soft, Tremulant;
bowed and reeds: Con Sordino, Spirited, Consort; bells: Bright, Soft, Long).

## Aether, the granular synth

The **Synth** menu (in Parts & sounds) switches every track between Arcana and Aether, so you can hear the
same piece on both. Aether is a granular synth, like Chordpeggio's: every note is a cloud of short,
overlapping grains (about 20 to 90 a second), each slightly detuned, delayed and panned, some an octave or a
twelfth up (shimmer). Each grain plays a single-cycle wave whose harmonics copy the instrument: a plucked
string's comb of partials, the organ's ranks, a bowed saw or pulse (through the same two formants), and a
bell's inharmonic FM partials as grains of their own. A quill's click, a pipe's chiff and bow noise give the
onsets, and strings and bells still ring away while pipes and bows hold.

All 770 instruments have an Aether version with the same name, made from the Arcana preset: plucks get short
grains, pipes and bows long ones, bells longer still; Arcana's magic layer becomes the cloud's character
(ensemble scatters the grains and widens them, shimmer lifts more of them up an octave or a twelfth, sparkle
adds bright partial grains). Both synths are level-matched, and the choice is kept in favourites and share
links.

## Building

`Web/build.sh [path-to-JUCE-8.0.4]` with Emscripten on the PATH builds `Web/site/`. It reuses Arpventcha
Web's JUCE patches, FX, mixer and MP3 encoder. The Arpventcha Web workflow builds it and publishes it in
the `baroque-fantasy/` folder of the site.
