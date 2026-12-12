# Arpventcha 1.8 — Mobile update (prompt)

Use this prompt on top of the Arpventcha 1.7 code base (JUCE 8, C++17; VST3 + Standalone on Windows,
macOS and Linux, Audio Unit on macOS).

---

Make Arpventcha much easier to use on a mobile device, and ship it as an Android app.

## 1. A mobile layout

Add a second layout to the editor. Android and iOS always use it. On the desktop a **Mobile** button
(top left, next to the logo) switches to it, and a **Desktop Layout** button on its Generator page
switches back. The choice is saved with the plugin state.

- **Page buttons across the top:** **Generator, SEQ, VST3, Synth, FX, Mixer, Batch**, followed by Play,
  Stop and Record so the transport is on every page. The row wraps onto a second line on a narrow
  (portrait) screen and is a single row on a landscape phone.
- **Make every button, drop-down, knob and line of text as big as possible.**
  - Lay the view out at a fixed design width: 960 in landscape, 540 in portrait. Scale it to the
    screen, so a phone shows finger-sized controls.
  - Give the look and feel a text boost (1.5 in the mobile layout) for button, drop-down, label, tab,
    knob-caption, knob-value, section-title and popup-menu text. Popup menus get rows twice the
    font height.
- **Pages scroll with a finger** (a Viewport with scroll-on-drag). Knobs, the piano roll, the
  on-screen keyboard and the BPM box keep their own drags (viewport-ignore-drag flag).
- Controls are placed in **wrapping rows** (a small flow layout: each item has a minimum width, the
  spare width is shared out, and an optional lock sits at the right end of its cell). The same page
  works on a portrait phone, a landscape phone, a tablet and a desktop window.
- A one-line status bar stays at the bottom of the screen.

### Generator page (the main page)
Several rows of everything that generates, in titled sections:
- **Clip:** the clip name (big), Rename, Undo, Redo, Presets, Templates.
- **Generator:** the big dice, New Arp / Motif, Variation, Section, Mode (Arp / Motif / Theme / Groove /
  Phrase), Style or Mood (each with its lock), the instrument name with its lock, Bass.
- **Knobs:** Density, Range, Rest, Speed, Length, Loop End (with their locks).
- **Key, scale, tempo & chords:** key, scale, time signature, BPM, progression, note length (with locks).
- **Performance:** Play Arp As Chord, Restart On Release, chord type (lock), strum type, Loop / Single,
  Follow Host, the Strum / Vary / Octave knobs, Sound, FX, Panic.
- **Import & export:** Import MIDI, MIDI, MP3, WAV, the theme, plus:
  - on the desktop, Drag MIDI and Desktop Layout;
  - on Android, an **Audio / MIDI Settings** button, because the Android standalone window has no
    Options button.

### SEQ page
- The piano roll with the on-screen keyboard under it.
- Beside it (landscape) or below it (portrait), a scrolling column holds **the buttons that edit the MIDI
  after generation**:
  - Quantize, Humanize, Lengths, Slide, Scatter, Inversion;
  - the four arrows and octave up / down;
  - Select, Draw, Paint, Erase, Select All, None, Delete, Duplicate, Clear;
  - Bar select, grid, Fit;
  - Rec Quantize, Loop Rec, Overdub;
  - a **Patterns** toggle that shows the clip library and pattern chain in place of the piano roll.

### VST3, Synth, FX, Mixer, Batch pages
The existing panels, each with a mobile layout:
- header controls in big wrapping rows;
- parameter groups packed into rows of big knobs (several groups side by side when they fit);
- Batch and the instrument panel as stacked rows.

Each panel reports its height for a given width so its page can scroll.

On Android and iOS the VST3 page explains that VST3 instruments only run on Windows, macOS and Linux.
Its VST3 buttons are disabled, and the instrument templates still work.

## 2. Export works like Import

MIDI, MP3 and WAV export (and the pattern-chain export and the Batch folder) use **the same kind of
picker as Import MIDI**: you choose a **folder**, and the files are written into it under their
automatic names:
- `Key Scale BPM - Name.mid`;
- plus `… Bass.mid` when Bass is on;
- the song type in the name, as before.

The folder is remembered for next time. A file with the same name is replaced.

- **Desktop:** an ordinary folder picker.
- **Android:** the system folder picker (Downloads, Music, Drive …). The app keeps persistent access to
  the folder, writes into it through the document provider (`AndroidDocument`), and imports by copying
  the picked document to a temporary file first.

## 3. The Android app

- JUCE's CMake API cannot build Android apps, so `packaging/android/make_jucer.py` writes a Projucer
  project from the source tree:
  - Standalone plugin format;
  - `JUCE_PLUGINHOST_VST3=0`;
  - minimum SDK 24 (Android 7.0), target SDK 34;
  - arm64-v8a + armeabi-v7a;
  - no microphone permission;
  - an app icon.
- CI builds the Projucer, generates the Android Studio project and runs
  `./gradlew assembleRelease_Release`. It attaches `Arpventcha-Android.apk` to the release, next to the
  Windows and macOS downloads.
- The APK is signed with the key in the repository secrets `ARPV_ANDROID_KEYSTORE_B64` /
  `ARPV_ANDROID_KEYSTORE_PASS` when they exist. Otherwise it uses a one-off key, and an older build then
  has to be uninstalled before a newer one is installed.
- VST3-only calls (`VST3PluginFormat::setStateFromVSTPresetFile`) are compiled only when VST3 hosting is
  on.

## 4. Unchanged

- The desktop layout, the engine, every generator mode, the presets and the demos are unchanged.
- The render tool's self-test still passes, and the demos render byte-identically.
