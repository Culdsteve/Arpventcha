# Final Battle Story — build prompt

Make a third web app beside Arpventcha Web and Bardbarian Web, called **Final Battle Story**. It looks and
works like the other two (same page layout, piano roll, Play / Dice / New / Vary / Undo / Redo, parts and
sounds, key / tempo / chords, edit buttons, MIDI / MP3 / WAV / MP3 + MIDI export, Share by text message,
Keep this idea), but its music is driven by the **13 example MIDI files** on the `Examples` branch of the
Arpventcha repository:

> Title, Map, Explore, Tutorial, Character, Team, Barracks, Shop, Nostalgia, Battle 1, Battle 2, Climax, Fanfare

## Styles

1. Each example is a **music style** named after its file (the Style picker replaces Bardbarian's Saga).
2. A style mirrors its example: tempo, time signature (and the metre changes inside it: Title's 2/4 bars,
   Climax's 3/4 passage, Nostalgia's 7/4), key and mode, expression (velocities, accents, how hard each
   section plays), the instruments and what each one does, the composition style (melody shape, rhythms,
   accompaniment figures, chord movement) and the **song structure** (intro, the sections of the loop
   in order with their lengths, which instruments play in each section, the ending).
3. The examples are analysed into **statistics only** (`tools/analyse.py` → `Web/styles.json`); no notes
   of the examples are stored or copied. For every instrument role (melody, counter melody, accompaniment,
   harmony, pad, bass, timpani, drums, colour) a profile keeps: General MIDI instrument, register, velocity
   and spread, an onset-probability grid over the bar (12 steps per beat, so triplets and 16ths both fit),
   note lengths / legato, chord sizes, interval habits (steps, leaps, repeats), arpeggio direction and span,
   echoes (a part answered by a quieter copy a little later). The harmony keeps the chord-movement
   statistics (which chord follows which, how often the chord changes, the first / last chord of each
   section). The form keeps the sections with their labels (A, B, C ... repeats keep their letter), bars,
   metres, playing roles and intensity.

## Generating

- **Song** (the default mode) writes a whole piece in the style's form. Sections with the same letter share
  their chords and themes (a returning A is the same A, a repeated A is varied at its end); each section
  plays only the roles the example plays there, at the example's intensity; the last section cadences.
  - Melody: motifs built from the melody grid and interval habits, repeated and sequenced in phrases
    (a a' b a''), chord tones on strong beats, cadence at the end of each section, the style's register,
    doubling and echo.
  - Counter melody answers the melody in contrary motion on the counter grid.
  - Accompaniment: the style's ostinato / arpeggio / scale-run figure over every chord.
  - Harmony and pad: chord voicings on the style's rhythm, sustained pads.
  - Bass: roots, fifths, pedal or walking per the style; timpani on tonic and dominant with rolls into
    loud sections; drums from each drum's own grid with fills; colour (bells, glockenspiel) on strong beats.
- **Section** writes one section of the form as a loop.
- **Arpeggio, Motif, Theme, Groove, Phrase** are Arpventcha's own generators writing the melody over a
  section of the style, with the style's other parts around it — "generated the way Arpventcha does".
- Dice picks a style, mode, key, tempo and new sounds for melody and counter melody; New, Vary, density,
  range and rests work as in Arpventcha.

## Instruments

- Style instruments that match the instruments of the examples (harp, pizzicato, string sections, cellos,
  contrabass, trumpet, horns, trombone, tuba, brass section, timpani, flute, piccolo, oboe, clarinet,
  piano, choir, tubular bells, glockenspiel, celesta, marimba, vibraphone), each built on Arpventcha's
  synth or Bardbarian's orchestra, plus every Arpventcha and Bardbarian preset.
- Each role of a style starts on the instrument the example uses; every role has its own sound picker.
- Drums play through Bardbarian's battle-drum kit (General MIDI drum keys mapped to it).

## Output

- MIDI export: one file per part plus "All Parts" (one track per part with its General MIDI program, drums on
  channel 10, the tempo and every metre change), zipped; MP3 / WAV of the full mix.
- Share links hold the settings (and the melody only if it was edited): the song is composed again from them.

## Web

Same technology as Arpventcha Web: the engines in WebAssembly in a Web Worker, segmented playback,
offline service worker, installable. Published with the Arpventcha site at
https://culdsteve.github.io/Arpventcha/final-battle-story/ by `.github/workflows/web.yml`.
