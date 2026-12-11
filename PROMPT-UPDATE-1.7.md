# Arpventcha 1.7 — Update Prompt

> Engineering prompt for the 1.7 update, on top of [`PROMPT.md`](PROMPT.md) (1.0) and the 1.1–1.6 update
> prompts. The same prompt is applied to **Bardbarian 3.5** (the Arpventcha Bardbarian edition), which
> shares this code base; only the lists of moods, grooves and phrase styles differ.

**Download (Windows x64):**
[Arpventcha-Windows-x64.zip](https://github.com/culdsteve/arpventcha/releases/latest/download/Arpventcha-Windows-x64.zip)

---

## Role

Same senior audio-software engineer (C++17, JUCE 8, VST3, MIDI, DSP). Keep every existing feature. The
audio thread stays lock-free and allocation-free. The headless render tool keeps using the same engine.

## 1. Random Preset button for the hosted VST3 (both apps)

- In the **Instrument (VST3)** tab, next to the instrument-template box: a **Random Preset** button
  with a **lock** right next to it.
- **Random Preset** picks a random preset of the loaded VST3 instrument:
  - if the plugin has its own programs (`getNumPrograms() > 1`), a random program that is **not** the
    current one;
  - otherwise a random `.vstpreset` for that plugin from the standard VST3 preset folders
    (`<root>/<vendor>/<plugin>/…`, sub-folders included; the plugin folder name is matched loosely and
    any vendor folder is accepted when the vendor name differs) or from the plugin bundle
    (`Contents/Resources`), never the file loaded last.
    Roots: Windows `Documents\VST3 Presets`, `%APPDATA%\VST3 Presets`, `%PROGRAMDATA%\VST3 Presets`;
    macOS `~/Library/Audio/Presets`, `/Library/Audio/Presets`; Linux `~/.vst3/presets`,
    `/usr/share/vst3/presets`, `/usr/local/share/vst3/presets`.
  - The change is made under the hosted-plugin lock (never while the audio thread is inside the
    plugin). The status line names the preset; if there is nothing to pick it says so.
  - The button is greyed out while the built-in synth is in use.
- **The lock** (key `vstPreset`, saved with the other locks in the session and in generator templates):
  - **unlocked** (default): every roll of the **big dice** also picks a random preset of the loaded
    VST3 (the status line adds `VST3 preset: <name>`). A dice roll with a bar selected leaves the
    instrument alone, as before.
  - **locked**: the dice keep the VST3's current preset.

## 2. Three new generator modes: Theme, Groove, Phrase (both apps)

The **mode** dropdown (above the style dropdown) becomes **Arpeggio, Motif, Theme, Groove, Phrase**.
The dropdown below it lists the styles of the chosen mode; for **Theme** it lists **moods**.
All three are deterministic for a seed, respect density / range / length / section / rest / loop end /
note length / bass / bar select / inversions / variations exactly like Arpeggio and Motif, and stay in
the clip's key and scale except where a mood asks for chromatic colour.

### Theme — a melody in a mood

- A memorable one-bar idea (two bars at 8+ bars), stated and developed as **A A′ B A″**: A′ is the
  idea moved by the mood's sequence step, B a contrasting idea (other rhythm, inverted contour, higher),
  A″ the idea again ending on a held tonic chord tone (the cadence). Two-bar clips: A A″.
- Notes on the beats land on chord tones of the bar's chord; the mood shapes everything else.
- **Moods (Arpventcha):** **Relaxing, Mysterious, Spooky, Suspense, Whimsical, Nostalgic, Scary,
  Happy, Sad.** (Bardbarian: **Battle, Respite, Noble**.)
- Each mood defines: rhythm cells (light / busy, by density), contour (arch, rise, fall, wave, pulse,
  zigzag, sigh), stepwise vs. leaps, chromatic approach / neighbour notes, tritone leaps, register,
  velocity / spread / downbeat accent / crescendo, articulation (staccato … legato), swing, breaths at
  phrase ends, and an accompaniment under the melody, gated by density:
  pad, open fifths, pulsing eighths, tritone drone, low semitone clusters, oom-pah, broken chord.

  | Mood | Character | Accompaniment | Scales it suggests | BPM |
  |---|---|---|---|---|
  | Relaxing | slow, legato, stepwise wave, soft | pad | Major Pentatonic, Lydian, Major, Yo | 64–84 |
  | Mysterious | zig-zag fourths, a hint of chromatics | open fifths | Dorian, Hirajoshi, Whole Tone, Egyptian, Phrygian | 70–96 |
  | Spooky | high plucked falling notes, tritones, chromatic slips | tritone drone | Hungarian Minor, Harmonic Minor, Whole Tone, Double Harmonic | 84–112 |
  | Suspense | pulsing ostinato with semitone neighbours, climbing a step every statement, crescendo | pulsing eighths | Phrygian, Natural Minor, Harmonic Minor | 96–124 |
  | Whimsical | bouncy staccato, dotted skips, big leaps, grace notes, swing | oom-pah | Lydian, Major, Mixolydian, Lydian Augmented | 104–132 |
  | Nostalgic | sighs: a leap up, a gentle fall onto the chord | broken chord | Mixolydian, Major, Dorian, Major Pentatonic | 72–92 |
  | Scary | low, sudden accents, clusters, tritones, long silences | low clusters | Locrian #2, Phrygian Dominant, Hungarian Minor, Dragon | 60–88 |
  | Happy | bright and high, climbing through the chord, light swing | oom-pah | Major, Major Pentatonic, Mixolydian, Lydian | 112–138 |
  | Sad | slow falling lines and sighs, quiet | pad | Natural Minor, Harmonic Minor, Dorian, Melodic Minor | 58–78 |

- **Picking a mood** in the dropdown (or the dice landing on Theme) also applies the mood's context:
  one of its scales, a tempo in its range and one of its progressions — each **unless locked**
  (scale / BPM / progression locks). The status line shows the mood, its description, scale and BPM.
- The export / file name carries the mood after the song type: `G Major Pentatonic 72bpm Relaxing - Name`.

### Groove — a rhythmic riff on the chord roots

- A one-bar riff of sixteenth steps, repeated on each bar's chord (root, third, fifth, seventh,
  octave, octave below, scale steps, chord stabs, ties, ghost notes), with swing where the groove
  asks for it, a sixteenth fill into every 4th bar, accents by position, and density thinning the weak
  hits only (the downbeat and accented hits always play). Range adds octave jumps.
