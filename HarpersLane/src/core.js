const $ = id => document.getElementById(id);
const KEYS = ["C","C#","D","Eb","E","F","F#","G","Ab","A","Bb","B"];
const STYLES = ["Street song", "Lively market", "Gentle evening", "Wandering"];
const STYLE_SHORT = ["Street", "Lively", "Gentle", "Wandering"];
// How far the middle sections travel from home. The file goes from B to F minor: a tritone.
const JOURNEYS = [["A tritone away (as in the file)", 6], ["Up a minor 3rd", 3], ["Down a minor 3rd", -3], ["Up a major 3rd", 4],
  ["Down a major 3rd", -4], ["Up a 4th", 5], ["Down a step", -2], ["Stays home", 0]];
const LENGTHS = ["About 1½ minutes (intro, themes, ending)", "About 1 minute", "About 30 seconds", "16 bars (loops)", "8 bars (loops)"];
const PARTS = ["Flute", "Harp", "Strings", "Bass"];
// Time signatures: each bar is a row of beat groups in 16th notes (4 = a quarter, 6 = a dotted quarter); half = where a
// bar's second chord starts; num/den for the MIDI file. Tempo (bpm) always counts quarter notes.
const METERS = {
  4: { n: "4/4", g: [4, 4, 4, 4], half: 8, num: 4, den: 2 },   3: { n: "3/4", g: [4, 4, 4], half: 8, num: 3, den: 2 },
  2: { n: "2/4", g: [4, 4], half: 4, num: 2, den: 2 },         6: { n: "6/8", g: [6, 6], half: 6, num: 6, den: 3 },
  9: { n: "9/8", g: [6, 6, 6], half: 12, num: 9, den: 3 },     12: { n: "12/8", g: [6, 6, 6, 6], half: 12, num: 12, den: 3 },
  5: { n: "5/4 (3+2)", g: [4, 4, 4, 4, 4], half: 12, num: 5, den: 2 }, 7: { n: "7/8 (2+2+3)", g: [4, 4, 6], half: 8, num: 7, den: 3 },
  10: { n: "5/8 (2+3)", g: [4, 6], half: 4, num: 5, den: 3 },  11: { n: "7/4 (4+3)", g: [4, 4, 4, 4, 4, 4, 4], half: 16, num: 7, den: 2 },
};
const METER_ORDER = [4, 3, 2, 6, 9, 12, 5, 7, 10, 11];
// Rhythm feels: each picks how the melody moves and how harp, bass and strings play
const FEELS = ["Lyrical (long notes)", "Flowing", "Dotted (lilting)", "Syncopated", "Dance"];
const PART_COLOR = ["#f3cf72", "#5fd0c0", "#c49be8", "#6f9bf0"];
const ENGINES = ["Classic", "Additive", "FM", "Granular", "String model", "SoundFont"];
const MODES = { maj: [0,2,4,5,7,9,11], lyd: [0,2,4,6,7,9,11], mix: [0,2,4,5,7,9,10], min: [0,2,3,5,7,8,10], dor: [0,2,3,5,7,9,10], hmin: [0,2,3,5,7,8,11] };
const RELATED = { min: ["dor", "hmin"], dor: ["min", "hmin"], maj: ["mix", "lyd"], mix: ["maj", "lyd"], lyd: ["maj", "mix"] };

/* ---------- the song form ----------
   A song is built like the file and like a real tune: an intro, a main THEME (8 bars) that comes back several times
   with the same melody and chords, a contrasting SECOND THEME in the far key, a short bridge (Hush, Call or Rise, from
   the file), the theme once more in full, and an ending. Which sections, how many and in what order change from song
   to song; each song is about a minute and a half.
   Chords are written against the section's key: semitones above it + M (major) or m (minor). Bars are split by |,
   a bar with two chords changes halfway.
   fl: flute (0 rests, 2 melody, 3 melody with a second flute, "call" repeated-note calls, "tag" an echo of the theme)
   hp: harp, st: strings, bs: bass, dyn: loudness. */
