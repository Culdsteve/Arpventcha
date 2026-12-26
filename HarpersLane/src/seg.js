// Endless: a song's first pass starts with the previous song's echo tail (unless that one faded out, then it starts
// clean). Further passes, when it plays more than once, play the song's repeat file, and the last one fades if asked.
function makeSegment(it, prev, reps, fade){
  const n = it.L, lastFade = fade && reps === 1;
  const chans = [0, 1].map(c => { const o = it.raw0[c].slice();
    if (prev && !fade) for (let i = 0; i < prev.tail[c].length && i < n; i++) o[i] += prev.tail[c][i];
    return o; });
  softLimit(chans); if (lastFade) fadeEnd(chans);
  return { sec: n / SR, url: URL.createObjectURL(wavBlob(chans)) };
}
function fadedPassUrl(it){
  if (!it.fadePassUrl) it.fadePassUrl = URL.createObjectURL(wavBlob(fadeEnd(loopChans(it))));
  return it.fadePassUrl;
}
let passLeft = 0;
