const $ = id => document.getElementById(id);
const KEYS = ["C","C#","D","Eb","E","F","F#","G","Ab","A","Bb","B"];
const STYLES = ["Royal fanfare", "Battle charge", "Noble anthem", "Medieval march"];
const STYLE_SHORT = ["Fanfare", "Battle", "Anthem", "March"];
// Where the middle sections go. "rel": the relative minor of a major theme (or the relative major of a minor one).
const JOURNEYS = [["Relative minor / major", "rel"], ["Up a 4th", 5], ["Down a step", -2], ["Up a minor 3rd", 3], ["Down a major 3rd", -4],
  ["Up a step", 2], ["A tritone away", 6], ["Stays home", 0]];
const LENGTHS = ["About 1½ minutes (intro, themes, finale)", "About 1 minute", "About 30 seconds", "16 bars (loops)", "8 bars (loops)"];
const PARTS = ["Trumpet", "Brass", "Strings", "Low brass & bass", "Timpani & drums"];
// Time signatures: each bar is a row of beat groups in 16th notes (4 = a quarter, 6 = a dotted quarter); half = where a
// bar's second chord starts; num/den for the MIDI file. Tempo (bpm) always counts quarter notes.
const METERS = {
  4: { n: "4/4", g: [4, 4, 4, 4], half: 8, num: 4, den: 2 },   3: { n: "3/4", g: [4, 4, 4], half: 8, num: 3, den: 2 },
  2: { n: "2/4", g: [4, 4], half: 4, num: 2, den: 2 },         6: { n: "6/8", g: [6, 6], half: 6, num: 6, den: 3 },
  9: { n: "9/8", g: [6, 6, 6], half: 12, num: 9, den: 3 },     12: { n: "12/8", g: [6, 6, 6, 6], half: 12, num: 12, den: 3 },
  5: { n: "5/4 (3+2)", g: [4, 4, 4, 4, 4], half: 12, num: 5, den: 2 }, 7: { n: "7/8 (2+2+3)", g: [4, 4, 6], half: 8, num: 7, den: 3 },
  10: { n: "5/8 (2+3)", g: [4, 6], half: 4, num: 5, den: 3 },  11: { n: "7/4 (4+3)", g: [4, 4, 4, 4, 4, 4, 4], half: 16, num: 7, den: 2 },
};
const METER_ORDER = [4, 3, 2, 6, 12, 9, 5, 7, 10, 11];
// Rhythm feels: each picks how the trumpet moves and how brass, strings, bass and timpani play
const FEELS = ["Majestic (long notes)", "Marching", "Fanfare (triplets & dotted)", "Heroic (syncopated)", "Galloping charge"];
const PART_COLOR = ["#ffd45e", "#ff8a4c", "#d77be8", "#6f9bf0", "#e8e2d0"];
const ENGINES = ["Classic", "Additive", "FM", "Granular", "String model", "SoundFont"];
const MODES = { maj: [0,2,4,5,7,9,11], lyd: [0,2,4,6,7,9,11], mix: [0,2,4,5,7,9,10], min: [0,2,3,5,7,8,10], dor: [0,2,3,5,7,9,10], hmin: [0,2,3,5,7,8,11] };
const RELATED = { min: ["hmin", "dor", "maj"], dor: ["min", "hmin", "mix"], hmin: ["min", "dor", "maj"], maj: ["mix", "min", "lyd", "dor"], mix: ["maj", "min", "dor"], lyd: ["maj", "mix", "min"] };   // borrowed chords: the parallel minor (or major) next
const MINOR = m => m === "min" || m === "dor" || m === "hmin";

/* ---------- the song form ----------
   A song is built like the fanfare it is modelled on and like a real battle theme: an intro (a herald's call or a
   timpani roll), a main THEME (8 bars) that comes back with the same melody and chords, a contrasting SECOND THEME in
   another key, a bridge (Herald's call, War drums or Charge), the theme once more in full, and a finale.
   Chords are written against the section's key: semitones above it + M (major) or m (minor). Bars are split by |,
   a bar with two chords changes halfway. Families ending in _m are used when the home key is minor.
   fl: trumpet (0 rests, 2 melody, 3 melody with a second trumpet, "call" the file's repeated-note fanfare, "tag" an
   echo of the theme); br: brass; st: strings; bs: low brass & bass; tp: timpani; dyn: loudness. */
