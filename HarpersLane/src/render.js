// A whole song, rendered: the notes in short pieces (a few at a time, so a phone never holds too much at once), then one
// pass for the delay, reverb and master chain over the whole. Returns the song's channels plus what rings on after its end.
const PIECE = 6, AT_ONCE = 2;   // seconds of note starts per piece; pieces rendering together
async function renderSong(st, lead = 0){
  await sfPrepare(st).catch(() => false);
  let spb, total, N, cl;
  withState(st, () => { cl = generate(); spb = 60 / S.bpm; total = cl.total * spb; N = Math.ceil((lead + total + TAIL) * SR); });
  // the master pass's two inputs (the dry mix and the reverb send) are filled straight from the pieces: no extra copies
  let out, ins;
  withState(st, () => { out = new OfflineAudioContext(2, N, SR); ins = [out.createBuffer(2, N, SR), out.createBuffer(2, N, SR)]; });
  const dry = [ins[0].getChannelData(0), ins[0].getChannelData(1), ins[1].getChannelData(0), ins[1].getChannelData(1)], starts = [];
  for (let c0 = 0; c0 < total; c0 += PIECE) starts.push(c0);
  const piece = async c0 => {
    let off, i0;
    withState(st, () => {
      const ns = cl.notes.filter(n => n.t * spb >= c0 && n.t * spb < c0 + PIECE);
      if (!ns.length) return;
      const len = Math.max(...ns.map(n => (n.t + n.d) * spb)) - c0 + 4;
      off = new OfflineAudioContext(4, Math.ceil(len * SR), SR); const B = makeBus(off, "chunk");
      for (const n of ns) voice(B, n, n.t * spb - c0, n.d * spb);
      i0 = Math.round((lead + c0) * SR);
    });
    if (!off) return;
    const buf = await off.startRendering();
    for (let ch = 0; ch < 4; ch++){ const d = buf.getChannelData(ch), o = dry[ch], m = Math.min(d.length, N - i0); for (let i = 0; i < m; i++) o[i0 + i] += d[i]; }
  };
  let next = 0;
  await Promise.all(Array.from({ length: AT_ONCE }, async () => { while (next < starts.length) await piece(starts[next++]); }));
  withState(st, () => {
    const B = makeBus(out, "master");
    const src = bb => { const s = out.createBufferSource(); s.buffer = bb; s.start(0); return s; };
    src(ins[0]).connect(B.post); src(ins[1]).connect(B.rev);
  });
  dry.length = 0; ins = null;
  const buf = await out.startRendering();
  return { chans: [buf.getChannelData(0), buf.getChannelData(1)], L: Math.round(total * SR) };
}
// One song, rendered and kept small: raw0 = the song as heard from silence, tail = what rings on after its end, and a
// playable file of the song with its own tail laid over its start (what a repeat sounds like).
const KEEP = 3;
function loopChans(it){ return softLimit(it.raw0.map((c, k) => { const o = c.slice(), t = it.tail[k]; for (let i = 0; i < t.length; i++) o[i % o.length] += t[i]; return o; })); }
function renderItem(st){
  const k = keyOf(st);
  if (cache.has(k)) return cache.get(k);
  const pr = (async () => {
    const { chans, L: Ls } = await renderSong(st), T = TAIL * SR;
    const it = { key: k, L: Ls, sec: Ls / SR, raw0: chans.map(c => c.subarray(0, Ls)), tail: chans.map(c => c.subarray(Ls, Ls + T)) };   // views of the render, not copies
    it.url = URL.createObjectURL(wavBlob(loopChans(it)));
    return it;
  })();
  cache.set(k, pr); pr.catch(() => cache.delete(k));
  if (cache.size > KEEP) for (const [ok, op] of cache){ if (cache.size <= KEEP) break;
    if (ok === curItem?.key || ok === k || ok === nextSeg?.key) continue;
    cache.delete(ok); op.then(it => { for (const u of [it.url, it.fadeUrl, it.fadePassUrl]) if (u) URL.revokeObjectURL(u); }).catch(() => {}); }
  return pr;
}
