import re
L = open('rogue-web/index.html').read().split('\n')
seg = lambda a, b: '\n'.join(L[a-1:b])
helpers = seg(512, 540) + '\n' + seg(541, 601)       # sweeten, initAudio, setDelayTime, synth helpers
play = seg(687, 1062)
play = seg(687, 1062)
def rep(s, a, b, count=1):
    assert s.count(a) == count, (a[:70], s.count(a))
    return s.replace(a, b)
helpers = rep(helpers, 'const j = pos | 0, fr = pos - j,', 'const j = pos | 0; if (j + 1 >= src.length) break; const fr = pos - j,')
helpers = rep(helpers, '  m.set(key, buf); return buf;\n}', '  m.set(key, buf); if (m.size > 60) m.delete(m.keys().next().value);   // a small cache: a phone has little memory to spare\n  return buf;\n}')
play = rep(play, '" (" + ENGINES[S.engine] + ")"', '" (" + PARTS[n.k] + ", " + ENGINES[S.eng[n.k]] + ")"')
play = rep(play, 'const CREATION = ["key","scale","progText","style","sig","bpm","inst","engine","dens","range","vary","fx","seed","name","bars"];',
                 'const CREATION = ["key","jour","style","sig","feel","bpm","inst","eng","dens","orn","vary","drums","fx","seed","cseed","name"];')
play = rep(play, 'const keyOf = st => JSON.stringify([CREATION.filter(k => k !== "name").map(k => st[k]), S.mix]);', 'const keyOf = st => JSON.stringify([CREATION.filter(k => k !== "name").map(k => st[k]), S.mix, S.len]);   // song length is one setting for every song')
play = rep(play, '"rogueEchoHist"', '"epicRoyalBattleHist"')
play = rep(play, '"rogueEcho"', '"epicRoyalBattle"')
play = rep(play, '`Creation ${hi + 1} of ${hist.length}`', '`Song ${hi + 1} of ${hist.length}`')
play = rep(play, 'const snap = () => { const o = {}; for (const k of CREATION) o[k] = S[k]; return o; };',
                 'const snap = () => { const o = {}; for (const k of CREATION) o[k] = Array.isArray(S[k]) ? S[k].slice() : S[k]; return o; };')
