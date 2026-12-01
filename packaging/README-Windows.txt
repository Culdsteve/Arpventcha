ARPVENTCHA - ambient fantasy arpeggio & motif generator (Windows x64)
=====================================================================

STANDALONE APP
  Double-click Arpventcha.exe.
  Options (top-left) > Audio/MIDI Settings:
    - pick your audio output device,
    - tick your MIDI keyboard under "Active MIDI inputs",
    - choose a "MIDI Output" device to send the generated notes to other synths.
  Windows SmartScreen may warn because the build is unsigned: "More info" > "Run anyway".

VST3 PLUGIN
  Copy the whole "Arpventcha.vst3" folder to:
      C:\Program Files\Common Files\VST3\
  Rescan plugins in your DAW and insert Arpventcha as an instrument.
  Arpventcha also outputs MIDI, so you can route it to another instrument track.

QUICK START
  1. Press the big dice (or "New Arp / Motif").
  2. Press Play (or Space).  Press LOOP / SINGLE to choose looping or one pass.
  3. Turn on "PLAY ARP AS CHORD", pick a chord (Octave, Power, Sus4 ...),
     and hold a key on your MIDI keyboard: the clip plays in that key with chords.
  4. Press Rec, play, press Rec again: everything you heard is now the clip
     (and it is saved to the Patterns tab library).
  5. Export: MIDI / MP3 / WAV buttons or drag "DRAG MIDI" into your DAW.
     Files are named after the generated clip name.

USER FILES
  Documents\Arpventcha\  (Presets, Synth Presets, Instrument Templates, FX Templates, Exports)
