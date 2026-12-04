# Arpventcha

**Ambient fantasy arpeggio & motif generator** — a Windows standalone app and VST3 instrument
for composing RPG soundtracks. Generate evocatively-named arps and motifs, play them across
chords from your MIDI keyboard, record everything you hear, chain clips into longer themes,
and export MIDI / MP3 / WAV.

### ⬇️ [Download for Windows (x64)](https://github.com/culdsteve/arpventcha/releases/latest/download/Arpventcha-Windows-x64.zip)

The zip contains `Arpventcha.exe` (standalone) and `Arpventcha.vst3` (copy to
`C:\Program Files\Common Files\VST3\`). Every push is built by
[GitHub Actions](.github/workflows/windows.yml) and published to
[Releases](https://github.com/culdsteve/arpventcha/releases).

![Arpventcha main window](docs/images/main-elven-dusk.png)

![Left Hand tab](docs/images/left-hand-tab.png)

## ✨ New in 1.2

Spec: [`PROMPT-UPDATE-1.2.md`](PROMPT-UPDATE-1.2.md).

- **Left Hand** tab: a second, matching part. It follows the same rules as the right hand
  (Arp / Motif, style, **Density**, **Range**, **Rest**, **Octave** (default −1), **Play As
  Chord**), is generated from the right hand's key, scale, chords, tempo and length, and
  regenerates with it (🔒 to keep it). Pick its own **synth preset** or its own **VST3**.
  A **RIGHT / LEFT** switch in the toolbar chooses which hand the sequencer edits; the other
  hand shows faintly behind. MIDI out: right hand channel 1, left hand channel 2.
- **What you hear is what you export**: MIDI, MP3, WAV, drag-to-DAW and batch files now contain
  the **chords from Play Arp As Chord**, the **strum**, octave and gate (two MIDI tracks, one per
  hand). **Recording keeps the strum** too (Rec Quantize snaps the chord, not each strummed note).
- **Play button fixed with Play Arp As Chord**: Play now plays every note as the chord; Record
  starts the transport and records the chords.
- **Rest** knob (random rests, seeded) and **Loop End** knob (default 1/4 bar, up to a whole bar)
  that empties the end of the last bar so delay / echo / reverb tails ring out.
- **Velocity / Gate lanes** get a 🔒 lock and a 🎲 randomise button; the big Dice re-rolls them
  unless locked.
- **Instrument templates** save both hands: built-in presets *or* VST3 instruments **with their
  current patch / preset state**. One click to load the whole setup (Synth or Instrument tab).
- **Batch** tab: number of files (1–100), file type (MIDI, MP3, WAV and combinations), *Dice each
  file*, output folder, **Generate** (runs in the background, cancellable).
- **Export key & octave** for every export, and file names that start with key, scale and tempo:
  `D Lydian 90bpm - Moonlit Elderglade Lullaby.mid`.
- **Click anywhere in the sequencer** to move the playhead there (any tool). **Letter labels** on
  every note. **Octave up / down** transpose buttons (fat arrows).
- **Icons**: universal ▶ ■ ● transport, trash can (Delete), eraser, paint brush, pencil, speaker
  (Sound, crossed out when off), skull & crossbones (Panic), square (Maximize), keyboard (Key),
  clock (Time signature). *Clear All* is now **Clear**.

## ✨ New in 1.1

Spec: [`PROMPT-UPDATE-1.1.md`](PROMPT-UPDATE-1.1.md).

- **Strum** dropdown with 13 strum types (Down, Up, Down-Up, Up-Down, Random, Inside Out,
  Outside In, Harp Glide, Lazy Drag, Swell, Rake, Flam) + **Strum** knob (0 ms – 2 s) and
  **Vary** knob for human timing / velocity variation.
- **Keyboard plays the arp**: with *Play Arp As Chord* off, holding a key plays the arp/motif
  at that key; hold several keys to play it on each of them.
- **Restart on release** toggle: letting go of the keys sends the motif back to its start.
- **Octave** knob (−3 … +3).
- **Velocity & Gate lanes** under the piano roll: click-drag across to paint values, or click a
  single stem to set just that note.
- **Click the ruler or empty grid to move the playhead**; Play resumes from there.
  **Stop** pauses, **Stop twice** jumps back to the beginning.
- **Recording shows notes live** as ghost notes while you play. New **LOOP REC** and
  **OVERDUB** modes.
- **Clear**, **Import MIDI** (button or drag a `.mid` onto the window), and picture
  **undo / redo** arrow buttons.
- **Mixer** tab: rumble cut, bass mono, dynamic harshness tamer, de-esser, smooth highs,
  compressor, warmth and a look-ahead limiter, plus 10 presets to stop clipping and avoid
  ear fatigue.
- **Echo**: tape echo in the FX chain with wow & flutter and darkening, saturated repeats.
- The project moved to [`culdsteve/arpventcha`](https://github.com/culdsteve/arpventcha).

## 🎧 Audio demos

Rendered by the real engine (`Tools/RenderDemos.cpp`: same generator, hybrid synth, FX chain and
MP3 encoder as the plugin). The file names are the names Arpventcha generated for each clip.
Each demo has its MIDI next to it.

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
| 17 | **Elderglade Spiral** | [Two hands: harp over felt piano](docs/audio/17-D-Lydian-84bpm-Elderglade-Spiral.mp3) · [MIDI, 2 tracks](docs/audio/17-D-Lydian-84bpm-Elderglade-Spiral.mid) | Elven Harp + LH Felt Lullaby Piano | Arp / Up-Down | D Lydian | 84 | Left hand (Arp / Up, Octave -1) + right hand, Rest 10%, Loop End 1/4 |
| 18 | **Runic Serenade** | [Chord mode from Play + Down strum](docs/audio/18-A-Dorian-76bpm-Runic-Serenade.mp3) · [MIDI, 2 tracks](docs/audio/18-A-Dorian-76bpm-Runic-Serenade.mid) | Silver Dulcimer + LH Warm Hearth Pad | Motif / Arch (chord: Sus2) | A Dorian | 76 | Play As Chord (Sus2) from the Play button, Strum Down 120 ms, LH chords (5th) |
| 19 | **Lattice of the Feywild Aerie** | [Rests + loop end + tape echo tails](docs/audio/19-G-Major-Pentatonic-92bpm-Lattice-of-the-Feywild-Aerie.mp3) · [MIDI, 2 tracks](docs/audio/19-G-Major-Pentatonic-92bpm-Lattice-of-the-Feywild-Aerie.mid) | Music Box + LH Moonwell | Arp / Sparkle | G Major Pentatonic | 92 | Rest 35%, Loop End 1/2 bar so the echo rings out |
| 20 | **Duskforged Deepkeep Spiral** | [Export key E, octave +1](docs/audio/20-E-Natural-Minor-88bpm-Duskforged-Deepkeep-Spiral.mp3) · [MIDI, 2 tracks](docs/audio/20-E-Natural-Minor-88bpm-Duskforged-Deepkeep-Spiral.mid) | Crystal Chime + LH Rhodes of Rivendale | Arp / Broken | E Natural Minor | 88 | Generated in A minor, exported in E (+1 octave): file name says E |

Demos 11–16 show the 1.1 features (strum, tape echo, keyed playback, mixer presets).
Demos 17–20 show 1.2: **both hands** (right hand + matching left hand with its own instrument),
chord mode played from the Play button with strum, rests + loop end letting the echo ring out, and
export key / octave. Their files are named the 1.2 way (key, scale, tempo first) and their MIDI
files have **two tracks** (right hand, left hand) with the chords and strums baked in. Every demo
runs through the new **Mixer** (default preset *Ear-Safe Ambient*) and is mastered with 2 dB of
headroom so MP3 playback never clips (true peak ≤ −0.8 dBTP, about −12 LUFS).

A player page with all demos is in [`docs/index.html`](docs/index.html) (enable GitHub Pages on
`/docs` to host it).

## Features

**Generation**
- *Arp* styles: Up, Down, Up-Down, Down-Up, Converge, Cascade, Broken, Pendulum, Random Walk,
  Sparkle, Harp Sweep, Ostinato Pedal. *Motif* styles: Rising Call, Falling Lament, Arch, Wave,
  Question & Answer, Ostinato, Drone Bells, Wanderer.
- 23 scales/modes (Lydian, Dorian, Hirajoshi, Hungarian minor, "Elven" Lydian b7, "Dragon"
  Neapolitan minor, …), 10 time signatures, roman-numeral chord progressions.
- **Density**, **Range**, **Speed** and **Length** knobs. Density and range reshape the *same*
  idea (seeded), so turning the knob adds or removes notes rather than re-rolling.
- **Random mood-matched names** for every arp/motif ("Moonlit Elderglade Lullaby",
  "Ashen Throne Procession", …). The name is shown on the main screen and used as the file name
  for MIDI, MP3, WAV and preset export.
- 🎲 **Dice** randomizes every unlocked setting. Every generator control has a 🔒 lock.
- **Variation** button: in-scale mutation of the current clip.

**Sequencer / piano roll** (two polyphonic tracks: right hand and left hand)
- Select (marquee, move, resize), Draw, Paint (single-note paint), Erase, Select All / None,
  Delete, Duplicate, snap (1/4 … 1/32, triplets, off), zoom, Alt+wheel velocity.
- Quantize, Humanize, **Lengths**, **Slide** (random left/right), **Scatter** (random up/down in
  scale), and ← → ↑ ↓ arrow buttons. MIDI is quantized to grid by default.
- Shows Note, Key, Scale, Sig, BPM and a clickable **chord progression lane**; all editable.
- **Velocity** and **Gate** lanes (paint by dragging, or click one stem).
- Click anywhere in the sequencer to move the playhead; letter labels on every note;
  octave up / down buttons; RIGHT / LEFT hand switch.
- **Clear**, **Import MIDI** (button or drag-and-drop).
- Undo / Redo arrow buttons (Ctrl+Z / Ctrl+Y).

**Performance**
- **Play arp as chord**: hold a key → every sequencer note becomes the chosen chord (43 types:
  dyads, octave, power, sus2/sus4, triads, 6ths, 7ths, 9ths, 11ths, quartal, quintal, clusters,
  mystic, …) transposed to your key, until you release. Hold several keys → your held shape
  (e.g. an octave) is applied to each note. Chords drawn in the sequencer play polyphonically.
- With chord play **off**, held keys play the arp/motif at the key(s) you hold.
- **Strum** (13 types, 0 ms – 2 s, Vary), **Octave** (−3 … +3), **Restart on release**.
- **Loop** / **Single** playback, **Speed** knob, MIDI in (keyboard) and MIDI out.
- **Record** captures everything you hear (arp/motif, keyed and chord-mode notes), shown live
  while recording, with **Loop Rec** and **Overdub** modes.
- **Stop** pauses; press again to return to the beginning.
- **Sound** (instrument on/off for MIDI-out use), **FX** on/off, **Panic**.

**Sound**
- Built-in **hybrid synth**: subtractive (2 osc + sub + noise, unison up to 7 voices, SVF filter
  with envelope), 2-op **FM** with feedback, **physical modeling** (Karplus-Strong string + struck
  bar), and a **formant choir**. 45 factory presets (pads, fantasy pads, bells, dreamy piano, choir,
  ambience, harps, music box, flutes, strings, drones) + **intelligent random preset generator**.
- Or load any **VST3 instrument** on either hand (scan / browse / open its editor).
- FX: **EQ** with presets matched to instrument types, **Unison** ensemble, **Chorus**,
  tempo-synced ping-pong **Delay**, tape **Echo** (wow & flutter), **Reverb** with pre-delay.
- **Mixer**: rumble cut, bass mono, harshness tamer, de-esser, smooth highs, compressor, warmth,
  look-ahead limiter; 10 presets (Transparent Safety, Gentle Glue, Ear-Safe Ambient, Soft & Warm,
  Crystal Bell Tamer, Headphone Comfort, Wide Cinematic, Loud & Safe, Choir Smoother,
  Lo-Fi Cassette Calm).
- **Instrument** and **FX template** dropdowns; synth preset save/load; whole-state **Presets**.

**Patterns**
- Library of saved clips and recordings with **Select** / **Select All**, a **chain** with
  repeats, and key/scale/BPM/progression controls. The chain is conformed to the first clip's
  key, scale and BPM, then built into the sequencer as one long motif.

**GUI**
- Scalable (50–200 %, free resize) with a **Maximize** button.
- 8 colour themes: Elven Dusk, Frost Crystal, Ember Forge, Verdant Grove, Arcane Midnight,
  Abyssal Tide, Shadowfell, Parchment.

| | |
|---|---|
| ![FX](docs/images/fx-frost-crystal.png) | ![Mixer](docs/images/mixer-abyssal-tide.png) |
| ![Patterns](docs/images/patterns-ember-forge.png) | ![Instrument](docs/images/instrument-parchment.png) |
| ![Synth](docs/images/synth-arcane-midnight.png) | |

## Building

Requires CMake ≥ 3.22 and a C++17 compiler (MSVC 2022 or newer on Windows). JUCE 8.0.4 is fetched
automatically.

```bash
cmake -S . -B build -DARPV_BUILD_RENDER_TOOL=ON
cmake --build build --config Release
# outputs: build/Arpventcha_artefacts/Release/{Standalone,VST3}
build/ArpventchaRender_artefacts/Release/ArpventchaRender --selftest   # engine tests
build/ArpventchaRender_artefacts/Release/ArpventchaRender docs/audio    # re-render demos
```

## Project layout

| Path | Contents |
|---|---|
| `PROMPT.md` | The build prompt/spec this code was written from |
| `PROMPT-UPDATE-1.1.md` | The 1.1 update prompt (strum, keyed playback, lanes, recording modes, mixer, echo) |
| `PROMPT-UPDATE-1.2.md` | The 1.2 update prompt (left hand, baked exports, rest / loop end, batch, export key, icons) |
| `Source/Engine/` | Music theory, clip model, generator, names, transforms, real-time player (keyed / chord mode, strum, recording), mixer, hybrid synth + presets, FX chain, MP3 writer, offline renderer |
| `Source/GUI/` | Themes/look-and-feel, piano roll, synth/FX/pattern/instrument/left-hand/batch panels, icon widgets |
| `Source/PluginProcessor.*` | Parameters, state, undo history, recording, VST3 hosting, export |
| `Source/PluginEditor.*` | Scalable main window |
| `Tools/RenderDemos.cpp` | Headless demo renderer and engine self-test |
| `ThirdParty/shine` | Embedded MP3 encoder (LGPL-2) |

## Licences

Arpventcha is built with [JUCE](https://juce.com) (GPLv3 / commercial) and the VST3 SDK it
bundles; MP3 export uses [shine](https://github.com/toots/shine) (LGPL-2, see
`ThirdParty/shine/COPYING`). Distributing binaries requires complying with those licences.