const BANK = {
  // royal themes (major home): I-IV-V, the heroic I-bVI-bVII-I, modal I-bVII-IV, the I-iii-IV-V climb, ...
  A: ["0M|5M|0M|7M|0M|5M|7M|0M", "0M|8M|10M|0M|0M|8M|10M 7M|0M", "0M|10M|5M|0M|0M|10M|5M 7M|0M", "0M|4m|5M|7M|0M|4m|5M 7M|0M",
      "0M|9m|5M|7M|0M|9m|2m 7M|0M", "0M|5M|9m|7M|0M|5M|2m 7M|0M", "0M|7M|9m|5M|0M|7M|5M 7M|0M", "0M 5M|0M 7M|0M 5M|7M|0M 5M|0M 7M|5M 7M|0M",
      "0M|3M|5M|0M|0M|3M|5M 7M|0M", "0M|0M|5M|5M|8M|10M|7M|0M", "5M|0M|5M|0M|2m|9m|5M 7M|0M", "0M|2M|5M|0M|0M|2M|7M|0M",
      "0M|10M|0M|10M|8M|10M|7M|0M", "0M 7M|9m 4m|5M 0M|2m 7M|0M 7M|9m 4m|5M 7M|0M", "8M|10M|0M|0M|8M|10M|5M 7M|0M", "0M|4M|9m|5M|0M|4M|5M 7M|0M"],
  // battle themes (minor home): the epic i-bVI-bVII-i, i-bVII-bVI-V, i-iv-V, the dark Phrygian bII, Dorian IV, ...
  A_m: ["0m|8M|10M|0m|0m|8M|10M|0m", "0m|10M|8M|7M|0m|10M|8M 7M|0m", "0m|5m|7M|0m|0m|5m|7M|0m", "0m|3M|10M|5m|0m|3M|7M|0m",
      "0m|10M|0m|10M|8M|10M|7M|0m", "0m|0m|8M|8M|3M|3M|10M 7M|0m", "0m 10M|8M 7M|0m 10M|8M 7M|0m 3M|10M 5m|8M 7M|0m", "5m|0m|5m|0m|8M|10M|7M|0m",
      "0m|7m|8M|5m|0m|3M|10M 7M|0m", "0m|5M|0m|5M|10M|5M|7M|0m", "0m|1M|0m|10m|0m|1M|10m 7M|0m", "0m|8M|3M|10M|0m|8M|10M 7M|0m",
      "0m|3M|5m|7M|0m|3M|5m 7M|0m", "8M|10M|0m|0m|8M|10M|7M|0m"],
  // second themes (minor) for a major home: the far key turns dark for the battle
  B: ["0m|8M|5m|10M|0m|8M|3M|7M", "0m|10M|8M|7M|0m|10M|8M 10M|0m", "0m|5m|10M|3M|8M|5m|7M|7M", "0m 3M|10M 5m|0m 3M|8M 7M|0m 3M|10M 5m|8M 10M|0m",
      "0m|0m|8M|8M|5m|5m|7M|7M", "5m|10M|3M|8M|5m|7M|0m|7M", "0m|3M|8M|10M|0m|3M|5m 7M|0m", "0m 10M|8M 10M|0m 10M|8M 7M|0m 10M|8M 10M|5m 7M|0m",
      "8M|10M|0m|0m|8M|10M|7M|7M", "0m|8M|10M|0m|0m|8M|10M|7M", "0m|1M|0m|1M|10m|8M|7M|7M"],
  // second themes (major) for a minor home: a triumphant turn in the far key
  B_m: ["0M|5M|0M|7M|0M|5M|7M|0M", "0M|8M|10M|0M|0M|8M|10M|0M", "0M|10M|5M|0M|0M|10M|5M 7M|0M", "5M|0M|5M|7M|5M|0M|2m 7M|0M",
      "0M|4m|5M|7M|0M|4m|5M 7M|0M", "0M|9m|5M|7M|0M|9m|5M 7M|0M"],
  drums: ["0m|0m|8M|7M", "0m|10M|0m|10M", "0m|8M|0m|7M", "0m|0m|0m|0m", "0m|1M|0m|1M"],
  call: ["7M|7M|0M|0M", "0M|0M|7M|7M", "5M 7M|0M|5M 7M|7M", "0M|10M|0M|7M", "0M|5M|0M|7M"],
  call_m: ["7M|7M|0m|0m", "0m|0m|7M|7M", "8M 10M|0m|8M 10M|7M", "0m|10M|0m|7M"],
  rise: ["5m 10M|10M 10m|10M 7m|7M", "8M 10M|8M 10M|7M|7M", "5m|10M|7M|7M", "3M 10M|8M 10M|5m 7M|7M", "0m|10M|8M|7M"],
  // intros and endings: the last bars are used (intros lead into the theme, endings land home)
  intro: ["0M|5M|0M|7M", "0M|0M|0M|0M", "5M|0M|5M|7M", "0M|10M|5M|7M", "8M|10M|8M|10M", "0M|0M|7M|7M", "0M|5M|0M|5M"],
  intro_m: ["0m|8M|10M|7M", "0m|0m|0m|0m", "0m|5m|0m|7M", "8M|10M|8M|7M", "0m|10M|8M|7M", "0m|0m|7M|7M"],
  outro: ["8M|10M|0M", "5M|7M|0M", "5M|5M 7M|0M", "0M|5M|0M", "8M|8M 10M|0M", "10M|5M|0M", "5M|10M|0M"],
  outro_m: ["8M|10M|0m", "5m|7M|0m", "8M|7M|0m", "10M|8M|0m", "8M|8M 10M|0m"],
};
const KINDS = {
  intro: { name: "Intro", at: "home", fl: 0, br: "swell", st: "trem", bs: "pedal", tp: "intro", dyn: 0.72 },
  A:     { name: "Theme", at: "home", fl: 2, br: "late", st: "feel", bs: "walk", tp: "feel", dyn: 0.84, mel: "A" },
  A2:    { name: "Theme", at: "home", fl: 2, br: "feel", st: "ostinato", bs: "walk", tp: "feel", dyn: 0.9, mel: "A", crash: 1 },
  B:     { name: "Second theme", at: "far", fl: 2, br: "stab", st: "ostinato", bs: "gallop", tp: "battle", dyn: 0.96, mel: "B", run: 1, crash: 1 },
  drums: { name: "War drums", at: "far", fl: 0, br: "fanfare", st: "ostinato", bs: "pedal", tp: "battle", dyn: 0.88, cresc: 1, snare: "battle" },
  call:  { name: "Herald's call", at: "home", fl: "call", br: "answer", st: "trem", bs: "pedal", tp: "pedal", dyn: 0.82, cresc: 1 },
  rise:  { name: "Charge", at: "far", fl: 2, br: "stab", st: "gallop", bs: "run", tp: "gallop", dyn: 0.95, mel: "C", cresc: 1 },
  Af:    { name: "Theme, full", at: "home", fl: 3, br: "hold", st: "feel", bs: "walk", tp: "feel", dyn: 1, mel: "A", run: 1, crash: 1 },
  outro: { name: "Finale", at: "home", fl: "tag", br: "hold", st: "trem", bs: "half", tp: "end", dyn: 0.92, end: 1 },
};
const MAX_SEC = 95, PLAN_SEC = [90, 60, 30];   // the length menu: about 1½ minutes, 1 minute, 30 seconds, then 16 and 8 bars
// Picks the song's form and fits it to its time (fewer sections at slow tempos, an extra one at fast tempos).
function buildForm(rc, lenIdx, bpb){
  if (lenIdx === 3) return [["A", 8], ["Af", 8]];                // 16 and 8 bars: the theme alone, loops cleanly
  if (lenIdx === 4) return [["A", 8]];
  const maxBars = Math.max(8, Math.floor((PLAN_SEC[lenIdx] || 90) * S.bpm / 60 / bpb));
  const st = S.style | 0, bridge = pickW(rc, [["drums", st === 1 || st === 3 ? 1.6 : 0.9], ["call", st === 0 ? 1.6 : 0.8], ["rise", st === 1 ? 1.4 : 1]]);
  const T = pickW(rc, [
    [["intro", "A", "B", "A2", bridge, "Af", "outro"], 3],
    [["intro", "A", "A2", "B", "Af", "outro"], 2],
    [["intro", "A", "B", bridge, "Af", "outro"], 1.5],
    [["intro", "A", "B", "A2", "B", "Af", "outro"], 1.2],
    [["intro", "A", bridge, "A2", "B", "Af", "outro"], 1],
  ]).slice();
  const len = { intro: 2 + ri(rc, 3), outro: 2 + ri(rc, 2), A: 8, A2: 8, Af: 8, B: 8, drums: 4, call: 4 + 2 * ri(rc, 2), rise: 4 };
  if (bpb <= 2.5) for (const k in len) len[k] *= 2;       // short bars (2/4, 5/8): sections twice as many bars
  const bars = () => T.reduce((a, k) => a + len[k], 0);
  if (lenIdx === 2){ T.length = 0; T.push("intro", "A", "outro"); len.intro = 1 + ri(rc, 2); len.outro = 2; if (bpb <= 2.5){ len.intro *= 2; len.outro *= 2; } }
  // too long: shorter intro and ending, then the bridge and theme repeats drop out (the second theme stays), then themes halve
  const count = k => T.filter(x => x === k).length, body = () => T.filter(x => x !== "intro" && x !== "outro").length;
  const dropOne = () => {
    for (const k of [bridge, "A2", "B"]){ const i = T.lastIndexOf(k); if (i > 0 && (k !== "B" || count("B") > 1 || body() > 2) && body() > 2){
      const t2 = T.slice(); t2.splice(i, 1); if (t2.some((x, j) => x === "B" && t2[j + 1] === "B")) continue;   // never two second themes in a row
      T.splice(i, 1); return true; } }
    return false; };
  while (bars() > maxBars){
    if (len.intro > 2){ len.intro--; continue; }
    if (len.outro > 2){ len.outro--; continue; }
    if (dropOne()) continue;
    if (len.intro > 1){ len.intro--; continue; }
    if (len.A > 4 * (bpb <= 2.5 ? 2 : 1)){ len.A = len.A2 = len.Af = len.B = len.A / 2; continue; }
    if (T.includes("intro")){ T.splice(T.indexOf("intro"), 1); continue; }
    break;
  }
  // room to spare (fast tempos, 3/4): more rounds of the second theme and the theme, then a bridge, before the full theme
  if (lenIdx <= 1){
    let add = 0;
    while (bars() + len.B <= maxBars && add < 4){ const i = T.indexOf("Af"), k = T[i - 1] === "B" ? "A2" : "B";   // never two of the same in a row
      T.splice(i, 0, k); add++; }
    if (!T.includes(bridge) && bars() + len[bridge] <= maxBars) T.splice(T.indexOf("Af"), 0, bridge);
    while (bars() + 1 <= maxBars && len.intro < 4){ len.intro++; }
  }
  return T.map(k => [k, len[k]]);
}

/* ---------- sounds ----------
   o: oscillators [wave, ratio, gain]; u: unison voices; dt: detune cents; a/d/s/r: envelope (s); c: filter cutoff Hz,
   ce: cutoff after the decay; q; fm: [ratio, index, decay s]; vib: [rate Hz, cents]; trem: [rate, depth]; rv: reverb send;
   g: level; wind: wind expression (br breath, sc scoop cents); pluck / bow: how the String model plays it;
   oct: plays an octave up (+1) or down (-1); gm: General MIDI program (the recorded instrument, and the saved MIDI file) */
const TP = (n, x) => Object.assign({ n, cat: "Trumpets & lead horns", o: [["sawtooth",1,0.5],["square",2,0.06]], u: 1, dt: 0,
  a: 0.03, d: 0.5, s: 0.9, r: 0.18, c: 2600, q: 1.2, rv: 0.4, g: 0.85, vib: [5.4, 9], wind: 1, br: 0.035, sc: 14, gm: 56 }, x);
const LD = (n, x) => Object.assign({ n, cat: "Lead strings, reeds & voices", o: [["sawtooth",1,0.4],["sawtooth",1.003,0.3]], u: 2, dt: 8,
  a: 0.08, d: 1, s: 0.9, r: 0.4, c: 2200, rv: 0.45, g: 0.8, vib: [5.6, 12], bow: 1, gm: 48 }, x);
const BR = (n, x) => Object.assign({ n, cat: "Horns & brass", o: [["sawtooth",1,0.45],["sine",1,0.35]], u: 2, dt: 6,
  a: 0.07, d: 0.8, s: 0.9, r: 0.35, c: 1400, rv: 0.5, g: 0.75, vib: null, gm: 60 }, x);
const CH = (n, x) => Object.assign({ n, cat: "Choir & organ", o: [["sawtooth",1,0.2],["sine",1,0.6]], u: 3, dt: 10,
  a: 0.3, d: 1, s: 0.9, r: 0.8, c: 1300, q: 1.4, rv: 0.6, g: 0.7, vib: [5, 6], gm: 52 }, x);
const ST = (n, x) => Object.assign({ n, cat: "Strings", o: [["sawtooth",1,0.35],["sawtooth",1.003,0.3]], u: 3, dt: 9,
  a: 0.12, d: 1, s: 0.9, r: 0.5, c: 1800, rv: 0.5, g: 0.72, vib: [5, 8], bow: 1, gm: 48 }, x);
const BS = (n, x) => Object.assign({ n, cat: "Low brass & basses", o: [["sawtooth",1,0.4],["sine",1,0.5]], u: 1, dt: 0,
  a: 0.04, d: 0.5, s: 0.85, r: 0.25, c: 750, rv: 0.3, g: 0.9, vib: null, gm: 58 }, x);
const DR = (n, x) => Object.assign({ n, cat: "Timpani & field drums", o: [["sine",1,1],["sine",1.5,0.35],["sine",2.0,0.18]], u: 1, dt: 0,
  a: 0.003, d: 1.6, s: 0, r: 1.6, c: 1200, ce: 300, rv: 0.55, g: 0.95, pluck: 1, fm: [1.48, 0.6, 0.25], gm: 47 }, x);
