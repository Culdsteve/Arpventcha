# Baroque Fantasy: build prompt

Build a third web app in the style of Arpventcha Web, Bardbarian Web and Final Battle Story: **Baroque Fantasy**,
a generator of **baroque music with a touch of fantasy**, where magical-sounding arpeggios run through every
piece. It works like Arpventcha (generate, dice, vary, undo, edit, play, export, share, keep) but has its own
composer and its own synth.

## Music

* **Forms** (the main choice, like Arpventcha's modes), each with its own metre, tempo range, rhythms and
  structure: Prelude, Invention, Minuet, Gavotte, Bourrée, Sarabande, Gigue, Chaconne, Air, Toccata,
  Concerto (ritornello) and Courante.
* **Length**: the whole movement (with its sections: binary dances `A A B B`, rounded binary, rondo,
  ritornello, a ground with variations, ...), or one section as a loop.
* **Baroque harmony**: phrases are built from schemata of the period: openings (I-V-I, I-IV-V-I),
  sequences (descending fifths, Romanesca, Pachelbel, Monte), grounds (lament tetrachord, Folia, Pachelbel)
  and cadences (perfect with a trill, half, deceptive, Phrygian), with applied dominants and modulations to
  the dominant or relative major in the middle sections and a return home.
* **Four instrument tracks**:
  1. **Melody**: a treble line from a one-bar motif that follows the harmony in sequences, chord tones on
     strong beats, passing and neighbour notes, ornaments (trills at cadences, mordents, appoggiaturas).
  2. **Magic arpeggios**: the fantasy part, in every piece: fast ripples, cascades, spirals, sweeps and
     shimmering tremolos high above the music, following the chords (with added ninths and sixths for colour).
     Its style is chosen like Arpventcha's styles: Starlight Ripples, Fairy Cascade, Crystal Spiral, Moonlit
     Broken Chords, Wizard Sweeps, Glimmer Tremolo, Harp of the Fae, Celestial Echo.
  3. **Continuo**: the chords, realised in smooth voice leading in the rhythm of the dance (harpsichord or organ).
  4. **Bass**: a basso continuo line: roots and inversions with passing notes, walking in quick forms, the
     ground in a Chaconne, imitating the melody's subject in an Invention.
* Knobs: density, range and rests (as in Arpventcha), key, scale, tempo; Dice, New, Vary, Undo/Redo and
  the melody edits (octave, quantize, humanize, scatter, accents, note lengths).

## The synth: Arcana

A new synthesizer made for baroque instruments and magical sounds. Each voice mixes four models:

* **Pluck**: Karplus-Strong strings with pluck position, brightness and decay, the quill's click and the
  damper's release thump, and an optional second (4') string: harpsichords, lutes, theorbo, harp, guitar.
* **Pipe**: additive organ ranks (sub, 8', 4', 2 2/3', 2', 1 3/5', 1') with the chiff of a pipe speaking
  and wind noise: organs, recorders, traverso, regal.
* **Bow / reed**: band-limited saw and pulse through two formant filters, delayed vibrato, bow or breath
  noise and a brightness envelope: violins, viola da gamba, cello, oboe, bassoon, natural trumpet.
* **Bell**: two-operator FM with its own decay: celesta, glass armonica, music box, crystal bells.
* **Magic**: a shimmer of octave-and-fifth partials that blooms over the note, "fairy dust" sparkles,
  stereo detune and a slow tremolo.

Plus an amplitude envelope, a filter with its envelope, vibrato and level. Presets in six families:
Harpsichords & Lutes, Organs & Pipes, Strings, Winds & Brass, Bells & Glass, Magical.

**Update: ten times the variety.** 770 instruments (77 instruments, each with nine variants: Enchanted,
Starlit, Moonlit, Fae, Arcane, Crystal, plus three suited to the instrument) and 81 magic arpeggio styles
(16 figure families, each in several rhythms, spans, chord colours, timings and registers), with the menus
grouped by instrument and by family.

## The second synth: Aether (granular)

A granular synth like Chordpeggio's, with a Synth menu to switch every track between Arcana and Aether.
Each note is a cloud of short overlapping grains with grain size, density, spray (pitch and timing scatter),
shimmer (grains an octave or a twelfth up) and stereo width. The grains read a single-cycle wave built from
the instrument's harmonics (on a half-harmonic grid, so an organ's sub rank fits; mip levels avoid
aliasing); bells add grains on their inharmonic FM partials. Every Arcana preset has an Aether twin with the
same name, so switching keeps the instrument and shows the difference; the twin's grain settings come from
the preset (model mix, envelope, magic layer). Level-matched with Arcana per model.

## Output and hosting

Playback in the browser (rendered in segments on several workers), MIDI (each track and all tracks), MP3,
WAV and MP3 + MIDI exports, share links by text message, kept favourites, autosave, home-screen app.
Published with Arpventcha's site at `https://culdsteve.github.io/Arpventcha/baroque-fantasy/`.
