# Arpventcha

**Ambient fantasy arpeggio & motif generator** — a Windows standalone app and VST3 instrument
for composing RPG soundtracks. Generate evocatively-named arps and motifs, play them across
chords from your MIDI keyboard, record everything you hear, chain clips into longer themes,
and export MIDI / MP3 / WAV.

### ⬇️ [Download for Windows (x64)](https://github.com/culdsteve/adventcha/releases/latest/download/Arpventcha-Windows-x64.zip)

The zip contains `Arpventcha.exe` (standalone) and `Arpventcha.vst3` (copy to
`C:\Program Files\Common Files\VST3\`). Every push is built by
[GitHub Actions](.github/workflows/windows.yml) and published to
[Releases](https://github.com/culdsteve/adventcha/releases).

![Arpventcha main window](docs/images/main-elven-dusk.png)

## 🎧 Audio demos

Rendered by the real engine (`Tools/RenderDemos.cpp`: same generator, hybrid synth, FX chain and
MP3 encoder as the plugin). The file names are the names Arpventcha generated for each clip.
Each demo has its MIDI next to it.

| # | Generated name | Demo | Instrument | Mode / Style | Key & scale | BPM |
|---|---|---|---|---|---|---|
| 1 | **Stair of the Starlit Willowmere** | [Elven harp arpeggio](docs/audio/01-Stair-of-the-Starlit-Willowmere.mp3) · [MIDI](docs/audio/01-Stair-of-the-Starlit-Willowmere.mid) | Elven Harp | Arp / Harp Sweep | D Lydian | 84 |
| 2 | **Oath of the Ashen Ashfall** | [Fantasy pad motif](docs/audio/02-Oath-of-the-Ashen-Ashfall.mp3) · [MIDI](docs/audio/02-Oath-of-the-Ashen-Ashfall.mid) | Moonwell | Motif / Arch | D Dorian | 70 |
| 3 | **Willowmere Lights** | [Music-box lullaby](docs/audio/03-Willowmere-Lights.mp3) · [MIDI](docs/audio/03-Willowmere-Lights.mid) | Music Box | Arp / Up-Down | G Major Pentatonic | 96 |
| 4 | **Requiem of the Withered Grimhold** | [Monastery choir lament](docs/audio/04-Requiem-of-the-Withered-Grimhold.mp3) · [MIDI](docs/audio/04-Requiem-of-the-Withered-Grimhold.mid) | Monastery Ahh | Motif / Falling Lament | E Harmonic Minor | 64 |
| 5 | **Procession of the Hollow Deepkeep** | [Dreamy piano question & answer](docs/audio/05-Procession-of-the-Hollow-Deepkeep.mp3) · [MIDI](docs/audio/05-Procession-of-the-Hollow-Deepkeep.mid) | Dream Keys | Motif / Question & Answer | A Natural Minor | 78 |
| 6 | **Elderglade Glissade** | [Chord-play: octave crystal arp](docs/audio/06-Elderglade-Glissade.mp3) · [MIDI](docs/audio/06-Elderglade-Glissade.mid) | Crystal Chime | Arp / Broken (chord: Octave) | C Major (Ionian) | 100 |
| 7 | **Spectral Lantern Road Chime** | [Chord-play: sus4 harp](docs/audio/07-Spectral-Lantern-Road-Chime.mp3) · [MIDI](docs/audio/07-Spectral-Lantern-Road-Chime.mid) | Silver Dulcimer | Arp / Pendulum (chord: Sus4) | F Mixolydian | 92 |
| 8 | **Orbit of the Nightbound Deepkeep** | [Dragon's lair cascade](docs/audio/08-Orbit-of-the-Nightbound-Deepkeep.mp3) · [MIDI](docs/audio/08-Orbit-of-the-Nightbound-Deepkeep.mid) | Dragon's Breath | Arp / Cascade | E Phrygian Dominant | 88 |
| 9 | **Lattice of the Blooming Elderglade** | [Starlight bells (half speed)](docs/audio/09-Lattice-of-the-Blooming-Elderglade.mp3) · [MIDI](docs/audio/09-Lattice-of-the-Blooming-Elderglade.mid) | Starlight Bells | Arp / Sparkle | B Elven (Lydian b7) | 110 |
| 10 | **Omen of the Sunken Throne** | [Wanderer's flute in 6/8](docs/audio/10-Omen-of-the-Sunken-Throne.mp3) · [MIDI](docs/audio/10-Omen-of-the-Sunken-Throne.mid) | Shepherd Flute | Motif / Wanderer | D Celtic (Hexatonic) | 100 |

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

**Sequencer / piano roll** (one polyphonic instrument track)
- Select (marquee, move, resize), Draw, Paint (single-note paint), Erase, Select All / None,
  Delete, Duplicate, snap (1/4 … 1/32, triplets, off), zoom, Alt+wheel velocity.
- Quantize, Humanize, **Lengths**, **Slide** (random left/right), **Scatter** (random up/down in
  scale), and ← → ↑ ↓ arrow buttons. MIDI is quantized to grid by default.
- Shows Note, Key, Scale, Sig, BPM and a clickable **chord progression lane**; all editable.
- Undo / Redo (Ctrl+Z / Ctrl+Y).

**Performance**
- **Play arp as chord**: hold a key → every sequencer note becomes the chosen chord (43 types:
  dyads, octave, power, sus2/sus4, triads, 6ths, 7ths, 9ths, 11ths, quartal, quintal, clusters,
  mystic, …) transposed to your key, until you release. Hold several keys → your held shape
  (e.g. an octave) is applied to each note. Chords drawn in the sequencer play polyphonically.
- **Loop** / **Single** playback, **Speed** knob, MIDI in (keyboard) and MIDI out.
- **Record** captures everything you hear: your keyboard + the arp/motif + chord-mode notes.
- **Sound** (instrument on/off for MIDI-out use), **FX** on/off, **Panic**.

**Sound**
- Built-in **hybrid synth**: subtractive (2 osc + sub + noise, unison up to 7 voices, SVF filter
  with envelope), 2-op **FM** with feedback, **physical modeling** (Karplus-Strong string + struck
  bar), and a **formant choir**. 45 factory presets (pads, fantasy pads, bells, dreamy piano, choir,
  ambience, harps, music box, flutes, strings, drones) + **intelligent random preset generator**.
- Or load any **VST3 instrument** on the track (scan / browse / open its editor).
- FX: **EQ** with presets matched to instrument types, **Unison** ensemble, **Chorus**,
  tempo-synced ping-pong **Delay**, **Reverb** with pre-delay.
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
| ![FX](docs/images/fx-frost-crystal.png) | ![Synth](docs/images/synth-arcane-midnight.png) |
| ![Patterns](docs/images/patterns-ember-forge.png) | ![Instrument](docs/images/instrument-parchment.png) |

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
| `Source/Engine/` | Music theory, clip model, generator, names, transforms, real-time player (chord mode, recording), hybrid synth + presets, FX chain, MP3 writer, offline renderer |
| `Source/GUI/` | Themes/look-and-feel, piano roll, synth/FX/pattern/instrument panels, widgets |
| `Source/PluginProcessor.*` | Parameters, state, undo history, recording, VST3 hosting, export |
| `Source/PluginEditor.*` | Scalable main window |
| `Tools/RenderDemos.cpp` | Headless demo renderer and engine self-test |
| `ThirdParty/shine` | Embedded MP3 encoder (LGPL-2) |

## Licences

Arpventcha is built with [JUCE](https://juce.com) (GPLv3 / commercial) and the VST3 SDK it
bundles; MP3 export uses [shine](https://github.com/toots/shine) (LGPL-2, see
`ThirdParty/shine/COPYING`). Distributing binaries requires complying with those licences.
