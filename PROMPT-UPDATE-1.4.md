# Arpventcha 1.4 — Update Prompt

> Engineering prompt for the 1.4 update, on top of [`PROMPT.md`](PROMPT.md) (1.0) and the 1.1, 1.2 and 1.3
> update prompts. The same prompt is applied to **Bardbarian** (the Arpventcha Bardbarian edition, 3.2),
> which shares this code base. It turns the user's wish-list into a precise, buildable spec.

**Download (Windows x64):**
[Arpventcha-Windows-x64.zip](https://github.com/culdsteve/arpventcha/releases/latest/download/Arpventcha-Windows-x64.zip)

---

## Role

Same senior audio-software engineer (C++17, JUCE 8, VST3, MIDI, DSP). Keep every existing feature. The
audio thread stays lock-free and allocation-free. The headless render tool keeps using the same engine.

## 0. Repository clean-up

- Delete every rendered audio demo (`.mp3` / `.wav`) from the repositories to free up space. Keep the
  demo MIDI files. Update READMEs, docs pages, release notes and CI steps that linked to or packaged the
  audio so nothing points at a missing file.

## 1. Bass

- New **Bass** toggle button in the toolbar, **between FX and Quantize**.
- ON: adds a bass line that matches the sequence: one bass note per chord bar on the downbeat (the
  chord root from the progression lane, two octaves under the key root, kept in a bass register), plus
  extra bass notes on the beats where the melody has an onset (root, fifth, octave, fifth…), each one
  held until the next bass note. Velocity follows the melody in that bar. Deterministic.
- While ON, every new clip (New, Variation, knobs, Dice, section change, progression change, MIDI
  import, Batch) gets a fresh matching bass. OFF removes the bass. Both are undoable.
- The bass is a **separate track** inside the clip (`Clip::bass`), saved with sessions, presets,
  pattern library and chain. Key / scale changes, export key / octave and the pattern chain transform it
  with the melody. Clear removes it too.
- The sequencer draws bass notes in a **different colour** from the MIDI notes (hue-rotated theme
  colour, labelled "BASS"); they are display-only and are not selected or edited by the note tools.
- Playback: the bass plays through the same instrument / hosted VST3 / FX / Mixer, on MIDI channel 1,
  but never chorded or strummed, and it is not captured by Record.
- Exports: audio exports (MP3 / WAV, batch) contain the bass. **MIDI exports write two files** when a
  bass exists: the melody file as before and a second file for the bass with the word **Bass** after the
  name, e.g. `D Lydian 84bpm Intro - Name.mid` and `D Lydian 84bpm Intro - Name Bass.mid`. Drag-to-DAW
  drags both files. Batch MIDI does the same.

## 2. Song type in export names

- The export name gains the song type (the clip's **Section**: Intro, Verse, Pre-Chorus, Chorus,
  Bridge, Breakdown, Build-Up, Interlude, Outro, Ending) **after the BPM and right before the name**:
  `Key Scale BPM Section - Name`, e.g. `D Lydian 84bpm Ending - Spiral of the Moonlit Faewood`.
  "Free" adds nothing. The section is stored on the clip (`Clip::section`) so library / chain clips keep
  theirs; a chained pattern has no single section.

## 3. Generator templates

- New **Templates** button in the top bar (next to Presets): **Save generator template…**, **Load
  template ▸** (saved list), **Load template file…**, **Open template folder**.
- A template saves the current app settings **including every lock**: all parameters (generator knobs,
  performance, synth, FX, mixer), generator mode / style / section, key, scale, time signature, BPM,
  chord progression, grid, note length, Bass on/off, export key / octave, mixer and instrument preset
  names. It does **not** store notes, the pattern library / chain or a hosted VST3.
- Loading a template applies all of that (locks included) and regenerates the clip with the current
  seed (undoable). Files: `Documents/<App>/Generator Templates/*.arpgen` (Bardbarian: `*.bardgen`).

## 4. Note length

- New **Note length** dropdown with a 🔒 lock in the info strip, right next to the chord-progression
  dropdown: **Free** (as generated), 1/1, 1/2, 1/4., 1/4, 1/4 T, 1/8., 1/8, 1/8 T, 1/16, 1/16 T, 1/32,
  **Legato** (each note lasts until the next one starts).
- Choosing a value sets **every note in the sequencer** (melody and bass) to that length (clamped to the
  clip end), undoable, and keeps applying to newly generated clips until set back to Free.
- The Dice picks a random note length (Free half of the time) unless the lock is on; Batch "Dice each
  file" too. Saved with the session and in templates.

## 5. Docs & download

- README, docs and release notes describe the four features; version bump (Arpventcha 1.4,
  Bardbarian 3.2); Windows download link in the README. The engine self-tests (render tool) cover: the
  bass follows the chord roots, adds notes on melody onsets and stays under the melody; it plays once
  per note, unchorded and unrecorded; bake keeps it separate; the bass MIDI file is written with the
  "Bass" suffix; clip state, export octave and the pattern chain carry it; the section appears in the
  export name; the note-length setter (1/4, Legato, Free).
