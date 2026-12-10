# Arpventcha 1.6 — Update Prompt

> Engineering prompt for the 1.6 update, on top of [`PROMPT.md`](PROMPT.md) (1.0) and the 1.1–1.5 update
> prompts. The same prompt is applied to **Bardbarian 3.4** (the Arpventcha Bardbarian edition), which
> shares this code base.

**Download (Windows x64):**
[Arpventcha-Windows-x64.zip](https://github.com/culdsteve/arpventcha/releases/latest/download/Arpventcha-Windows-x64.zip)

---

## Role

Same senior audio-software engineer (C++17, JUCE 8, VST3, MIDI, DSP). Keep every existing feature. The
audio thread stays lock-free and allocation-free. The headless render tool keeps using the same engine.

## 1. Inversion button (both apps)

- New **Inversion** button in the toolbar, right after **Scatter**.
- **Bar 1 is the model.** Clicking it rewrites every other bar as **bar 1's figure** (same rhythm,
  lengths, velocities, gates and melodic shape) played on **that bar's chord** (from the progression
  lane), in a **randomly chosen inversion**:
  - **Root position**: the figure moved to the bar's chord, scale degree for scale degree (the nearest
    instance of the chord, so it stays in the same register).
  - **1st inversion**: as root position, but every note that is the chord's root (in bar 1: the root of
    bar 1's chord) is raised an octave, so the third becomes the lowest chord tone.
  - **2nd inversion**: the root and the third are raised an octave, so the fifth is the lowest chord tone.
  - Passing / non-chord notes follow the figure unchanged. Everything stays in the key and scale
    (pentatonic and hexatonic scales too). After voicing, the bar is moved by whole octaves to the
    register of bar 1 (mean pitch within ±6 semitones).
- **Random**: every click rolls new inversions. Neighbouring bars never get the same inversion, so the
  bars always differ. Bar 1 itself is left exactly as it is.
- The status line names the choice, e.g. `Inversions: bar 2 root, bar 3 1st, bar 4 2nd`.
- **Bar select**: with a bar selected, only that bar is rewritten (bar 1's figure on its chord in a
  random inversion). With **bar 1** selected, bar 1 itself gets a random 1st or 2nd inversion of its
  own chord.
- The bass (and Bardbarian's drums) follow the new notes; one undo step; works on a recorded or
  imported clip too (whatever is in bar 1). An empty bar 1 does nothing (status message).

## 2. Docs, tests & download

- Self-tests: bar 1 unchanged; every other bar has bar 1's rhythm, lengths and velocities; bar 1's
  chord tones land on chord tones of the bar's chord; the inversion raises the root (1st) or root and
  third (2nd) an octave relative to root position; neighbouring bars differ; different random seeds give
  different results; only the selected bar changes in bar mode.
- New audio demo: a clip and its Inversion version (rendered by CI, attached to the release).
- README / release notes; versions Arpventcha 1.6, Bardbarian 3.4; Windows download links.
