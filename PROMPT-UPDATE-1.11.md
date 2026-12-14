# Arpventcha 1.11 — Mobile update: Counter melody, bass instruments, Song mode, export progress

## 1. Counter button: a counter melody on its own instrument

- A **Counter** toggle next to **Bass** (Generator page / sequencer toolbar).
- While on, every clip gets a **counter melody** (`Clip::counter`), a second line that answers the melody:
  - one note per beat or slower; it moves where the melody holds or rests, so the two lines interlock;
  - chord tones on strong beats, passing scale tones between them;
  - mostly **contrary motion** to the melody, in the register below it (tenor range), never the same pitch
    class as the melody on a strong beat;
  - in bars without melody it plays a lyrical line of its own (half / quarter notes);
  - a little softer than the melody; deterministic (same clip → same counter).
- Drawn in the piano roll in its own colour (like the bass), never recorded, follows keyed transposition and
  octave like the bass, and is not chorded or strummed.
- **Its own instrument:** a **Counter instrument** dropdown (built-in presets). Default: *Solo Cello*.
- Export:
  - MIDI: `<name> Counter.mid` next to the melody file (like `<name> Bass.mid`); and when the clip has bass or
    counter, `<name> All Parts.mid` with one track per part (Melody ch 1, Bass ch 2, Counter ch 3).
  - MP3 / WAV: the counter is rendered with its instrument and mixed in.

## 2. Bass on its own instrument

- A **Bass instrument** dropdown next to the Bass button. Default: **Same as melody**: the bass plays on the
  melody's instrument (the built-in preset, or the loaded VST3 / AUv3). You can change it to a preset that
  makes sense for a bass: *Double Bass (pizz.)*, *Bowed Double Bass*, *Low Strings*, *Cello Section*,
  *Warm Sub Bass*, *Deep Cavern Bass*, *Tuba & Low Brass*, *Bass Harp*, *Fretless Bass*.
- Bass (with its own preset) and counter play on their own built-in synths (MIDI channels 2 and 3), so they
  keep their sound even when the melody uses another preset, a VST3 or an AUv3. Live playback, MIDI out
  (channels 1 / 2 / 3) and MP3 / WAV export all use the separate instruments.
- Their levels sit under the melody (bass −2 dB, counter −4 dB, on top of the preset level).

## 3. More synth presets; softer plucks

- New presets: guitars (*Nylon Guitar*, *Steel Guitar*, *Mandolin Tremolo*), *Celtic Harp*, *Kalimba*,
  *Glass Harmonica*, *Warm Brass*, *Low Whistle*, *Clarinet Shadow*, *Solo Cello*, *Viola Song*,
  *String Ensemble*, *Choir Pad Ahh*, *Ethereal Voice*, *Sitar Dream*, the bass presets above, and more.
- **Guitar, harp and pluck presets are softer**: every preset in *Harp & Pluck* (and the new guitar / harp
  presets) gets a synth level of about −15 dB (was −6 dB), because the physical-model pluck is much louder
  than the other layers at the same level.

## 4. Song mode

- **Song** is a sixth entry in the Arpeggio / Motif / Theme / Groove / Phrase dropdown. **Its styles are the
  Theme moods** (picking one also sets the mood's scale, tempo and progression, as for Theme). The song form
  comes from the seed (New / dice give another form):
  - *Ballad*: Intro, Verse, Chorus, Verse, Chorus, Bridge, Chorus, Ending
  - *Hero's Journey*: Intro, Verse, Pre-Chorus, Chorus, Interlude, Verse, Pre-Chorus, Chorus, Chorus, Outro
  - *Short Song*: Intro, Verse, Chorus, Chorus, Ending
  - *Lullaby*: Intro, Verse, Verse, Chorus, Verse, Ending
  - *Epic Saga*: Intro, Verse, Pre-Chorus, Chorus, Breakdown, Build-Up, Chorus, Bridge, Chorus, Ending
  - *Rondo*: Chorus, Verse, Chorus, Bridge, Chorus, Ending
- **One main theme** (the chorus melody) is written first and **comes back** in every chorus, slightly varied
  on each return (a few neighbour tones, an ornament at the phrase end; the first note of every bar and the
  last note stay). The intro states the theme's opening softly; the ending brings the theme back and lands on
  a long tonic. The verse opens with the main motif moved down a third, then continues with its own line, and
  repeats (varied) in every verse. The bridge is new, contrasting material.
- **Arrangement**: the three parts do not all play the whole song. A per-bar arrangement (`Clip::arrangement`)
  says which parts play:
  - Intro: melody alone (soft)
  - Verse: melody + bass (first), melody + counter (second), melody alone (third)
  - Pre-Chorus: counter + bass (the melody rests)
  - Chorus: melody + bass, later choruses melody + bass + counter
  - Bridge: melody + counter; Breakdown: bass alone; Build-Up and Interlude: counter + bass
  - Outro: melody + counter; Ending: melody + bass
  - A part whose button is off never plays; a section left with nothing plays the melody.
- Sections are a whole number of chord cycles (at least 4 bars), so every section starts on the first chord.
  Length: the song form decides it (the Length knob is not used).
- The theme uses the Theme engine with the chosen mood; the bridge and interlude borrow a second mood for contrast.
- **Theme and Song turn Bass and Counter on** when you switch to them (you can turn them off again).
- The bass and counter follow the arrangement, also after edits that rebuild them (variation, inversions,
  note length). In bars where the bass plays without melody it walks on the beat (root, fifth, octave).

## 5. Export: progress bar and MP3 + MIDI

- The save panel shows a **progress bar below Save / Cancel** while it exports (MIDI, MP3, WAV, MP3+MIDI,
  pattern chain). Rendering runs on a background thread; the panel stays open until the files are written,
  then closes and reports what was saved. The desktop Save dialog shows the same progress panel after it closes.
- A new **MP3+MIDI** button saves both from one Save As: `<name>.mp3` and `<name>.mid` (plus Bass / Counter /
  All Parts MIDI files when those parts exist).

## 6. Plugin scan inside StudioPort

- **Problem:** Scan for VST3 / Scan for AUv3 found only Arpventcha itself; Spire (imported into StudioPort)
  was not found.
- StudioPort runs macOS plugins on iPhone / iPad and keeps imported plugins in its own storage. Arpventcha
  runs inside StudioPort's process, so the scan now also searches:
  - **around Arpventcha's own plugin bundle**: the folder it was loaded from, its parent and grandparent
    (imported plugins are stored side by side / in per-plugin folders);
  - the **host app's container** (home folder, Documents, Library, Application Support) and folders whose
    name contains "StudioPort", "Plug-Ins", "Plugins", "VST3" or "Components";
  - with a deeper search (8 levels) in those places.
- Every plugin file found is reported, also the ones that cannot be used: the status lists `.vst3` files that
  failed to load (with the reason), `.component` (AU v2) bundles (they can only be loaded by the host app),
  and `.vst` (VST2, not supported). So "not found" and "found but would not load" can be told apart.
- **Load .vst3 File...** opens the in-window browser in the mobile layout (remote-screen apps do not show the
  system file dialog), and accepts a folder to scan.

## Build / release

- Version 1.11.0, release tags `v1.11.N`.
- Downloads: `Arpventcha-iOS.ipa`, `Arpventcha-Mobile-macOS.zip`, `Arpventcha-macOS-Universal.zip`,
  `Arpventcha-Windows-x64.zip`, `Arpventcha-Android.apk`.
