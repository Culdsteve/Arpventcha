/* ---------- String model: plucked strings (Karplus-Strong, computed into a buffer) and bowed strings ---------- */
const ksCache = new WeakMap();
let ksTurn = 0;
function ksBuffer(ctx, P, midi, len){
  let m = ksCache.get(ctx); if (!m){ m = new Map(); ksCache.set(ctx, m); }
  const variant = ksTurn++ % 3, key = P.n + "|" + midi + "|" + Math.round(len * 4) + "|" + variant;
  if (m.has(key)) return m.get(key);
  const sr = ctx.sampleRate, f = 440 * 2 ** ((midi - 69) / 12), per = sr / f, N = Math.max(64, Math.ceil(len * sr));
  const buf = ctx.createBuffer(1, N, sr), y = buf.getChannelData(0);
  const L = Math.max(2, Math.floor(per - 0.5)), frac = per - 0.5 - L;
  const T60 = Math.max(0.25, P.d * 1.5) * Math.min(1.6, (262 / f) ** 0.3);          // low strings ring longer
  const rho = Math.pow(10, -3 / (T60 * f));
  const r = rng(midi * 977 + variant * 31 + P.n.length * 7);
  // the pluck: one period of soft noise (a finger, not a pick), darker for softer sounds, plucked a little off-centre
  const fc = Math.min(7000, P.c * 1.6), a = 1 - Math.exp(-2 * Math.PI * fc / sr), exc = new Float32Array(L + 2);
  let e = 0; for (let i = 0; i < exc.length; i++){ e += a * ((r() * 2 - 1) - e); exc[i] = e; }
  const pos = Math.max(1, Math.round(L * (0.12 + variant * 0.03)));
  for (let i = exc.length - 1; i >= pos; i--) exc[i] -= exc[i - pos];
  let mean = 0; for (const x of exc) mean += x / exc.length; for (let i = 0; i < exc.length; i++) exc[i] -= mean;
  let zPrev = 0;
  for (let i = 0; i < N; i++){
    const z = i - L - 1 >= 0 ? (1 - frac) * y[i - L] + frac * y[i - L - 1] : i - L >= 0 ? y[i - L] : 0;
    y[i] = (i < exc.length ? exc[i] : 0) + rho * 0.5 * (z + zPrev); zPrev = z;
  }
  let pk = 0; for (let i = 0; i < Math.min(N, sr * 0.1); i++) pk = Math.max(pk, Math.abs(y[i]));
  const g = pk > 0 ? 0.9 / pk : 1, F = Math.min(N, Math.floor(sr * 0.03));
  for (let i = 0; i < N; i++) y[i] *= g * (i >= N - F ? (N - i) / F : 1);
  m.set(key, buf);
  if (m.size > 100) m.delete(m.keys().next().value);   // a small cache: a phone has little memory to spare
  return buf;
}
const noiseCache = new WeakMap();
function noiseBuf(ctx){
  if (noiseCache.has(ctx)) return noiseCache.get(ctx);
  const b = ctx.createBuffer(1, ctx.sampleRate * 2, ctx.sampleRate), d = b.getChannelData(0), r = rng(4242);
  for (let i = 0; i < d.length; i++) d[i] = r() * 2 - 1;
  noiseCache.set(ctx, b); return b;
}
const BODY = [[280, 1.2, 4], [1100, 1.6, 2], [1700, 2, -2], [2700, 2, 2.5]];   // a string instrument's wooden body
const ENGINE_LEVEL = [1, 0.76, 1.14, 3.4, 1, 6];
const PART_GAIN = [5, -2, 7, -2, -8].map(x => 10 ** (x / 20));
const SF_PART = [8.5, -4, 5, -1, 0].map(x => 10 ** (x / 20));   // the balance with the recorded instruments: the trumpet leads, brass and strings under it
const LEVELS = [[0,0,3.5,0,-0.5,-6.5,-6,5,-4,3.5,0,4,2,-3,0,0,0,1.5,-1,0,-1,2,-5,2,1,2.5,2,0,-1.5,0,5.5,-8,-4.5,-2.5,6.5,6.5,0,4,-4.5,1.5,-1,2.5,0],[-3.5,-3,0,-3,-3,-6,-6,1.5,-4,-1.5,-4.5,-1.5,-1,-1,-0.5,-0.5,-0.5,1.5,-1.5,-0.5,-1.5,3.5,-2.5,3.5,-6,-4,-5.5,-6,-6,-6,2,-7,-4,-3,2,2.5,0,4.5,-4,4,1.5,5,2.5],[-11,-11,-7.5,-9.5,-9.5,-9.5,-8.5,-5,-11,-6.5,-10.5,-4.5,-9,-5.5,-3,-2.5,-2.5,-0.5,-4.5,-3,-4.5,0,-7.5,0,-8.5,-7,-9,-9.5,-10,-9,-0.5,-10,-6.5,-6,-2.5,-2,-6.5,0.5,-6.5,1.5,-0.5,3,0.5],[-13.5,-11,-13,-13,-14,-13,-12.5,-13,-12.5,-11.5,-10.5,-10,-11.5,-12.5,-11.5,-11.5,-11.5,-10,-13,-9.5,-13.5,-11,-11.5,-11.5,-18.5,-15,-18,-17,-20,-17,-3.5,-15,-11,-10,-7.5,-8.5,-8,-3.5,-10,-1.5,-3,0,-4],[-6,-5.5,-2.5,-5.5,-5.5,-8,-8.5,-1,-6,-4.5,-8,-6,-3.5,-5,-2.5,-2.5,-2.5,-1,-3.5,-2.5,-4,-2,-8,-2,-10.5,-8.5,-10,-10.5,-10,-10.5,8.5,-1.5,-6.5,-5.5,-1,-1,-2.5,9.5,-6.5,11,9.5,11.5,9],[-3.5,-3,-3,-4,-5,-4,-8.5,-5,-7.5,0,-2.5,-2,-5.5,-1.5,5.5,6,1.5,5.5,5.5,8,0.5,10,5,7,-0.5,1,-3,-2,-3.5,-4.5,0,1,4.5,9,6.5,9,8.5,8,8,15,14,15,13.5]];   // per synth type, per sound: evens out the loudness (measured)
/* ---------- the field drums: a military snare and a cymbal, made from noise (the SoundFont has no drum kit) ---------- */
const DRUM_GAIN = 1.6;
function drumVoice(B, n, t){
  const ctx = B.ctx, v = (n.v / 127) * 0.22 * DRUM_GAIN;
  const post = ctx.createGain(); post.connect(B.tracks[4]);
  const rs = ctx.createGain(); rs.gain.value = n.dr === "cy" ? 0.35 : 0.5; post.connect(rs); rs.connect(B.revs[4]);
  const ns = ctx.createBufferSource(); ns.buffer = noiseBuf(ctx);
  const g = ctx.createGain(); g.gain.setValueAtTime(0, t);
  if (n.dr === "cy"){                     // a crash cymbal: bright noise that shimmers away
    const hp = ctx.createBiquadFilter(); hp.type = "highpass"; hp.frequency.value = 4200;
    const pk = ctx.createBiquadFilter(); pk.type = "peaking"; pk.frequency.value = 7500; pk.Q.value = 1.2; pk.gain.value = 5;
    g.gain.linearRampToValueAtTime(v * 0.55, t + 0.004); g.gain.setTargetAtTime(v * 0.2, t + 0.01, 0.12); g.gain.setTargetAtTime(0, t + 0.2, 0.65);
    ns.connect(hp); hp.connect(pk); pk.connect(g); g.connect(post); ns.start(t, Math.random() * 0.2); ns.stop(t + 1.9);
    return;
  }
  // a field snare: the drumhead's knock and the rattle of the snares, quieter and shorter in a roll
  const roll = !!n.rl, dec = roll ? 0.045 : 0.09;
  const bp = ctx.createBiquadFilter(); bp.type = "bandpass"; bp.frequency.value = 2600; bp.Q.value = 0.7;
  const hp = ctx.createBiquadFilter(); hp.type = "highpass"; hp.frequency.value = 700;
  g.gain.linearRampToValueAtTime(v * 0.6, t + 0.002); g.gain.setTargetAtTime(0, t + 0.004, dec);
  ns.connect(bp); bp.connect(hp); hp.connect(g); g.connect(post); ns.start(t, Math.random() * 1.5); ns.stop(t + dec * 8);
  const o = ctx.createOscillator(), og = ctx.createGain(); o.type = "triangle"; o.frequency.setValueAtTime(230, t); o.frequency.exponentialRampToValueAtTime(160, t + 0.05);
  og.gain.setValueAtTime(0, t); og.gain.linearRampToValueAtTime(v * (roll ? 0.25 : 0.5), t + 0.002); og.gain.setTargetAtTime(0, t + 0.004, 0.03);
  o.connect(og); og.connect(post); o.start(t); o.stop(t + 0.25);
}
function voice(B, n, t, dur){
  if (n.dr){ drumVoice(B, n, t); return; }
  const ctx = B.ctx, idx = S.inst[n.k]; let E = S.eng[n.k] | 0, P = SOUNDS[idx] || SOUNDS[0];
  const midi = sfPitch(P, n.p), smp = E === 5 ? sfGet(P.gm | 0, midi) : null;
  if (E === 5 && !smp) E = 0;            // samples not here (offline the first time): the Classic synth plays instead
  const f = 440 * 2 ** ((midi - 69) / 12), wind = !!P.wind, plucky = !wind && (P.pluck || P.s < 0.3);
  const v = (n.v / 127) * 0.22 * P.g * PART_GAIN[n.k] * (E === 5 ? SF_PART[n.k] : 1) * ENGINE_LEVEL[E] * 10 ** (((LEVELS[E] || [])[idx] || 0) / 20);
  const post = ctx.createGain(); post.connect(B.tracks[n.k]);
  const rs = ctx.createGain(); rs.gain.value = P.rv; post.connect(rs); rs.connect(B.revs[n.k]);
  const out = ctx.createGain(); out.connect(post);
  const lp = ctx.createBiquadFilter(); lp.type = "lowpass"; lp.Q.value = E === 0 ? (P.q || 0.7) : 0.7;
  // brightness follows the note a little, but high notes stay soft (no shrill top end)
  const kt = Math.min(1.35, (f / 262) ** 0.2) * (f > 600 ? (600 / f) ** 0.35 : 1), cutMul = E === 0 ? 1 : E === 2 ? 1.5 : 1.2;
  const velB = wind ? 0.75 + 0.5 * n.v / 127 : 1, c0 = Math.min(6500, P.c * kt * cutMul * velB);
  lp.frequency.setValueAtTime(c0, t);
  if (P.ce) lp.frequency.exponentialRampToValueAtTime(Math.max(60, P.ce * kt * cutMul), t + P.d);
  lp.connect(out);
  const leg = wind && n.leg, rel = P.r, end = t + dur + rel * 1.2 + 0.1, env = out.gain;
  const att = Math.min(leg ? 0.025 : P.a, Math.max(0.003, dur * 0.9));
  env.setValueAtTime(0, t);
  if (wind){                             // woodwind breath: a slightly soft start, then a swell on long notes
    env.linearRampToValueAtTime(v * 0.82, t + att);
    if (dur > 0.6) env.linearRampToValueAtTime(v, t + att + (dur - att) * 0.55);
  } else { env.linearRampToValueAtTime(v, t + att); env.setTargetAtTime(v * P.s, t + att, P.d / 4); }
  env.cancelAndHoldAtTime ? env.cancelAndHoldAtTime(t + Math.max(dur, att)) : env.setValueAtTime(P.s > 0 ? v * P.s : v * 0.3, t + Math.max(dur, att));
  env.setTargetAtTime(0, t + Math.max(dur, att), rel / 4);
  const oscs = [];
  const bowed = E === 4 && !plucky && !wind;
  let vib = null;
  if (P.vib && !bowed){ vib = ctx.createOscillator(); const vg = ctx.createGain(); vib.frequency.value = P.vib[0]; vib.connect(vg); vib.vg = vg; oscs.push(vib);
    if (wind){                           // vibrato starts a moment after the note, with a little breath pulse in the volume
      vg.gain.setValueAtTime(0, t); vg.gain.setValueAtTime(0, t + 0.18); if (dur > 0.3) vg.gain.linearRampToValueAtTime(P.vib[1], t + Math.min(dur, 0.7));
      const ag = ctx.createGain(); ag.gain.setValueAtTime(0, t); ag.gain.setValueAtTime(0, t + 0.2); if (dur > 0.3) ag.gain.linearRampToValueAtTime(v * 0.05, t + Math.min(dur, 0.75));
      vib.connect(ag); ag.connect(env);
    } else vg.gain.value = P.vib[1]; }
  if (wind){                             // breath noise: a chiff on tongued notes, a soft hiss under the tone
    const ns = ctx.createBufferSource(); ns.buffer = noiseBuf(ctx); ns.loop = true;
    const bp = ctx.createBiquadFilter(); bp.type = "bandpass"; bp.frequency.value = Math.max(2400, Math.min(7000, f * 3)); bp.Q.value = 0.7;   // breath is airy hiss: kept high, so low notes never get a drum-like knock
    const hp = ctx.createBiquadFilter(); hp.type = "highpass"; hp.frequency.value = 1500;
    const bg = ctx.createGain(), br = P.br * v * (smp ? 0.5 * smp.buf.rms / 0.7 : 1), b1 = t + Math.max(dur, 0.03);   // a recording already breathes: just a touch more, matched to its loudness
    bg.gain.setValueAtTime(0, t);
    if (!leg && !n.o){ bg.gain.linearRampToValueAtTime(br * 1.3, t + 0.022); bg.gain.setTargetAtTime(br * 0.45, t + 0.026, 0.05); }   // a soft "t" of air, not a click
    else bg.gain.linearRampToValueAtTime(br * 0.45, t + 0.04);
    bg.gain.cancelAndHoldAtTime ? bg.gain.cancelAndHoldAtTime(b1) : bg.gain.setValueAtTime(br * 0.45, b1);
    bg.gain.setTargetAtTime(0, b1, 0.03);
    ns.connect(bp); bp.connect(hp); hp.connect(bg); bg.connect(post);
    ns.start(t, Math.random() * 1.5); ns.stop(b1 + 0.3);
  }
  let dest = lp;
  const TRM = P.trem || (n.tr ? [10.5, 0.45] : null);
  if (TRM){ const tr = ctx.createOscillator(), tg = ctx.createGain(), am = ctx.createGain(); tr.frequency.value = TRM[0]; tg.gain.value = TRM[1] * 0.5;
    am.gain.value = 1 - TRM[1] * 0.5; tr.connect(tg); tg.connect(am.gain); am.connect(lp); oscs.push(tr); dest = am; }
  const MX = S.mix || MIX0, U = MX.uni > 0 && !wind ? MX.uni : E === 5 ? 1 : (P.u || 1), keys = P.s < 0.3;
  P = MX.uni > 0 && !wind ? Object.assign({}, P, { dt: MX.det }) : P;
  const spread = k => U > 1 ? (k / (U - 1) - 0.5) * 2 * P.dt : 0;
  // a woodwind scoops up into a tongued note, and slides from the last note when it's played legato
  const scoop = !wind || n.o ? 0 : leg ? Math.max(-80, Math.min(80, (n.leg - n.p) * 40)) : -P.sc * (0.6 + 0.4 * n.v / 127);
  const bend = (param, det) => { if (!scoop) return; param.setValueAtTime(det + scoop, t); param.linearRampToValueAtTime(det, t + (leg ? 0.03 : 0.07)); };   // a slur only hints at the last note: a big fast slide sounds like a tom drum
  const osc = (freq, det, wave) => { const o = ctx.createOscillator(); if (wave instanceof PeriodicWave) o.setPeriodicWave(wave); else o.type = wave;
    o.frequency.value = freq; o.detune.value = det; bend(o.detune, det); if (vib) vib.vg.connect(o.detune); oscs.push(o); return o; };
  const path = E === 4 && wind ? 1 : E;  // on the String model, woodwinds play as additive air columns

  if (path === 5){                       // SoundFont: the recorded instrument, with the same breath, scoop, vibrato and softening
    lp.frequency.cancelScheduledValues(t); lp.frequency.setValueAtTime(Math.min(9000, Math.max(3200, P.c * 2.4) * kt * velB), t);
    const sustain = wind || (!plucky && P.s >= 0.3), sb = smp.buf, hold = t + Math.max(dur, 0.02);
    for (let k = 0; k < U; k++){
      const rate = 2 ** ((midi - smp.a) / 12), loops = sustain && sb.duration < dur * rate + 0.4;
      const s0 = ctx.createBufferSource(); s0.buffer = loops ? sfLoopBuf(sb) : sb; s0.playbackRate.value = rate;
      if (s0.detune){ const det = spread(k); s0.detune.value = det; bend(s0.detune, det); if (vib) vib.vg.connect(s0.detune); }
      if (loops){ s0.loop = true; s0.loopStart = s0.buffer.lpA; s0.loopEnd = s0.buffer.lpB; }
      const g = ctx.createGain(); g.gain.value = 1 / U; s0.connect(g); g.connect(dest);
      s0.start(t + k * 0.006); s0.stop(end);
    }
    env.cancelScheduledValues(t); env.setValueAtTime(0, t);
    if (wind){ env.linearRampToValueAtTime(v * 0.85, t + 0.012); if (dur > 0.6) env.linearRampToValueAtTime(v, t + 0.012 + dur * 0.5); env.setValueAtTime(dur > 0.6 ? v : v * 0.85, hold);
      env.setTargetAtTime(0, hold, Math.min(rel, 0.5) / 4); }
    else if (sustain && n.sw){ env.linearRampToValueAtTime(v * 0.35, t + 0.08); env.linearRampToValueAtTime(v * 1.15, hold); env.setTargetAtTime(0, hold, Math.min(rel, 0.8) / 4); }
    else if (sustain){ env.linearRampToValueAtTime(v, t + Math.min(0.12, Math.max(0.01, P.a * 0.5))); env.setValueAtTime(v, hold); env.setTargetAtTime(0, hold, Math.min(rel, 0.8) / 4); }
    else { env.linearRampToValueAtTime(v, t + 0.003); const r0 = hold + Math.min(rel, 2.5) * 0.3; env.setValueAtTime(v, r0); env.setTargetAtTime(0, r0, Math.min(rel, 2.5) / 3); }
  } else if (path === 4 && plucky){             // String model, plucked
    const len = Math.min(end, t + dur + Math.min(rel, 3) + 0.1) - t;
    const body = ctx.createBiquadFilter(); body.type = "peaking"; body.frequency.value = 240; body.Q.value = 1; body.gain.value = 3; body.connect(dest);
    for (let k = 0; k < U; k++){
      const s0 = ctx.createBufferSource(); s0.buffer = ksBuffer(ctx, P, midi, len); s0.detune.value = spread(k);
      const g = ctx.createGain(); g.gain.value = 1.3 / U; s0.connect(g); g.connect(body); s0.start(t + k * 0.004); s0.stop(t + len + 0.05);
    }
    // a plucked note keeps ringing: the envelope only closes when the next note on the same string would
    env.cancelScheduledValues(t); env.setValueAtTime(0, t); env.linearRampToValueAtTime(v, t + 0.003);
    env.setValueAtTime(v, t + Math.max(dur, 0.01) + rel * 0.3); env.setTargetAtTime(0, t + Math.max(dur, 0.01) + rel * 0.3, rel / 3);
  } else if (path === 4){                // String model, bowed: a bowed-string wave through a wooden body, every player with their own vibrato
    const src = P.bow ? [["sawtooth", 1, 0.6]] : P.o;
    const parts = partialsOf(Object.assign({}, P, { o: src }), f, P.c * kt * 1.15).filter(([m]) => Math.abs(m - Math.round(m)) < 0.004).map(([m, a]) => [Math.round(m), a]);
    const wave = waveFrom(ctx, parts.length ? parts : [[1, 0.6]]);
    out.disconnect(); post.disconnect(); out.connect(B.body[n.k]); out.connect(rs);   // through the part's shared wooden body
    const bodyIn = dest;
    const r = rng(midi * 31 + Math.round(t * 1000));
    for (let k = 0; k < U; k++){
      const det = spread(k) + (r() - 0.5) * 4, o = osc(f, det, wave), g = ctx.createGain();
      if (P.vib){ const lf = ctx.createOscillator(), lg = ctx.createGain(); lf.frequency.value = P.vib[0] * (0.9 + 0.2 * (U > 1 ? k / (U - 1) : 0.5));
        lg.gain.setValueAtTime(P.vib[1] * 0.3, t); lg.gain.linearRampToValueAtTime(P.vib[1], t + 0.7); lf.connect(lg); lg.connect(o.detune); oscs.push(lf); }
      g.gain.setValueAtTime(0, t); g.gain.linearRampToValueAtTime(1 / U, t + 0.02 + k * 0.03);
      o.connect(g); g.connect(bodyIn);
    }
    const ns = ctx.createBufferSource(); ns.buffer = noiseBuf(ctx); ns.loop = true;
    const bp = ctx.createBiquadFilter(); bp.type = "bandpass"; bp.frequency.value = 2600; bp.Q.value = 0.8;
    const ng = ctx.createGain(); ng.gain.value = 0.02; ns.connect(bp); bp.connect(ng); ng.connect(bodyIn); ns.start(t, Math.random()); ns.stop(end);
  } else if (path === 0){                // Classic: the preset's oscillators through the filter (with its FM touch)
    let mod = null;
    if (P.fm){ mod = ctx.createOscillator(); const mg = ctx.createGain(); mod.frequency.value = f * P.fm[0];
      mg.gain.setValueAtTime(f * P.fm[1], t); mg.gain.setTargetAtTime(f * P.fm[1] * 0.05, t, P.fm[2] / 3); mod.connect(mg); mod.mg = mg; oscs.push(mod); }
    for (const [type, ratio, gain] of P.o) for (let k = 0; k < U; k++){
      const o = osc(f * ratio, spread(k), type), g = ctx.createGain();
      if (mod && ratio === 1) mod.mg.connect(o.frequency);
      g.gain.value = gain / U; o.connect(g); g.connect(dest);
    }
  } else if (path === 1){                // Additive: the same partials, summed as sines; the upper ones fade sooner
    const parts = partialsOf(P, f, P.c * kt);
    const body = [], air = [], loose = [];
    for (const [m, a] of parts){
      const h = Math.round(m);
      if (Math.abs(m - h) > 0.004 || h < 1) loose.push([m, a]); else (h <= 2 ? body : air).push([h, a]);
    }
    const airG = ctx.createGain(); airG.connect(dest);
    airG.gain.setValueAtTime(1, t); airG.gain.setTargetAtTime(keys ? 0.15 : 0.55, t + 0.01, keys ? P.d / 5 : 1.8);
    const bw = body.length ? waveFrom(ctx, body) : null, aw = air.length ? waveFrom(ctx, air) : null;
    for (let k = 0; k < U; k++){
      if (bw){ const o = osc(f, spread(k), bw), g = ctx.createGain(); g.gain.value = 1 / U; o.connect(g); g.connect(dest); }
      if (aw){ const o = osc(f, spread(k) * 1.4, aw), g = ctx.createGain(); g.gain.value = 1 / U; o.connect(g); g.connect(airG); }
    }
    loose.sort((x, y) => y[1] - x[1]);
    for (const [m, a] of loose.slice(0, 6)){ const o = osc(f * m, 0, "sine"), g = ctx.createGain(); g.gain.value = a; o.connect(g); g.connect(dest); }
  } else if (path === 2){                // FM: a sine carrier and modulators set from the preset's waves and brightness
    const main = P.o[0][0], ratio = P.fm ? P.fm[0] : main === "square" ? 2 : 1;
    const bright = Math.max(0.25, Math.min(3.5, P.c / 900));
    const idx2 = 0.75 * (P.fm ? P.fm[1] * 1.5 : main === "sawtooth" ? 1.6 * bright : main === "square" ? 1.1 * bright : main === "triangle" ? 0.6 * bright : 0.35 * bright);
    for (let k = 0; k < U; k++){
      const car = osc(f, spread(k), "sine"), m1 = osc(f * ratio, spread(k), "sine"), mg = ctx.createGain();
      if (keys){ mg.gain.setValueAtTime(f * idx2, t); mg.gain.setTargetAtTime(f * idx2 * 0.12, t, (P.fm ? P.fm[2] : P.d) / 3); }
      else { mg.gain.setValueAtTime(f * idx2 * 0.35, t); mg.gain.linearRampToValueAtTime(f * idx2, t + Math.max(0.15, P.a)); }
      m1.connect(mg); mg.connect(car.frequency);
      const g = ctx.createGain(); g.gain.value = 0.9 / U; car.connect(g); g.connect(dest);
    }
  } else {                               // Granular: short overlapping grains of the preset's tone
    const len = Math.min(end, t + dur + Math.min(rel, 3) + 0.1) - t;
    const s0 = ctx.createBufferSource(); s0.buffer = grainCloud(ctx, P, midi, len, keys, U);
    bend(s0.detune, 0); if (vib) vib.vg.connect(s0.detune);
    s0.connect(dest); s0.start(t); s0.stop(t + len + 0.05);
  }
  for (const o of oscs){ o.start(t); o.stop(end); }
}
