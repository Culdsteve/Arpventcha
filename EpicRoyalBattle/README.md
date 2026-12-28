# Epic Royal Battle

A mobile web app that generates noble fanfares and battle music for brass, strings and timpani in a medieval
orchestral style. It is modelled on the "Silver Trumpet" fanfare MIDI (`source-silver-trumpet.mid`): quick tongued
notes, a leap of a 5th, triplet runs and a long held note.

**Play it:** https://culdsteve.github.io/Arpventcha/epic-royal-battle/ (add it to your Home Screen to use it like an app, also offline).

Parts: trumpet lead, brass section (horns and trombones), strings, low brass and bass, and timpani with a field snare
and cymbals. Songs have an intro, a main theme that returns, a second theme in another key, a bridge (Herald's call, War
drums or Charge), the full theme and a finale. It has 4 styles, 10 time signatures, 5 rhythm feels, a mixer, Endless
mode, and MIDI and MP3 saving. It uses the same engine as Harper's Lane. Sounds are recorded instruments from the free
FluidR3 General MIDI SoundFont (MIT licence), and every part also has 5 synth types.

`src/` has the sources. `build.py` splices them with shared helpers from the Rogue Echo web app into one `index.html`.
