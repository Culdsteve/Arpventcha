/* ---------- SoundFont: real recorded instruments (the General MIDI FluidR3 SoundFont, as served for MIDI.js and
   soundfont-player). Each sound plays the instrument of its General MIDI program. Only the notes a song needs are
   decoded (one sample every three semitones, shifted at most a semitone), so memory stays small on a phone. ---------- */
const GM_NAMES = ("acoustic_grand_piano bright_acoustic_piano electric_grand_piano honkytonk_piano electric_piano_1 electric_piano_2 harpsichord clavinet " +
  "celesta glockenspiel music_box vibraphone marimba xylophone tubular_bells dulcimer drawbar_organ percussive_organ rock_organ church_organ reed_organ " +
  "accordion harmonica tango_accordion acoustic_guitar_nylon acoustic_guitar_steel electric_guitar_jazz electric_guitar_clean electric_guitar_muted " +
  "overdriven_guitar distortion_guitar guitar_harmonics acoustic_bass electric_bass_finger electric_bass_pick fretless_bass slap_bass_1 slap_bass_2 " +
  "synth_bass_1 synth_bass_2 violin viola cello contrabass tremolo_strings pizzicato_strings orchestral_harp timpani string_ensemble_1 string_ensemble_2 " +
  "synth_strings_1 synth_strings_2 choir_aahs voice_oohs synth_choir orchestra_hit trumpet trombone tuba muted_trumpet french_horn brass_section " +
  "synth_brass_1 synth_brass_2 soprano_sax alto_sax tenor_sax baritone_sax oboe english_horn bassoon clarinet piccolo flute recorder pan_flute " +
  "blown_bottle shakuhachi whistle ocarina lead_1_square lead_2_sawtooth lead_3_calliope lead_4_chiff lead_5_charang lead_6_voice lead_7_fifths " +
  "lead_8_bass__lead pad_1_new_age pad_2_warm pad_3_polysynth pad_4_choir pad_5_bowed pad_6_metallic pad_7_halo pad_8_sweep fx_1_rain fx_2_soundtrack " +
  "fx_3_crystal fx_4_atmosphere fx_5_brightness fx_6_goblins fx_7_echoes fx_8_scifi sitar banjo shamisen koto kalimba bagpipe fiddle shanai " +
  "tinkle_bell agogo steel_drums woodblock taiko_drum melodic_tom synth_drum reverse_cymbal guitar_fret_noise breath_noise seashore bird_tweet " +
  "telephone_ring helicopter applause gunshot").split(" ");
