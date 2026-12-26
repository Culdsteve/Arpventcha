async function renderMp3(){
  const sr = SR, { chans, L: Ls } = await renderSong(snap(), 0.05);
  let L = chans[0], R = chans[1];
  if (S.fadeEnd){ const n = Math.round(0.05 * sr) + Ls; L = L.slice(0, n); R = R.slice(0, n); fadeEnd([L, R]); }   // fades out at the song's end
  let peak = 0; for (let i = 0; i < L.length; i++) peak = Math.max(peak, Math.abs(L[i]), Math.abs(R[i]));
  const gain = peak > 0 ? 0.79 / peak : 1;   // normalise to -2 dB
  const to16 = (src, i0, i1) => { const o = new Int16Array(i1 - i0); for (let i = i0; i < i1; i++) o[i - i0] = Math.max(-32768, Math.min(32767, src[i] * gain * 32767)); return o; };
  const enc = new lamejs.Mp3Encoder(2, sr, 192), parts = [];
  for (let i = 0; i < L.length; i += 1152){ const j = Math.min(L.length, i + 1152); const m = enc.encodeBuffer(to16(L, i, j), to16(R, i, j)); if (m.length) parts.push(new Uint8Array(m)); }
  const e = enc.flush(); if (e.length) parts.push(new Uint8Array(e));
  return new Blob(parts, { type: "audio/mpeg" });
}
