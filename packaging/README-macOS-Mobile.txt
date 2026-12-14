ARPVENTCHA MOBILE - big-button layout for using Arpventcha from a phone (macOS, Universal)
=====================================================================================
The same Arpventcha instrument, but the plugin window always opens in the mobile layout:
page buttons across the top (Generator, SEQ, VST3, Synth, FX, Mixer, Batch) and large
buttons, dropdowns, knobs and text, so it is easy to use on an iPhone through a
remote-screen app such as StudioPort.

It has its own plugin ID, so it installs next to the regular Arpventcha. In your DAW it
shows up as "Arpventcha Mobile".

WHAT'S IN THE ZIP
  Arpventcha Mobile.vst3       VST3 instrument (Ableton Live, Reaper, Bitwig, Cubase, Studio One ...)
  Arpventcha Mobile.component  Audio Unit instrument (Logic Pro, GarageBand, MainStage)
  Arpventcha Mobile.app        standalone app with the same layout

INSTALL
  VST3:       copy "Arpventcha Mobile.vst3" to       ~/Library/Audio/Plug-Ins/VST3/
  Audio Unit: copy "Arpventcha Mobile.component" to  ~/Library/Audio/Plug-Ins/Components/
  (In Finder: Go > Go to Folder..., paste the path. Create the folder if it is missing.)
  Then rescan plug-ins in your DAW (Logic: restart it).

  The plug-ins are not notarized. If macOS blocks them, run once in Terminal:
    xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/"Arpventcha Mobile.vst3"
    xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/Components/"Arpventcha Mobile.component"

NEW IN 1.11
  - Counter button: a counter melody on its own instrument (box next to it). The bass plays on the
    melody's instrument by default, or pick its own (Double Bass, Low Strings, Cello Section, Tuba...).
  - Song mode (in the Arpeggio / Motif / Theme... drop-down, with the Theme moods): intro, verses, repeated chorus around one
    main theme, bridge, ending; melody, bass and counter take turns.
  - 30 new synth presets; guitar, harp and pluck presets are softer.
  - Progress bar under Save / Cancel while exporting, and an MP3+MIDI button.
  - Scan for VST3 inside StudioPort searches next to Arpventcha's own plug-in folder and the host's
    storage, and lists plug-ins it found but could not load (with the reason).

NEW IN 1.10
  - VST3 page: "Scan for AUv3..." finds the AUv3 instruments installed on the iPhone, iPad or
    Mac it runs on (it replaces "Load AUv3..." and "Load AUv3 using AUM..."). Pick one from the
    menu, or later from the instrument list with Load Selected.
  - "Scan for VST3..." (mobile layout) also searches the iPhone / iPad file structure: Files (On My iPhone /
    iPad), iCloud Drive and app Documents - and on the Mac iCloud Drive and iPhone / iPad app
    folders. "Load .vst3 File..." accepts a folder to scan, and remembers it.

NEW IN 1.9
  - Nothing plays until you press Play, and Stop always stops (also while AUM / StudioPort /
    the DAW keeps its transport running).
  - MIDI / MP3 / WAV export: a Save As panel opens inside the plugin window with the Arpventcha
    file name filled in (key, scale, BPM, mood, name). Pick a folder, press Save.
  - VST3 page: AUv3 instruments load like VST3 instruments.

TIPS
  - Make the plugin window taller than it is wide and the pages switch to a portrait
    layout (good for holding the phone upright); wider than tall gives the landscape layout.
  - "Desktop Layout" on the Generator page switches this instance to the classic layout;
    "Mobile" (top left) switches back. The choice is saved with your project.