const SOUNDS = [
  // ---- trumpets & lead horns (the melody)
  TP("Royal Trumpet"),
  TP("Herald's Trumpet", { c: 3200, vib: [5.8, 7], a: 0.02, sc: 10, g: 0.8 }),
  TP("Twin Trumpets", { u: 2, dt: 7, g: 0.8 }),
  TP("Distant Tower Trumpet", { c: 1800, rv: 0.85, vib: [5, 8] }),
  TP("Muted Trumpet", { c: 1500, q: 3, br: 0.02, gm: 59 }),
  TP("Heroic French Horn", { o: [["sawtooth",1,0.35],["sine",1,0.5]], c: 1200, a: 0.06, sc: 16, vib: [4.8, 6], gm: 60 }),
  TP("Noble Trombone", { o: [["sawtooth",1,0.45],["sine",1,0.4]], c: 1400, a: 0.05, sc: 20, vib: [4.6, 6], oct: -1, gm: 57 }),
  TP("Brass Section Lead", { u: 3, dt: 9, c: 2000, gm: 61 }),
  TP("Highland War Pipes", { o: [["sawtooth",1,0.4],["square",1,0.2]], c: 2400, q: 2.5, vib: null, sc: 4, br: 0.05, gm: 109 }),
  // ---- lead strings, reeds & voices
  LD("Violin Section Lead", { gm: 48 }),
  LD("Solo Violin", { u: 1, c: 2600, vib: [5.8, 16], a: 0.06, gm: 40 }),
  LD("Heroic Cellos", { c: 1500, oct: -1, gm: 42 }),
  LD("Castle Oboe", { o: [["sawtooth",1,0.42],["square",2,0.05]], u: 1, c: 1700, q: 2.4, wind: 1, br: 0.04, sc: 12, vib: [5.6, 10], bow: 0, gm: 68 }),
  LD("Knights' Choir", { o: [["sawtooth",1,0.2],["sine",1,0.6]], c: 1300, q: 1.6, a: 0.2, bow: 0, vib: [5, 7], gm: 52 }),
  // ---- horns & brass (chords)
  BR("French Horns"),
  BR("Brass Section", { c: 1900, gm: 61 }),
  BR("Trombone Choir", { c: 1500, gm: 57 }),
  BR("Royal Brass Ensemble", { u: 3, dt: 8, c: 1700, gm: 61 }),
  BR("Low Horns", { c: 1000, oct: -1, gm: 60 }),
  BR("Trumpet Section", { c: 2300, gm: 56 }),
  BR("Tuba & Horns", { c: 900, oct: -1, gm: 58 }),
  // ---- choir, organ & hits
  CH("Castle Choir"),
  CH("Cathedral Organ", { o: [["sine",1,0.7],["sine",2,0.35],["sine",4,0.1]], u: 1, a: 0.05, s: 1, r: 0.4, c: 2200, vib: null, gm: 19 }),
  CH("Battle Choir Oohs", { gm: 53 }),
  // ---- strings
  ST("Battle Strings"),
  ST("Tremolo Strings", { trem: [11, 0.4], gm: 44 }),
  ST("Warm String Section", { c: 1400, a: 0.25, gm: 49 }),
  ST("Driving Violas", { c: 1600, a: 0.05, gm: 41 }),
  ST("Cello Section", { c: 1100, oct: -1, gm: 42 }),
  ST("Violins", { c: 2200, a: 0.06, vib: [5.8, 12], gm: 40 }),
  ST("Pizzicato Strings", { a: 0.004, d: 0.5, s: 0, r: 0.45, c: 1500, ce: 600, pluck: 1, bow: 0, gm: 45 }),
  ST("Harp of the Court", { o: [["triangle",1,0.9],["sine",2,0.18]], u: 1, a: 0.004, d: 2.4, s: 0, r: 2, c: 2100, ce: 850, pluck: 1, bow: 0, gm: 46 }),
  // ---- low brass & basses
  BS("Tuba"),
  BS("Bass Trombones", { o: [["sawtooth",1,0.5],["sine",1,0.3]], c: 950, sc: 12, gm: 57 }),
  BS("Bowed Contrabass", { o: [["sawtooth",1,0.35],["sawtooth",1.003,0.3]], u: 2, dt: 8, a: 0.06, c: 700, bow: 1, vib: [4.6, 5], gm: 43 }),
  BS("Cellos & Basses", { o: [["sawtooth",1,0.35],["sawtooth",1.003,0.3]], u: 2, dt: 8, a: 0.08, c: 850, bow: 1, vib: [4.8, 6], gm: 42 }),
  BS("Bassoon", { o: [["sawtooth",1,0.35],["square",1,0.2]], c: 800, vib: [5, 5], gm: 70 }),
  BS("Pizzicato Basses", { o: [["triangle",1,0.85],["sine",2,0.12]], a: 0.006, d: 1.3, s: 0, r: 0.6, c: 900, ce: 380, pluck: 1, vib: null, gm: 45 }),
  BS("Low Horn Pedal", { c: 800, gm: 60 }),
  // ---- timpani (kettle drums); the field snare and cymbals are added by the drum part itself
  DR("Concert Timpani"),
  DR("Thunder Timpani", { rv: 0.8, d: 2.2, r: 2.2, g: 1.05 }),
  DR("Kettle Drums", { d: 1.2, r: 1.2, c: 1500, ce: 380, rv: 0.45 }),
  DR("Distant Castle Timpani", { rv: 0.95, c: 900, ce: 250, g: 1.1 }),
];
const PART_CATS = [["Trumpets & lead horns", "Lead strings, reeds & voices"], ["Horns & brass", "Choir & organ"], ["Strings"], ["Low brass & basses"], ["Timpani & field drums"]];
const NP = PARTS.length;
const byName = nm => SOUNDS.findIndex(x => x.n === nm);
const DEF_INST = [byName("Royal Trumpet"), byName("French Horns"), byName("Battle Strings"), byName("Tuba"), byName("Concert Timpani")];
const DEF_ENG = [5, 5, 5, 5, 5];   // recorded SoundFont instruments for every part
const W1 = ["Royal","Golden","Crimson","Iron","Silver","Lion","Dragon","Crown","Banner","Eagle","Valiant","Storm","Ember","High","Sun","Steel","Thunder","Noble","Gallant","Ivory"];
const W2 = ["Keep","Citadel","Throne","Legion","Vanguard","Bastion","Rampart","Field","Pass","Gate","Host","Hall","Banners","Shield","Lance","Bridge"];
const W3 = ["Fanfare","March","Anthem","Charge","Triumph","Herald","Oath","Siege","Procession","Clash","Rally","Coronation","Crusade","Victory","Muster","Tourney"];

const fill = (id, arr) => $(id).innerHTML = arr.map((v,i) => `<option value="${i}">${v}</option>`).join("");
fill("key", KEYS); fill("style", STYLES); fill("jour", JOURNEYS.map(j => j[0])); fill("len", LENGTHS); fill("feel", ["Surprise me (every song different)", ...FEELS]);
$("sig").innerHTML = METER_ORDER.map(k => `<option value="${k}">${METERS[k].n}</option>`).join("");
const soundOptions = k => [...new Set(SOUNDS.map(x => x.cat))].sort((a, b) => (PART_CATS[k].includes(b) ? 1 : 0) - (PART_CATS[k].includes(a) ? 1 : 0)).map(cat => `<optgroup label="${cat}">` +
  SOUNDS.map((x, i) => x.cat === cat ? `<option value="${i}">${x.n}</option>` : "").join("") + "</optgroup>").join("");
$("parts").innerHTML = PARTS.map((p, k) => `<div class="part"><h3><i style="background:${PART_COLOR[k]}"></i>${p}</h3><div class="two">
  <div><label for="inst${k}">Sound</label><select id="inst${k}">${soundOptions(k)}</select></div>
  <div><label for="eng${k}">Synth type</label><select id="eng${k}">${ENGINES.map((e, i) => `<option value="${i}">${e}</option>`).join("")}</select></div></div></div>`).join("");

let S = { key: 9, jour: 0, style: 0, len: 0, sig: 4, bpm: 112, inst: DEF_INST.slice(), eng: DEF_ENG.slice(), endless: false, reps: 1, fadeEnd: false,
          mix: null, dens: 0.6, orn: 0.3, feel: 0, vary: 0.5, drums: true, fx: true, seed: 12345, cseed: 777, name: "" };
let clip = null;

function rng(seed){ let a = seed >>> 0; return () => { a = (a + 0x6D2B79F5) >>> 0; let t = a; t = Math.imul(t ^ t >>> 15, t | 1); t ^= t + Math.imul(t ^ t >>> 7, t | 61); return ((t ^ t >>> 14) >>> 0) / 4294967296; }; }
const ri = (r, n) => Math.floor(r() * n);
const pickW = (r, opts) => { let tot = 0; for (const [, w] of opts) tot += Math.max(0, w); let x = r() * tot; for (const [v, w] of opts){ x -= Math.max(0, w); if (x <= 0) return v; } return opts[0][0]; };
const parseProg = txt => txt.split("|").map(b => b.trim().split(/\s+/).map(c => [parseInt(c, 10), c.slice(-1)]));
const pcs = (root, q) => [root % 12, (root + (q === "m" ? 3 : 4)) % 12, (root + 7) % 12];

