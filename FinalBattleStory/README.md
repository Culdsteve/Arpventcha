# Final Battle Story

**Open it: https://culdsteve.github.io/Arpventcha/final-battle-story/** (iPhone: *Share → Add to Home Screen*)

A web app like Arpventcha Web and Bardbarian Web that writes music in thirteen styles. Each style is named
after one of the example MIDI files (the `Examples` branch) and learned from it:

| Style | BPM | Metre | Key | Form of the example | Default instruments |
|---|---|---|---|---|---|
| Title | 120 | 4/4 + 2/4 | C Major (Ionian) | A B B C D E F G H B B I J K F G Ending | Trumpet, French Horns, Staccato Strings, Trumpet, Bass Strings, Timpani, Concert Harp, drums |
| Map | 154 | 4/4 | D Mixolydian | A B A B C B A B A B A B C B A B Ending | Trumpet, Violins, Concert Harp, Slow Strings, Timpani, drums |
| Explore | 220 | 3/4 | E Dorian | A A A A B C B D E E F | Flute, Marimba, Pizzicato, French Horns, Slow Strings, Bass Strings, Tubular Bells |
| Tutorial | 131 | 4/4 | D Major (Ionian) | A B B C D D E F Ending | Clarinet, Piccolo, Staccato Strings, Slow Strings, Contrabass, drums |
| Character | 90 | 4/4 | F Mixolydian | A B C A B C Ending | Oboe, Concert Harp, Choir Aahs, Pizzicato |
| Team | 114 | 3/4 | D Natural Minor | A A B C | Violins, French Horns, Staccato Strings, French Horns, Bass Strings |
| Barracks | 115 | 4/4 | D Major (Ionian) | Intro A B B Ending | Flute, Trumpet, Staccato Strings, Slow Strings, Tubular Bells, drums |
| Shop | 96 | 4/4 | F Harmonic Minor | A B C A B | Flute, Flute, Staccato Strings, Flute, Contrabass |
| Nostalgia | 216 | 7/4 | E Major (Ionian) | A B A B C D E F | Flute, Grand Piano, Staccato Strings, Slow Strings, Grand Piano, drums |
| Battle 1 | 103 | 4/4 | D# Phrygian | A A B C A B D E E Ending | Violins, French Horns, Pizzicato, Brass Section, Slow Strings, Bass Strings, Timpani, drums |
| Battle 2 | 161 | 4/4 | F Phrygian | A B C C D E F G H I J K K D L F M Ending | French Horns, Violins, Staccato Strings, Trumpet, Slow Strings, Bass Strings, Timpani, drums |
| Climax | 132 | 4/4 + 3/4 | F Mixolydian | A A A B C D E E E E E Ending | Brass Section, Violins, Concert Harp, French Horns, Slow Strings, Cellos, Timpani, drums |
| Fanfare | 142 | 4/4 | E Mixolydian | A | Brass Section, Violins, French Horns, Tuba, Timpani, drums |

## How the styles are made

`tools/analyse.py` reads the example files and writes `Web/styles.json`, a profile of statistics for each one:

* **tempo, time signatures** (including bars of another metre, such as Title's 2/4 bars and Climax's 3/4 bars) and **key / mode**;
* **form**: the sections of the piece (Intro, A, B, …, Ending), found by comparing its phrases; repeated
  letters are repeats. Each section records which parts play in it and how strongly;
* **parts**: melody, counter-melody, accompaniment, harmony, pad, bass, timpani, colour (harp, bells) and
  drums, each with its General MIDI instrument, register, loudness, note lengths, chord size, notes per bar,
  rhythm (where in the bar its notes start), melodic intervals, step / leap mix and echo;
* **harmony**: how the chords move (a Markov table of scale degrees) and how often they change.

Only these statistics are used: no melody or MIDI data from the examples is copied into the app, so every
piece is new music in the style of its example.

`python3 tools/analyse.py <folder of the .mid files> Web/styles.json` rebuilds the profiles.

## The app

* **Style**: one of the thirteen; **Mode**: *Song* (the whole form), *Section* (one section as a loop) or one
  of Arpventcha's generators (Arpeggio, Motif, Theme, Groove, Phrase) as the melody, over the style's chords,
  metre and instruments.
* **Parts**: each part of the style can be turned on or off and given any instrument: 36 orchestral
  instruments made for the styles (strings, brass, woodwinds, harp, bells, choir, timpani), plus all of
  Arpventcha's and Bardbarian's presets.
* Dice, New, Vary, Undo / Redo, density / range / rests, key, scale and tempo, melody edits, Repeat and FX.
* Export MIDI (each part plus *All Parts.mid* with the tempo and metre changes), MP3, WAV, or MP3 + MIDI.
* Share (a link holding the settings), keep favourites, autosave.

## Building

`Web/build.sh [path-to-JUCE-8.0.4]` with Emscripten on the PATH builds `Web/site/`. It reuses Arpventcha
Web's JUCE patches and objects and compiles Bardbarian's orchestra (`Engine/Bard`) in its own namespace.
The Arpventcha Web workflow builds it and publishes it in the `final-battle-story/` folder of the site.
`PROMPT.md` is the specification.
