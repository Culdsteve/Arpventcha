# Arpventcha Web

Arpventcha Mobile as a web page: https://culdsteve.github.io/Arpventcha/

The real Arpventcha engine (generator, Song mode, bass, counter melody, the hybrid synth and its presets,
FX and mixer, MIDI / MP3 / WAV export) compiled to WebAssembly. It runs entirely in the browser, in a
Web Worker; nothing is uploaded. Ideas you keep are stored on the device (localStorage).

**Three synths.** The *Synth* menu (Parts & sounds) switches every part between the hybrid synth, a
granular synth (`GrainSynth.cpp`, like Chordpeggio's). The granular synth plays the same presets: every note
is a cloud of short overlapping grains (detuned, scattered in time and across the stereo field, some an
octave or a twelfth up), and each grain reads the preset's own sources (the two oscillators' waves with
their harmonics, the sub, the FM pair's sidebands, the plucked string, the formant choir) through the same
filter, envelopes and LFO. The analog synth (`AnalogSynth.cpp`) is a virtual analog: free-running
oscillators that drift a little out of tune (every voice and unison copy on its own), PolyBLEP saw, square
and pulse waves with slow pulse-width movement, a square sub an octave down, a ring modulator in place of FM
for bells, a decaying "pluck" saw, a string-machine vox through formants, gentle saturation and a resonant
four-pole transistor-ladder filter, with exponential (RC-style) envelopes. It also brings 18 presets of its
own (*Analog Classics* and *Analog Bass*: Warm Poly Chords, String Machine, Brass Stab, Mono Lead, PWM Pad,
Sweeping Pad, Resonant Pluck, Fat Analog Bass, Squelch Bass and more), which play on every synth.
All three are level-matched; the choice is kept in favourites and share links.

On a phone: open the link, then Share → Add to Home Screen (iPhone) or ⋮ → Install app (Android).

*Share by text message* opens Messages with a link that holds the whole idea (notes, chords, sounds,
settings); whoever opens it gets exactly the same idea. Nothing is uploaded: the idea is inside the link.

Not in the web version: hosting VST3 / AUv3 plugins (e.g. Spire), use inside StudioPort or a DAW,
and live MIDI in/out (iPhone Safari has no Web MIDI).

## Build

    source /path/to/emsdk/emsdk_env.sh      # Emscripten 7.0.5
    Web/build.sh                            # fetches JUCE 8.0.4, patches it for WebAssembly, builds Web/site
    python3 -m http.server -d Web/site      # then open http://localhost:8000

- `ArpWeb.cpp`: the engine API the page calls (JSON in / out, mirrors the plugin's processor).
- `JuceWasmGlue.cpp`, `patch-juce.sh`, `web-prefix.h`: the bits JUCE 8.0.4 lacks for WebAssembly.
- `www/`: the page (`app.js`), the worker that runs the engine, the offline service worker and icons.

`.github/workflows/web.yml` builds it on every push that touches the engine or `Web/` and publishes
`Web/site` to the `gh-pages` branch, which GitHub Pages serves.