/* ---------- the generator ---------- */
function generate(){
  const r = rng(S.seed), rc = rng(S.cseed ^ 0x2545F491);
  const MT = METERS[S.sig] || METERS[4], G = MT.g, SL = 4, barSl = G.reduce((a, x) => a + x, 0), bpb = barSl / SL, half = MT.half;   // 16th-note slots
  const gStarts = G.map((_, i) => G.slice(0, i).reduce((a, x) => a + x, 0));   // where each beat group starts in a bar
  const isGroupStart = o => gStarts.includes(((o % barSl) + barSl) % barSl);
  const style = S.style | 0, vary = Math.min(1, S.vary + (style === 3 ? 0.15 : 0));
  const lively = style === 1, gentle = style === 2, medieval = style === 3, drumsOn = S.drums !== false;
  // ---- the song's rhythm feel
  const fi = S.feel > 0 ? Math.min(FEELS.length, S.feel) - 1
           : pickW(r, [[0, 1.6 + (gentle ? 2.5 : 0)], [1, 1.6 + (medieval ? 2 : 0)], [2, 2.2 + (style === 0 ? 1.5 : 0)], [3, 1.2], [4, 1.2 + (lively ? 2.5 : 0)]]);
  const FEEL = { fi,
    bass: pickW(r, [[["half", 2], ["root5", 1]], [["root5", 3], ["walk8", 1]], [["lilt", 2], ["root5", 1.5]], [["sync", 3], ["root5", 1]], [["gallop", 3], ["walk8", 1]]][fi]),
    brass: pickW(r, [[["hold", 3], ["swell", 1.5]], [["march", 3], ["hold", 1]], [["fanfare", 3], ["stab", 1]], [["sync", 2.5], ["stab", 1.5]], [["gallop", 2], ["stab", 2]]][fi]),
    str: pickW(r, [[["pad", 2], ["trem", 1.5]], [["beats", 2], ["ostinato", 1.5]], [["ostinato", 2], ["after", 1]], [["sync", 2], ["ostinato", 1.5]], [["gallop", 3], ["ostinato", 1.5]]][fi]),
    timp: pickW(r, [[["boom", 3], ["march", 1]], [["march", 3]], [["march", 2], ["fanfare", 1.5]], [["sync", 2], ["march", 1]], [["gallop", 3], ["battle", 1]]][fi]) };
  // ---- the theme's mode: major and Mixolydian for the royal styles, minor for battle, modal for the medieval march
  const themeMode = lively ? pickW(rc, [["min", 0.5], ["hmin", 0.3], ["dor", 0.2]])
                  : medieval ? pickW(rc, [["dor", 0.4], ["mix", 0.35], ["min", 0.25]])
                  : vary < 0.2 ? "maj" : pickW(rc, [["maj", 0.65], ["mix", 0.2 + vary * 0.15], ["lyd", 0.05 + vary * 0.1]]);
  const minorHome = MINOR(themeMode), farMode = minorHome ? "maj" : "min";
  const jv = JOURNEYS[S.jour] ? JOURNEYS[S.jour][1] : "rel", jOff = jv === "rel" ? (minorHome ? 3 : -3) : jv;
  const home = S.key, far = (S.key + jOff + 12) % 12;
  const lenIdx = Math.max(0, Math.min(LENGTHS.length - 1, S.len | 0)), form = buildForm(rc, lenIdx, bpb);
  const hasEnd = form[form.length - 1][0] === "outro";
  // ---- chords: one progression per kind of section, so every return of the theme has the same chords
  const progs = {};
  const bankOf = fam => {
    if (fam === "B") return BANK[minorHome ? "B_m" : "B"];
    if (fam === "A") return BANK[minorHome ? "A_m" : "A"];
    if (minorHome && BANK[fam + "_m"]) return BANK[fam + "_m"];
    return BANK[fam]; };
  const choose = fam => { const bank = bankOf(fam);
    let prog = parseProg(bank[pickW(rc, bank.map((_, i) => [i, i === 0 && style === 0 ? 1.6 : 1]))]);
    prog = prog.map((bar, bi) => bar.map(([s, q]) => {     // with more Variation a few chords swap to their relatives
      if (bi < prog.length - 1 && bi > 0 && rc() < vary * 0.08) return q === "M" ? [(s + 9) % 12, "m"] : [(s + 3) % 12, "M"];
      return [s, q];
    }));
    return prog; };
  const famOf = k => k === "A2" || k === "Af" ? "A" : k;
  const bars = [], secs = [];
  for (const [k, nb] of form){
    const fam = famOf(k), def = Object.assign({}, KINDS[k]);
    if (minorHome && (k === "drums" || k === "rise")) def.at = "home";     // a minor home fights its battles at home
    const key = def.at === "home" ? home : far;
    if (!progs[fam]) progs[fam] = choose(fam);
    let prog = progs[fam];
    if (fam === "intro" || fam === "outro") prog = prog.slice(-nb);
    if (k === "intro"){ if (rc() < 0.55) def.fl = "call"; if (rc() < 0.4) def.st = "pad"; if (rc() < 0.35) def.br = "hold"; }   // often the herald calls first, as in the file
    if (k === "outro" && rc() < 0.2) def.fl = 0;           // sometimes the brass and strings finish alone
    if (k === "B" && lively && rc() < 0.5) def.fl = 3;
    const mode = fam === "A" || k === "intro" || k === "outro" || k === "call" ? themeMode
               : def.at === "home" ? themeMode : farMode;
    secs.push({ sk: k, name: def.name, bar0: bars.length, n: nb, def });
    for (let b = 0; b < nb; b++){
      const src = prog[b % prog.length];
      const ch = src.map(([s, q], i) => ({ root: (key + s) % 12, q, at: src.length > 1 ? (i ? half : 0) : 0, len: src.length > 1 ? (i ? barSl - half : half) : barSl }));
      bars.push({ sk: k, sec: def, key, mode, ch, inSec: b, secLen: nb, secIdx: secs.length - 1 });
    }
  }
  const last = bars[bars.length - 1];
  if (hasEnd){ const k = last.key; last.ch = [{ root: k, q: !MINOR(last.mode) || r() < 0.6 ? "M" : "m", at: 0, len: barSl }]; }   // ends at home (a minor song usually ends in triumph, on a major chord)
  const nb = bars.length, total = nb * bpb, notes = [];
  const chordAt = slot => { const b = bars[Math.max(0, Math.min(nb - 1, Math.floor(slot / barSl)))], o = ((slot % barSl) + barSl) % barSl; let c = b.ch[0]; for (const x of b.ch) if (o >= x.at) c = x; return { b, c }; };
  // a scale for each chord: the section's mode if the chord belongs to it, else the nearest related mode, else the chord's own
  const scaleOf = (b, c) => {
    const sec = MODES[b.mode].map(x => (x + b.key) % 12), tones = pcs(c.root, c.q);
    if (tones.every(t => sec.includes(t))) return sec;
    for (const m of RELATED[b.mode]){ const sc = MODES[m].map(x => (x + b.key) % 12); if (tones.every(t => sc.includes(t))) return sc; }
    return MODES[c.q === "M" ? "mix" : "dor"].map(x => (x + c.root) % 12);
  };
  const add = (k, slot, len, p, v, extra) => { if (slot >= nb * barSl - 1e-6 || slot < 0) return; notes.push(Object.assign({ k, t: slot / SL, d: Math.max(0.04, Math.min(len, nb * barSl - slot) / SL), p, v: Math.max(20, Math.min(122, Math.round(v))) }, extra || {})); };
  const dynAt = b => b.sec.dyn * (b.sec.cresc ? 0.8 + 0.3 * b.inSec / Math.max(1, b.secLen - 1) : 1);
  const groupsIn = (from, len) => { const g = []; gStarts.forEach((x, i) => { if (x >= from && x < from + len) g.push([x, Math.min(G[i], from + len - x)]); }); return g.length ? g : [[from, len]]; };
  const secEnd = bi => bars[bi].inSec === bars[bi].secLen - 1;                 // the last bar of its section
  const nextBig = bi => bi + 1 < nb && bars[bi + 1].inSec === 0 && (bars[bi + 1].sec.dyn >= 0.9 || bars[bi + 1].sec.crash);

  // ---- low brass & bass: the song's bass feel, played on the meter's beat groups
  let prevBass = 40;
  const nearR = (pc, around) => { let best = 0, bd = 99; for (let p = 28; p <= 52; p++) if (p % 12 === pc && Math.abs(p - around) < bd){ bd = Math.abs(p - around); best = p; } return best; };
  for (let bi = 0; bi < nb; bi++){
    const b = bars[bi], dyn = dynAt(b);
    let m = b.sec.bs;
    if (gentle && (m === "walk" || m === "run" || m === "gallop")) m = "half";
    if (lively && m === "half" && !b.sec.end) m = "walk";
    if (bi === nb - 1 && hasEnd) m = "end";
    if (m === "walk") m = FEEL.bass;
    for (const c of b.ch){
      const s0 = bi * barSl + c.at;
      const rootPc = m === "pedal" ? b.key : c.root;
      const R = nearR(rootPc, Math.max(35, Math.min(45, prevBass))), F = R + 7 <= 52 ? R + 7 : R - 5, O = R + 12 <= 55 ? R + 12 : R;
      prevBass = R;
      if (m === "none") continue;
      if (m === "end"){ add(3, s0, c.len, R, 92 * dyn); add(3, s0, c.len, R - 12 >= 28 ? R - 12 : R, 70 * dyn); continue; }
      const nextC = chordAt(s0 + c.len).c, nextR = nearR(nextC.root, R);
      const grp = groupsIn(c.at, c.len), at = g => bi * barSl + g;
      if (m === "pedal"){ grp.forEach(([g, l], i) => add(3, at(g), l * 0.9, i % 2 ? F : R, (i ? 60 : 76) * dyn)); continue; }
      if (m === "half"){ const mid = grp.length >= 2 ? Math.floor(grp.length / 2) : -1;
        grp.forEach(([g, l], i) => { if (i === 0) add(3, at(g), (mid > 0 ? grp[mid][0] - g : c.len) - 0.5, R, 82 * dyn); else if (i === mid) add(3, at(g), c.at + c.len - g - 0.5, F, 70 * dyn); }); continue; }
      if (m === "root5"){ grp.forEach(([g, l], i) => add(3, at(g), l * 0.75, i === 0 ? R : i % 2 ? F : R, (i ? 66 : 84) * dyn)); continue; }
      if (m === "lilt"){ grp.forEach(([g, l], i) => { const a = i % 2 ? F : R, bq = i % 2 ? R : F;   // long-short: dotted eighth + 16th, or quarter + eighth
          if (l >= 6){ add(3, at(g), 3.6, a, (i ? 70 : 84) * dyn); add(3, at(g) + 4, 1.7, bq, 60 * dyn); }
          else if (l >= 4){ add(3, at(g), 2.6, a, (i ? 70 : 84) * dyn); add(3, at(g) + 3, 0.9, bq, 60 * dyn); }
          else add(3, at(g), l * 0.8, a, 72 * dyn); }); continue; }
      if (m === "gallop"){ grp.forEach(([g, l], i) => {    // the battle gallop: long-short-short in every beat
          const fig = l >= 6 ? [[0, 2], [4, 1], [5, 1]] : l >= 4 ? [[0, 2], [2, 1], [3, 1]] : [[0, l]];
          fig.forEach(([o, d], j) => add(3, at(g) + o, d * 0.85, j === 0 && i % 2 ? F : R, (j === 0 ? (i ? 74 : 86) : 58) * dyn)); }); continue; }
      if (m === "sync"){                                   // 3 + 3 + 2, leading into the next chord
        const pos = []; for (let o = 0; o < c.len; o += 8){ pos.push(o); if (o + 3 < c.len) pos.push(o + 3); if (o + 6 < c.len) pos.push(o + 6); }
        pos.forEach((o, i) => { const lastOne = i === pos.length - 1; let p = i === 0 ? R : i % 3 === 1 ? F : O;
          if (lastOne && nextR !== R && i > 0) p = nextR + (nextR > R ? -1 : 1) * 2;
          add(3, s0 + o, Math.min(2.8, (pos[i + 1] ?? c.len) - o - 0.2), p, (i === 0 ? 84 : 66) * dyn); }); continue; }
      // walk8 / run: eighth notes (three to a group in compound time), a run leads into the next chord
      const pats4 = [R, O, F, O], pats6 = [R, F, O];
      for (const [g, l] of grp){ const pat = l >= 6 ? pats6 : pats4;
        for (let o = 0; o < l; o += 2){
          let p = pat[(o / 2) % pat.length]; const lastOne = g + o + 2 >= c.at + c.len;
          if ((m === "run" || r() < 0.5) && lastOne && nextR !== R) p = nextR + (nextR > R ? -1 : 1) * (r() < 0.5 ? 1 : 2);
          add(3, at(g) + o, m === "run" ? 1.8 : 1.6, p, (o === 0 ? (g === c.at ? 84 : 72) : 60) * dyn); } }
    }
  }

  // ---- strings: voice-led chords, a driving ostinato, gallops, tremolo, runs into the big sections
  let voicing = null;
  const voiceChord = (c, lo = 55, hi = 67, prevV) => {
    const t = pcs(c.root, c.q), cands = [];
    for (let low = lo; low <= hi; low++) if (t.includes(low % 12)){
      const i = t.indexOf(low % 12), v = [low]; let p = low;
      for (let j = 1; j < 3; j++){ const pc = t[(i + j) % 3]; p++; while (p % 12 !== pc) p++; v.push(p); }
      v.push(low + 12); cands.push(v);
    }
    if (!prevV) return cands[Math.floor(cands.length / 2)];
    let best = cands[0], bd = 1e9; for (const v of cands){ const d = v.reduce((s, x, i) => s + Math.abs(x - prevV[i]), 0); if (d < bd){ bd = d; best = v; } } return best;
  };
  const ostFig = pickW(r, [[[0, 0, 1, 0, 2, 0, 1, 0], 1.2], [[0, 0, 0, 1, 0, 0, 2, 1], 1], [[0, 1, 2, 1, 0, 1, 2, 1], 0.8], [[0, 0, 2, 0, 0, 2, 1, 2], 0.8]]);
  for (let bi = 0; bi < nb; bi++){
    const b = bars[bi], dyn = dynAt(b); let m = b.sec.st;
    if (m === "feel") m = gentle && (FEEL.str === "ostinato" || FEEL.str === "gallop") ? "beats" : FEEL.str;
    if (gentle && m === "ostinato") m = "pad";
    if (bi === nb - 1 && hasEnd) m = "trem";
    for (const c of b.ch){
      const v = voiceChord(c, 55, 67, voicing); voicing = v; const s0 = bi * barSl + c.at, grp = groupsIn(c.at, c.len), n = lively ? 4 : 3;
      let lowR = 50; while (lowR % 12 !== c.root) lowR++;                       // the ostinato's register: violas and cellos
      const ost = [lowR, lowR + 7, lowR + 12];
      if (m === "beats") grp.forEach(([g, l], i) => { for (const p of v.slice(0, n)) add(2, bi * barSl + g, Math.min(l - 1, 3.4), p, (i ? 60 : 72) * dyn); });
      else if (m === "after"){                              // the "pah" after the bass's "oom"
        const hits = grp.length > 1 ? grp.slice(1) : [[c.at + 2, 2]];
        for (const [g, l] of hits) for (const p of v.slice(0, n)) add(2, bi * barSl + g, Math.min(l, 3) - 0.4, p, 62 * dyn);
      }
      else if (m === "ostinato"){                           // driving 16ths (8ths at fast tempos) on the root, 5th and octave
        const step = S.bpm > 110 ? 2 : 1;
        for (let o = 0, j = 0; o < c.len; o += step, j++){ const acc = isGroupStart(c.at + o);
          add(2, s0 + o, step * 0.8, ost[ostFig[j % 8]], (acc ? 74 : 54 + (o % 2 ? 0 : 5)) * dyn); }
        if (dyn >= 0.9) add(2, s0, c.len - 0.3, v[2], 46 * dyn);                    // a high held note over it
      }
      else if (m === "gallop"){ grp.forEach(([g, l], i) => {
          const fig = l >= 6 ? [[0, 2], [2, 2], [4, 1], [5, 1]] : [[0, 2], [2, 1], [3, 1]];
          fig.forEach(([o, d], j) => add(2, bi * barSl + g + o, d * 0.8, j === 0 ? ost[i % 2 ? 1 : 0] : ost[j === fig.length - 1 ? 2 : 0], (j ? 56 : 72) * dyn));
          if (i === 0) for (const p of v.slice(1, 3)) add(2, bi * barSl + g, 1.6, p, 58 * dyn); }); }
      else if (m === "sync"){ const pos = []; for (let o = 0; o < c.len; o += 8){ pos.push(o); if (o + 3 < c.len) pos.push(o + 3); if (o + 6 < c.len) pos.push(o + 6); }
        pos.forEach((o, i) => { for (const p of v.slice(0, n)) add(2, s0 + o, Math.min(2.6, (pos[i + 1] ?? c.len) - o - 0.3), p, (i ? 60 : 70) * dyn); }); }
      else if (m === "trem") for (const p of v.slice(0, n)) add(2, s0, c.len - 0.2, p, 56 * dyn, { tr: 1 });
      else for (const p of v.slice(0, 3)) add(2, s0, c.len - 0.2, p, 56 * dyn);
    }
    // a string run up into a big section
    if (secEnd(bi) && bi + 1 < nb && bars[bi + 1].sec.run && r() < 0.75){
      const nb1 = bars[bi + 1], c1 = nb1.ch[0], sc = scaleOf(nb1, c1), end = (bi + 1) * barSl;
      let p = 72; while (p % 12 !== c1.root) p++;
      const run = []; let q = p; for (let i = 0; i < 8; i++){ q--; while (!sc.includes(((q % 12) + 12) % 12)) q--; run.unshift(q); }
      run.forEach((x, i) => add(2, end - 4 + i * 0.5, 0.5, x, 50 + i * 4, { o: 1 }));
    }
  }

  // ---- brass: horns and trombones on the chords, voiced open (5ths and octaves) for the medieval sound
  let bVoice = null;
  const voiceBrass = (c, open) => {
    const t = pcs(c.root, c.q); let low = 46; while (low % 12 !== c.root) low++;
    if (open) return [low, low + 7, low + 12, low + 19];                     // root, 5th, octave, 5th: no 3rd, like a medieval cadence
    const v = voiceChord(c, 50, 61, bVoice); return v;
  };
  for (let bi = 0; bi < nb; bi++){
    const b = bars[bi], dyn = dynAt(b); let m = b.sec.br;
    if (m === "late") m = b.inSec < 4 ? "none" : FEEL.brass === "hold" || FEEL.brass === "swell" ? "hold" : "march";
    if (m === "feel") m = FEEL.brass;
    if (gentle && (m === "stab" || m === "gallop" || m === "sync")) m = "hold";
    if (bi === nb - 1 && hasEnd) m = "final";
    for (const c of b.ch){
      const open = medieval ? r() < 0.7 : r() < 0.18, v = voiceBrass(c, open); if (!open) bVoice = v;
      const s0 = bi * barSl + c.at, grp = groupsIn(c.at, c.len), n = dyn >= 0.9 ? 4 : 3, vs = v.slice(0, n), at = g => bi * barSl + g;
      if (m === "none") continue;
      if (m === "hold" || m === "final") for (const p of vs) add(1, s0, c.len - 0.25, p, (m === "final" ? 86 : 64) * dyn);
      else if (m === "swell") for (const p of vs) add(1, s0, c.len - 0.25, p, 66 * dyn, { sw: 1 });
      else if (m === "march") grp.forEach(([g, l], i) => { for (const p of vs) add(1, at(g), Math.min(l * 0.7, 3), p, (i ? 60 : 74) * dyn); });
      else if (m === "stab"){ grp.forEach(([g, l], i) => { if (i % 2) return; for (const p of vs) add(1, at(g), 1.4, p, (i ? 66 : 80) * dyn); });
        const lg = grp[grp.length - 1]; if (lg[1] >= 4) for (const p of vs) add(1, at(lg[0]) + lg[1] - 2, 1.2, p, 62 * dyn); }
      else if (m === "sync"){ const pos = []; for (let o = 0; o < c.len; o += 8){ pos.push(o); if (o + 3 < c.len) pos.push(o + 3); if (o + 6 < c.len) pos.push(o + 6); }
        pos.forEach((o, i) => { for (const p of vs) add(1, s0 + o, Math.min(2.6, (pos[i + 1] ?? c.len) - o - 0.3), p, (i ? 62 : 76) * dyn); }); }
      else if (m === "gallop") grp.forEach(([g, l], i) => { const fig = l >= 6 ? [[0, 2], [4, 1], [5, 1]] : [[0, 2], [2, 1], [3, 1]];
          fig.forEach(([o, d], j) => { for (const p of vs.slice(0, j ? 2 : n)) add(1, at(g) + o, d * 0.8, p, (j ? 56 : 74) * dyn); }); });
      else if (m === "fanfare" || m === "answer"){          // the file's figure: an eighth and three quick tongued notes, then a held chord
        if (m === "answer" && b.inSec % 2 === 0){ for (const p of vs.slice(0, 3)) add(1, s0, c.len - 0.25, p, 52 * dyn); continue; }
        grp.forEach(([g, l], i) => {
          if (i === 0){ const fig = l >= 6 ? [[0, 3], [3, 1], [4, 1], [5, 1]] : [[0, 2], [2, 0.667], [2.667, 0.667], [3.333, 0.667]];
            fig.forEach(([o, d], j) => { for (const p of vs.slice(0, 3)) add(1, at(g) + o, d * 0.8, p, (j ? 62 : 76) * dyn); }); }
          else if (i === 1) for (const p of vs) add(1, at(g), c.at + c.len - g - 0.3, p, 72 * dyn);
        });
      }
    }
  }

  // ---- timpani & drums: the tonic and dominant drums, rolls into the big sections, field snare and cymbals
  const timpOf = (key, c) => {
    let T = 41; while (T % 12 !== key) T++; const D = T + 7 <= 52 ? T + 7 : T - 5;
    let F4 = T + 5 <= 52 ? T + 5 : T - 7;
    const t = pcs(c.root, c.q);
    if (c.root === key) return [T, D]; if (c.root === (key + 7) % 12) return [D, T]; if (c.root === (key + 5) % 12) return [F4, T];
    if (t.includes(key % 12)) return [T, D]; if (t.includes((key + 7) % 12)) return [D, T];
    let R = 41; while (R % 12 !== c.root) R++; return [R, R + 7 <= 52 ? R + 7 : R - 5];   // a pedal timpani retuned to the chord
  };
  const roll = (from, to, p, v0, v1, step = 0.667) => { for (let s = from, i = 0, n = Math.max(1, (to - from) / step); s < to - 1e-6; s += step, i++) add(4, s, step * 1.6, p, v0 + (v1 - v0) * i / n, { o: 1 }); };
  const snare = (slot, v, extra) => { if (drumsOn) add(4, slot, 0.5, 38, v, Object.assign({ dr: "sn" }, extra || {})); };
  const crash = (slot, v) => { if (drumsOn) add(4, slot, 8, 49, v, { dr: "cy" }); };
  const snRoll = (from, to, v0, v1) => { if (!drumsOn) return; for (let s = from, i = 0, n = (to - from) / 0.5; s < to - 1e-6; s += 0.5, i++) snare(s, v0 + (v1 - v0) * i / n, { rl: 1 }); };
  for (let bi = 0; bi < nb; bi++){
    const b = bars[bi], dyn = dynAt(b); let m = b.sec.tp;
    if (m === "feel") m = gentle && FEEL.timp !== "boom" ? (b.sk === "Af" ? "march" : "boom") : FEEL.timp;
    const s0b = bi * barSl, rollEnd = secEnd(bi) && nextBig(bi) && r() < (lively ? 0.85 : 0.65);
    if (b.inSec === 0 && b.sec.crash && bi > 0 && dyn >= 0.88) crash(s0b, 92 * dyn);
    if (bi === nb - 1 && hasEnd){                          // the last chord: a big hit with a crash, and it rings
      const [P] = timpOf(b.key, b.ch[0]); add(4, s0b, barSl, P, 112 * dyn); add(4, s0b, barSl, P - 12 >= 36 ? P - 12 : P, 80 * dyn); crash(s0b, 104 * dyn); continue; }
    if (m === "end" && bi === nb - 2 && hasEnd){ const [P] = timpOf(b.key, b.ch[b.ch.length - 1]); roll(s0b, s0b + barSl, P, 42, 104); snRoll(s0b + barSl / 2, s0b + barSl, 40, 96); continue; }
    if (m === "intro"){                                    // soft hits, then a roll into the theme
      const [P] = timpOf(b.key, b.ch[0]);
      if (secEnd(bi)) { roll(s0b, s0b + barSl, P, 36, 100); if (lively || r() < 0.5) snRoll(s0b + barSl / 2, s0b + barSl, 34, 88); }
      else add(4, s0b, barSl, P, 62 * dyn);
      continue;
    }
    for (const c of b.ch){
      const [P, Q] = timpOf(b.key, c), s0 = s0b + c.at, grp = groupsIn(c.at, c.len), at = g => s0b + g;
      const lastG = grp[grp.length - 1], rollHere = rollEnd && c === b.ch[b.ch.length - 1];
      const body = rollHere ? grp.slice(0, -1) : grp;
      if (m === "boom" || m === "end"){ if (body.length) add(4, s0, c.len, P, 88 * dyn); }
      else if (m === "pedal"){ if (c.at === 0 && body.length) add(4, s0, c.len, P, 54 * dyn); }
      else if (m === "march") body.forEach(([g, l], i) => add(4, at(g), l, i % 2 ? Q : P, (i ? 64 : 88) * dyn));
      else if (m === "fanfare") body.forEach(([g, l], i) => { if (i === 0){ const fig = l >= 6 ? [[0, 3], [3, 1], [4, 1], [5, 1]] : [[0, 2], [2, 0.667], [2.667, 0.667], [3.333, 0.667]];
          fig.forEach(([o, d], j) => add(4, at(g) + o, d, P, (j ? 62 : 90) * dyn)); } else add(4, at(g), l, i % 2 ? Q : P, 70 * dyn); });
      else if (m === "gallop") body.forEach(([g, l], i) => { const fig = l >= 6 ? [[0, 2], [4, 1], [5, 1]] : [[0, 2], [2, 1], [3, 1]];
          fig.forEach(([o, d], j) => add(4, at(g) + o, d, j === 0 && i % 2 ? Q : P, (j ? 56 : (i ? 76 : 90)) * dyn)); });
      else if (m === "sync"){ const pos = []; for (let o = 0; o < c.len; o += 8){ pos.push(o); if (o + 3 < c.len) pos.push(o + 3); if (o + 6 < c.len) pos.push(o + 6); }
        pos.forEach((o, i) => { if (rollHere && o >= lastG[0]) return; add(4, s0 + o, 2, i % 3 === 1 ? Q : P, (i ? 70 : 90) * dyn); }); }
      else if (m === "battle") body.forEach(([g, l], i) => {   // boom ... ba-ba BOOM: a hit on every beat, two 16ths leading into the next bar
          add(4, at(g), l, i % 2 ? Q : P, (i === 0 ? 96 : 76) * dyn);
          if (i === body.length - 1 && l >= 4 && !rollHere){ add(4, at(g) + l - 2, 1, P, 64 * dyn); add(4, at(g) + l - 1, 1, P, 72 * dyn); } });
      if (rollHere){ roll(at(lastG[0]), at(lastG[0]) + lastG[1], P, 44, 100); snRoll(at(lastG[0]), at(lastG[0]) + lastG[1], 38, 92); }
    }
    // the field snare: a march cadence on the theme, 16th-note drive in the war drums and the battle
    const sm = b.sec.snare || (m === "battle" ? "battle" : (m === "march" || m === "gallop" || m === "fanfare") && dyn >= 0.84 && !gentle ? "march" : null);
    if (sm && drumsOn) G.forEach((gl, i) => { const g = s0b + gStarts[i];
      if (rollEnd && i === G.length - 1) return;
      if (sm === "battle"){ for (let o = 0; o < gl; o += 2) snare(g + o, (o === 0 ? 70 : 44) * dyn); if (i === G.length - 1){ snare(g + gl - 1, 40 * dyn); } }
      else if (gl >= 6){ snare(g, (i ? 56 : 66) * dyn); snare(g + 4, 40 * dyn); snare(g + 5, 48 * dyn); }
      else if (i % 2 === 1 || G.length === 1){ snare(g, 64 * dyn); snare(g + 3, 42 * dyn); }
      else if (r() < 0.5){ snare(g + 2, 40 * dyn); snare(g + 3, 46 * dyn); } });
  }

  // ---- trumpet: motif-built fanfare melodies on the 16th grid
  // rhythm cells, one beat group each: [slot, length] notes in 16ths; rep = quick tongued notes on one pitch (the file's
  // "ta ta-ta-ta"), then a leap; span = a quarter-note triplet over two beats; h = hold; x = rest; tie = an off-beat note
  // held over. w: weights for the five feels (Majestic, Marching, Fanfare, Heroic, Galloping).
  const CELL4 = [
    { p: [[0,4]], w: [4, 3, 2.4, 2.4, 2], first: 3 },  { p: [[0,2],[2,2]], w: [1.2, 3, 1.5, 1.4, 1.6], first: 2 },
    { p: [[0,3],[3,1]], w: [0.8, 1.6, 2.8, 0.6, 1.2], first: 1.5 },
    { p: [[0,2],[2,0.667],[2.667,0.667],[3.333,0.667]], rep: 1, w: [0.15, 0.8, 2.6, 0.5, 1.2], first: 1.4 },
    { p: [[0,1.333],[1.333,1.333],[2.667,1.333]], w: [0.2, 0.5, 1.5, 0.5, 2.6], first: 1 },
    { p: [[0,2.667],[2.667,2.667],[5.333,2.667]], span: 2, w: [1.4, 0.5, 1.6, 1, 0.5] },
    { p: [[0,2],[2,1],[3,1]], w: [0, 0.4, 0.7, 0.4, 2.4], busy: 1 },
    { p: [[2,2]], w: [0.4, 0.3, 0.5, 2.2, 0.5], first: 1 },
    { tie: 1, w: [0, 0.2, 0.3, 2.2, 0.3] },
    { h: 1, w: [5, 2.2, 2, 1.8, 1.4] }, { x: 1, w: [1, 0.8, 0.8, 0.9, 0.7] } ];
  const CELL6 = [
    { p: [[0,6]], w: [4, 3, 2, 2, 2], first: 3 }, { p: [[0,4],[4,2]], w: [2, 3, 2.4, 1.5, 3.5], first: 3 },
    { p: [[0,2],[2,2],[4,2]], w: [0.6, 2, 1.2, 0.8, 2.2], first: 1.5 }, { p: [[0,3],[3,1],[4,2]], w: [0.3, 0.7, 3, 0.5, 1.4], first: 1.5 },
    { p: [[0,3],[3,1],[4,1],[5,1]], rep: 1, w: [0.15, 0.6, 2.4, 0.4, 1.6], first: 1.2 },
    { p: [[0,2],[2,4]], w: [0.4, 1, 0.8, 2.5, 1], first: 1 }, { p: [[2,4]], w: [0.3, 0.4, 0.4, 2, 0.5], first: 1 },
    { h: 1, w: [5, 2.2, 2, 1.8, 1.4] }, { x: 1, w: [1, 0.8, 0.8, 0.9, 0.7] } ];
  const longCell = g => ({ p: [[0, g]] });
  const STEPS = [[0, 0.08], [1, 0.22], [-1, 0.25], [2, 0.14], [-2, 0.12], [3, 0.07], [-3, 0.05], [4, 0.05], [-4, 0.02]];
  const phraseGroups = nBars => { const g = []; for (let i = 0; i < nBars; i++) g.push(...G); return g; };
  const makeMotif = (lvl, groups, endHold, mf = fi) => {
    const out = [], d = S.dens * (lvl >= 3 ? 1.2 : 0.9) * (gentle ? 0.7 : lively ? 1.2 : 1), n = groups.length;
    let forceOff = false;
    for (let i = 0; i < n; i++){
      const g = groups[i], set = g >= 6 ? CELL6 : CELL4;
      let cell;
      if (i >= n - endHold) cell = i === n - endHold ? longCell(g) : { h: 1 };
      else if (forceOff) cell = { p: [[2, g - 2]] };
      else if (i === 0) cell = pickW(r, set.filter(c => c.first).map(c => [c, c.first * (c.w[mf] + 0.3)]));
      else cell = pickW(r, set.filter(c => !c.span || (i + 1 < n - endHold && groups[i + 1] === 4)).map(c => [c, c.w[mf] * (c.busy || c.rep ? 0.2 + d * 1.6 : c.h ? 1.5 - d * 0.6 : 1) + 0.01]));
      forceOff = !!cell.tie; out.push(cell);
      if (cell.span){ out.push({ sk: 1 }); i++; }
    }
    const steps = []; for (let i = 0; i < 40; i++) steps.push(pickW(r, STEPS));
    return { cells: out, steps };
  };
  const cutCells = (cells, n) => { const c = cells.slice(0, n); if (c.length && c[c.length - 1].span) c[c.length - 1] = longCell(4); return c; };
  let prevMel = 69 + ri(r, 7), lastNote = null;   // each song's melody starts somewhere new
  const melNotes = [];
  const inScale = (p, sc) => sc.includes(((p % 12) + 12) % 12);
  const stepIn = (p, n, sc) => { let q = p; const dir = Math.sign(n); for (let i = 0; i < Math.abs(n); i++){ q += dir; while (!inScale(q, sc)) q += dir; } return q; };
  const snapChord = (p, c) => { const t = pcs(c.root, c.q); let best = p, bd = 99; for (let q = p - 4; q <= p + 4; q++) if (t.includes(((q % 12) + 12) % 12) && Math.abs(q - p) < bd){ bd = Math.abs(q - p); best = q; } return best; };
  const LO = 62, HI = 84;                                 // the trumpet's singing range (the file: E4 to E5)
  const contrast = () => { const o = [0, 1, 2, 3, 4].filter(x => x !== fi); return o[ri(r, o.length)]; };
  const melFeel = { A: fi, B: contrast(), C: contrast() };   // the second theme moves differently from the main one
  const writeMelody = (sec, lvl, out) => {
    const mf = melFeel[sec.def.mel] ?? fi;
    const phBars = bpb <= 2.5 ? 4 : 2;                 // short bars (2/4, 5/8): 4-bar phrases
    const nPh = Math.ceil(sec.n / phBars);
    let A = null, Bm = null;
    for (let ph = 0; ph < nPh; ph++){
      const bar0 = sec.bar0 + ph * phBars, barsHere = Math.min(phBars, sec.bar0 + sec.n - bar0);
      const groups = phraseGroups(barsHere), beats = groups.length, finalPh = ph === nPh - 1;
      let motif;
      if (lvl === "call"){                                // the herald's call, as in the file: ta ta-ta-ta, a leap up, a triplet run down
        const rep = g => g >= 6 ? { p: [[0,3],[3,1],[4,1],[5,1]], rep: 1 } : { p: [[0,2],[2,0.667],[2.667,0.667],[3.333,0.667]], rep: 1 };
        const tri = g => g >= 6 ? { p: [[0,2],[2,2],[4,2]] } : { p: [[0,1.333],[1.333,1.333],[2.667,1.333]] };
        const kinds = ph % 2 ? ["t", "t", "l", "h", "r", "l", "h", "x"] : ["r", "l", "t", "t", "r", "l", "h", "x"];
        const cells = groups.map((g, i) => ({ r: rep(g), l: longCell(g), t: tri(g), h: { h: 1 }, x: { x: 1 } })[kinds[i % 8]]);
        motif = { cells, steps: [-1, 1, -1, -1, 2, -1, -2, 1, -1, 0] };
      } else {
        const form = ph % 4;                               // A A' B A''
        if (!A || form === 0 && ph >= 4 && r() < vary) A = makeMotif(lvl, groups, 1 + ri(r, 2), mf);
        if (form === 2){ Bm = makeMotif(lvl, groups, 1 + ri(r, 2), mf); motif = Bm; }
        else { motif = { cells: cutCells(A.cells, beats), steps: A.steps.slice() };
          if (form === 1 || form === 3){ const k = 3 + ri(r, 4); motif.steps[k] = pickW(r, STEPS); motif.steps[k + 1] = pickW(r, STEPS); } }
        if (motif.cells.length < beats) motif = makeMotif(lvl, groups, 1, mf);
      }
      if (finalPh && beats >= 3){ const c = motif.cells.slice(); c[beats - 1] = { h: 1 }; const pc = c[beats - 2]; if (pc?.h || pc?.x || pc?.tie || pc?.sk) c[beats - 2] = longCell(groups[beats - 2]); if (c[beats - 3]?.span && c[beats - 2] !== pc) c[beats - 3] = longCell(groups[beats - 3]); motif = { cells: c, steps: motif.steps }; }
      // phrase start: a chord tone near the section's arc (rises in the middle, settles at the end)
      const arc = 71 + Math.round(4 * Math.sin(Math.PI * (ph + 0.5) / nPh)) + (lvl >= 3 ? 3 : 0);
      const startSlot = bar0 * barSl;
      let { b, c } = chordAt(startSlot);
      let p = snapChord(Math.round((prevMel + arc) / 2), c), si = 0;
      const events = [];
      let off = 0, leapNext = false;
      motif.cells.forEach((cell, gi) => {
        const g = groups[gi] || 4, here = startSlot + off; off += g;
        if (cell.sk) return;
        if (cell.h){ const le = events[events.length - 1]; if (le) le.len += g; return; }
        if (cell.x){ events.push(null); leapNext = false; return; }
        if (cell.tie){ events.push({ slot: here + 2, len: g }); return; }    // held over into the next beat
        cell.p.forEach(([o, l], j) => { events.push({ slot: here + o, len: l, rep: cell.rep && j > 0, leap: j === 0 && leapNext }); });
        leapNext = !!cell.rep;
      });
      const real = events.filter(Boolean);
      real.forEach((e, i) => {
        ({ b, c } = chordAt(e.slot));
        const sc = scaleOf(b, c);
        if (i > 0 && !e.rep){
          if (e.leap) p = stepIn(p, (p > 76 ? -1 : 1) * (r() < 0.55 ? 4 : 3), sc);     // after the tongued notes: a 5th or 4th
          else p = stepIn(p, motif.steps[si++ % motif.steps.length], sc);
        }
        if (p > HI){ p = stepIn(p, -2 - ri(r, 3), sc); motif.steps = motif.steps.map(x => -Math.abs(x) * (r() < 0.6 ? 1 : -1)); }
        if (p < LO){ p = stepIn(p, 2 + ri(r, 3), sc); }
        const strong = (isGroupStart(e.slot) || e.len >= 4) && !e.rep;
        if (strong || e.leap) p = snapChord(p, c);
        if (!inScale(p, sc)) p = stepIn(p, 1, sc);
        if (i === real.length - 1 && finalPh){ const t = pcs(c.root, c.q); const targets = sec.def.mel === "A" || bars[sec.bar0 + sec.n - 1] === last ? [t[0]] : [t[0], t[2]];
          let best = p, bd = 99; for (let q = p - 12; q <= p + 12; q++) if (q >= LO && q <= HI && targets.includes(((q % 12) + 12) % 12) && Math.abs(q - p) < bd){ bd = Math.abs(q - p); best = q; } p = best; }
        while (p > HI + 1) p -= 12; while (p < LO - 2) p += 12;
        const accent = e.slot % barSl === 0 ? 8 : isGroupStart(e.slot) ? 3 : e.rep ? -6 : -3;
        const v = (68 + accent + Math.min(10, e.len) + ri(r, 7) - 3) * dynAt(b);
        out.push({ slot: e.slot, len: Math.min(e.len, nb * barSl - e.slot), p, v, sc, c, lvl, x: e.rep ? 1 : r() });
      });
      prevMel = p;
    }
  };
  // every section: the theme's melody is written the first time and played again note for note when the theme returns
  const melCache = {};
  for (const sec of secs){
    let lvl = sec.def.fl;
    if (lvl === 0){ lastNote = null; continue; }
    if (gentle && lvl === 3) lvl = 2;
    const base = sec.bar0 * barSl, dyn = dynAt(bars[sec.bar0]);
    if (lvl === "tag"){                                    // the finale echoes the theme's first bar, then holds home
      const A = melCache.A, endSlot = (sec.bar0 + sec.n - 1) * barSl;
      if (A && sec.n >= 2){
        for (const m of A.notes) if (m.off < barSl && base + m.off < endSlot){
          const { b, c } = chordAt(base + m.off), sc = scaleOf(b, c);
          let p = m.p; if (m.off % 8 === 0 || m.len >= 4) p = snapChord(p, c); if (!inScale(p, sc)) p = stepIn(p, 1, sc);
          melNotes.push({ slot: base + m.off, len: Math.min(m.len, endSlot - base - m.off), p, v: m.v * 0.95, sc, c, lvl: 3, x: m.x });
        }
      }
      const { b, c } = chordAt(endSlot), t = pcs(c.root, c.q); let best = 72, bd = 99;
      for (let q = LO + 2; q <= HI; q++) if ((q % 12 === t[0] || q % 12 === t[2]) && Math.abs(q - prevMel - 2) < bd){ bd = Math.abs(q - prevMel - 2); best = q; }
      melNotes.push({ slot: endSlot, len: barSl, p: best, v: 84 * dynAt(b), sc: scaleOf(b, c), c, lvl: 3, x: 1 });
      continue;
    }
    const id = sec.def.mel;
    if (id && melCache[id] && melCache[id].n === sec.n){
      const M = melCache[id];
      for (const m of M.notes){ const { b, c } = chordAt(base + m.off);
        melNotes.push({ slot: base + m.off, len: m.len, p: m.p, v: m.v * dyn / M.dyn, sc: scaleOf(b, c), c, lvl, x: m.x }); }
      prevMel = M.notes.length ? M.notes[M.notes.length - 1].p : prevMel;
      continue;
    }
    const out = []; writeMelody(sec, lvl, out); melNotes.push(...out);
    if (id) melCache[id] = { n: sec.n, dyn, notes: out.map(m => ({ off: m.slot - base, len: m.len, p: m.p, v: m.v, x: m.x })) };
  }
  // a fanfare pickup into the first theme: three quick tongued notes on the 5th below its first note
  const firstA = secs.find(x => x.def.mel === "A"), firstN = firstA && melNotes.find(m => m.slot === firstA.bar0 * barSl);
  if (firstA && firstA.bar0 > 0 && firstN && r() < 0.6 && !melNotes.some(m => m.slot >= firstN.slot - 4 && m.slot < firstN.slot)){
    const { b, c } = chordAt(firstN.slot - 1), sc = scaleOf(b, c), q = stepIn(firstN.p, -4, sc);
    [[-2, 0.667], [-1.333, 0.667], [-0.667, 0.667]].forEach(([o, l], i) => melNotes.push({ slot: firstN.slot + o, len: l, p: q, v: 60 + i * 4, sc, c, lvl: 2, x: 1 }));
  }
  // flourishes and the second trumpet, then legato marks
  const orn = S.orn * (lively ? 1.2 : gentle ? 0.6 : 1);
  melNotes.sort((a, b) => a.slot - b.slot);
  for (let i = 0; i < melNotes.length; i++){
    const m = melNotes[i], nx = melNotes[i + 1], len = nx ? Math.min(m.len, nx.slot - m.slot) : m.len;
    const up = stepIn(m.p, 1, m.sc), dn = stepIn(m.p, -1, m.sc);
    const x = m.x;                                         // the same flourishes every time a melody returns
    if (len >= 8 && x < 0.1 * orn){                        // a rip: a quick run up into a long note
      const a = stepIn(m.p, -3, m.sc), b2 = stepIn(m.p, -2, m.sc);
      add(0, m.slot - 1, 0.33, a, m.v - 14, { o: 1 }); add(0, m.slot - 0.667, 0.33, b2, m.v - 10, { o: 1, leg: 1 }); add(0, m.slot - 0.333, 0.33, dn, m.v - 6, { o: 1, leg: 1 });
      add(0, m.slot, len * 0.96, m.p, m.v + 4, { leg: 1 });
    } else if (len >= 6 && x < 0.22 * orn){               // a grace note from below
      add(0, m.slot, 0.5, dn, m.v - 6, { o: 1 }); add(0, m.slot + 0.5, len - 0.5, m.p, m.v, { leg: 1 });
    } else if (len >= 12 && x < 0.28 * orn){              // a shake on a long note: 16ths with the note above
      const tl = Math.min(len - 4, 4); let k = 0;
      for (let q = 0; q < tl; q += 1, k++) add(0, m.slot + q, 1, k % 2 ? up : m.p, m.v - (k % 2 ? 8 : 4), { o: 1, leg: k ? 1 : 0 });
      add(0, m.slot + tl, len - tl, m.p, m.v - 2, { leg: 1 });
    } else add(0, m.slot, len * (len <= 2 ? 0.8 : 0.94), m.p, m.v);
    if ((m.lvl === 3 || (lively && m.lvl === 2)) && len >= 2){   // a second trumpet a 3rd (or 6th) below on the longer notes
      let h = stepIn(m.p, -2, m.sc); if (h < 60) h = stepIn(m.p, 2, m.sc);
      add(0, m.slot, len * 0.92, h, m.v - 12, { h2: 1 });
    }
  }
  notes.sort((a, b) => a.t - b.t || a.k - b.k || a.p - b.p);
  // legato: a trumpet note that follows straight on from the one before slurs from its pitch (repeated notes are tongued)
  let prev = null;
  for (const n of notes){ if (n.k !== 0 || n.h2) continue;
    if (prev && n.t - (prev.t + prev.d) < 0.06 && Math.abs(n.p - prev.p) <= 7) n.leg = n.p === prev.p ? 0 : prev.p; else n.leg = 0;
    prev = n; }
  // same part, same pitch, overlapping: trim
  for (let k = 0; k < NP; k++){
    const ns = notes.filter(n => n.k === k && !n.dr);
    for (let i = 0; i < ns.length; i++) for (let j = i + 1; j < ns.length && ns[j].t < ns[i].t + ns[i].d; j++)
      if (ns[j].p === ns[i].p){ ns[i].d = Math.max(0.04, ns[j].t - ns[i].t - 0.01); break; }
  }
  const chordName = c => KEYS[c.root] + (c.q === "m" ? "m" : "");
  return { notes, bars: nb, bpb, total, secs, meter: MT.n, feel: FEELS[fi].split(" ")[0], mode: themeMode, barChords: bars.map(b => b.ch.map(chordName).join(" ")), home, far };
}
