
function newName(){ const r = rng(S.seed ^ 0x5bd1e995); const a = W1[ri(r,W1.length)], b = W2[ri(r,W2.length)], c = W3[ri(r,W3.length)];
  return ri(r, 2) ? `${c} of the ${a} ${b}` : `${a} ${b} ${c}`; }
function metaText(){
  const secs = clip.total * 60 / S.bpm, mn = { maj: "", mix: " Mixolydian", lyd: " Lydian", min: " minor", dor: " Dorian", hmin: " minor" }[clip.mode] || "";
  return `${KEYS[S.key]}${mn} home${clip.far !== clip.home ? " · " + KEYS[clip.far] + " middle" : ""} · ${clip.meter.split(" ")[0]} · ${clip.feel} · ${S.bpm} bpm · ${clip.bars} bars · ${secs >= 60 ? Math.floor(secs / 60) + ":" + String(Math.round(secs % 60)).padStart(2, "0") : Math.round(secs) + " s"}`;
}
function rebuild(keepName){
  clip = generate();
  if (!keepName || !S.name) S.name = newName();
  $("name").textContent = S.name;
  $("meta").textContent = metaText();
  $("densV").textContent = Math.round(S.dens * 100) + "%"; $("ornV").textContent = Math.round(S.orn * 100) + "%";
  draw(); save();
}
function syncUI(){
  for (const k of ["key","style","jour","len"]) $(k).value = S[k];
  for (let k = 0; k < NP; k++){ $("inst" + k).value = S.inst[k]; $("eng" + k).value = S.eng[k]; }
  $("vary").value = S.vary; $("varyV").textContent = Math.round(S.vary * 100) + "%";
  $("drums").setAttribute("aria-pressed", S.drums !== false); $("drums").textContent = S.drums !== false ? "Drums on" : "Drums off"; $("sig").value = S.sig; $("feel").value = S.feel | 0; $("bpm").value = S.bpm; $("dens").value = S.dens; $("orn").value = S.orn;
  syncMixer();
  $("reps").value = S.reps; $("endless").setAttribute("aria-pressed", !!S.endless); $("fade").setAttribute("aria-pressed", !!S.fadeEnd);
}

/* ---------- piano roll ---------- */
const cv = $("cv"), cx = cv.getContext("2d");
let playPos = -1;
function draw(){
  if (!clip) return;
  const dpr = window.devicePixelRatio || 1, w = cv.clientWidth, h = cv.clientHeight;
  if (cv.width !== Math.round(w * dpr) || cv.height !== Math.round(h * dpr)){ cv.width = Math.round(w * dpr); cv.height = Math.round(h * dpr); }
  cx.setTransform(dpr, 0, 0, dpr, 0, 0); cx.clearRect(0, 0, w, h);
  const ps = clip.notes.filter(n => !n.dr).map(n => n.p), lo = Math.min(...ps) - 1, hi = Math.max(...ps) + 1;
  const top = 30, rh = (h - top - 6) / (hi - lo + 1), bx = w / clip.total;
  for (let p = lo; p <= hi; p++){ const blk = [1,3,6,8,10].includes(p % 12); cx.fillStyle = blk ? "#071014" : "#0b171c"; cx.fillRect(0, top + (hi - p) * rh, w, rh); }
  cx.font = "600 12px 'Alegreya Sans', sans-serif"; cx.textBaseline = "middle";
  clip.secs.forEach((s, i) => {
    const x = s.bar0 * clip.bpb * bx, sw = s.n * clip.bpb * bx;
    cx.fillStyle = i % 2 ? "#15262d" : "#1d323b"; cx.fillRect(x + 1, 4, sw - 2, 20);
    cx.fillStyle = "#eef3ee"; cx.textAlign = "left";
    const label = sw > 70 ? s.name + " · " + clip.barChords[s.bar0].split(" ")[0] : sw > 34 ? s.name.split(" ")[0] : "";
    cx.save(); cx.beginPath(); cx.rect(x + 1, 4, sw - 2, 20); cx.clip(); cx.fillText(label, x + 5, 14); cx.restore();
    cx.fillStyle = "#2e4a55"; cx.fillRect(x, top, 1, h - top);
  });
  for (const n of clip.notes){
    if (n.dr && (n.p < lo || n.p > hi)) continue;
    const y = top + (hi - n.p) * rh, x = n.t * bx, nw = Math.max(2, n.d * bx - 0.5), nh = Math.max(2, rh - 0.5);
    const on = playPos >= n.t && playPos < n.t + n.d;
    cx.globalAlpha = n.h2 ? 0.6 : n.dr ? 0.45 : 1; cx.fillStyle = on ? "#ffffff" : PART_COLOR[n.k];
    cx.fillRect(x, y, nw, nh);
  }
  cx.globalAlpha = 1;
  if (playPos >= 0){ cx.fillStyle = "#fff8e6"; cx.fillRect(playPos * bx, top, 2, h - top); }
}
const ro = new ResizeObserver(draw); ro.observe(cv);

