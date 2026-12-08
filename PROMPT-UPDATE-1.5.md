# Arpventcha 1.5 — Update Prompt

> Engineering prompt for the 1.5 update, on top of [`PROMPT.md`](PROMPT.md) (1.0) and the 1.1–1.4 update
> prompts. The same prompt is applied to **Bardbarian 3.3** (the Arpventcha Bardbarian edition), which
> shares this code base and also gets the **Drums** section below.

**Download (Windows x64):**
[Arpventcha-Windows-x64.zip](https://github.com/culdsteve/arpventcha/releases/latest/download/Arpventcha-Windows-x64.zip)

---

## Role

Same senior audio-software engineer (C++17, JUCE 8, VST3, MIDI, DSP). Keep every existing feature. The
audio thread stays lock-free and allocation-free. The headless render tool keeps using the same engine.

## 1. Bar select (both apps)

- New **Bar** button in the toolbar (between **Clear** and the grid box). Clicking it opens a menu:
  **All bars** or **Bar 1 … Bar N** (one entry per bar of the clip, ticked when chosen). The button shows
  the choice: `Bar: All` / `Bar 3`. **Double-clicking a bar number** in the sequencer's bar ruler selects
  that bar (double-click it again to go back to all bars).
- The sequencer shows the selected bar: the other bars are dimmed and the selected one is outlined, with
  `BAR n SELECTED` in the corner.
- **While a bar is selected, it is the only bar that changes.** Every note-changing action is confined to
  it; the other bars keep their notes exactly:
  - **Dice**: rolls the generator knobs, mode / style / section and note length (unless locked) and
    re-generates **only that bar** with a new seed. Context that belongs to the whole clip (key, scale,
    time signature, BPM, progression, length, instrument, chord type, speed) is not rolled while a bar
    is selected.
  - **Knobs** (density, range, rest, loop end…), **New**, **Variation**, Section / Mode / Style changes:
    re-generate only that bar.
  - **Buttons**: Quantize, Humanize, Lengths, Slide, Scatter, arrows, octave up / down, velocity and
    gate dice, Note length, Select All (selects that bar's notes) and Clear act only on that bar. Slide
    and the left / right arrows wrap inside the bar.
  - The bass (and Bardbarian's drums) of the selected bar are re-generated with it.
- Key / scale / time-signature changes and the Bass / Drums on-off switches stay clip-wide. Hand edits
  with the mouse in the sequencer are not restricted.
- The selection resets to **All** when the bar no longer exists (shorter clip). Undo / redo as usual.

## 2. Drums (Bardbarian only)

- New **Drums** toggle in the toolbar, next to **Bass** (order: FX, Bass, Drums, Quantize).
- ON: adds **battle drums and battle percussion** that match the generated MIDI, using the orchestra's
  synthesized percussion section (gran cassa, low / mid / high toms, tenor drum, snare and accented
  snare, suspended cymbal, tam-tam, low / high anvil):
  - **Style**: one groove per saga, built on the clip's metric groups (12/8 + 10/8, 7/8 + 9/8 …):
    *Forge March* (war march: gran cassa and tenor drum on the groups, snare pick-ups, anvil hammer),
    *Wheel of Toil* (driving anvil ostinato over gran cassa), *Riders of Wrath* (slow doom: gran cassa,
    tam-tam, low toms), *Steel Fanfare* (heroic: snare rolls into the downbeats, cymbal crashes),
    *Tender Oath* (very soft, sparse low tom), *Funeral Pyre* (funeral toll: gran cassa and tam-tam),
    *Hyborian Battle* (taiko-style toms that follow the melody's onsets, accented snares).
  - **Section**: Intro starts sparse and crescendos, Verse plays the groove, Pre-Chorus ends on a tom
    fill, Chorus adds snare eighths and a cymbal on each bar, Bridge goes half-time, Breakdown is
    almost silent, Build-Up is a snare roll that gets denser and louder, Climax plays everything with
    toms on the melody, Ending closes on one huge gran cassa + cymbal + tam-tam hit.
  - **Melody**: tom hits are added on the melody's strong onsets; a sparse melody thins the groove.
    Deterministic for a seed.
- While ON, every new clip gets matching drums (and the selected bar's drums when a bar is selected);
  OFF removes them; undoable. Drums are a **separate track** (`Clip::drums`), saved with sessions,
  presets, library and chain, drawn in the sequencer as a **drum strip** at the bottom in their own
  colour.
- Playback: drums always play on the built-in percussion section (also when a VST3 instrument is
  hosted), through FX and Mixer; MIDI out on **channel 10** (General-MIDI-compatible keys). Never
  chorded, strummed, transposed or recorded.
- Export: audio includes the drums; MIDI export writes a **third file** with **Drums** after the name
  (channel 10), e.g. `G Natural Minor 128bpm Chorus - Name Drums.mid`. Drag-to-DAW, chain and Batch too.
- Saved in generator templates (on / off).

## 3. Audio examples & download

- Audio examples go back, but **not into the repositories** (they stay small): CI renders every demo
  with the real engine and attaches the MP3s (and MIDI) to the GitHub release. READMEs link to them.
- New demos: Arpventcha: bass + bar-select variation; Bardbarian: every saga with drums, and a bar
  variation.
- Self-tests: bar merge leaves other bars untouched; transforms inside a bar wrap in the bar; drums are
  deterministic, follow the saga / section (Ending's single final hit, Build-Up's crescendo), play on
  channel 10, are not recorded, and export as "… Drums.mid".
- README / release notes; versions Arpventcha 1.5, Bardbarian 3.3; Windows download links.
