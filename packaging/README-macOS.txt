ARPVENTCHA - ambient fantasy arpeggio & motif generator (macOS, Universal)
=========================================================================
One download for Apple silicon (M1/M2/M3/M4) and Intel Macs, macOS 10.13 or newer.

WHAT'S IN THE ZIP
  Arpventcha.app        the standalone app
  Arpventcha.vst3       VST3 instrument (Ableton Live, Reaper, Bitwig, Cubase, Studio One ...)
  Arpventcha.component  Audio Unit instrument (Logic Pro, GarageBand, MainStage)

INSTALL
  1. Unzip (double-click the zip).
  2. App:        drag Arpventcha.app into /Applications.
     VST3:       copy Arpventcha.vst3 to  ~/Library/Audio/Plug-Ins/VST3/
     Audio Unit: copy Arpventcha.component to  ~/Library/Audio/Plug-Ins/Components/
     (In Finder: Go > Go to Folder..., paste the path. Create the folder if it is missing.)
  3. Rescan plugins in your DAW. In Logic: Settings > Plug-in Manager.

FIRST START: "CANNOT BE OPENED" / "IS DAMAGED"
  This build is not signed with an Apple Developer ID, so macOS blocks it the first time.
  Easiest fix - open Terminal and run (for the copies you installed):
      xattr -dr com.apple.quarantine /Applications/Arpventcha.app
      xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/Arpventcha.vst3
      xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/Components/Arpventcha.component
  Or for the app only: try to open it once, then System Settings > Privacy & Security >
  scroll down > "Open Anyway".

MOBILE LAYOUT (new in 1.8)
  Click "Mobile" next to the logo for big-button pages across the top:
  Generator, SEQ, VST3, Synth, FX, Mixer, Batch. Click "Desktop Layout" on the
  Generator page to switch back. The choice is remembered.

QUICK START
  1. Press the big dice (or "New Arp / Motif").
  2. Press Play (or Space). LOOP / SINGLE chooses looping or one pass.
  3. MODE (above the style box): Arpeggio, Motif, Theme, Groove or Phrase.
     THEME writes a melody in a mood (Relaxing, Mysterious, Spooky, Suspense,
     Whimsical, Nostalgic, Scary, Happy, Sad).
  4. Standalone app: Options (top-left) > Audio/MIDI Settings to pick the audio
     output and tick your MIDI keyboard.
  5. Export: MIDI / MP3 / WAV buttons, or drag "DRAG MIDI" into your DAW.

USER FILES
  ~/Documents/Arpventcha/  (Presets, Synth Presets, Instrument Templates, FX Templates, Exports, Batch)
