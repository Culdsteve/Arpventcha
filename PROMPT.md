# Arpventcha — Build Prompt

> This is the engineering prompt the Arpventcha codebase was written from.
> It turns the original feature wish-list into a precise, buildable spec.
> The 1.1 update (strum, keyed playback, lanes, loop/overdub recording, mixer, echo) is specified in
> [`PROMPT-UPDATE-1.1.md`](PROMPT-UPDATE-1.1.md), and the 1.2 update (left hand, baked exports with chords and
> strum, rest / loop end, vel & gate locks, instrument templates with VST3 state, batch tab, export key /
> octave, icons) in [`PROMPT-UPDATE-1.2.md`](PROMPT-UPDATE-1.2.md). The 1.3 update (back to one track without the
> left hand, song sections, pattern chain play / stop / export, toolbar icons) is in
> [`PROMPT-UPDATE-1.3.md`](PROMPT-UPDATE-1.3.md).

---

## Windows download

**[Arpventcha-Windows-x64.zip](https://github.com/culdsteve/arpventcha/releases/latest/download/Arpventcha-Windows-x64.zip)**
— `Arpventcha.exe` (standalone) + `Arpventcha.vst3` (copy to `C:\Program Files\Common Files\VST3\`).
Built and published automatically by `.github/workflows/windows.yml` on every push.

## Audio demos (rendered by the engine built from this prompt)

| # | Generated name | Demo | Instrument | Mode / Style | Key & scale | BPM | Shows |
|---|---|---|---|---|---|---|---|
| 1 | **Stair of the Starlit Willowmere** | [Elven harp arpeggio](docs/audio/01-Stair-of-the-Starlit-Willowmere.mp3) · [MIDI](docs/audio/01-Stair-of-the-Starlit-Willowmere.mid) | Elven Harp | Arp / Harp Sweep | D Lydian | 84 | Ear-Safe Ambient mixer |
| 2 | **Oath of the Ashen Ashfall** | [Fantasy pad motif](docs/audio/02-Oath-of-the-Ashen-Ashfall.mp3) · [MIDI](docs/audio/02-Oath-of-the-Ashen-Ashfall.mid) | Moonwell | Motif / Arch | D Dorian | 70 | Ear-Safe Ambient mixer |
| 3 | **Willowmere Lights** | [Music-box lullaby](docs/audio/03-Willowmere-Lights.mp3) · [MIDI](docs/audio/03-Willowmere-Lights.mid) | Music Box | Arp / Up-Down | G Major Pentatonic | 96 | Ear-Safe Ambient mixer |
| 4 | **Requiem of the Withered Grimhold** | [Monastery choir lament](docs/audio/04-Requiem-of-the-Withered-Grimhold.mp3) · [MIDI](docs/audio/04-Requiem-of-the-Withered-Grimhold.mid) | Monastery Ahh | Motif / Falling Lament | E Harmonic Minor | 64 | Ear-Safe Ambient mixer |
| 5 | **Procession of the Hollow Deepkeep** | [Dreamy piano question & answer](docs/audio/05-Procession-of-the-Hollow-Deepkeep.mp3) · [MIDI](docs/audio/05-Procession-of-the-Hollow-Deepkeep.mid) | Dream Keys | Motif / Question & Answer | A Natural Minor | 78 | Ear-Safe Ambient mixer |
| 6 | **Elderglade Glissade** | [Chord-play: octave crystal arp](docs/audio/06-Elderglade-Glissade.mp3) · [MIDI](docs/audio/06-Elderglade-Glissade.mid) | Crystal Chime | Arp / Broken (chord: Octave) | C Major (Ionian) | 100 | Ear-Safe Ambient mixer |
| 7 | **Spectral Lantern Road Chime** | [Chord-play: sus4 harp](docs/audio/07-Spectral-Lantern-Road-Chime.mp3) · [MIDI](docs/audio/07-Spectral-Lantern-Road-Chime.mid) | Silver Dulcimer | Arp / Pendulum (chord: Sus4) | F Mixolydian | 92 | Ear-Safe Ambient mixer |
| 8 | **Orbit of the Nightbound Deepkeep** | [Dragon's lair cascade](docs/audio/08-Orbit-of-the-Nightbound-Deepkeep.mp3) · [MIDI](docs/audio/08-Orbit-of-the-Nightbound-Deepkeep.mid) | Dragon's Breath | Arp / Cascade | E Phrygian Dominant | 88 | Ear-Safe Ambient mixer |
| 9 | **Lattice of the Blooming Elderglade** | [Starlight bells (half speed)](docs/audio/09-Lattice-of-the-Blooming-Elderglade.mp3) · [MIDI](docs/audio/09-Lattice-of-the-Blooming-Elderglade.mid) | Starlight Bells | Arp / Sparkle | B Elven (Lydian b7) | 110 | Ear-Safe Ambient mixer |
| 10 | **Omen of the Sunken Throne** | [Wanderer's flute in 6/8](docs/audio/10-Omen-of-the-Sunken-Throne.mp3) · [MIDI](docs/audio/10-Omen-of-the-Sunken-Throne.mid) | Shepherd Flute | Motif / Wanderer | D Celtic (Hexatonic) | 100 | Ear-Safe Ambient mixer |
| 11 | **Spiral of the Veiled Silent Lake** | [Strummed harp chords (Down strum)](docs/audio/11-Spiral-of-the-Veiled-Silent-Lake.mp3) · [MIDI](docs/audio/11-Spiral-of-the-Veiled-Silent-Lake.mid) | Elven Harp | Arp / Pendulum (chord: Power + Oct) | D Dorian | 76 | Chord mode + Strum: Down 90 ms, Vary 30% |
| 12 | **Lullaby of the Morning Skyharbor** | [Slow harp-glide rolls](docs/audio/12-Lullaby-of-the-Morning-Skyharbor.mp3) · [MIDI](docs/audio/12-Lullaby-of-the-Morning-Skyharbor.mid) | Silver Dulcimer | Motif / Arch (chord: Double Octave) | G Lydian | 66 | Chord mode + Strum: Harp Glide 900 ms |
| 13 | **Crystal Sunhollow Lights** | [Tape-echo music box](docs/audio/13-Crystal-Sunhollow-Lights.mp3) · [MIDI](docs/audio/13-Crystal-Sunhollow-Lights.mid) | Music Box | Arp / Sparkle | C Major Pentatonic | 84 | Echo: 1/8 dot, feedback 65%, wow 50% |
| 14 | **Prophecy of the Ruined Cinderpeak** | [Keyed motif on two keys](docs/audio/14-Prophecy-of-the-Ruined-Cinderpeak.mp3) · [MIDI](docs/audio/14-Prophecy-of-the-Ruined-Cinderpeak.mid) | Moonwell | Motif / Wave | A Natural Minor | 72 | Play-as-chord OFF, holding A + E, Octave -1 |
| 15 | **Wheel of the Moonlit Willowmere** | [Bright bells, Crystal Bell Tamer](docs/audio/15-Wheel-of-the-Moonlit-Willowmere.mp3) · [MIDI](docs/audio/15-Wheel-of-the-Moonlit-Willowmere.mid) | Starlight Bells | Arp / Cascade (chord: Octave) | E Lydian | 96 | Mixer: Crystal Bell Tamer, Strum: Swell |
| 16 | **Old Library Stair** | [Lo-fi cassette keys (Down-Up)](docs/audio/16-Old-Library-Stair.mp3) · [MIDI](docs/audio/16-Old-Library-Stair.mid) | Dream Keys | Arp / Broken (chord: Power (5th)) | F Dorian | 80 | Mixer: Lo-Fi Cassette Calm, Strum: Down-Up, Echo |

## Role

You are a senior audio-software engineer fluent in C++17, JUCE 8, VST3, MIDI and DSP.
Build **Arpventcha**: a Windows **standalone app** and **VST3 instrument plugin** that
generates playable **ambient fantasy motifs and arpeggios** for composing RPG video-game
soundtracks. Ship a single JUCE/CMake codebase that builds both formats, plus a GitHub
Actions workflow that publishes a Windows x64 zip to GitHub Releases.

## Deliverables

1. `CMakeLists.txt` building `Arpventcha` (VST3 + Standalone) from one source tree.
2. A headless render tool (`ArpventchaRender`) that uses the *same* engine to render
   audio demos (`docs/audio/*.mp3`) so demos are true to the product.
3. `.github/workflows/windows.yml` → builds on `windows-latest`, zips
   `Arpventcha.exe` + `Arpventcha.vst3`, and publishes
   `Arpventcha-Windows-x64.zip` as the latest release asset.
4. `README.md` with feature list, audio demo links and the Windows download link
   `https://github.com/culdsteve/arpventcha/releases/latest/download/Arpventcha-Windows-x64.zip`.

## Core concept

One instrument track holds one polyphonic **clip** (the sequencer). The clip can be
generated, edited, varied, played, recorded and chained. Everything you *hear* can
be recorded back into the clip.

- **Generator** — creates an *Arp* (structured, chord-following figures: up, down,
  up-down, converge, cascade, broken, pendulum, random-walk) or a *Motif* (melodic
  contour: rising call, falling lament, arch, wave, question/answer, ostinato, drone
  bell) over the current **key, scale, time signature and chord progression**.
- **Names** — every generation gets a random evocative name matching its mood
  (scale brightness, register, mode). e.g. *"Moonlit Elderglade Lullaby"*,
  *"Ashen Throne Procession"*. The name is shown large on the main screen and is
  used as the filename for MIDI, MP3/WAV and preset export.
- **Grid** — notes are quantized to the grid by default.

## Generation controls (every one has a 🔒 lock; locked values survive the Dice)

| Control | Function |
|---|---|
| Mode / Style | Arp or Motif, and the figure style |
| Key, Scale | 12 keys × 20+ scales/modes (Lydian, Dorian, Phrygian, Hirajoshi, Hungarian minor, Whole-tone, Pentatonics, …) |
| Sig | Time signature (2/4, 3/4, 4/4, 5/4, 6/8, 7/8, 9/8, 12/8) |
| BPM | Tempo |
| Progression | Roman-numeral chord progression (e.g. `i VI III VII`), editable |
| **Density** knob | Fewer ↔ more notes |
| **Range** knob | Narrow ↔ wide pitch area (octaves) |
| **Speed** knob | Playback speed multiplier (¼× … 4×) |
| **Length** knob | Clip length in bars (1–16) |
| 🎲 **Dice** (large) | Randomizes every unlocked setting and regenerates |
| **Variation** | New random variation of the current clip (keeps identity: rhythm/pitch mutations in-scale) |

## Clip transforms (buttons)

Quantize · Humanize · **Lengths** (randomly shorter/longer notes) · **Slide**
(dramatically shifts notes left/right randomly) · **Scatter** (moves notes up/down
randomly, staying in scale) · Arrow buttons ← → ↑ ↓ (drawn arrow icons) move the
selection (or all notes) by one grid step / one scale step. All are undoable.

## Sequencer / piano roll

- Polyphonic: draw chords and they play as chords inside the arp.
- Tools: **Select** (marquee, move, resize), **Draw** (click-drag to create a note
  with length), **Paint** (drag to paint repeated grid notes), **Erase**.
- Select All, Delete, Duplicate, velocity via mouse-wheel, zoom, snap/grid size.
- Header shows **Note** under cursor, **Scale**, **Sig**, and the **chord
  progression lane** (chord name per bar). All are editable.
- **Undo / Redo** (deep history, buttons + Ctrl+Z / Ctrl+Y).
- **Record**: while playing, records your live MIDI-keyboard notes **plus** every
  note produced by the arp/motif **plus** chord-mode notes — i.e. everything you hear.

## Playback & performance

- **Loop** / **Single** toggle: loop repeats the clip; single plays once.
- **Chord mode** ("play arp as chord"): hold one key → the clip plays with each
  sequencer note expanded into the selected chord type (dyads, octave, power, sus2,
  sus4, major, minor, dim, aug, 6, maj7, m7, 7, add9, m9, maj9, quartal, quintal,
  cluster, …) and transposed by the held key. Hold several keys → the *shape you
  hold* (e.g. an octave) is applied to every note in the clip. Chords follow the
  sequencer notes all the way through until all keys are released.
- **MIDI in** (keyboard) and **MIDI out** (to other synths / DAW).
- **Sound** button: mute internal instruments (to drive external gear via MIDI out).
- **FX** button: bypass/enable the effect chain.
- **Panic**: all-notes-off everywhere and voice reset.

## Instrument

- The track can **load a VST3 instrument** (scan/browse, open its editor). If none is
  loaded, the built-in synth plays.
- **Built-in hybrid synth**: subtractive (2 osc + sub + noise, SVF filter with env),
  **FM** (operator with ratio/index/env), **physical modeling** (Karplus-Strong pluck
  / struck bar exciter) and a **formant** "choir" stage. Unison voices with detune
  & spread. Dozens of factory presets for ambient fantasy music: pads, bells, dreamy
  piano, fantasy pads, choir, ambience, harp, celesta, music box, glass, flute, …
- Save / load synth presets and an **intelligent random preset generator** (picks an
  archetype then randomizes within musically safe ranges).

## FX chain (per track)

EQ (low-cut, low shelf, mid peak, high shelf, high-cut, with presets matching
instrument types) → Unison/Ensemble → Chorus → Delay (ping-pong, tempo-synced) →
Reverb (huge ambient size). Each with on/off and knobs.

## Templates & presets

- **Presets** button: save/load the entire state (clip + settings) named after the clip.
- **Instrument template** and **FX template** dropdowns: save/load the current synth
  or effect settings.

## Pattern section

- Save recordings/clips from the sequencer into a **clip library**.
- **Select** / **Select All** clips; build a **chain** (ordered list with repeats).
- The chain is conformed to the **first clip's key, scale and BPM** (other clips are
  transposed and pitch-snapped). Key/scale/BPM/progression can be changed here too.
- Render chain into the sequencer as one large motif.

## Export

- **MIDI export** (`<Name>.mid`), **MIDI drag** (drag the clip straight into a DAW).
- **Audio export** as **MP3** (embedded encoder) or WAV, rendered offline through the
  current instrument + FX, named after the clip.

## GUI

- Scalable vector UI (zoom 50–200 %, resizable with fixed aspect) and a **Maximize**
  button. Multiple **color themes** (Elven Dusk, Frost Crystal, Ember Forge, Verdant
  Grove, Arcane Midnight, Abyssal Tide, Parchment).

## Technical constraints

- Audio thread never allocates or locks; clips are swapped via atomic `shared_ptr`.
- Recording goes through a lock-free FIFO to the message thread.
- All state (clip, library, chain, settings, theme) persists in the plugin state.
- Must compile with MSVC 2022+ (Windows) and GCC/Clang (Linux CI sanity build).