// the app's own copy first (kept with the page, so it works offline once heard), then the public MIDI.js copy
const SF_BASES = (location.protocol.startsWith("http") && !window.claude ? ["sf/"] : []).concat("https://gleitz.github.io/midi-js-soundfonts/FluidR3_GM/");
const SF_NOTE = ["C","Db","D","Eb","E","F","Gb","G","Ab","A","Bb","B"], sfNoteName = m => SF_NOTE[m % 12] + (Math.floor(m / 12) - 1);
const sfData = new Map(), sfBuf = new Map();     // program -> Promise of { note name: data URI }; "program|midi" -> AudioBuffer
let sfDec = null;
function sfLoad(gm){
  if (sfData.has(gm)) return sfData.get(gm);
  const get = i => fetch(SF_BASES[i] + GM_NAMES[gm] + "-mp3.js").then(r => { if (!r.ok) throw new Error("HTTP " + r.status); return r.text(); })
    .catch(e => { if (i + 1 < SF_BASES.length) return get(i + 1); throw e; });
  const pr = get(0).then(t => {
    const a = t.indexOf("{", t.lastIndexOf("MIDI.Soundfont.")), b = t.lastIndexOf("}");
    return JSON.parse(t.slice(a, b + 1).replace(/,\s*}$/, "}"));
  });
  sfData.set(gm, pr); pr.catch(() => sfData.delete(gm));
  if (sfData.size > 8) for (const k of sfData.keys()){ if (sfData.size <= 8) break; if (k !== gm) sfData.delete(k); }
  return pr;
}
// the recorded note a pitch plays from: one every three semitones, the nearest the SoundFont has
function sfAnchor(data, midi){
  for (const d of [0, 1, -1, 2, -2, 3, -3, 4, -4, 5, -5, 6, -6]){ const a = Math.round(midi / 3) * 3 + d; if (data[sfNoteName(a)]) return a; }
  return null;
}
function sfDecode(gm, data, a){
  const key = gm + "|" + a;
  if (sfBuf.has(key)) return Promise.resolve(sfBuf.get(key));
  const uri = data[sfNoteName(a)], bin = atob(uri.slice(uri.indexOf(",") + 1)), ab = new ArrayBuffer(bin.length), u8 = new Uint8Array(ab);
  for (let i = 0; i < bin.length; i++) u8[i] = bin.charCodeAt(i);
  if (!sfDec) sfDec = new (window.OfflineAudioContext || window.webkitOfflineAudioContext)(1, 44100, 44100);
  return new Promise((ok, no) => { const p = sfDec.decodeAudioData(ab, ok, no); if (p && p.catch) p.catch(no); })
    .then(buf => { if (buf.numberOfChannels > 1){      // one channel is plenty (each part has its own pan) and half the memory
        const m = sfDec.createBuffer(1, buf.length, buf.sampleRate), o = m.getChannelData(0), L = buf.getChannelData(0), R = buf.getChannelData(1);
        for (let i = 0; i < o.length; i++) o[i] = (L[i] + R[i]) * 0.5;
        buf = m; }
      const x = buf.getChannelData(0), i0 = Math.min(x.length - 1, Math.floor(buf.sampleRate * 0.3)), i1 = Math.min(x.length, Math.floor(buf.sampleRate * 1.3));
      let q = 0; for (let i = i0; i < i1; i++) q += x[i] * x[i]; buf.rms = Math.sqrt(q / Math.max(1, i1 - i0)) || 0.1;   // how loud the recording plays, for the breath
      sfBuf.set(key, buf); return buf; });
}
const sfPitch = (P, p) => { let m = p + 12 * (P.oct || 0); if (m > 100) m -= 12; if (m < 26) m += 12; return m; };
const sfUses = st => (st.eng || []).some(e => e === 5);
// gets every sample a song needs; resolves false if the samples couldn't be fetched (those parts then play the Classic synth)
async function sfPrepare(st){
  if (!sfUses(st)) return true;
  const need = new Map();
  withState(st, () => {
    const cl = generate();
    for (const n of cl.notes){ if (S.eng[n.k] !== 5 || n.dr) continue; const P = SOUNDS[S.inst[n.k]] || SOUNDS[0], gm = P.gm | 0;
      if (!need.has(gm)) need.set(gm, new Set()); need.get(gm).add(sfPitch(P, n.p)); }
  });
  let ok = true;
  await Promise.all([...need].map(async ([gm, ps]) => {
    try { const data = await sfLoad(gm), as = new Set([...ps].map(p => sfAnchor(data, p)).filter(a => a != null));
      sfData.get(gm).data = data;
      await Promise.all([...as].map(a => sfDecode(gm, data, a))); }
    catch (e) { ok = false; }
  }));
  // keep the decoded samples to what the last few songs used
  if (sfBuf.size > 160){ const keep = new Set(); for (const [gm, ps] of need){ const d = sfData.get(gm)?.data; if (d) for (const p of ps) keep.add(gm + "|" + sfAnchor(d, p)); }
    for (const k of [...sfBuf.keys()]){ if (sfBuf.size <= 120) break; if (!keep.has(k)) sfBuf.delete(k); } }
  return ok;
}
function sfGet(gm, midi){
  const d = sfData.get(gm)?.data; if (!d) return null;
  const a = sfAnchor(d, midi); if (a == null) return null;
  const buf = sfBuf.get(gm + "|" + a);
  return buf ? { buf, a } : null;
}
// a long note holds by looping the middle of the recording; the loop's end is crossfaded into its start so it never clicks
const sfLoops = new WeakMap();
function sfLoopBuf(buf){
  if (sfLoops.has(buf)) return sfLoops.get(buf);
  const sr = buf.sampleRate, n = buf.length, A = Math.floor(n * 0.4), Bn = Math.floor(n * 0.85), X = Math.min(Math.floor(sr * 0.25), A, Math.floor((Bn - A) / 2));
  const o = sfDec.createBuffer(1, n, sr), d = o.getChannelData(0); d.set(buf.getChannelData(0));
  for (let i = 0; i < X; i++){ const w = i / X, a = Math.sqrt(1 - w), b = Math.sqrt(w); d[Bn - X + i] = d[Bn - X + i] * a + d[A - X + i] * b; }
  o.lpA = A / sr; o.lpB = Bn / sr;
  sfLoops.set(buf, o); return o;
}
