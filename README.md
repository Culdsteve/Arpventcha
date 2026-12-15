# Arpventcha

**Ambient fantasy arpeggio & motif generator** — a standalone app and VST3 instrument for Windows,
macOS and Linux, and an app for Android phones and tablets, for composing RPG soundtracks. Generate evocatively-named arps and motifs, play them across
chords from your MIDI keyboard, record everything you hear, chain clips into longer themes,
and export MIDI / MP3 / WAV.

#**Mac, big-button mobile layout (just the app):** https://github.com/culdsteve/arpventcha/releases/latest/download/Arpventcha-Mobile-macOS.zip

## 🌐 [Arpventcha Web: open it in your browser (iPhone, Android, any computer)](https://culdsteve.github.io/Arpventcha/)
Nothing to install: the generator (all modes including Song), bass, counter melody, the built-in synth with
its presets, and MIDI / MP3 / WAV export, in a web page. On iPhone, *Share → Add to Home Screen*.
It cannot host VST3 / AUv3 plugins or run inside StudioPort. See [Web/README.md](Web/README.md).

## ⚔️ [Final Battle Story: a sister web app](https://culdsteve.github.io/Arpventcha/final-battle-story/)

Thirteen music styles, each learned from one of the example MIDI files (tempo, metres, key, form, instruments,
rhythms, harmony): Title, Map, Explore, Tutorial, Character, Team, Barracks, Shop, Nostalgia, Battle 1, Battle 2,
Climax and Fanfare. It composes whole pieces in the form of the example with Arpventcha's and Bardbarian's
instruments. See [FinalBattleStory/README.md](FinalBattleStory/README.md).

## 🎻 [Baroque Fantasy: baroque music with a touch of fantasy](https://culdsteve.github.io/Arpventcha/baroque-fantasy/)

Preludes, inventions, dances (minuet, gavotte, bourrée, sarabande, gigue, courante), a chaconne, an air, a
toccata and a concerto, built from the harmonic patterns of the period, with magical arpeggios running through
every piece, on its own synth (Arcana). See [BaroqueFantasy/README.md](BaroqueFantasy/README.md).

## ⬇️ [Download for Windows (x64)](https://github.com/culdsteve/arpventcha/releases/latest/download/Arpventcha-Windows-x64.zip)
### 🍎 [Download for macOS (Universal: Apple silicon + Intel)](https://github.com/culdsteve/arpventcha/releases/latest/download/Arpventcha-macOS-Universal.zip)
### 📱 [Download for Android (phones & tablets, Android 7.0+)](https://github.com/culdsteve/arpventcha/releases/latest/download/Arpventcha-Android.apk)

**Android:** open the link on your phone, then open the downloaded `Arpventcha-Android.apk`. The first
time, Android asks you to allow your browser to *install unknown apps*: allow it and tap *Install*.
The app is not from the Play Store. If a newer build will not install over an older one, uninstall the
old one first. VST3 instruments only run on the desktop; on Android Arpventcha plays its built-in
Hybrid Synth. Plug in a USB MIDI keyboard, or pair a Bluetooth one, and choose it under
*Generator → Audio / MIDI Settings*.

The Mac zip contains `Arpventcha.app`, `Arpventcha.vst3` and the Audio Unit `Arpventcha.component`
(Logic Pro / GarageBand). It is not signed with an Apple Developer ID, so the first time macOS blocks it:
run `xattr -dr com.apple.quarantine` on each file you installed, or use *System Settings → Privacy &
Security → Open Anyway*. Step-by-step instructions are in the `README.txt` inside the zip.