# rolled state
a = play.index('function rolledState(base, keepSound){'); b = play.index('function applyCreation')
play = play[:a] + '''function rolledState(base, keepSound){
  const st = Object.assign({}, base), r = rng(rand32());
  st.key = [0, 2, 3, 5, 7, 9, 10, 4][ri(r, 8)];   // brass keys: C, D, Eb, F, G, A, Bb, E
  st.jour = r() < 0.5 ? 0 : 1 + ri(r, JOURNEYS.length - 2);
  st.style = [0, 0, 1, 1, 2, 3][ri(r, 6)];
  st.bpm = st.style === 1 ? 128 + ri(r, 23) : st.style === 2 ? 76 + ri(r, 19) : st.style === 3 ? 100 + ri(r, 21) : 100 + ri(r, 21);
  // a time signature for every new song (tempo counts quarter notes, so compound and odd meters get their own range)
  st.sig = pickW(r, [[4, 5], [3, st.style === 2 ? 2.5 : 1.2], [6, st.style === 1 ? 2 : 1.4], [12, 1], [2, st.style === 3 ? 2 : 0.8], [9, 0.4], [5, 0.3], [7, st.style === 1 ? 0.8 : 0.3], [10, 0.2], [11, 0.2]]);
  if ([6, 9, 12].includes(st.sig)) st.bpm = Math.min(160, st.style === 2 ? 112 + ri(r, 16) : st.style === 1 ? 140 + ri(r, 21) : 126 + ri(r, 22));
  else if ([7, 10].includes(st.sig)) st.bpm = 120 + ri(r, 31);
  else if (st.sig === 2) st.bpm = 96 + ri(r, 25);
  if (!keepSound){
    st.inst = PARTS.map((_, k) => { const ids = SOUNDS.map((x, i) => PART_CATS[k].includes(x.cat) ? i : -1).filter(i => i >= 0); return r() < (k === 0 ? 0.45 : 0.3) ? DEF_INST[k] : ids[ri(r, ids.length)]; });
    st.eng = (base.eng || DEF_ENG).slice();   // new sounds, played by the synth types you have chosen (SoundFont unless changed)
  } else { st.inst = (base.inst || DEF_INST).slice(); st.eng = (base.eng || DEF_ENG).slice(); }
  st.dens = Math.round((0.3 + r() * 0.6) * 20) / 20; st.orn = Math.round((0.1 + r() * 0.4) * 20) / 20; st.vary = Math.round((0.3 + r() * 0.5) * 20) / 20;
  st.seed = rand32(); st.cseed = rand32();
  st.name = withState(st, newName);
  return st;
}
''' + play[b:]
play = rep(play, '''album: `${KEYS[S.key]} ${SCALES[S.scale][0]} · ${SOUNDS[S.inst].n}`''', '''album: `${KEYS[S.key]} · ${SOUNDS[S.inst[0]].n}, ${SOUNDS[S.inst[1]].n}`''')
play = rep(play, 'artist: "Rogue Echo"', "artist: \"Epic Royal Battle\"")
# multi-track MIDI
a = play.index('function midiBytes(){'); b = play.index('let dl = null;')
play = play[:a] + '''function midiBytes(){
  const tpq = 480, us = Math.round(60000000 / S.bpm), MTR = METERS[S.sig] || METERS[4], num = MTR.num, den = MTR.den;
  const chunk = bytes => [0x4d,0x54,0x72,0x6b, bytes.length >>> 24 & 255, bytes.length >> 16 & 255, bytes.length >> 8 & 255, bytes.length & 255, ...bytes];
  const txt = (type, s) => { const b = [...new TextEncoder().encode(s)]; return [0, 0xff, type, ...vlq(b.length), ...b]; };
  const tracks = [chunk([...txt(3, S.name), 0, 0xff, 0x51, 3, us >> 16 & 255, us >> 8 & 255, us & 255, 0, 0xff, 0x58, 4, num, den, 24, 8, 0, 0xff, 0x2f, 0])];
  PARTS.forEach((pname, k) => {
    const ev = [];
    for (const n of clip.notes) if (n.k === k && !n.dr){ const on = Math.round(n.t * tpq), off = Math.max(on + 1, Math.round((n.t + n.d) * tpq)); ev.push([on, 1, n.p, n.v], [off, 0, n.p, 0]); }
    ev.sort((a, b) => a[0] - b[0] || a[1] - b[1]);
    const P = SOUNDS[S.inst[k]];
    const trk = [...txt(3, pname + " - " + P.n), 0, 0xc0 | k, P.gm || 0];
    let last = 0;
    for (const [t, on, p, v] of ev){ trk.push(...vlq(t - last), (on ? 0x90 : 0x80) | k, p, v); last = t; }
    const endT = Math.round(clip.total * tpq); trk.push(...vlq(Math.max(0, endT - last)), 0xff, 0x2f, 0);
    tracks.push(chunk(trk));
  });
  if (clip.notes.some(n => n.dr)){                       // the field snare and cymbals on the General MIDI drum channel
    const ev = []; for (const n of clip.notes) if (n.dr){ const on = Math.round(n.t * tpq); ev.push([on, 1, n.p, n.v], [on + 60, 0, n.p, 0]); }
    ev.sort((a, b) => a[0] - b[0] || a[1] - b[1]);
    const trk = [...txt(3, "Field drums")]; let last = 0;
    for (const [t, on, p, v] of ev){ trk.push(...vlq(t - last), (on ? 0x99 : 0x89), p, v); last = t; }
    trk.push(0, 0xff, 0x2f, 0); tracks.push(chunk(trk));
  }
  return new Uint8Array([0x4d,0x54,0x68,0x64,0,0,0,6,0,1,0,tracks.length,tpq >> 8,tpq & 255, ...tracks.flat()]);
}
const fileName = (ext = "mid") => `${KEYS[S.key]} ${S.bpm}bpm Epic Royal Battle ${STYLE_SHORT[S.style]} - ${S.name}.${ext}`.replace(/[\\\\/:*?"<>|]/g, "");

''' + play[b:]
play = rep(play, '$("msg").textContent = "Rendering the loop with " + SOUNDS[S.inst].n + " (" + ENGINES[S.engine] + ")…";', '$("msg").textContent = "Rendering " + S.name + "…";')
play = rep(play, "const pickCat", "const pickCat", 0) if False else play
a = play.index('function renderItem(st){'); b = play.index('// Fade out: the volume')
play = play[:a] + open('erb/src/render.js').read() + play[b:]
a = play.index('async function renderMp3(){'); b = play.index('/* ---------- MIDI file')
play = play[:a] + open('erb/src/mp3.js').read() + '\n' + play[b:]
a = play.index('// Endless: a creation played'); b = play.index('function fadedLoopUrl(it){')
play = play[:a] + open('erb/src/seg.js').read() + play[b:]
play = rep(play, "    curSeg = ok ? nextSeg.seg : makeSegment(it, prevItem, S.reps, S.fadeEnd); nextSeg = null;\n",
  "    curSeg = ok ? nextSeg.seg : makeSegment(it, prevItem, S.reps, S.fadeEnd); nextSeg = null; passLeft = S.reps - 1;\n")
play = rep(play, """  if (!playing || !S.endless) return;
  const prev = curItem;""", """  if (!playing || !S.endless) return;
  if (passLeft > 0 && curItem){ passLeft--; setSrc(passLeft === 0 && S.fadeEnd ? fadedPassUrl(curItem) : curItem.url, false, 0); return; }   // the same song again
  const prev = curItem;""")
play = rep(play, """  const tk = ++token, st = snap(), cached = cache.has(keyOf(st));
  let bridged = false;""", """  const tk = ++token, st = snap(), cached = cache.has(keyOf(st));
  let bridged = false;
  if (!cached && sfUses(st)){              // the instruments' samples first (fetched once, then kept by the browser)
    const slow = setTimeout(() => { if (tk === token) $("msg").textContent = "Loading instruments…"; }, 150);
    const ok = await sfPrepare(st).catch(() => false); clearTimeout(slow);
    if (tk !== token || !playing) return;
    $("msg").textContent = ok ? "" : "Couldn't load the SoundFont instruments (offline?), so the synth is standing in.";
  }""")
out = open('erb/src/head.html').read() + '\n' + open('erb/src/core.js').read() + '\n' + open('erb/src/audio.js').read() + '\n' + helpers + '\n' + open('erb/src/voice.js').read() + '\n' + open('erb/src/sf.js').read() + '\n' + play + '\n' + open('erb/src/ui.js').read()
open('erb/index.html', 'w').write(out)
print(len(out.split('\n')))
