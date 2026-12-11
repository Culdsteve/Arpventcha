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
  3. Hold a key on your MIDI keyboard: the arp/motif plays in that key
     (hold several keys to play it on each of them). RESTART ON RELEASE
     sends it back to the start when you let go.
     Turn on "PLAY ARP AS CHORD" and pick a chord (Octave, Power, Sus4 ...)
     to turn every note into that chord. Use "Strum:" + the STRUM / VARY
     knobs to roll the chords like a harp or guitar, OCTAVE to shift.
     SECTION (above Arpeggio / Motif): Intro, Verse, Chorus, Bridge, Ending...
     shapes the generated MIDI for that part of the song (lock it to keep it).
  4. Press Rec, play, press Rec again: everything you heard is now the clip
     (notes appear live while recording). LOOP REC records into the looping
     clip; OVERDUB adds to the notes that are already there.
  5. Click anywhere in the sequencer to move the playhead. Stop pauses;
     press Stop again to go back to the beginning.
  6. Shape notes in the VEL and GATE lanes: click-drag across to paint,
     or click one stem to set just that note. The small dice re-rolls a
     lane; the lock keeps it when you press the big dice.
     REST removes notes at random; LOOP END empties the end of the last bar
     so echo and reverb tails can ring out.
  7. Mixer tab: pick a preset (Ear-Safe Ambient is the default) to stop
     clipping and tame harsh frequencies. FX tab has the new tape Echo.
  8. Export: MIDI / MP3 / WAV buttons or drag "DRAG MIDI" into your DAW.
     Import MIDI with the button or by dropping a .mid on the window.
     Files are named "Key Scale BPM - Name" and contain what you hear
     (chords, strum, octave). Export key / octave and the Batch generator
     (many random files at once) are in the BATCH tab. Instrument templates
     save the instrument, including VST3 plugins and their current preset.
  9. Patterns tab: "+ Add Sequencer to Chain" adds the current clip to the
     chain. Play / Stop the chain without touching the sequencer, and export
     the whole chain as MIDI / MP3 / WAV.
 10. MODE (above the style box): Arpeggio, Motif, Theme, Groove or Phrase.
     THEME writes a melody in a mood, chosen in the box below it: Relaxing,
     Mysterious, Spooky, Suspense, Whimsical, Nostalgic, Scary, Happy or Sad.
     Picking a mood also sets its scale, tempo and chord progression, unless
     they are locked. GROOVE plays a riff on the chord roots, and PHRASE
     writes whole sentences that end in a cadence.
 11. Instrument (VST3) tab: RANDOM PRESET loads a random preset of the
     loaded VST3. While the lock next to it is open, every roll of the big
     dice picks a random VST3 preset too.

USER FILES
  Documents\Arpventcha\  (Presets, Synth Presets, Instrument Templates, FX Templates, Exports, Batch)
