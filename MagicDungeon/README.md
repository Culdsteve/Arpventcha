# Magic Dungeon

Fantasy RPG dungeon music in the style of 1990s adventure-game soundtracks: washy, echoing ambient pads, magical
cascading arpeggios and dungeon atmospheres, made as **seamless loops of about 30 seconds**.

- **Web app:** https://culdsteve.github.io/Arpventcha/magic-dungeon/ (works on phones; add it to the home screen)
- **Windows VST3 + standalone app:** the latest `magic-dungeon-v*` release of this repository

## The music it makes

Each loop is built on a chord progression written as scale degrees (`1, 2, 3, 4, 1, 5`, `1, 6, 3, 7`, ...;
26 progressions are built in, or type your own). Three parts:

- **Wash:** chord tones of each chord's inversion that start and stop at random times with random lengths, so
  they overlap and echo into a wash. Every note stays inside its chord; some notes echo again, softer.
- **Arpeggios:** magical cascades (down, up, rise and fall, sparkle, rolling harp, or a mix) high above.
- **Pad:** the chord's inversion held low with the root underneath.

*Pause between chords* leaves a short silence before each bar line (the `1, 2, 3, 4, 1, 5` progression uses
one). The tempo and number of passes through the progression are chosen so the loop is close to 30 seconds,
every note ends before the loop does, and audio exports fold the reverb and echo tails back into the start,
so the loop repeats without a seam.

18 **dungeon scenes** (Crystal Caverns, Forgotten Crypt, Wizard's Tower, Sunken Temple, Dragon's Lair...) set
the scale, tempo, chords, sounds, reverb space and atmosphere. 12 synthesised **atmospheres and sound
effects** (dripping cave, howling wind, torchlit hall, deep rumble, underground river, crypt whispers, chains,
magic sparkles, temple chimes, a dragon's breath, footsteps, a bubbling cauldron) loop with the music and can
be exported on their own.

## Sounds

Seven synths play every preset: Arpventcha's hybrid, granular, analog, additive and FM synths, plus two new
ones, all level-matched:

- **Wavetable** (`Engine/WavetableSynth.cpp`): morphing band-limited wavetables (sine to glass, organ, saw to
  hollow vowel, square to bell, pulse sweep; bell, pluck and vowel tables for the FM, pluck and choir layers)
  scanned by the filter envelope and LFO, followed by a resonant low-pass.
- **Phase distortion** (`Engine/PhaseDistSynth.cpp`): a cosine read with a bent phase; the envelope bends it
  from a sine to saw, square, pulse and resonant waves; the choir is three windowed cosines on the formants.

104 Magic Dungeon presets (Dungeon Pads, Washes & Echoes, Cascade Arps, Choirs & Spirits, Drones & Bass,
Magic & Sparkle, Retro 90s Synth, Strings & Winds, Dark & Eerie), followed by Arpventcha's whole factory library.

## Import and export (as in Arpventcha)

- Export **MIDI** (all parts in one file, one track each, plus Wash / Arps / Pad files), **MP3**, **WAV**,
  **MP3 + MIDI**, the **atmosphere** as WAV, the **idea** (`.mdungeon`) and the **sound presets** (`.arsynth`,
  the same format as Arpventcha's). Files are named like Arpventcha's: `Key Scale BPM - Name`.
- Import **MIDI** (a plain file becomes the wash; Magic Dungeon's own files bring back all three parts),
  `.mdungeon` ideas and `.arsynth` presets (also Arpventcha's).
- Share by text message (the whole idea travels in the link) and keep favourite ideas on the device.

## Code

- `Engine/`: the composer, scenes, presets, atmospheres, the two new synths and `DungeonCore` (state, rendering,
  export), shared by the web app and the plugin. Arpventcha's engine (`Source/Engine`) and synths (`Web/`) are reused.
- `Web/`: the WebAssembly build (`build.sh`) and the page.
- `Plugin/`: the JUCE VST3 / standalone (`CMakeLists.txt` here).
