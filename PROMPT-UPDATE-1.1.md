# Arpventcha 1.1 — Update Prompt

> Engineering prompt for the 1.1 update. It turns the user's wish-list into a precise,
> buildable spec on top of the 1.0 codebase described in [`PROMPT.md`](PROMPT.md).

**Download (Windows x64):**
[Arpventcha-Windows-x64.zip](https://github.com/culdsteve/arpventcha/releases/latest/download/Arpventcha-Windows-x64.zip)

---

## Role

You are the same senior audio-software engineer (C++17, JUCE 8, VST3, MIDI, DSP) who built
Arpventcha 1.0. Extend it without breaking any 1.0 feature, keep the audio thread free of
locks and allocations, and keep the headless render tool (`ArpventchaRender`) using the exact
same engine so the audio demos stay true to the product.

## 0. Repository

- The project now lives in **`culdsteve/arpventcha`** (moved from a branch of `culdsteve/adventcha`,
  history preserved).
- All download links, README links and the release workflow point to
  `https://github.com/culdsteve/arpventcha/releases/latest/download/Arpventcha-Windows-x64.zip`.
- Version bumps to **1.1.0**; releases are tagged `v1.1.<run>`.

## 1. Strum

- **Strum dropdown** (`p_strumType`) with these strum types:

  | Type | Behaviour for notes that start together (a chord) |
  |---|---|
  | Off | All notes sound together |
  | Down | Low → high (guitar down-stroke) |
  | Up | High → low (up-stroke) |
  | Down-Up | Alternates down / up on every chord |
  | Up-Down | Alternates up / down on every chord |
  | Random | New random order every chord |
  | Inside Out | Middle note first, spreading outwards |
  | Outside In | Outer notes first, closing in on the middle |
  | Harp Glide | Low → high, accelerating (gaps shrink) |
  | Lazy Drag | Low → high, decelerating (gaps grow) |
  | Swell | Low → high with a velocity crescendo |
  | Rake | High → low, ghosted first notes rising to full velocity |
  | Flam | Lowest note first, the rest land together |

- **Strum knob** (`p_strum`): total spread of one strum, **0 – 2000 ms**, skewed so the useful
  0 – 150 ms region gets most of the travel while slow 1–2 s harp rolls remain reachable.
- **Strum Vary knob** (`p_strumVary`, 0 – 100 %): per-chord randomisation of total strum time
  (±40 %), per-note timing jitter and velocity spread. 0 % = machine-exact, 100 % = loose human.
- Strum applies to every group of simultaneous notes the player emits: chords drawn in the
  sequencer, chord-mode shapes and held-key shapes. Strummed notes end together (their length
  shrinks by their delay, never below 30 % of the original).
- Implementation: delayed note-ons go into a pre-reserved pending queue inside `ArpPlayer`,
  re-based each block exactly like pending note-offs. Stop / release / panic clear the queue.

## 2. Keyboard playing when "Play Arp As Chord" is OFF

- Holding keys now **plays through the arp / motif**, just like chord mode, but at the pitch of
  the key(s) you hold instead of expanding into the chord type:
  - one key → the clip transposed so its root lands on that key;
  - several keys → the clip is played once per held key (the shape you hold).
- With no keys held and the transport playing, the clip plays untransposed as before.
- Chord mode ON keeps 1.0 behaviour (one key = selected chord type, several keys = held shape).
- Keys are no longer passed straight through to the instrument (they would double the arp).
  Piano-roll key previews go to the instrument through a separate preview path so they never
  trigger the arp.

## 3. Restart on release

- Toggle `p_restart` (**RESTART ON RELEASE**, default on). When the last held MIDI key is
  released, the arp / motif position returns to the beginning, so the next key press starts the
  motif from bar 1. Off: the motif pauses where it was and resumes from there on the next press.

## 4. Octave knob

- `p_octave`, integer **−3 … +3** octaves, applied to every note the player emits
  (sequencer playback, keyed playback, chord mode, recordings of what you hear).

## 5. Editing

- **Clear All** button: deletes every note in the clip (undoable).
- **Undo / Redo** buttons are drawn as two curved arrow pictures pointing in opposite directions
  (↶ / ↷), with tooltips and Ctrl+Z / Ctrl+Y as before.
- **Import MIDI**: button + drag-and-drop of `.mid/.midi` files onto the window. All tracks are
  merged into the clip; tempo and time signature are read from the file; key, scale and
  progression of the current clip are kept; the clip is named after the file. Undoable.

## 6. Gate & Velocity lanes

- Two lanes under the piano roll, aligned with the grid: **VELOCITY** (1–127) and **GATE**
  (5 – 200 % of the note's length; 100 % marked by a guide line, >100 % = legato overlap).
- Each note is drawn as a stem with a handle at its value.
- **Click and hold, then drag across the lane** to paint values quickly over every note you pass
  (a line is interpolated between mouse positions so fast drags don't skip notes).
- **Click a single stem** to set just that note (the nearest stem under the mouse; chords at the
  same time are set together). Dragging vertically after the click keeps adjusting that note.
- If notes are selected, lane edits only affect the selected notes.
- Gate is a new per-note value (`Note::gate`, default 1.0) saved in the clip, honoured by the
  player and baked into MIDI export.

## 7. Transport & sequencer navigation

- **Click the ruler** (bar numbers) or **click empty grid space** with the Select tool (no drag)
  to move the playhead to that position; dragging along the ruler scrubs.
- **Play** resumes from the playhead position. **Stop** pauses (playhead stays);
  **pressing Stop a second time** while stopped returns the playhead to the beginning.
- After a Single (non-loop) pass ends, Play restarts from the beginning.

## 8. Recording

- **Live notes while recording**: every note captured so far is drawn in the piano roll as a
  translucent "ghost" note in the record colour, growing in real time while held.
- **LOOP REC**: notes are recorded at their position in the clip (wrapping at the clip end) while
  the clip loops. Without overdub, the result is the most recent loop's worth of notes.
- **OVERDUB**: recorded notes are merged into the existing clip instead of replacing it;
  duplicates (same pitch within 0.05 beats) are dropped so re-recording the clip's own playback
  never doubles notes. Linear overdub extends the clip if the take runs past its end.
- Linear without overdub = 1.0 behaviour (new clip from the take, trimmed to the bar).
- Rec Quantize applies to the take only, never to notes that already existed.

## 9. Mixer section (new tab)

A mastering-style safety chain after the FX, active even when FX is bypassed
(own **ON** switch). Goal: stop clipping and tame frequencies that cause ear fatigue.

| Stage | Controls | Purpose |
|---|---|---|
| Rumble cut | Low Cut 20–150 Hz | Remove sub-sonic energy that eats headroom |
| Bass mono | Mono Below 0–300 Hz | Mono low end (avoids phasey bass on headphones) |
| Harshness tamer | Tame (0–100 %) | Dynamic cut of the 2.5–4.5 kHz "ear-fatigue" band when it gets loud |
| De-esser | De-Ess (0–100 %) | Dynamic cut of 6–9 kHz sibilance / glassy bell spikes |
| Smooth highs | Air −9…+3 dB | Static high shelf at 9 kHz |
| Compressor | Threshold, Ratio, Attack, Release, Makeup, Mix (parallel) | Glue and level control, soft knee |
| Warmth | Drive | Gentle tube-style saturation |
| Limiter | Ceiling −12…0 dBFS, Release | 1.5 ms look-ahead brick-wall; final safety clamp at the ceiling |
| Output | Trim −24…+12 dB | |

- **Gain-reduction readout** (compressor + limiter) in the Mixer tab header.
- **Presets**: Transparent Safety, Gentle Glue, Ear-Safe Ambient (default), Soft & Warm (Late Night),
  Crystal Bell Tamer, Headphone Comfort, Wide Cinematic, Loud & Safe, Choir Smoother,
  Lo-Fi Cassette Calm.
- Mixer values are part of FX templates and of the plugin / preset state.

## 10. Echo (new FX)

A tape-style **Echo** in the FX chain (after Delay, before Reverb): On, Sync, Note (synced
division), Time (ms), Feedback (up to 110 % with soft saturation in the loop so it blooms
without exploding), Wow (tape wow & flutter), Tone (low-pass in the loop, darker every repeat),
Spread (stereo offset of the repeats), Mix.

## 11. Layout

- Base editor size grows to **1600 × 1000** (still vector-scaled, fixed aspect, 50–200 %).
- Performance section: Chord toggle, Restart toggle, Follow Host, Chord type, Strum type,
  Loop / Single, plus knobs Strum, Vary, Octave.
- Toolbar gains Clear All; info strip gains Import, LOOP REC and OVERDUB.

## 12. Audio examples & download

- The render tool gains strum, octave, keyed-playback and mixer options and renders a new set of
  demos into `docs/audio/` showing strummed chords, the tape echo, keyed playback and the mixer
  presets. `README.md` links each MP3 + MIDI and the Windows download.
- Self-tests (`ArpventchaRender --selftest`, run in CI) cover: keyed playback transposes the clip,
  strum spreads chord notes in the right order and time, octave shifts, restart on release,
  gate shortens notes, overdub de-duplication, mixer limiter never exceeds its ceiling.

## Technical constraints (unchanged)

- Audio thread never allocates or locks (pending strum queue and group buffers are reserved in
  `prepare`); clips are swapped via atomic `shared_ptr`; recording goes through the lock-free FIFO.
- Must compile with MSVC 2022+ and GCC/Clang.