const BANK = {
  // main themes (home key). The first is the file's own Theme; the rest are the kinds of progressions such scores use:
  // modal I-bVII-IV, the I-bVI-bVII-I lift, the IV-V-iii-vi "royal road", canon-like steps, ...
  A: ["8M|3M|7m|5M|0M|0M|0M|7M", "0M|5M|9m|7M|0M|5M|2m 7M|0M", "0M|7M|9m|5M|0M|7M|5M 7M|0M", "9m|5M|0M|7M|9m|5M|2m 7M|0M",
      "0M|10M|5M|0M|0M|10M|5M 7M|0M", "0M|4m|5M|7M|0M|4m|5M 7M|0M", "0M|8M|10M|0M|0M|8M|10M 7M|0M", "5M|7M|4m|9m|2m|7M|0M|0M",
      "0M|2m|5M 7M|0M|0M|2m|5M 7M|0M", "0M 7M|9m 4m|5M 0M|2m 7M|0M 7M|9m 4m|5M 7M|0M", "0M|0M|5M|0M|10M|5M|7M|0M",
      "0M|9m|2m|7M|0M|9m|5M 7M|0M", "5M|0M|5M|0M|2m|9m|5M 7M|0M", "0M|5M|0M|7M|9m|5M|2m 7M|0M", "8M|10M|0M|0M|8M|10M|5M 7M|0M",
      "0M|3M|5M|0M|0M|3M|5M 7M|0M"],
  // second themes (far key, minor). The first two are the file's Full street; then Andalusian, circle-of-4ths, ...
  B: ["8M 0m|5m 8M|5m|8M 0m|0m 5M|0m 5M|8M 5m|0m", "0m 8M|5m 3M|3M 10M|10m|0m 8M|5m 3M|8M 10M|0m",
      "0m|8M|5m|10M|0m|8M|3M|7M", "0m|10M|8M|7M|0m|10M|8M 10M|0m", "0m|5m|10M|3M|8M|5m|7M|7M",
      "0m 3M|10M 5m|0m 3M|8M 7M|0m 3M|10M 5m|8M 10M|0m", "0m|0m|8M|8M|5m|5m|7M|7M", "5m|10M|3M|8M|5m|7M|0m|7M",
      "0m|3M|8M|10M|0m|3M|5m 7M|0m", "0m 10M|8M 10M|0m 10M|8M 7M|0m 10M|8M 10M|5m 7M|0m", "8M|10M|0m|0m|8M|10M|7M|7M"],
  hush: ["0m 7m|0m|0m 7m|0m", "0m 8M|0m|0m 8M|7M", "0m|5m|0m|7M", "0m|8M|0m|8M"],
  call: ["2m|2m 7M|7M|7M 2m|2m 7M|7M", "5M 7M|5M 7M|9m|7M|5M 7M|7M", "2m 7M|4m 9m|2m 7M|7M|2m 7M|7M", "5M|7M|5M|7M|5M 7M|7M"],
  rise: ["5m 10M|10M 10m|10M 7m|7M", "8M 10M|8M 10M|7M|7M", "5m|10M|7M|7M", "3M 10M|8M 10M|5m 7M|7M"],
  // intros and endings: the last bars are used (intros lead into the theme, endings land home)
  intro: ["0M|5M|0M|7M", "0M|0M|0M|0M", "5M|0M|5M|7M", "0M|10M|5M|7M", "8M|10M|8M|10M", "0M|4m|5M|7M", "0M|5M|0M|5M"],
  outro: ["8M|10M|0M", "5M|7M|0M", "5M|5M 7M|0M", "0M|5M|0M", "2m|7M|0M", "8M|8M 10M|0M", "10M|5M|0M", "5M|10M|0M"],
};
const KINDS = {
  intro: { name: "Intro", at: "home", mode: "maj", fl: 0, hp: "arp", st: "none", bs: "none", dyn: 0.7 },
  A:     { name: "Theme", at: "home", mode: "maj", fl: 2, hp: "arp", st: "late", bs: "walk", dyn: 0.84, mel: "A" },
  A2:    { name: "Theme", at: "home", mode: "maj", fl: 2, hp: "arp", st: "pad", bs: "walk", dyn: 0.88, mel: "A" },
  B:     { name: "Second theme", at: "far", mode: "min", fl: 2, hp: "arp", st: "stab", bs: "late", dyn: 0.95, mel: "B", gliss: 1 },
  hush:  { name: "Hush", at: "far", mode: "min", fl: 0, hp: "sparse", st: "pad", bs: "pedal", dyn: 0.62, pedal: 7 },
  call:  { name: "Call", at: "home", mode: "maj", fl: "call", hp: "arp", st: "pad", bs: "lateWalk", dyn: 0.82, cresc: 1 },
  rise:  { name: "Rise", at: "far", mode: "min", fl: 2, hp: "roll", st: "pad", bs: "run", dyn: 0.95, mel: "C" },
  Af:    { name: "Theme, full", at: "home", mode: "maj", fl: 3, hp: "arp", st: "stab", bs: "walk", dyn: 1, mel: "A", gliss: 1 },
  outro: { name: "Ending", at: "home", mode: "maj", fl: "tag", hp: "arp", st: "pad", bs: "half", dyn: 0.8, end: 1 },
};
const MAX_SEC = 95, PLAN_SEC = [90, 60, 30];   // the length menu: about 1½ minutes, 1 minute, 30 seconds, then 16 and 8 bars
// Picks the song's form and fits it to its time (fewer sections at slow tempos, an extra one at fast tempos).
function buildForm(rc, lenIdx, bpb){
  const lastBars = (txt, n) => txt.split("|").slice(-n).join("|");
  if (lenIdx === 3) return [["A", 8], ["Af", 8]];                // 16 and 8 bars: the theme alone, loops cleanly
  if (lenIdx === 4) return [["A", 8]];
  const maxBars = Math.max(8, Math.floor((PLAN_SEC[lenIdx] || 90) * S.bpm / 60 / bpb));
  const street = (S.style | 0) === 0, bridge = pickW(rc, [["hush", street ? 1.2 : 1], ["call", street ? 1.2 : 0.8], ["rise", 1]]);
  const T = pickW(rc, [
    [["intro", "A", "B", "A2", bridge, "Af", "outro"], 3],
    [["intro", "A", "A2", "B", "Af", "outro"], 2],
    [["intro", "A", "B", bridge, "Af", "outro"], 1.5],
    [["intro", "A", "B", "A2", "B", "Af", "outro"], 1.2],
    [["intro", "A", bridge, "A2", "B", "Af", "outro"], 1],
  ]).slice();
  const len = { intro: 2 + ri(rc, 3), outro: 2 + ri(rc, 2), A: 8, A2: 8, Af: 8, B: 8, hush: 4, call: 4 + 2 * ri(rc, 2), rise: 4 };
  const bars = () => T.reduce((a, k) => a + len[k], 0);
  if (lenIdx === 2){ T.length = 0; T.push("intro", "A", "outro"); len.intro = 1 + ri(rc, 2); len.outro = 2; }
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
    if (len.A > 4){ len.A = len.A2 = len.Af = len.B = 4; continue; }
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
   g: level; wind: woodwind expression (br breath, sc scoop cents); pluck / bow: how the String model plays it;
   oct: plays an octave up (+1) or down (-1); gm: General MIDI program for the saved MIDI file */
const FL = (n, x) => Object.assign({ n, cat: "Flutes & woodwinds", o: [["sine",1,1],["triangle",2,0.1],["sine",3,0.035]], u: 1, dt: 0,
  a: 0.06, d: 0.6, s: 0.88, r: 0.16, c: 2500, rv: 0.42, g: 0.85, vib: [5.2, 14], wind: 1, br: 0.12, sc: 22, gm: 73 }, x);
const HP = (n, x) => Object.assign({ n, cat: "Harps & plucked", o: [["triangle",1,0.9],["sine",2,0.18]], u: 1, dt: 0,
  a: 0.004, d: 2.6, s: 0, r: 2.2, c: 2100, ce: 850, rv: 0.5, g: 0.8, pluck: 1, gm: 46 }, x);
const KB = (n, x) => Object.assign({ n, cat: "Keys & bells", o: [["sine",1,1],["triangle",2,0.1]], u: 1, dt: 0,
  a: 0.006, d: 2.2, s: 0, r: 1.8, c: 2000, rv: 0.5, g: 0.75, pluck: 1, gm: 8 }, x);
const ST = (n, x) => Object.assign({ n, cat: "Strings & voices", o: [["sawtooth",1,0.35],["sawtooth",1.003,0.3]], u: 3, dt: 9,
  a: 0.35, d: 1, s: 0.9, r: 0.9, c: 1500, rv: 0.55, g: 0.7, vib: [5, 8], bow: 1, gm: 48 }, x);
const BS = (n, x) => Object.assign({ n, cat: "Basses", o: [["triangle",1,0.85],["sine",2,0.12]], u: 1, dt: 0,
  a: 0.006, d: 1.3, s: 0, r: 0.6, c: 900, ce: 380, rv: 0.25, g: 0.9, pluck: 1, gm: 45 }, x);
const SOUNDS = [
  // ---- flutes & woodwinds (the melody)
  FL("Market Flute"),
  FL("Silver Piccolo", { oct: 1, o: [["sine",1,1],["sine",2,0.05]], c: 3000, br: 0.08, vib: [5.7, 12], g: 0.7, gm: 72 }),
  FL("Velvet Alto Flute", { c: 1700, br: 0.18, vib: [4.9, 12], a: 0.08, g: 0.9 }),
  FL("Wooden Folk Flute", { o: [["triangle",1,0.95],["sine",2,0.12]], c: 1900, br: 0.22, vib: [5, 6], a: 0.035, sc: 30 }),
  FL("Alto Recorder", { o: [["sine",1,1],["sine",2,0.22],["sine",3,0.07]], c: 2300, br: 0.06, vib: [5, 4], a: 0.03, sc: 12, gm: 74 }),
  FL("Hillside Pan Pipes", { o: [["sine",1,1],["sine",2,0.08]], c: 2100, br: 0.34, vib: [4.6, 7], a: 0.05, gm: 75 }),
  FL("Breathy Bamboo Flute", { c: 1700, br: 0.4, vib: [5, 18], sc: 42, a: 0.09, gm: 77 }),
  FL("Clay Ocarina", { o: [["sine",1,1],["sine",3,0.02]], c: 1800, br: 0.1, vib: [5.5, 10], gm: 79 }),
  FL("Twin Flutes", { u: 2, dt: 7, br: 0.13, g: 0.8 }),
  FL("Parade Fife", { oct: 1, c: 2600, br: 0.2, vib: [6, 8], a: 0.02, g: 0.62 }),
  FL("Distant Shepherd Flute", { c: 1400, br: 0.26, rv: 0.8, vib: [4.8, 16] }),
  FL("Hollow Reed Flute", { c: 1500, br: 0.5, sc: 60, vib: [4.4, 24], a: 0.12, gm: 77 }),
  FL("Glass Flute", { o: [["sine",1,1],["sine",4,0.025]], c: 2400, br: 0.05, vib: [5.3, 11] }),
  FL("Pastoral Oboe", { o: [["sawtooth",1,0.42],["square",2,0.05]], c: 1600, q: 2.4, br: 0.04, vib: [5.6, 10], a: 0.04, sc: 14, gm: 68 }),
  FL("Mellow Clarinet", { o: [["square",1,0.45],["sine",3,0.05]], c: 1500, br: 0.05, vib: [5, 5], a: 0.05, sc: 10, gm: 71 }),
  FL("Warm French Horn", { o: [["sawtooth",1,0.35],["sine",1,0.5]], c: 900, br: 0.03, vib: [4.8, 6], a: 0.09, sc: 18, oct: -1, gm: 60 }),
  // ---- harps & plucked
  HP("Concert Harp"),
  HP("Celtic Harp", { d: 1.8, c: 2500, ce: 1000 }),
  HP("Lute of the Lanes", { o: [["triangle",1,0.8],["sawtooth",2,0.06]], d: 1.3, r: 1.2, c: 1800, ce: 600, gm: 24 }),
  HP("Bright Mandolin", { u: 2, dt: 4, d: 0.9, r: 0.8, c: 2300, ce: 900, gm: 25 }),
  HP("Hammered Dulcimer", { u: 2, dt: 3, d: 2, c: 2500, ce: 1000, gm: 15 }),
  HP("Soft Lyre", { d: 2.2, c: 1400, ce: 650, rv: 0.6 }),
  HP("Zither Mist", { u: 2, dt: 5, d: 2.8, c: 2000, ce: 800, rv: 0.65 }),
  HP("Nylon Street Guitar", { o: [["triangle",1,0.85],["sine",2,0.15]], d: 1.6, c: 1700, ce: 650, gm: 24 }),
  HP("Pizzicato Strings", { d: 0.5, r: 0.45, c: 1500, ce: 600, u: 2, dt: 6, gm: 45 }),
  HP("Kantele Bells", { o: [["sine",1,1],["sine",3,0.08]], d: 2.4, c: 2200, ce: 1100 }),
  // ---- keys & bells
  KB("Town Celesta", { o: [["sine",1,1],["sine",4,0.04]], d: 1.6, c: 2400, gm: 8 }),
  KB("Glockenspiel", { o: [["sine",1,1],["sine",2.76,0.08]], d: 1.4, c: 2600, oct: 1, g: 0.55, gm: 9 }),
  KB("Toy Bells", { o: [["sine",1,1],["sine",3.01,0.05]], d: 1.1, c: 2200, g: 0.65, gm: 10 }),
  KB("Lane Harpsichord", { o: [["sawtooth",1,0.28],["triangle",2,0.1]], d: 1.8, c: 1500, ce: 700, gm: 6 }),
  KB("Soft Square Piano", { d: 3, c: 1300, fm: [1, 0.8, 0.8], gm: 0 }),
  KB("Street Accordion", { o: [["sawtooth",1,0.3],["sawtooth",1.004,0.25]], a: 0.05, d: 0.5, s: 0.85, r: 0.25, c: 1500, pluck: 0, vib: [5.5, 6], gm: 21 }),
  // ---- strings & voices
  ST("Town Strings"),
  ST("Chamber Quartet", { u: 1, c: 1700, vib: [5.5, 10], a: 0.2 }),
  ST("Warm Violas", { c: 1200, a: 0.4 }),
  ST("Cello Section", { c: 1000, oct: -1, a: 0.3, gm: 42 }),
  ST("Soft Tremolo Strings", { trem: [9, 0.35], a: 0.3, gm: 44 }),
  ST("Distant Hall Strings", { a: 0.8, r: 1.6, rv: 0.85, c: 1300 }),
  ST("Short Bow Strings", { a: 0.02, d: 0.25, s: 0.35, r: 0.25, c: 1700 }),
  ST("Violin Solo", { u: 1, c: 2000, vib: [5.8, 16], a: 0.12, gm: 40 }),
  ST("Street Choir Ah", { o: [["sawtooth",1,0.2],["sine",1,0.6]], c: 1100, q: 1.6, a: 0.5, bow: 0, vib: [5, 7], gm: 52 }),
  ST("Organ of the Square", { o: [["sine",1,0.7],["sine",2,0.35],["sine",4,0.1]], u: 1, a: 0.05, s: 1, r: 0.3, c: 2200, vib: null, bow: 0, gm: 19 }),
  // ---- basses
  BS("Pizzicato Contrabass"),
  BS("Cello Pizzicato", { c: 1200, ce: 500, d: 0.9 }),
  BS("Bowed Contrabass", { a: 0.06, d: 0.6, s: 0.85, r: 0.35, c: 700, ce: null, pluck: 0, bow: 1, vib: [4.6, 5], gm: 43 }),
  BS("Bassoon", { o: [["sawtooth",1,0.35],["square",1,0.2]], a: 0.04, d: 0.5, s: 0.85, r: 0.15, c: 800, ce: null, pluck: 0, wind: 1, br: 0.04, sc: 12, vib: [5, 5], gm: 70 }),
  BS("Theorbo Bass", { d: 1.8, c: 1100, ce: 450, gm: 24 }),
  BS("Harp Bass", { d: 2.4, c: 1000, ce: 420, gm: 46 }),
  BS("Soft Tuba", { o: [["sine",1,1],["triangle",2,0.15]], a: 0.05, d: 0.5, s: 0.85, r: 0.2, c: 700, ce: null, pluck: 0, wind: 1, br: 0.03, sc: 10, vib: [4.5, 4], gm: 58 }),
  BS("Dark Bowed Cellos", { o: [["sawtooth",1,0.35],["sawtooth",1.003,0.3]], u: 2, dt: 8, a: 0.12, d: 1, s: 0.85, r: 0.4, c: 750, ce: null, pluck: 0, bow: 1, vib: [4.8, 6], gm: 42 }),
];
const PART_CATS = [["Flutes & woodwinds"], ["Harps & plucked", "Keys & bells"], ["Strings & voices"], ["Basses"]];
const byName = nm => SOUNDS.findIndex(x => x.n === nm);
const DEF_INST = [byName("Market Flute"), byName("Concert Harp"), byName("Town Strings"), byName("Pizzicato Contrabass")];
const DEF_ENG = [5, 5, 5, 5];   // recorded SoundFont instruments for every part
const W1 = ["Lantern","Cobble","Copper","Market","Harbor","Guild","Bell","Rose","Amber","Willow","Tavern","Silver","Spice","Clock","Merchant","Old","Linden","Weaver"];
const W2 = ["Street","Square","Lane","Bridge","Gate","Row","Fountain","Quarter","Alley","Wharf","Plaza","Arcade","Steps","Crossing"];
const W3 = ["Air","Reel","Dance","Song","Serenade","Promenade","Carol","Round","Pavane","Jig","Ballad","Morning","Stroll","Festival"];

const fill = (id, arr) => $(id).innerHTML = arr.map((v,i) => `<option value="${i}">${v}</option>`).join("");
fill("key", KEYS); fill("style", STYLES); fill("jour", JOURNEYS.map(j => j[0])); fill("len", LENGTHS); fill("feel", ["Surprise me (every song different)", ...FEELS]);
$("sig").innerHTML = METER_ORDER.map(k => `<option value="${k}">${METERS[k].n}</option>`).join("");
const soundOptions = () => [...new Set(SOUNDS.map(x => x.cat))].map(cat => `<optgroup label="${cat}">` +
  SOUNDS.map((x, i) => x.cat === cat ? `<option value="${i}">${x.n}</option>` : "").join("") + "</optgroup>").join("");
$("parts").innerHTML = PARTS.map((p, k) => `<div class="part"><h3><i style="background:${PART_COLOR[k]}"></i>${p}</h3><div class="two">
  <div><label for="inst${k}">Sound</label><select id="inst${k}">${soundOptions()}</select></div>
  <div><label for="eng${k}">Synth type</label><select id="eng${k}">${ENGINES.map((e, i) => `<option value="${i}">${e}</option>`).join("")}</select></div></div></div>`).join("");

let S = { key: 11, jour: 0, style: 0, len: 0, sig: 4, bpm: 115, inst: DEF_INST.slice(), eng: DEF_ENG.slice(), endless: false, reps: 1, fadeEnd: false,
          mix: null, dens: 0.6, orn: 0.35, feel: 0, vary: 0.5, fx: true, seed: 12345, cseed: 777, name: "" };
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
  const style = S.style | 0, vary = Math.min(1, S.vary + (style === 3 ? 0.3 : 0));
  // ---- the song's rhythm feel
  const fi = S.feel > 0 ? Math.min(FEELS.length, S.feel) - 1
           : pickW(r, [[0, 2 + (style === 2 ? 2 : 0)], [1, 2], [2, 1.6], [3, 1.2 + (style === 1 ? 1 : 0)], [4, 1.3 + (style === 1 ? 1.5 : 0)]]);
  const FEEL = { fi,
    bass: pickW(r, [[["half", 2], ["root5", 1.2]], [["walk8", 2], ["root5", 1.5]], [["lilt", 3], ["root5", 1]], [["sync", 3], ["walk8", 1]], [["root5", 3], ["lilt", 1]]][fi]),
    harp: pickW(r, [[["broken", 2], ["arp8", 1.5]], [["arp8", 3], ["alberti", 1]], [["arp8", 2], ["alberti", 1.5], ["broken", 1]], [["alberti", 2], ["arp8", 1.5]], [["waltz", 3], ["alberti", 1]]][fi]),
    str: pickW(r, [[["pad", 3], ["beats", 1]], [["beats", 2], ["pulse", 1]], [["after", 2], ["beats", 1.5]], [["after", 2], ["pulse", 1.5]], [["after", 3], ["beats", 1]]][fi]) };
  const home = S.key, far = (S.key + JOURNEYS[S.jour][1] + 12) % 12;
  const lenIdx = Math.max(0, Math.min(LENGTHS.length - 1, S.len | 0)), form = buildForm(rc, lenIdx, bpb);
  const hasEnd = form[form.length - 1][0] === "outro";
  // ---- chords: one progression per kind of section, so every return of the theme has the same chords
  const themeMode = vary < 0.2 ? "maj" : pickW(rc, [["maj", 0.6], ["lyd", 0.2 + vary * 0.2], ["mix", 0.2 + vary * 0.2]]);
  const street = style === 0, progs = {};
  const choose = fam => { const bank = BANK[fam], fileW = street ? 3 : 1;
    let txt = bank[pickW(rc, bank.map((_, i) => [i, (fam === "A" && i === 0) || (fam === "B" && i < 2) ? fileW * (1.2 - vary) : 1]))];
    let prog = parseProg(txt);
    prog = prog.map((bar, bi) => bar.map(([s, q]) => {     // with more Variation a few chords swap to their relatives
      if (bi < prog.length - 1 && rc() < vary * 0.1) return q === "M" ? [(s + 9) % 12, "m"] : [(s + 3) % 12, "M"];
      return [s, q];
    }));
    return prog; };
  const famOf = k => k === "A2" || k === "Af" ? "A" : k;
  const bars = [], secs = [];
  for (const [k, nb] of form){
    const fam = famOf(k), def = Object.assign({}, KINDS[k]), key = def.at === "home" ? home : far;
    if (!progs[fam]) progs[fam] = choose(fam);
    let prog = progs[fam];
    if (fam === "intro" || fam === "outro") prog = prog.slice(-nb);
    if (k === "intro"){ if (rc() < 0.45) def.st = "pad"; if (rc() < 0.4) def.bs = "half"; if (rc() < 0.3) def.hp = "roll"; }
    if (k === "outro" && rc() < 0.3) def.fl = 0;           // sometimes the harp and strings finish alone
    if (k === "B" && street && rc() < 0.6) def.fl = 3;      // the file's Full street: the busiest flute, with a second flute
    const mode = famOf(k) === "A" || k === "intro" || k === "outro" ? themeMode : def.mode;
    secs.push({ sk: k, name: def.name, bar0: bars.length, n: nb, def });
    for (let b = 0; b < nb; b++){
      const src = prog[b % prog.length];
      const ch = src.map(([s, q], i) => ({ root: (key + s) % 12, q, at: src.length > 1 ? (i ? half : 0) : 0, len: src.length > 1 ? (i ? barSl - half : half) : barSl }));
      bars.push({ sk: k, sec: def, key, mode, ch, inSec: b, secLen: nb, secIdx: secs.length - 1, pedal: def.pedal != null ? (key + def.pedal) % 12 : null });
    }
  }
  const last = bars[bars.length - 1];
  if (hasEnd){ const k = last.key; last.ch = [{ root: k, q: last.mode === "maj" || last.mode === "lyd" || last.mode === "mix" ? "M" : "m", at: 0, len: barSl }]; }   // ends at home
  const nb = bars.length, total = nb * bpb, notes = [];
  const chordAt = slot => { const b = bars[Math.min(nb - 1, Math.floor(slot / barSl))], o = slot % barSl; let c = b.ch[0]; for (const x of b.ch) if (o >= x.at) c = x; return { b, c }; };
  // a scale for each chord: the section's mode if the chord belongs to it, else the chord's own (Ionian / Dorian)
  const scaleOf = (b, c) => {
    const sec = MODES[b.mode].map(x => (x + b.key) % 12), tones = pcs(c.root, c.q);
    if (tones.every(t => sec.includes(t))) return sec;
    // a borrowed chord: first the nearest mode on the same home note (minor <-> Dorian, major <-> Mixolydian / Lydian), then the chord's own
    for (const m of RELATED[b.mode]){ const sc = MODES[m].map(x => (x + b.key) % 12); if (tones.every(t => sc.includes(t))) return sc; }
    return MODES[c.q === "M" ? "mix" : "dor"].map(x => (x + c.root) % 12).filter(() => true);
  };
  const add = (k, slot, len, p, v, extra) => { if (slot >= nb * barSl - 1e-6) return; notes.push(Object.assign({ k, t: slot / SL, d: Math.max(0.05, Math.min(len, nb * barSl - slot) / SL), p, v: Math.max(20, Math.min(118, Math.round(v))) }, extra || {})); };
  const dynAt = b => b.sec.dyn * (b.sec.cresc ? 0.85 + 0.25 * b.inSec / Math.max(1, b.secLen - 1) : 1);
  const lively = style === 1, gentle = style === 2;

  // ---- bass: the song's bass feel, played on the meter's beat groups
  let prevBass = 40;
  const nearR = (pc, around) => { let best = 0, bd = 99; for (let p = 28; p <= 52; p++) if (p % 12 === pc && Math.abs(p - around) < bd){ bd = Math.abs(p - around); best = p; } return best; };
  const groupsIn = (from, len) => { const g = []; gStarts.forEach((x, i) => { if (x >= from && x < from + len) g.push([x, Math.min(G[i], from + len - x)]); }); return g.length ? g : [[from, len]]; };
  for (let bi = 0; bi < nb; bi++){
    const b = bars[bi], dyn = dynAt(b);
    let m = b.sec.bs;
    if (m === "late") m = b.inSec < 4 ? "none" : "half";
    if (m === "lateWalk") m = b.inSec < 1 ? "none" : "walk";
    if (gentle && (m === "walk" || m === "run")) m = "half";
    if (lively && m === "half") m = "walk";
    if (bi === nb - 1 && hasEnd) m = "end";
    if (m === "walk") m = FEEL.bass;
    for (const c of b.ch){
      const s0 = bi * barSl + c.at;
      const rootPc = b.pedal != null ? b.pedal : c.root;
      const R = nearR(rootPc, Math.max(35, Math.min(45, prevBass))), F = R + 7 <= 52 ? R + 7 : R - 5, O = R + 12 <= 55 ? R + 12 : R;
      prevBass = R;
      if (m === "none") continue;
      if (m === "end"){ add(3, s0, c.len, R, 82 * dyn); add(3, s0, c.len, R - 12 >= 28 ? R - 12 : R, 60 * dyn); continue; }
      const nextC = chordAt(s0 + c.len).c, nextR = nearR(b.pedal != null ? b.pedal : nextC.root, R);
      const grp = groupsIn(c.at, c.len), at = g => bi * barSl + g;
      if (m === "pedal"){ const pat = [O, 0, R, 0, R, R, 0, R]; for (let i = 0; i < c.len / 2; i++) if (pat[i % 8]) add(3, s0 + i * 2, 1.7, pat[i % 8], (i % 4 ? 58 : 70) * dyn); continue; }
      if (m === "half"){ const mid = grp.length >= 2 ? Math.floor(grp.length / 2) : -1;
        grp.forEach(([g, l], i) => { if (i === 0) add(3, at(g), (mid > 0 ? grp[mid][0] - g : c.len) - 0.5, R, 78 * dyn); else if (i === mid) add(3, at(g), c.at + c.len - g - 0.5, F, 66 * dyn); }); continue; }
      if (m === "root5"){ grp.forEach(([g, l], i) => add(3, at(g), l * 0.8, i === 0 ? R : i % 2 ? F : O, (i ? 64 : 80) * dyn)); continue; }
      if (m === "lilt"){ grp.forEach(([g, l], i) => { const a = i % 2 ? F : R, bq = i % 2 ? O : F;   // long-short in every beat: quarter + eighth, or dotted eighth + 16th
          if (l >= 6){ add(3, at(g), 3.6, a, (i ? 68 : 80) * dyn); add(3, at(g) + 4, 1.7, bq, 58 * dyn); }
          else if (l >= 4){ add(3, at(g), 2.7, a, (i ? 68 : 80) * dyn); add(3, at(g) + 3, 0.9, bq, 56 * dyn); }
          else add(3, at(g), l * 0.8, a, 70 * dyn); }); continue; }
      if (m === "sync"){                                   // 3 + 3 + 2 (or the eighth before the beat), leading into the next chord
        const pos = []; for (let o = 0; o < c.len; o += 8){ pos.push(o); if (o + 3 < c.len) pos.push(o + 3); if (o + 6 < c.len) pos.push(o + 6); }
        pos.forEach((o, i) => { const lastOne = i === pos.length - 1; let p = i === 0 ? R : i % 3 === 1 ? F : O;
          if (lastOne && nextR !== R && i > 0) p = nextR + (nextR > R ? -1 : 1) * 2;
          add(3, s0 + o, Math.min(2.8, (pos[i + 1] ?? c.len) - o - 0.2), p, (i === 0 ? 80 : 64) * dyn); }); continue; }
      // walk8 / run: eighth notes (three to a group in compound time), a run leads into the next chord
      const pats4 = [R, O, F, O], pats6 = [R, F, O];
      let i = 0;
      for (const [g, l] of grp){ const pat = l >= 6 ? pats6 : pats4;
        for (let o = 0; o < l; o += 2, i++){
          let p = pat[(o / 2) % pat.length]; const lastOne = g + o + 2 >= c.at + c.len;
          if ((m === "run" || lastOne && r() < 0.5) && lastOne && nextR !== R) p = nextR + (nextR > R ? -1 : 1) * (r() < 0.5 ? 1 : 2);
          add(3, at(g) + o, m === "run" ? 1.8 : 1.6, p, (o === 0 ? (g === c.at ? 80 : 70) : 58) * dyn); } }
    }
  }

  // ---- strings: voice-led chords, in the song's pattern
  let voicing = null;
  const voiceChord = (c) => {
    const t = pcs(c.root, c.q), cands = [];
    for (let low = 52; low <= 64; low++) if (t.includes(low % 12)){
      const i = t.indexOf(low % 12), v = [low]; let p = low;
      for (let j = 1; j < 3; j++){ const pc = t[(i + j) % 3]; p++; while (p % 12 !== pc) p++; v.push(p); }
      v.push(low + 12); cands.push(v);
    }
    if (!voicing) return cands[Math.floor(cands.length / 2)];
    let best = cands[0], bd = 1e9; for (const v of cands){ const d = v.reduce((s, x, i) => s + Math.abs(x - voicing[i]), 0); if (d < bd){ bd = d; best = v; } } return best;
  };
  for (let bi = 0; bi < nb; bi++){
    const b = bars[bi], dyn = dynAt(b); let m = b.sec.st;
    if (m === "late") m = b.inSec < 4 ? "none" : "pad";
    if (m === "stab") m = gentle ? "pad" : FEEL.str;
    for (const c of b.ch){
      const v = voiceChord(c); voicing = v; const s0 = bi * barSl + c.at, grp = groupsIn(c.at, c.len), n = lively ? 4 : 3;
      if (m === "none") continue;
      if (m === "beats") grp.forEach(([g, l], i) => { for (const p of v.slice(0, n)) add(2, bi * barSl + g, Math.min(l - 1, 4), p, (i ? 58 : 70) * dyn); });
      else if (m === "after"){                              // the "pah" after the bass's "oom"
        const hits = grp.length > 1 ? grp.slice(1).map(([g, l]) => [g, l]) : [[c.at + (grp[0][1] >= 6 ? 2 : 2), 2]];
        if (grp.length > 1 && grp.every(([, l]) => l === 4) && grp.length === 2) hits.unshift([c.at + 2, 2]);
        for (const [g, l] of hits) for (const p of v.slice(0, n)) add(2, bi * barSl + g, Math.min(l, 3) - 0.4, p, 60 * dyn);
      }
      else if (m === "pulse"){ for (let o = 0; o < c.len; o += 2) for (const p of v.slice(0, 3)) add(2, s0 + o, 1.6, p, (isGroupStart(c.at + o) ? 58 : 46) * dyn); }
      else for (const p of v.slice(0, 3)) add(2, s0, c.len - 0.2, p, 54 * dyn);
    }
  }

  // ---- harp: the song's pattern
  const harpFig = pickW(r, [[[0,1,2,3,4,3,2,1], 1.2], [[0,2,1,3,2,4,3,1], 1], [[0,1,2,3,2,4,3,2], 0.8], [[0,2,4,2,3,1,2,1], 0.6]]);
  for (let bi = 0; bi < nb; bi++){
    const b = bars[bi], dyn = dynAt(b); let m = b.sec.hp;
    if (bi === nb - 1 && hasEnd) m = "roll";
    for (const c of b.ch){
      const s0 = bi * barSl + c.at, grp = groupsIn(c.at, c.len);
      let low = 48; while (low % 12 !== c.root) low++;
      const tones = [low, low + 7, low + 12, low + 12 + (c.q === "m" ? 3 : 4), low + 19, low + 24];
      if (m === "roll"){ grp.forEach(([g], gi) => { if (gi && grp.length > 2 && gi % 2) return; tones.slice(0, 5).forEach((p, i) => add(1, bi * barSl + g + i * 0.5, (gi ? grp[gi][1] : c.len) - i * 0.5, p, (64 - i * 2 - (gi ? 8 : 0)) * dyn)); }); continue; }
      if (m === "sparse"){ add(1, s0, c.len, tones[0], 50 * dyn); add(1, s0, c.len, tones[1], 46 * dyn); if (c.len >= 12) add(1, s0 + 8, c.len - 8, tones[3], 44 * dyn); continue; }
      let pat = gentle && FEEL.harp === "arp8" ? "broken" : FEEL.harp;
      if (pat === "waltz"){                                // a low note on the first beat, the chord on the others
        grp.forEach(([g, l], i) => { if (i === 0) add(1, bi * barSl + g, l * 1.5, tones[0], 66 * dyn); else [tones[2], tones[3], tones[4]].forEach((p, j) => add(1, bi * barSl + g + j * 0.25, l * 0.9, p, (52 - j * 2) * dyn)); });
        if (grp.length === 1) [tones[2], tones[3]].forEach(p => add(1, s0 + Math.min(4, c.len / 2), 2, p, 50 * dyn));
      } else if (pat === "broken"){                         // quarter notes (quarter + eighth in compound time)
        let j = 0; for (const [g, l] of grp){ add(1, bi * barSl + g, l * 2, tones[harpFig[j++ % 8] % 5], (g === c.at ? 64 : 54) * dyn); if (l >= 6) add(1, bi * barSl + g + 4, 3, tones[harpFig[j++ % 8] % 5], 50 * dyn); }
      } else {                                             // eighths (arp8), or the Alberti low-high-middle-high
        const fig = pat === "alberti" ? [0, 3, 2, 3] : lively && b.sk !== "A" ? [0,1,2,3,4,5,4,3,2,3,4,5,4,3,2,1] : harpFig, step = lively && pat === "arp8" && b.sk !== "A" ? 1 : 2;
        for (let i = 0, j = 0; i < c.len; i += step, j++) add(1, s0 + i, step * 2.5, tones[fig[j % fig.length]], ((isGroupStart(c.at + i) ? 66 : 54) + ri(r, 7) - 3) * dyn);
      }
      if (vary > 0.3 && b.inSec === 0 && c.at === 0 && bi > 0 && b.sec.gliss && r() < 0.7){   // a harp glissando into the section
        const sc = scaleOf(b, c); let p = tones[2] + 12; const run = [];
        for (let i = 0; i < 8; i++){ p--; while (!sc.includes(((p % 12) + 12) % 12)) p--; run.unshift(p); }
        run.forEach((q, i) => add(1, s0 - 4 + i * 0.5, 1, q, 40 + i * 3));
      }
    }
  }

  // ---- flute: motif-built melodies on the 16th grid, with ornaments
  // rhythm cells, one beat group each: [slot, length] notes in 16ths; h = hold the last note; x = rest; tie = an
  // eighth on the off-beat held over into the next beat. w: weights for the five feels.
  const CELL4 = [
    { p: [[0,4]], w: [4, 4, 3, 2.5, 3], first: 3 },  { p: [[0,2],[2,2]], w: [1, 2.6, 1.4, 1.4, 2.6], first: 2 },
    { p: [[0,3],[3,1]], w: [0.3, 0.6, 4, 0.5, 1.4], first: 1.5 }, { p: [[0,2],[2,1],[3,1]], w: [0, 0.2, 0.4, 0.2, 0.8], busy: 1 },
    { p: [[0,1],[1,1],[2,2]], w: [0, 0.2, 0.2, 0.2, 0.6], busy: 1 }, { p: [[2,2]], w: [0.4, 0.5, 0.5, 2.5, 0.6], first: 1 },
    { p: [[0,1],[1,3]], w: [0, 0.1, 0.9, 0.7, 0.3] }, { tie: 1, w: [0, 0.2, 0.2, 2.4, 0.3] },
    { h: 1, w: [5, 2.4, 2, 1.8, 1.3] }, { x: 1, w: [1.1, 0.6, 0.7, 0.9, 0.7] } ];
  const CELL6 = [
    { p: [[0,6]], w: [4, 3, 2, 2, 2], first: 3 }, { p: [[0,4],[4,2]], w: [2, 3, 2, 1.5, 4], first: 3 },
    { p: [[0,2],[2,2],[4,2]], w: [0.5, 2.2, 0.8, 0.8, 2.2], first: 1.5 }, { p: [[0,3],[3,1],[4,2]], w: [0.3, 0.7, 3.5, 0.5, 1.4], first: 1.5 },
    { p: [[0,2],[2,4]], w: [0.4, 1, 0.8, 2.5, 1], first: 1 }, { p: [[2,4]], w: [0.3, 0.4, 0.4, 2, 0.5], first: 1 },
    { p: [[0,2],[2,1],[3,1],[4,2]], w: [0, 0.2, 0.3, 0.2, 0.6], busy: 1 },
    { h: 1, w: [5, 2.4, 2, 1.8, 1.3] }, { x: 1, w: [1.1, 0.6, 0.7, 0.9, 0.7] } ];
  const longCell = g => ({ p: [[0, g]] });
  const STEPS = [[0, 0.1], [1, 0.25], [-1, 0.27], [2, 0.12], [-2, 0.11], [3, 0.05], [-3, 0.05], [4, 0.04], [-4, 0.03], [5, 0.02]];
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
      else cell = pickW(r, set.map(c => [c, c.w[mf] * (c.busy ? 0.2 + d * 1.6 : c.h ? 1.5 - d * 0.6 : 1) + 0.01]));
      forceOff = !!cell.tie; out.push(cell);
    }
    const steps = []; for (let i = 0; i < 40; i++) steps.push(pickW(r, STEPS));
    return { cells: out, steps };
  };
  let prevMel = 74 + ri(r, 9), lastNote = null;   // each song's melody starts somewhere new
  const melNotes = [];
  const inScale = (p, sc) => sc.includes(((p % 12) + 12) % 12);
  const stepIn = (p, n, sc) => { let q = p; const dir = Math.sign(n); for (let i = 0; i < Math.abs(n); i++){ q += dir; while (!inScale(q, sc)) q += dir; } return q; };
  const snapChord = (p, c) => { const t = pcs(c.root, c.q); let best = p, bd = 99; for (let q = p - 4; q <= p + 4; q++) if (t.includes(((q % 12) + 12) % 12) && Math.abs(q - p) < bd){ bd = Math.abs(q - p); best = q; } return best; };
  const LO = 72, HI = 93;
  // one section's melody, written into `out`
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
      if (lvl === "call"){                                // repeated-note calls, as in the file's bridge
        const fig = g => g >= 6 ? { p: [[0,4],[4,2]] } : { p: [[0,2],[2,2]] }, kinds = ["f", "l", "h", "x", "f", "f", "l", "h"];
        const cells = groups.map((g, i) => ({ f: fig(g), l: longCell(g), h: { h: 1 }, x: { x: 1 } })[kinds[i % 8]]);
        motif = { cells, steps: [0, 0, 0, 0, 0, 0, r() < 0.5 ? 4 : 3, -1, 0, -2] };
        if (ph % 2) motif.steps = [0, 0, 0, 2, -1, 0, -2, 0, -1, 0];
      } else {
        const form = ph % 4;                               // A A' B A''
        if (!A || form === 0 && ph >= 4 && r() < vary) A = makeMotif(lvl, groups, 1 + ri(r, 2), mf);
        if (form === 2){ Bm = makeMotif(lvl, groups, 1 + ri(r, 2), mf); motif = Bm; }
        else { motif = { cells: A.cells.slice(0, beats), steps: A.steps.slice() };
          if (form === 1 || form === 3){ const k = 3 + ri(r, 4); motif.steps[k] = pickW(r, STEPS); motif.steps[k + 1] = pickW(r, STEPS); } }
        if (motif.cells.length < beats) motif = makeMotif(lvl, groups, 1, mf);
      }
      if (finalPh && beats >= 3){ const c = motif.cells.slice(); c[beats - 1] = { h: 1 }; if (c[beats - 2]?.h || c[beats - 2]?.x || c[beats - 2]?.tie) c[beats - 2] = longCell(groups[beats - 2]); motif = { cells: c, steps: motif.steps }; }
      // phrase start: a chord tone near the section's arc (rises in the middle, settles at the end)
      const arc = 79 + Math.round(4 * Math.sin(Math.PI * (ph + 0.5) / nPh)) + (lvl >= 3 ? 3 : 0) + (lvl === 1 ? -1 : 0);
      const startSlot = bar0 * barSl;
      let { b, c } = chordAt(startSlot);
      let p = snapChord(Math.round((prevMel + arc) / 2), c), si = 0;
      const events = [];
      let off = 0;
      motif.cells.forEach((cell, gi) => {
        const g = groups[gi] || 4, here = startSlot + off; off += g;
        if (cell.h){ const le = events[events.length - 1]; if (le) le.len += g; return; }
        if (cell.x){ events.push(null); return; }
        if (cell.tie){ events.push({ slot: here + 2, len: g }); return; }    // held over into the next beat
        for (const [o, l] of cell.p) events.push({ slot: here + o, len: l });
      });
      const real = events.filter(Boolean);
      real.forEach((e, i) => {
        ({ b, c } = chordAt(e.slot));
        const sc = scaleOf(b, c);
        if (i > 0) p = stepIn(p, motif.steps[si++ % motif.steps.length], sc);
        if (p > HI){ p = stepIn(p, -2 - ri(r, 3), sc); motif.steps = motif.steps.map(x => -Math.abs(x) * (r() < 0.6 ? 1 : -1)); }
        if (p < LO){ p = stepIn(p, 2 + ri(r, 3), sc); }
        const strong = isGroupStart(e.slot) || e.len >= 4;
        if (strong) p = snapChord(p, c);
        if (!inScale(p, sc)) p = stepIn(p, 1, sc);
        if (i === real.length - 1 && finalPh){ const t = pcs(c.root, c.q); const targets = sec.def.mel === "A" || bars[sec.bar0 + sec.n - 1] === last ? [t[0]] : [t[0], t[1]];
          let best = p, bd = 99; for (let q = p - 12; q <= p + 12; q++) if (q >= LO && q <= HI && targets.includes(((q % 12) + 12) % 12) && Math.abs(q - p) < bd){ bd = Math.abs(q - p); best = q; } p = best; }
        while (p > HI + 1) p -= 12; while (p < LO - 2) p += 12;
        const accent = e.slot % barSl === 0 ? 8 : isGroupStart(e.slot) ? 3 : -3;
        const v = (64 + accent + Math.min(10, e.len) + ri(r, 7) - 3) * dynAt(b);
        out.push({ slot: e.slot, len: Math.min(e.len, nb * barSl - e.slot), p, v, sc, c, lvl, x: r() });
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
    if (lvl === "tag"){                                    // the ending echoes the theme's first bar, then holds home
      const A = melCache.A, endSlot = (sec.bar0 + sec.n - 1) * barSl;
      if (A && sec.n >= 2){
        for (const m of A.notes) if (m.off < barSl && base + m.off < endSlot){
          const { b, c } = chordAt(base + m.off), sc = scaleOf(b, c);
          let p = m.p; if (m.off % 8 === 0 || m.len >= 4) p = snapChord(p, c); if (!inScale(p, sc)) p = stepIn(p, 1, sc);
          melNotes.push({ slot: base + m.off, len: Math.min(m.len, endSlot - base - m.off), p, v: m.v * 0.92, sc, c, lvl: 2, x: m.x });
        }
      }
      const { b, c } = chordAt(endSlot), t = pcs(c.root, c.q); let best = 79, bd = 99;
      for (let q = LO; q <= HI; q++) if (q % 12 === t[0] && Math.abs(q - prevMel) < bd){ bd = Math.abs(q - prevMel); best = q; }
      melNotes.push({ slot: endSlot, len: barSl, p: best, v: 66 * dynAt(b), sc: scaleOf(b, c), c, lvl: 2, x: 1 });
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
  // a pickup into the first theme: two quick notes climbing to its first note
  const firstA = secs.find(x => x.def.mel === "A"), firstN = firstA && melNotes.find(m => m.slot === firstA.bar0 * barSl);
  if (firstA && firstA.bar0 > 0 && firstN && r() < 0.6){
    const { b, c } = chordAt(firstN.slot - 1), sc = scaleOf(b, c);
    melNotes.push({ slot: firstN.slot - 4, len: 2, p: stepIn(firstN.p, -2, sc), v: 58, sc, c, lvl: 2, x: 1 }, { slot: firstN.slot - 2, len: 2, p: stepIn(firstN.p, -1, sc), v: 62, sc, c, lvl: 2, x: 1 });
  }
  // ornaments and the second flute, then legato marks
  const orn = S.orn * (lively ? 1.25 : gentle ? 0.6 : 1);
  melNotes.sort((a, b) => a.slot - b.slot);
  for (let i = 0; i < melNotes.length; i++){
    const m = melNotes[i], nx = melNotes[i + 1], len = nx ? Math.min(m.len, nx.slot - m.slot) : m.len;
    const up = stepIn(m.p, 1, m.sc), dn = stepIn(m.p, -1, m.sc);
    const x = m.x;                                         // the same ornaments every time a melody returns
    if (len >= 12 && x < 0.05 * orn){                      // trill on a long note: 16ths with the note above, then the note
      const tl = Math.min(len - 4, 4); let k = 0;
      for (let q = 0; q < tl; q += 1, k++) add(0, m.slot + q, 1, k % 2 ? up : m.p, m.v - (k % 2 ? 8 : 4), { o: 1, leg: k ? 1 : 0 });
      add(0, m.slot + tl, len - tl, m.p, m.v - 2, { leg: 1 });
    } else if (len >= 6 && x < 0.16 * orn){               // grace note from above
      add(0, m.slot, 0.5, up, m.v - 6, { o: 1 }); add(0, m.slot + 0.5, len - 0.5, m.p, m.v, { leg: 1 });
    } else if (len >= 8 && isGroupStart(m.slot) && x < 0.24 * orn){   // mordent: note, the one below, note
      add(0, m.slot, 0.5, m.p, m.v, { o: 1 }); add(0, m.slot + 0.5, 0.5, dn, m.v - 8, { o: 1, leg: 1 }); add(0, m.slot + 1, len - 1, m.p, m.v - 2, { leg: 1 });
    } else add(0, m.slot, len * (len <= 2 ? 0.85 : 0.96), m.p, m.v);
    if ((m.lvl === 3 || (lively && m.lvl === 2)) && len >= 2){   // a second flute a 3rd or 6th below on the longer notes
      let h = stepIn(m.p, -2, m.sc); if (h < 67) h = stepIn(m.p, 2, m.sc);
      add(0, m.slot, len * 0.94, h, m.v - 14, { h2: 1 });
    }
  }
  notes.sort((a, b) => a.t - b.t || a.k - b.k || a.p - b.p);
  // legato: a flute note that follows straight on from the one before slides from its pitch
  let prev = null;
  for (const n of notes){ if (n.k !== 0 || n.h2) continue;
    if (prev && n.t - (prev.t + prev.d) < 0.06 && Math.abs(n.p - prev.p) <= 7) n.leg = n.p === prev.p ? 0 : prev.p; else if (n.leg === 1) n.leg = 0; else n.leg = 0;
    prev = n; }
  // same part, same pitch, overlapping: trim
  for (const k of [0, 1, 2, 3]){
    const ns = notes.filter(n => n.k === k);
    for (let i = 0; i < ns.length; i++) for (let j = i + 1; j < ns.length && ns[j].t < ns[i].t + ns[i].d; j++)
      if (ns[j].p === ns[i].p){ ns[i].d = Math.max(0.06, ns[j].t - ns[i].t - 0.01); break; }
  }
  const chordName = c => KEYS[c.root] + (c.q === "m" ? "m" : "");
  return { notes, bars: nb, bpb, total, secs, meter: MT.n, feel: FEELS[fi].split(" ")[0], barChords: bars.map(b => b.ch.map(chordName).join(" ")), home, far };
}