The zip contains `Arpventcha.exe` (standalone) and `Arpventcha.vst3` (copy to
`C:\Program Files\Common Files\VST3\`). Every push is built by
[GitHub Actions](.github/workflows/windows.yml) and published to
[Releases](https://github.com/culdsteve/arpventcha/releases).

![Arpventcha main window](docs/images/main-elven-dusk.png)

## 🎼 New in 1.11: Counter melody, Song mode, bass instruments, export progress

Spec: [`PROMPT-UPDATE-1.11.md`](PROMPT-UPDATE-1.11.md).

- **Counter**: a counter melody that answers the melody (it moves where the melody holds, mostly in
  contrary motion, below it) on its own instrument; drawn in its own colour. MIDI export writes
  `... Counter.mid` and `... All Parts.mid` (melody ch 1, bass ch 2, counter ch 3) as well.
- **Bass instrument**: by default the bass plays on the melody's instrument (*Same as melody*, also a loaded
  VST3 / AUv3); pick Double Bass (pizz.), Bowed Double Bass, Low Strings, Cello Section, Warm Sub Bass,
  Tuba & Low Brass, Bass Harp, Fretless Bass... to give it its own.
- **Song** (in the Arpeggio / Motif / Theme / Groove / Phrase drop-down) uses the same moods as Theme; the
  form (Ballad, Hero's Journey, Short Song, Lullaby, Epic Saga, Rondo) comes from the seed. One main theme returns in every chorus (lightly varied), the verse
  opens with the motif a third lower, the bridge contrasts, the ending lands on a long tonic. Melody, bass
  and counter take turns: bass alone, melody alone, counter + bass, all three only in the big choruses.
  Theme and Song switch Bass and Counter on.
- **30 new presets** (Guitar, Woodwind & Brass, Bass, World, more strings and choirs); every guitar,
  harp and pluck preset is softer (−15 dB).
- **Export progress bar** under Save / Cancel, and an **MP3+MIDI** button that saves both.
- **Plug-in scan in StudioPort**: Scan for VST3 searches around Arpventcha's own plug-in folder and the
  host's storage, follows links, and reports plug-ins found but not loadable (Intel-only, Windows-only...),
  AU `.component` and VST2 `.vst` files. Load .vst3 opens the in-window browser.

## 📱 New in 1.10: Scan for AUv3, VST3 scan for iPhone / iPad

Spec: [`PROMPT-UPDATE-1.10.md`](PROMPT-UPDATE-1.10.md).

- **📱 New: Arpventcha for iPhone / iPad** ([`Arpventcha-iOS.ipa`](https://github.com/culdsteve/arpventcha/releases/latest/download/Arpventcha-iOS.ipa)):
  the native app scans the AUv3 synths installed on the device the way AUM and Cubasis do, plays the
  generated MIDI through them and opens their own screens. Unsigned: install it with Sideloadly or AltStore.
- **AUv3 instruments are found again** on iPhone / iPad: the scan asks the system's AUv3 registry (the list
  AUM shows) and waits for the app extensions to register.
- **Scan for AUv3...** replaces *Load AUv3...* and *Load AUv3 using AUM...*: it scans the iPhone, iPad or Mac
  for AUv3 instruments, opens a menu grouped by maker, and adds them to the instrument list.
- **VST3 scan on iPhone / iPad**: in the mobile layout (and on iPhone / iPad) **Scan for VST3...** searches
  inside the page, also through the iPhone / iPad file structure (Files › On My iPhone / iPad, shared Files
  storage, iCloud Drive, app Documents) and on the Mac iCloud Drive and the folders of iPhone / iPad apps.
  The desktop layout keeps the usual Scan / Manage VST3 window. **Load .vst3 File...** accepts a folder to scan, and remembers it.

## 📱 New in 1.8: the mobile layout

Spec: [`PROMPT-UPDATE-1.8.md`](PROMPT-UPDATE-1.8.md).

![Mobile layout on a phone: Generator, SEQ and Synth pages](docs/images/mobile-portrait.png)

- **Page buttons across the top:** **Generator, SEQ, VST3, Synth, FX, Mixer, Batch**, with Play, Stop
  and Record next to them on every page.
- **Everything is as big as the screen allows.** The view is laid out at a phone-sized design width and
  scaled to fill the screen, and every button, drop-down, knob and line of text is enlarged. Pages scroll
  with a finger. Knobs, the piano roll and the keyboard keep their own drags.
- **Generator page (the main page):** several rows of everything that generates, in sections:
  - **Clip:** name, Rename, Undo / Redo, Presets, Templates.
  - **Generator:** dice, New, Variation, Section / Mode / Style with locks, instrument, Bass.
  - **Knobs:** Density, Range, Rest, Speed, Length, Loop End.
  - **Key, scale, tempo & chords.**
  - **Performance:** chord mode, restart, chord type, strum type, Loop / Single, Follow Host, the Strum /
    Vary / Octave knobs, Sound, FX, Panic.
  - **Import & export:** Import MIDI, MIDI, MP3, WAV.
- **SEQ page:** the piano roll and keyboard. Beside them (landscape) or below them (portrait) are the
  buttons that edit the notes after generation:
  - Quantize, Humanize, Lengths, Slide, Scatter, Inversion;
  - the arrows and octave up / down;
  - the tools, selection, Duplicate, Clear;
  - Bar select, grid, Fit, and the recording options;
  - a **Patterns** button that swaps in the clip library and pattern chain.
- **VST3, Synth, FX, Mixer, Batch pages:** the same panels as the desktop tabs, rearranged into big rows.
- **Export works like Import:** MIDI, MP3 and WAV export (and the chain export and the Batch folder) open a
  picker where you **choose the folder**. The file gets its automatic name (`Key Scale BPM - Name`, plus
  `… Bass.mid`). The folder is remembered for next time. On Android this is the system folder picker
  (Downloads, Music, Drive …).
- **On the desktop**, the **Mobile** button next to the logo switches to the mobile layout (handy on a
  touch screen or in a small window). **Desktop Layout** on its Generator page switches back.

| Landscape phone: SEQ | Landscape phone: Generator |
|---|---|
| ![SEQ page, landscape](docs/images/mobile-seq-landscape.png) | ![Generator page, landscape](docs/images/mobile-generator-landscape.png) |

## ✨ New in 1.7

Spec: [`PROMPT-UPDATE-1.7.md`](PROMPT-UPDATE-1.7.md).

- **Three new generator modes** in the mode dropdown: **Arpeggio, Motif, Theme, Groove, Phrase**.
  - **Theme** writes a melody in a **mood**, chosen in the dropdown below:
    - The moods are **Relaxing, Mysterious, Spooky, Suspense, Whimsical, Nostalgic, Scary, Happy** and **Sad**.
    - A one-bar idea is stated and developed as A A′ B A″, ending on a cadence.
    - The mood shapes the rhythm, the contour, steps versus leaps, chromatic notes, register, dynamics, articulation, swing and breaths. It also chooses the accompaniment: pad, open fifths, pulsing eighths, tritone drone, low clusters, oom-pah or broken chord.
    - Picking a mood also sets its scale, tempo and chord progression, unless they are locked.
    - Export names carry the mood, for example `G Major Pentatonic 72bpm Relaxing - Name`.
  - **Groove** plays a one-bar riff on each chord's root, with ghost notes, swing and a fill into every 4th bar. The grooves are Four on the Floor, Offbeat Skank, Syncopated Funk, Broken Beat, Shuffle, Tresillo, Half-Time and Pulse Ostinato.
  - **Phrase** writes whole melodic sentences that end on a held chord tone. The styles are Question & Reply, Sentence, Rising Line, Falling Line, Long Breath, Sequence, Echo Phrase and Ballad Period.
  - The dice now pick among all five modes.
- **Random Preset** button with a lock, in the **Instrument (VST3)** tab:
  - The button loads a random preset of the loaded VST3 instrument. It picks one of the plugin's own programs, or a `.vstpreset` file from the standard VST3 preset folders.
  - While the lock is **open**, every roll of the **big dice** also picks a random VST3 preset, and the status line names it.
  - **Close** the lock to keep the current preset.
![Theme mode with the Relaxing mood](docs/images/theme-moods.png)
![Instrument (VST3) tab: Random Preset with its lock](docs/images/vst-random-preset.png)

- New audio examples:
  - Demos 28–36: one Theme for each mood.
  - Demo 37: a Groove.
  - Demo 38: a Phrase.

## ✨ New in 1.6

Spec: [`PROMPT-UPDATE-1.6.md`](PROMPT-UPDATE-1.6.md).

- **Inversion** button in the toolbar, right after **Scatter**. Bar 1 is the model: every other bar
  plays **bar 1's figure** (same rhythm, lengths and velocities) on **its own chord** from the
  progression lane, in a **random inversion**: root position, 1st inversion (the chord's root moves up
  an octave, so the third is lowest) or 2nd inversion (root and third up, the fifth is lowest).
  Neighbouring bars never get the same inversion, every click rolls new ones, and the status line says
  which bar got which. Everything stays in the scale and in bar 1's register; the bass follows; undoable.
- With a bar selected (**Bar select**), only that bar is rewritten; with bar 1 selected, bar 1 itself
  gets a 1st or 2nd inversion of its own chord.
- New audio example (demo 27): a clip as generated, then after the Inversion button.

## ✨ New in 1.5

Spec: [`PROMPT-UPDATE-1.5.md`](PROMPT-UPDATE-1.5.md).

- **Bar select**: a new **Bar** button in the toolbar (between **Clear** and the grid box) opens
  **All bars / Bar 1 … Bar N** (each with its chord). You can also **double-click a bar number** in the
  sequencer's bar ruler (double-click it again for all bars). The other bars are dimmed and the selected
  one is outlined.
- **While a bar is selected, only that bar changes.** The **Dice** re-rolls the generator knobs, mode,
  style, section and note length (unless locked) and re-generates just that bar with a new seed. The
  clip's key, scale, metre, tempo, progression, length, instrument, chord type and speed stay as they
  are. The **knobs**, **New**, **Variation**, **Quantize / Humanize / Lengths / Slide / Scatter**, the
  arrows, octave up / down, the velocity and gate dice, **Note length**, **Select All** and **Clear** all
  act on that bar only. Slide and the left / right arrows wrap inside the bar, and the bar's bass is
  re-generated with it. Use it to add a variation to one bar without touching the rest. Undo works as usual.

  ![Bar 3 selected: the other bars are dimmed](docs/images/bar-select.png)
- **Audio examples are back** as [release downloads](https://github.com/culdsteve/arpventcha/releases/latest):
  every build renders all demos with the real engine and attaches the MP3s and MIDI to the release
  (they are not stored in the repository). See the table below.

## ✨ New in 1.4

Spec: [`PROMPT-UPDATE-1.4.md`](PROMPT-UPDATE-1.4.md).

- **Bass** button in the toolbar, between **FX** and **Quantize**. It adds a bass line that matches the
  sequence: the chord root (from the progression lane) on every bar's downbeat, plus root / fifth /
  octave on the beats where the melody plays, kept under the melody. Bass notes are drawn in **their own
  colour** in the sequencer. While Bass is on, every new clip (New, Variation, knobs, Dice, sections,
  import, Batch) gets a fresh matching bass; switching it off removes it (both undoable). The bass plays
  through the instrument, FX and Mixer but is never chorded, strummed or recorded.
- **Bass MIDI export:** when the clip has a bass, MIDI export (button, drag-to-DAW and Batch) writes
  **two files**: the melody, and the bass with **Bass** after the name, e.g.
  `D Lydian 84bpm Intro - Spiral of the Moonlit Faewood Bass.mid`. MP3 / WAV include the bass.
- **Song type in file names:** the section (Intro, Verse, Pre-Chorus, Chorus, Bridge, Breakdown,
  Build-Up, Interlude, Outro, Ending) goes after the BPM and right before the name:
  `D Lydian 84bpm Ending - Name.mid`. "Free" adds nothing.
- **Generator templates** (top bar → **Templates**): save the current app settings **including every
  lock** (all knobs, performance, synth, FX and mixer parameters, mode / style / section, key, scale,
  time signature, BPM, progression, note length, Bass on/off, export key / octave) to
  `Documents/Arpventcha/Generator Templates/*.arpgen`, and load them back. No notes are stored; loading
  regenerates the clip with the template's settings (undoable).
- **Note length** dropdown with a 🔒 lock next to the chord progression: Free, 1/1, 1/2, 1/4., 1/4,
  1/4 T, 1/8., 1/8, 1/8 T, 1/16, 1/16 T, 1/32, Legato. It sets every note in the sequencer (and the bass)
  to that length and keeps applying to new clips; the Dice rolls it unless locked.
- The rendered MP3 demos were removed from the repository to save space; the demo MIDI files stay.

## ✨ New in 1.3

Spec: [`PROMPT-UPDATE-1.3.md`](PROMPT-UPDATE-1.3.md).

- **Song sections**: a new **Section** dropdown (with 🔒) above Arpeggio / Motif — *Free, Intro,
  Verse, Pre-Chorus, Chorus, Bridge, Breakdown, Build-Up, Interlude, Outro, Ending*. The generated
  MIDI is shaped to the section: an Intro starts thin and soft and grows in, a Chorus is dense, wide,
  loud and accented, a Build-Up goes from sparse to very dense with a crescendo, an Ending thins out
  and lands on a long tonic in the last bar, and so on. The Dice picks a section unless it is locked.
- **Pattern chain**: **+ Add Sequencer to Chain** (one click), chain **▶ Play / ■ Stop** (plays the
  chain without replacing the sequencer clip), and **Export MIDI / MP3 / WAV** of the whole chain.
- **Back to one track**: the left hand is gone (tab, RIGHT / LEFT switch, second synth / VST3,
  MIDI channel 2, second export track). The sequencer is the original single track again; 1.2
  sessions and templates still load (their left-hand parts are ignored).
- **Toolbar**: Draw, Paint, Erase, then **Select** as a mouse-pointer icon next to **Select All**
  (dotted square) and **None** (cancel symbol). The keyboard and clock icons by Key and Time
  signature are removed.

![Patterns tab with a chain built from song sections](docs/images/patterns-ember-forge.png)

## ✨ New in 1.2

Spec: [`PROMPT-UPDATE-1.2.md`](PROMPT-UPDATE-1.2.md).

- *(A left hand part was added in 1.2 and removed again in 1.3.)*
- **What you hear is what you export**: MIDI, MP3, WAV, drag-to-DAW and batch files now contain
  the **chords from Play Arp As Chord**, the **strum**, octave and gate. **Recording keeps the strum** too (Rec Quantize snaps the chord, not each strummed note).
- **Play button fixed with Play Arp As Chord**: Play now plays every note as the chord; Record
  starts the transport and records the chords.
- **Rest** knob (random rests, seeded) and **Loop End** knob (default 1/4 bar, up to a whole bar)
  that empties the end of the last bar so delay / echo / reverb tails ring out.
- **Velocity / Gate lanes** get a 🔒 lock and a 🎲 randomise button; the big Dice re-rolls them
  unless locked.
- **Instrument templates** save built-in presets *or* VST3 instruments **with their
  current patch / preset state**. One click to load the whole setup (Synth or Instrument tab).
- **Batch** tab: number of files (1–100), file type (MIDI, MP3, WAV and combinations), *Dice each
  file*, output folder, **Generate** (runs in the background, cancellable).
- **Export key & octave** for every export, and file names that start with key, scale and tempo:
  `D Lydian 90bpm - Moonlit Elderglade Lullaby.mid`.
- **Click anywhere in the sequencer** to move the playhead there (any tool). **Letter labels** on
  every note. **Octave up / down** transpose buttons (fat arrows).
- **Icons**: universal ▶ ■ ● transport, trash can (Delete), eraser, paint brush, pencil, speaker
  (Sound, crossed out when off), skull & crossbones (Panic), square (Maximize). *Clear All* is
  now **Clear**.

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

## 🎧 Audio examples

Rendered by the real generator and synth engine (`Tools/RenderDemos.cpp`). Click a demo name to play or
download its MP3. Every build renders the audio and attaches it to the
[latest release](https://github.com/culdsteve/arpventcha/releases/latest) (the MP3s are not stored in the
repository; the MIDI files are in [`docs/audio`](docs/audio)). The file names are the names Arpventcha
generated for each clip.

| # | Generated name | Demo | Instrument | Mode / Style | Key & scale | BPM | Shows |
|---|---|---|---|---|---|---|---|
| 1 | **Stair of the Starlit Willowmere** | 🔊 [Elven harp arpeggio](https://github.com/culdsteve/arpventcha/releases/latest/download/01-Stair-of-the-Starlit-Willowmere.mp3) · [MIDI](docs/audio/01-Stair-of-the-Starlit-Willowmere.mid) | Elven Harp | Arp / Harp Sweep | D Lydian | 84 | Ear-Safe Ambient mixer |
| 2 | **Oath of the Ashen Ashfall** | 🔊 [Fantasy pad motif](https://github.com/culdsteve/arpventcha/releases/latest/download/02-Oath-of-the-Ashen-Ashfall.mp3) · [MIDI](docs/audio/02-Oath-of-the-Ashen-Ashfall.mid) | Moonwell | Motif / Arch | D Dorian | 70 | Ear-Safe Ambient mixer |
| 3 | **Willowmere Lights** | 🔊 [Music-box lullaby](https://github.com/culdsteve/arpventcha/releases/latest/download/03-Willowmere-Lights.mp3) · [MIDI](docs/audio/03-Willowmere-Lights.mid) | Music Box | Arp / Up-Down | G Major Pentatonic | 96 | Ear-Safe Ambient mixer |
| 4 | **Requiem of the Withered Grimhold** | 🔊 [Monastery choir lament](https://github.com/culdsteve/arpventcha/releases/latest/download/04-Requiem-of-the-Withered-Grimhold.mp3) · [MIDI](docs/audio/04-Requiem-of-the-Withered-Grimhold.mid) | Monastery Ahh | Motif / Falling Lament | E Harmonic Minor | 64 | Ear-Safe Ambient mixer |
| 5 | **Procession of the Hollow Deepkeep** | 🔊 [Dreamy piano question & answer](https://github.com/culdsteve/arpventcha/releases/latest/download/05-Procession-of-the-Hollow-Deepkeep.mp3) · [MIDI](docs/audio/05-Procession-of-the-Hollow-Deepkeep.mid) | Dream Keys | Motif / Question & Answer | A Natural Minor | 78 | Ear-Safe Ambient mixer |
| 6 | **Elderglade Glissade** | 🔊 [Chord-play: octave crystal arp](https://github.com/culdsteve/arpventcha/releases/latest/download/06-Elderglade-Glissade.mp3) · [MIDI](docs/audio/06-Elderglade-Glissade.mid) | Crystal Chime | Arp / Broken (chord: Octave) | C Major (Ionian) | 100 | Ear-Safe Ambient mixer |
| 7 | **Spectral Lantern Road Chime** | 🔊 [Chord-play: sus4 harp](https://github.com/culdsteve/arpventcha/releases/latest/download/07-Spectral-Lantern-Road-Chime.mp3) · [MIDI](docs/audio/07-Spectral-Lantern-Road-Chime.mid) | Silver Dulcimer | Arp / Pendulum (chord: Sus4) | F Mixolydian | 92 | Ear-Safe Ambient mixer |
| 8 | **Orbit of the Nightbound Deepkeep** | 🔊 [Dragon's lair cascade](https://github.com/culdsteve/arpventcha/releases/latest/download/08-Orbit-of-the-Nightbound-Deepkeep.mp3) · [MIDI](docs/audio/08-Orbit-of-the-Nightbound-Deepkeep.mid) | Dragon's Breath | Arp / Cascade | E Phrygian Dominant | 88 | Ear-Safe Ambient mixer |
| 9 | **Lattice of the Blooming Elderglade** | 🔊 [Starlight bells (half speed)](https://github.com/culdsteve/arpventcha/releases/latest/download/09-Lattice-of-the-Blooming-Elderglade.mp3) · [MIDI](docs/audio/09-Lattice-of-the-Blooming-Elderglade.mid) | Starlight Bells | Arp / Sparkle | B Elven (Lydian b7) | 110 | Ear-Safe Ambient mixer |
| 10 | **Omen of the Sunken Throne** | 🔊 [Wanderer's flute in 6/8](https://github.com/culdsteve/arpventcha/releases/latest/download/10-Omen-of-the-Sunken-Throne.mp3) · [MIDI](docs/audio/10-Omen-of-the-Sunken-Throne.mid) | Shepherd Flute | Motif / Wanderer | D Celtic (Hexatonic) | 100 | Ear-Safe Ambient mixer |
| 11 | **Spiral of the Veiled Silent Lake** | 🔊 [Strummed harp chords (Down strum)](https://github.com/culdsteve/arpventcha/releases/latest/download/11-Spiral-of-the-Veiled-Silent-Lake.mp3) · [MIDI](docs/audio/11-Spiral-of-the-Veiled-Silent-Lake.mid) | Elven Harp | Arp / Pendulum (chord: Power + Oct) | D Dorian | 76 | Chord mode + Strum: Down 90 ms, Vary 30% |
| 12 | **Lullaby of the Morning Skyharbor** | 🔊 [Slow harp-glide rolls](https://github.com/culdsteve/arpventcha/releases/latest/download/12-Lullaby-of-the-Morning-Skyharbor.mp3) · [MIDI](docs/audio/12-Lullaby-of-the-Morning-Skyharbor.mid) | Silver Dulcimer | Motif / Arch (chord: Double Octave) | G Lydian | 66 | Chord mode + Strum: Harp Glide 900 ms |
| 13 | **Crystal Sunhollow Lights** | 🔊 [Tape-echo music box](https://github.com/culdsteve/arpventcha/releases/latest/download/13-Crystal-Sunhollow-Lights.mp3) · [MIDI](docs/audio/13-Crystal-Sunhollow-Lights.mid) | Music Box | Arp / Sparkle | C Major Pentatonic | 84 | Echo: 1/8 dot, feedback 65%, wow 50% |
| 14 | **Prophecy of the Ruined Cinderpeak** | 🔊 [Keyed motif on two keys](https://github.com/culdsteve/arpventcha/releases/latest/download/14-Prophecy-of-the-Ruined-Cinderpeak.mp3) · [MIDI](docs/audio/14-Prophecy-of-the-Ruined-Cinderpeak.mid) | Moonwell | Motif / Wave | A Natural Minor | 72 | Play-as-chord OFF, holding A + E, Octave -1 |
| 15 | **Wheel of the Moonlit Willowmere** | 🔊 [Bright bells, Crystal Bell Tamer](https://github.com/culdsteve/arpventcha/releases/latest/download/15-Wheel-of-the-Moonlit-Willowmere.mp3) · [MIDI](docs/audio/15-Wheel-of-the-Moonlit-Willowmere.mid) | Starlight Bells | Arp / Cascade (chord: Octave) | E Lydian | 96 | Mixer: Crystal Bell Tamer, Strum: Swell |
| 16 | **Old Library Stair** | 🔊 [Lo-fi cassette keys (Down-Up)](https://github.com/culdsteve/arpventcha/releases/latest/download/16-Old-Library-Stair.mp3) · [MIDI](docs/audio/16-Old-Library-Stair.mid) | Dream Keys | Arp / Broken (chord: Power (5th)) | F Dorian | 80 | Mixer: Lo-Fi Cassette Calm, Strum: Down-Up, Echo |
| 17 | **Runic Serenade** | 🔊 [Chord mode from Play + Down strum](https://github.com/culdsteve/arpventcha/releases/latest/download/17-A-Dorian-76bpm-Runic-Serenade.mp3) · [MIDI](docs/audio/17-A-Dorian-76bpm-Runic-Serenade.mid) | Silver Dulcimer | Motif / Arch (chord: Sus2) | A Dorian | 76 | Play As Chord (Sus2) from the Play button, Strum Down 120 ms |
| 18 | **Lattice of the Feywild Aerie** | 🔊 [Rests + loop end + tape echo tails](https://github.com/culdsteve/arpventcha/releases/latest/download/18-G-Major-Pentatonic-92bpm-Lattice-of-the-Feywild-Aerie.mp3) · [MIDI](docs/audio/18-G-Major-Pentatonic-92bpm-Lattice-of-the-Feywild-Aerie.mid) | Music Box | Arp / Sparkle | G Major Pentatonic | 92 | Rest 35%, Loop End 1/2 bar so the echo rings out |
| 19 | **Duskforged Deepkeep Spiral** | 🔊 [Export key E, octave +1](https://github.com/culdsteve/arpventcha/releases/latest/download/19-E-Natural-Minor-88bpm-Duskforged-Deepkeep-Spiral.mp3) · [MIDI](docs/audio/19-E-Natural-Minor-88bpm-Duskforged-Deepkeep-Spiral.mid) | Crystal Chime | Arp / Broken | E Natural Minor | 88 | Generated in A minor, exported in E (+1 octave): file name says E |
| 20 | **Spiral of the Moonlit Faewood Intro** | 🔊 [Section: Intro](https://github.com/culdsteve/arpventcha/releases/latest/download/20-D-Lydian-84bpm-Intro-Spiral-of-the-Moonlit-Faewood-Intro.mp3) · [MIDI](docs/audio/20-D-Lydian-84bpm-Intro-Spiral-of-the-Moonlit-Faewood-Intro.mid) | Elven Harp | Arp / Up-Down, Section Intro | D Lydian | 84 | Song section "Intro" (same seed as the other sections) |
| 21 | **Spiral of the Moonlit Faewood Chorus** | 🔊 [Section: Chorus](https://github.com/culdsteve/arpventcha/releases/latest/download/21-D-Lydian-84bpm-Chorus-Spiral-of-the-Moonlit-Faewood-Chorus.mp3) · [MIDI](docs/audio/21-D-Lydian-84bpm-Chorus-Spiral-of-the-Moonlit-Faewood-Chorus.mid) | Elven Harp | Arp / Up-Down, Section Chorus | D Lydian | 84 | Song section "Chorus" (same seed as the other sections) |
| 22 | **Spiral of the Moonlit Faewood Build-Up** | 🔊 [Section: Build-Up](https://github.com/culdsteve/arpventcha/releases/latest/download/22-D-Lydian-84bpm-BuildUp-Spiral-of-the-Moonlit-Faewood-BuildUp.mp3) · [MIDI](docs/audio/22-D-Lydian-84bpm-BuildUp-Spiral-of-the-Moonlit-Faewood-BuildUp.mid) | Elven Harp | Arp / Up-Down, Section Build-Up | D Lydian | 84 | Song section "Build-Up" (same seed as the other sections) |
| 23 | **Spiral of the Moonlit Faewood Ending** | 🔊 [Section: Ending](https://github.com/culdsteve/arpventcha/releases/latest/download/23-D-Lydian-84bpm-Ending-Spiral-of-the-Moonlit-Faewood-Ending.mp3) · [MIDI](docs/audio/23-D-Lydian-84bpm-Ending-Spiral-of-the-Moonlit-Faewood-Ending.mid) | Elven Harp | Arp / Up-Down, Section Ending | D Lydian | 84 | Song section "Ending" (same seed as the other sections) |
| 24 | **Spiral of the Moonlit Faewood Saga** | 🔊 [Song from sections (pattern chain)](https://github.com/culdsteve/arpventcha/releases/latest/download/24-D-Lydian-84bpm-Spiral-of-the-Moonlit-Faewood-Saga.mp3) · [MIDI](docs/audio/24-D-Lydian-84bpm-Spiral-of-the-Moonlit-Faewood-Saga.mid) | Elven Harp | Arp / Up-Down, chained sections | D Lydian | 84 | Intro, Verse x2, Chorus x2, Ending chained in the pattern chain, tape echo |
| 25 | **Runic Driftwood Shore Spiral** | 🔊 [Harp arp + Bass](https://github.com/culdsteve/arpventcha/releases/latest/download/25-A-Dorian-80bpm-Verse-Runic-Driftwood-Shore-Spiral.mp3) · [MIDI](docs/audio/25-A-Dorian-80bpm-Verse-Runic-Driftwood-Shore-Spiral.mid) · [Bass MIDI](docs/audio/25-A-Dorian-80bpm-Verse-Runic-Driftwood-Shore-Spiral-Bass.mid) | Elven Harp | Arp / Pendulum + Bass | A Dorian | 80 | Bass button: a matching bass line on the chord roots and the melody's onsets (separate Bass MIDI) |
| 26 | **Runic Driftwood Shore Spiral (bar 3 variation)** | 🔊 [Bar select: bar 3 re-rolled](https://github.com/culdsteve/arpventcha/releases/latest/download/26-A-Dorian-80bpm-Verse-Runic-Driftwood-Shore-Spiral-bar-3-variation.mp3) · [MIDI](docs/audio/26-A-Dorian-80bpm-Verse-Runic-Driftwood-Shore-Spiral-bar-3-variation.mid) · [Bass MIDI](docs/audio/26-A-Dorian-80bpm-Verse-Runic-Driftwood-Shore-Spiral-bar-3-variation-Bass.mid) | Elven Harp | Arp / Pendulum + Bass | A Dorian | 80 | Bar select: the clip, then the same clip with only bar 3 re-generated by the dice; bars 1, 2 and 4 unchanged |
| 27 | **Opaline Spiral (inversions)** | 🔊 [Inversion button](https://github.com/culdsteve/arpventcha/releases/latest/download/27-D-Lydian-84bpm-Verse-Opaline-Spiral-inversions.mp3) · [MIDI](docs/audio/27-D-Lydian-84bpm-Verse-Opaline-Spiral-inversions.mid) · [Bass MIDI](docs/audio/27-D-Lydian-84bpm-Verse-Opaline-Spiral-inversions-Bass.mid) | Silver Dulcimer | Arp / Up-Down + Bass | D Lydian | 84 | Inversion: the clip as generated, then after the Inversion button (bar 1's figure on every chord: bar 2 1st, bar 3 2nd, bar 4 root) |
| 28 | **Elderglade Hymn** | 🔊 [Theme: Relaxing](https://github.com/culdsteve/arpventcha/releases/latest/download/28-G-Major-Pentatonic-72bpm-Relaxing-Elderglade-Hymn.mp3) · [MIDI](docs/audio/28-G-Major-Pentatonic-72bpm-Relaxing-Elderglade-Hymn.mid) | Felt Lullaby Piano | Theme / Relaxing | G Major Pentatonic | 72 | Theme mode, mood Relaxing: Slow, legato and stepwise in the middle register, soft dynamics over a warm pad (Major Pentatonic, 72 BPM, I ii I ii) |
| 29 | **Dreaming Serenade** | 🔊 [Theme: Mysterious](https://github.com/culdsteve/arpventcha/releases/latest/download/29-D-Dorian-73bpm-Mysterious-Dreaming-Serenade.mp3) · [MIDI](docs/audio/29-D-Dorian-73bpm-Mysterious-Dreaming-Serenade.mid) | Koto Mist | Theme / Mysterious | D Dorian | 73 | Theme mode, mood Mysterious: Zig-zagging fourths, a hint of chromatic colour and long open fifths underneath (Dorian, 73 BPM, i VII i VII) |
| 30 | **Dirge of the Iron Ashfall** | 🔊 [Theme: Spooky](https://github.com/culdsteve/arpventcha/releases/latest/download/30-E-Hungarian-Minor-107bpm-Spooky-Dirge-of-the-Iron-Ashfall.mp3) · [MIDI](docs/audio/30-E-Hungarian-Minor-107bpm-Spooky-Dirge-of-the-Iron-Ashfall.mid) | Celesta of Dreams | Theme / Spooky | E Hungarian Minor | 107 | Theme mode, mood Spooky: High plucked notes that fall, tritone leaps and chromatic slips over a ghostly drone (Hungarian Minor, 107 BPM, i V i vii) |
| 31 | **Grim Deepkeep Lament** | 🔊 [Theme: Suspense](https://github.com/culdsteve/arpventcha/releases/latest/download/31-A-Phrygian-112bpm-Suspense-Grim-Deepkeep-Lament.mp3) · [MIDI](docs/audio/31-A-Phrygian-112bpm-Suspense-Grim-Deepkeep-Lament.mid) | Ancient Strings | Theme / Suspense | A Phrygian | 112 | Theme mode, mood Suspense: A pulsing ostinato with semitone neighbours that climbs a step every statement and grows louder (Phrygian, 112 BPM, i i VI VII) |
| 32 | **Sunhollow Serenade** | 🔊 [Theme: Whimsical](https://github.com/culdsteve/arpventcha/releases/latest/download/32-C-Lydian-112bpm-Whimsical-Sunhollow-Serenade.mp3) · [MIDI](docs/audio/32-C-Lydian-112bpm-Whimsical-Sunhollow-Serenade.mid) | Woodland Marimba | Theme / Whimsical | C Lydian | 112 | Theme mode, mood Whimsical: Bouncy staccato with dotted skips, big leaps, chromatic grace notes and an oom-pah underneath (Lydian, 112 BPM, I iii ii V) |
| 33 | **Pearl Nocturne** | 🔊 [Theme: Nostalgic](https://github.com/culdsteve/arpventcha/releases/latest/download/33-F-Mixolydian-73bpm-Nostalgic-Pearl-Nocturne.mp3) · [MIDI](docs/audio/33-F-Mixolydian-73bpm-Nostalgic-Pearl-Nocturne.mid) | Memory Piano | Theme / Nostalgic | F Mixolydian | 73 | Theme mode, mood Nostalgic: Sighing figures: a leap up, then a gentle fall onto the chord, over a soft broken chord (Mixolydian, 73 BPM, vi IV I V) |
| 34 | **Lament of the Obsidian Throne** | 🔊 [Theme: Scary](https://github.com/culdsteve/arpventcha/releases/latest/download/34-E-Aeolian-b5-Locrian-2-81bpm-Scary-Lament-of-the-Obsidian-Throne.mp3) · [MIDI](docs/audio/34-E-Aeolian-b5-Locrian-2-81bpm-Scary-Lament-of-the-Obsidian-Throne.mid) | Cello of Sorrows | Theme / Scary | E Aeolian b5 (Locrian #2) | 81 | Theme mode, mood Scary: Low and dark: sudden loud accents, semitone clusters, tritones and long silences (Aeolian b5 (Locrian #2), 81 BPM, i i II i) |
| 35 | **Feywild Lumenvale Dance** | 🔊 [Theme: Happy](https://github.com/culdsteve/arpventcha/releases/latest/download/35-C-Major-Ionian-125bpm-Happy-Feywild-Lumenvale-Dance.mp3) · [MIDI](docs/audio/35-C-Major-Ionian-125bpm-Happy-Feywild-Lumenvale-Dance.mid) | Glass Vibes | Theme / Happy | C Major (Ionian) | 125 | Theme mode, mood Happy: Bright and high, climbing through the chord with a light swing and a bouncy bass (Major (Ionian), 125 BPM, I ii V I) |
| 36 | **Ashfall Dirge** | 🔊 [Theme: Sad](https://github.com/culdsteve/arpventcha/releases/latest/download/36-A-Natural-Minor-62bpm-Sad-Ashfall-Dirge.mp3) · [MIDI](docs/audio/36-A-Natural-Minor-62bpm-Sad-Ashfall-Dirge.mid) | Dream Keys | Theme / Sad | A Natural Minor | 62 | Theme mode, mood Sad: Slow falling lines and sighs in a low-middle register, quiet, over a sustained minor pad (Natural Minor, 62 BPM, i VI III VII) |
| 37 | **Shimmy of the Hidden Lantern Road** | 🔊 [Groove: Syncopated Funk](https://github.com/culdsteve/arpventcha/releases/latest/download/37-D-Dorian-104bpm-Shimmy-of-the-Hidden-Lantern-Road.mp3) · [MIDI](docs/audio/37-D-Dorian-104bpm-Shimmy-of-the-Hidden-Lantern-Road.mid) | Woodland Marimba | Groove / Syncopated Funk | D Dorian | 104 | Groove mode: a one-bar riff on each chord's root with ghost notes and a fill into bar 4 (Dorian, 104 BPM, i IV i VII) |
| 38 | **Nightbound Sunken Abbey Dirge** | 🔊 [Phrase: Question & Reply](https://github.com/culdsteve/arpventcha/releases/latest/download/38-A-Natural-Minor-86bpm-Nightbound-Sunken-Abbey-Dirge.mp3) · [MIDI](docs/audio/38-A-Natural-Minor-86bpm-Nightbound-Sunken-Abbey-Dirge.mid) | Shepherd Flute | Phrase / Question & Reply | A Natural Minor | 86 | Phrase mode: a two-bar question that ends open on the fifth, answered by a reply that comes home (Natural Minor, 86 BPM, i VI III VII) |

Demos 11–16 show the 1.1 features (strum, tape echo, keyed playback, mixer presets).
Demos 17–19 show 1.2: chord mode played from the Play button with strum, rests + loop end letting
the echo ring out, and export key / octave. Demos 20–23 show 1.3 **song sections**: the same seed
and style generated as Intro, Chorus, Build-Up and Ending. Demo 24 is a small **song built in the
pattern chain** from sections (Intro, Verse ×2, Chorus ×2, Ending). Files from 17 on are named the
1.2 way (key, scale, tempo first) with the chords and strums baked into the MIDI. Every demo
runs through the new **Mixer** (default preset *Ear-Safe Ambient*) and is mastered with 2 dB of
headroom so MP3 playback never clips (true peak ≤ −0.8 dBTP, about −12 LUFS). Demo 27 shows 1.6's **Inversion** button (the clip, then the clip after one click). Demos 28–36 are 1.7's **Theme** mode, one per mood (each with the scale, tempo and progression the mood picked), demo 37 a **Groove** and demo 38 a **Phrase**. Demos 25–26 show 1.4's
**Bass** (with its own `-Bass.mid`) and 1.5's **bar select**: the clip, then the same clip with only
bar 3 re-rolled by the dice.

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
- **Song sections** (Intro, Verse, Pre-Chorus, Chorus, Bridge, Breakdown, Build-Up, Interlude,
  Outro, Ending) shape density, register, dynamics and phrase endings to fit the part of the song.
- 🎲 **Dice** randomizes every unlocked setting. Every generator control has a 🔒 lock.
- **Variation** button: in-scale mutation of the current clip.

**Sequencer / piano roll** (polyphonic)
- Draw, Paint (single-note paint), Erase, Select (pointer: marquee, move, resize), Select All / None,
  Delete, Duplicate, snap (1/4 … 1/32, triplets, off), zoom, Alt+wheel velocity.
- Quantize, Humanize, **Lengths**, **Slide** (random left/right), **Scatter** (random up/down in
  scale), and ← → ↑ ↓ arrow buttons. MIDI is quantized to grid by default.
- Shows Note, Key, Scale, Sig, BPM and a clickable **chord progression lane**; all editable.
- **Velocity** and **Gate** lanes (paint by dragging, or click one stem).
- Click anywhere in the sequencer to move the playhead; letter labels on every note;
  octave up / down buttons.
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
- Or load any **VST3 instrument** (scan / browse / open its editor).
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
  key, scale and BPM.
- **+ Add Sequencer to Chain**, chain **Play / Stop** (the sequencer clip stays as it is),
  **Export MIDI / MP3 / WAV** of the chain, or **Build Chain** into the sequencer as one long motif.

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
| `PROMPT-UPDATE-1.3.md` | The 1.3 update prompt (one track again, song sections, chain play / export, toolbar icons) |
| `PROMPT-UPDATE-1.4.md` | The 1.4 update prompt (bass, song type in file names, generator templates, note length, audio clean-up) |
| `PROMPT-UPDATE-1.5.md` | The 1.5 update prompt (bar select, audio examples as release downloads) |
| `PROMPT-UPDATE-1.6.md` | The 1.6 update prompt (Inversion button) |
| `PROMPT-UPDATE-1.7.md` | The 1.7 update prompt (Theme moods, Groove, Phrase; VST3 Random Preset + lock) |
| `PROMPT-UPDATE-1.8.md` | The 1.8 update prompt (mobile layout, folder-picker export, Android app) |
| `packaging/android/make_jucer.py` | Writes the Projucer project the Android app is built from (see the `android` job in the workflow) |
| `Source/Engine/` | Music theory, clip model, generator, names, transforms, real-time player (keyed / chord mode, strum, recording), mixer, hybrid synth + presets, FX chain, MP3 writer, offline renderer |
| `Source/GUI/` | Themes/look-and-feel, piano roll, synth/FX/pattern/instrument/batch panels, icon widgets |
| `Source/PluginProcessor.*` | Parameters, state, undo history, recording, VST3 hosting, export |
| `Source/PluginEditor.*` | Scalable main window |
| `Tools/RenderDemos.cpp` | Headless demo renderer and engine self-test |
| `ThirdParty/shine` | Embedded MP3 encoder (LGPL-2) |

## Licences

Arpventcha is built with [JUCE](https://juce.com) (GPLv3 / commercial) and the VST3 SDK it
bundles; MP3 export uses [shine](https://github.com/toots/shine) (LGPL-2, see
`ThirdParty/shine/COPYING`). Distributing binaries requires complying with those licences.