- **Grooves (Arpventcha):** Four on the Floor, Offbeat Skank, Syncopated Funk, Broken Beat, Shuffle,
  Tresillo, Half-Time, Pulse Ostinato. (Bardbarian: War March, Gallop Groove, Shield Stomp, Tavern Jig,
  Siege Engine, Forge Hammer.)

### Phrase — whole melodic sentences with cadences

- Lines with a start and an end degree, the contour as a bump on the path, ending on a held chord tone
  with a breath after it.
- **Phrase styles (Arpventcha):** Question & Reply (2 bars to the fifth, answered by a reply that starts
  the same and comes home), Sentence (idea, idea a step up, busier continuation to a cadence: 1+1+2),
  Rising Line, Falling Line, Long Breath (one legato 4-bar phrase), Sequence (a figure a step lower
  every bar, then a cadence), Echo Phrase (call, then its echo an octave up and softer), Ballad Period
  (4-bar question, 4-bar answer). (Bardbarian: Herald's Call, Bard's Verse, Oath, Lament,
  Rallying Cry, Saga Line.)

### Everywhere else

- The **dice** pick among all five modes (Arpeggio stays the most likely), then a style / mood (each
  unless locked); the Batch dice do the same. Old sessions and templates (mode 0 / 1) load unchanged;
  unknown mode numbers fall back to Arpeggio.
- Style tooltips describe the selected mood / groove / phrase style.

## 3. Docs, tests & download

- Self-tests: the five modes and their style lists; the dice reach every mode; every Theme / Groove /
  Phrase style writes notes inside the clip at 1, 2, 4 and 8 bars, deterministically; every mood
  suggests one of its own scales, a tempo in its range and a valid progression; moods without chromatic
  colour stay in the scale; Happy is higher, louder and busier than Sad; a groove repeats bar after bar
  and starts every bar on its chord's root; a phrase ends on a held chord tone; the export name carries
  the mood; the random-preset folder search finds `<vendor>/<plugin>` presets (sub-folders too, loose
  plugin-name match) and nothing else; the random program is always a different one and every other one
  is reachable.
- New audio demos: one Theme per mood, a Groove and a Phrase (rendered by CI, attached to the release).
- README / release notes; versions Arpventcha 1.7, Bardbarian 3.5; Windows download links.
