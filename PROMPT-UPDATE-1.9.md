# Arpventcha 1.9 — Mobile update for iPhone and iPad

Arpventcha Mobile is the VST3 / AU plugin in the big-button mobile layout. People use it from an
iPhone or iPad through remote / hosting apps such as StudioPort and AUM. This update fixes what got in
the way there and adds AUv3 instruments.

## 1. Playback is stopped by default, and Stop always stops

- **Problem:** when the plugin loaded, the MIDI started playing on its own, and the Stop button did not
  stop it. The cause was the "Follow Host" option: while the host's transport (AUM, StudioPort, a DAW)
  was running, Arpventcha played along. Stop only stopped Arpventcha's own transport.
- **Nothing plays when the plugin loads**, even if the host's transport is already running.
- **Stop always stops**, also when playback follows the host. After Stop, the host transport does not
  start the clip again until:
  - the host itself is stopped and started again, or
  - you press Play.
- The Play button lights up whenever the clip is audible, including when it follows the host.
  Pressing it while lit stops playback.
- A second press of Stop returns to the beginning and silences hanging notes.

## 2. Export = Save As, with the Arpventcha file name

- **Problem:** MIDI / MP3 / WAV export opened a folder picker and nothing was saved.
- **Now:** every export is a real **Save As**:
  - The dialog opens in the last export folder (first time: `Documents/Arpventcha/Exports`).
  - The **file name is filled in** with the Arpventcha naming scheme: key, scale, BPM, mood and song
    name, e.g. `D Lydian 84bpm Relaxing - Spiral of the Moonlit Faewood.mid`.
  - You pick the folder, can change the name, and press **Save**.
  - The extension is added if you remove it.
  - Saving over an existing file asks first: the button changes to **Replace?**, press it again to replace.
- **In the mobile layout** the save panel opens **inside the plugin window**, so it shows up wherever
  the plugin window is shown (remote-screen apps show only the plugin window). It has:
  - large folder shortcuts: Exports, Desktop, Documents, Music, Downloads, plus **New Folder**;
  - the path box and an Up button;
  - a big file list (tap a folder to open it);
  - the Name box;
  - big **Cancel / Save** buttons.
  - In landscape the shortcuts become a column on the left, so the file list keeps its height.
- The desktop layout uses the system Save dialog.
- **Saving stops the music first:** playback, recording and hanging notes.
- The same Save As is used by:
  - the SEQ page's MIDI / MP3 / WAV export;
  - the pattern-chain export.
- **Import MIDI** uses the same in-window panel (Open) in the mobile layout.
- **Batch** asks for its folder with the in-window panel ("Use This Folder").
- When **Bass** is on, `... Bass.mid` is saved next to the main MIDI file, as before.

## 3. Load AUv3 instruments (VST3 page)

Under the VST3 section there are two new buttons:

- **Load AUv3...**
  - Lists every Audio Unit instrument installed on the Mac, AUv3 and AUv2, grouped by maker. AUv3
    entries are marked.
  - The one you pick loads like a VST3 instrument: it plays the generated MIDI through the FX chain and
    Mixer, and its editor opens with **Open Plugin Editor**.
- **Load AUv3 using AUM...**
  - Lists only AUv3 app-extension instruments, the kind AUM hosts. On Apple silicon Macs this includes
    iPhone / iPad instrument apps.
  - Loads them the same way.
- AUv3 instruments are created asynchronously, which they require. Saved projects and instrument
  templates bring them back the same way.
- AU hosting is enabled on macOS (`JUCE_PLUGINHOST_AU=1`). On Windows, Linux and Android the buttons
  are shown disabled, with a tooltip.

## 4. Wider scroll bar

- The scroll bar on the side of the mobile pages is 22 px wide (was 14), easier to grab with a finger.

## Build / release

- Version 1.9.0, release tags `v1.9.N`.
- Downloads:
  - `Arpventcha-Mobile-macOS.zip`: Arpventcha Mobile VST3 + AU + app in the big-button layout.
  - The usual Windows, macOS and Android downloads.