/* ---------- audio ---------- */
let ac = null, bus = null, playing = false, startTime = 0, nextIdx = 0, loopN = 0, timer = null, raf = 0;
function impulse(ctx, secs){
  const len = Math.floor(ctx.sampleRate * secs), buf = ctx.createBuffer(2, len, ctx.sampleRate);
  for (let ch = 0; ch < 2; ch++){ const d = buf.getChannelData(ch); let lp = 0;
    for (let i = 0; i < len; i++){ lp = lp * 0.55 + (Math.random() * 2 - 1) * 0.45; d[i] = lp * (1 - i / len) ** 2.8; } }
  return buf;
}
/* ---------- mixer: four instrument tracks (level, pan, EQ, reverb send) -> group (chorus) -> delay / reverb -> master ---------- */
const PK = ["f", "h", "s", "b", "t"];
const MIX0 = { uni: 0, det: 12, chMix: 0, chRate: 0.5, chDepth: 50,
  dlMix: 18, dlTime: 0.75, dlFb: 35, dlTone: 2400, rvMix: 100, rvSize: 3.4, rvTone: 3600,
  sw: 0, swMode: 0, cpOn: true, cpTh: -16, cpRatio: 3, lmOn: true, lmCeil: -1, mst: 0 };
[[0, 0.06, 1], [0, -0.3, 1], [0, 0.32, 1], [0, 0, 0.6], [0, -0.08, 1]].forEach(([l, p, rv], k) => Object.assign(MIX0,
  { [PK[k] + "on"]: true, [PK[k] + "lvl"]: l, [PK[k] + "pan"]: p, [PK[k] + "lo"]: 0, [PK[k] + "hi"]: -2, [PK[k] + "rv"]: Math.round(rv * 100) }));
