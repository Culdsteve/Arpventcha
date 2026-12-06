# Arpventcha 1.3 — Update Prompt

> Engineering prompt for the 1.3 update, on top of [`PROMPT.md`](PROMPT.md) (1.0),
> [`PROMPT-UPDATE-1.1.md`](PROMPT-UPDATE-1.1.md) and [`PROMPT-UPDATE-1.2.md`](PROMPT-UPDATE-1.2.md).
> It turns the user's wish-list into a precise, buildable spec.

**Download (Windows x64):**
[Arpventcha-Windows-x64.zip](https://github.com/culdsteve/arpventcha/releases/latest/download/Arpventcha-Windows-x64.zip)

---

## Role

Same senior audio-software engineer (C++17, JUCE 8, VST3, MIDI, DSP). Keep every 1.0 / 1.1 / 1.2
feature that is not removed below. The audio thread stays lock-free and allocation-free (try-locks only
around the hosted plugin). The headless `ArpventchaRender` tool keeps using the same engine.

## 1. Back to one track: remove the left hand completely

- Remove the **Left Hand** tab, the **RIGHT / LEFT** hand switch, the faint "other hand" notes, the
  left hand's parameters (`lh_*`), its synth preset, its VST3 slot, its MIDI channel 2 output and its
  track in exports, batch files, templates and saved sessions. No "right hand" / "left hand" wording
  anywhere in the UI.
- The processor goes back to a single clip, undo history, player, built-in synth and hosted VST3 slot,
  exactly the original style. MIDI out is channel 1 again; exported MIDI has one track.
- Everything else from 1.2 stays: baked exports (chords, strum, octave, gate), strum kept in
  recordings, Rest and Loop End knobs, velocity / gate locks + randomise, instrument templates with the
  VST3 description and state, Batch tab, export key / octave, "Key Scale BPM - Name" file names,
  click-to-seek, note letters, octave transpose buttons, icons.
- Compatibility: 1.2 sessions, presets and templates still load; the left-hand parts are ignored.

## 2. Toolbar and icons

- Remove the **keyboard** icon (next to Key) and the **clock** icon (next to the time signature).
- **Select** becomes a **mouse-pointer arrow** icon and moves next to **Select All**.
- **Select All** becomes a **dotted (marquee) square** icon.
- **None** (deselect) becomes a **cancel symbol** (circle with a diagonal slash).
- Tool group order: Draw (pencil), Paint (brush), Erase (eraser) … Select (pointer), Select All,
  None, Delete (trash), Duplicate, Clear. Every icon keeps a tooltip.

## 3. Pattern chain

- **Add Sequencer to Chain**: one click stores the current sequencer clip in the library and appends
  it to the chain (repeat 1).
- **Play ▶ / Stop ■** for the chain: Play builds the chain (conformed to the first clip's key, scale
  and BPM) and plays it through the instrument, FX and Mixer **without replacing the sequencer clip**;
  Stop (or the main Stop, or any edit) returns playback to the sequencer clip.
- **Export MIDI / MP3 / WAV** of the chain, baked like every other export (chords, strum, octave,
  gate, export key / octave) and named "Key Scale BPM - Name Saga".

## 4. Song sections

- New **Section** dropdown in the Generator, **above** the Arpeggio / Motif dropdown, with a 🔒 lock
  (the dice leaves it alone when locked): **Free** (no shaping), **Intro, Verse, Pre-Chorus, Chorus,
  Bridge, Breakdown, Build-Up, Interlude, Outro, Ending**.
- The generated MIDI matches the section (deterministic for a seed, on top of the style):

| Section | Density / range | Shape over the clip | Dynamics / register |
|---|---|---|---|
| Intro | sparse, narrow | thin start, grows in | soft, gentle crescendo |
| Verse | moderate, narrow | even | medium-soft, lower register |
| Pre-Chorus | moderate | denser towards the end | crescendo |
| Chorus | dense, wide | full throughout | loud, accented downbeats, higher register |
| Bridge | moderate | lifted contour (2 scale steps up), contrast | medium |
| Breakdown | very sparse | long notes, held | soft |
| Build-Up | grows | sparse start → very dense end | strong crescendo, rising |
| Interlude | light | even | medium-soft |
| Outro | thinning | gets sparser towards the end | diminuendo |
| Ending | thinning | sparser, ends on a long tonic in the last bar | diminuendo, final tonic |

- Dice randomises the section unless locked; batch "Dice each file" too. The section is saved with
  the session.

## 5. Audio examples & download

- New demos: a song built from sections (Intro → Verse → Chorus → Ending) as a pattern chain, and
  single-section examples. MP3 + MIDI each, linked from the README and the docs page.
- Self-tests: section shaping is deterministic; Chorus is denser than Intro; Build-Up's second half is
  denser than its first; Intro gets louder; Ending finishes on a long tonic; one-track MIDI export.
- README / docs / release tag `v1.3.<run>` with the Windows download link.