const dbg = x => 10 ** (x / 20);
// mode "full": everything (live playback). "chunk": the four tracks only, out on 4 channels (dry L/R, reverb send L/R),
// so a long song can be rendered in short pieces in parallel. "master": delay, reverb and the master chain, fed by the pieces.
function makeBus(ctx, mode = "full"){
  const M = Object.assign({}, MIX0, S.mix || {}), B = { ctx };
  const gain = v => { const n = ctx.createGain(); n.gain.value = v; return n; };
  const filt = (type, f, q, g) => { const n = ctx.createBiquadFilter(); n.type = type; n.frequency.value = f; if (q != null) n.Q.value = q; if (g != null) n.gain.value = g; return n; };
  const chain = (...ns) => { for (let i = 0; i < ns.length - 1; i++) ns[i].connect(ns[i + 1]); return ns[ns.length - 1]; };
  if (mode === "chunk"){
    const mg = ctx.createChannelMerger(4); mg.connect(ctx.destination);
    B.post = gain(1); B.rev = gain(1);
    [B.post, B.rev].forEach((n, j) => { const sp = ctx.createChannelSplitter(2); n.connect(sp); sp.connect(mg, 0, j * 2); sp.connect(mg, 1, j * 2 + 1); });
  } else {
    B.master = gain(0.5);
    let node = B.master;
    if (M.sw > 0) node = sweeten(ctx, node, M.sw / 100, M.swMode | 0, gain, filt);
    if (M.cpOn){ const c = ctx.createDynamicsCompressor(); c.threshold.value = M.cpTh; c.ratio.value = M.cpRatio; c.knee.value = 6; c.attack.value = 0.012; c.release.value = 0.25; node.connect(c); node = c; }
    const outG = gain(dbg(M.mst)); node.connect(outG); node = outG;
    if (M.lmOn){
      const ceil = dbg(M.lmCeil), l = ctx.createDynamicsCompressor();
      l.threshold.value = M.lmCeil - 3; l.knee.value = 0; l.ratio.value = 20; l.attack.value = 0.001; l.release.value = 0.08;
      const clipper = ctx.createWaveShaper(), cvv = new Float32Array(2049);
      for (let i = 0; i < cvv.length; i++){ const x = (i / 1024 - 1) * 2; cvv[i] = ceil * Math.tanh(x / ceil); }
      clipper.curve = cvv; node.connect(l); l.connect(clipper); node = clipper;
    }
    node.connect(ctx.destination); B.comp = node;
    B.rev = ctx.createConvolver(); B.rev.buffer = impulse(ctx, M.rvSize);
    chain(B.rev, filt("highpass", 140), filt("lowpass", M.rvTone), gain(0.9 * M.rvMix / 100), B.master);
    B.post = gain(1); B.post.connect(B.master);
    B.echo = gain(S.fx ? M.dlMix / 100 : 0); B.post.connect(B.echo);
    B.dl = ctx.createDelay(4); B.dl.delayTime.value = Math.min(3.9, 60 / S.bpm * M.dlTime);
    const fb = gain(M.dlFb / 100), tone = filt("lowpass", M.dlTone), thin = filt("highpass", 200);
    B.echo.connect(B.dl); chain(B.dl, tone, thin, fb, B.dl); thin.connect(B.master);
  }
  if (mode === "master") return B;
  B.grp = gain(1);
  B.tracks = []; B.revs = []; B.body = [];
  PK.forEach((pk, k) => {
    const t = gain(M[pk + "on"] ? dbg(M[pk + "lvl"]) : 0);
    const eq = chain(t, filt("highpass", k >= 3 ? 30 : 60, 0.7), filt("lowshelf", 220, null, M[pk + "lo"]), filt("highshelf", 5000, null, M[pk + "hi"]), filt("lowpass", 12500, 0.6));
    let out = eq; if (ctx.createStereoPanner && M[pk + "pan"]){ const p = ctx.createStereoPanner(); p.pan.value = M[pk + "pan"]; eq.connect(p); out = p; }
    out.connect(B.grp);
    const rs = gain(M[pk + "on"] ? M[pk + "rv"] / 100 * dbg(M[pk + "lvl"]) : 0); rs.connect(B.rev);
    // a wooden body shared by the part's bowed notes (String model)
    let bodyIn = t; for (const [bf, bq, bgn] of BODY){ const bb = filt("peaking", bf, bq, bgn); bb.connect(bodyIn); bodyIn = bb; }
    B.tracks.push(t); B.revs.push(rs); B.body.push(bodyIn);
  });
  const cm = M.chMix / 100;
  B.grp.connect(gain(1 - cm * 0.4)).connect(B.post);
  if (cm > 0){
    for (const [base, side, ph] of [[0.017, -0.8, 0], [0.023, 0.8, 0.5]]){
      const d = ctx.createDelay(0.1); d.delayTime.value = base;
      const lfo = ctx.createOscillator(), lg = gain(0.0035 * M.chDepth / 100); lfo.frequency.value = M.chRate * (1 + ph * 0.3);
      lfo.connect(lg); lg.connect(d.delayTime); lfo.start(0);
      const wg = gain(cm * 0.7); B.grp.connect(d); d.connect(wg);
      if (ctx.createStereoPanner){ const p = ctx.createStereoPanner(); p.pan.value = side; wg.connect(p); p.connect(B.post); } else wg.connect(B.post);
    }
  }
  return B;
}
