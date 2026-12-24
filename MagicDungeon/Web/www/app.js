// Magic Dungeon: the page. The engine (WebAssembly, in worker.js) composes, renders and exports; this file
// draws the piano roll, plays the loop and keeps ideas in localStorage.
'use strict';
const $ = (id) => document.getElementById(id);
const worker = new Worker('worker.js');
let nextId = 1, pending = 0;
const waiting = new Map();
worker.onmessage = (e) => {
  const w = waiting.get(e.data.id);
  waiting.delete(e.data.id);
  if (--pending === 0) setBusy(false);
  if (!w) return;
  if (e.data.error) w.reject(new Error(e.data.error)); else w.resolve(e.data);
};
function call(fn, ...args) {
  return new Promise((resolve, reject) => {
    const id = nextId++;
    waiting.set(id, { resolve, reject });
    if (pending++ === 0) setBusy(true);
    worker.postMessage({ id, fn, args });
  });
}
let busyTimer = null;
function setBusy(on) {
  clearTimeout(busyTimer);
  if (on) busyTimer = setTimeout(() => document.body.classList.add('busy'), 250);
  else document.body.classList.remove('busy');
}
function status(text, ms) {
  $('status').textContent = text || '';
  if (ms) setTimeout(() => { if ($('status').textContent === text) $('status').textContent = ''; }, ms);
}

let L = null;      // lists from the engine
let C = null;      // the current loop and settings (JSON from the engine)

const SYNTH_DESC = [
  'The hybrid synth: detuned oscillators, FM bells, plucked strings and a formant choir.',
  'The granular synth: every note is a cloud of tiny overlapping grains, detuned and spread wide, some an octave or a twelfth up. Soft and dreamlike.',
  'The analog synth: drifting oscillators, slow pulse-width movement, gentle saturation and a warm, resonant ladder filter.',
  'The additive synth: every note built from up to a hundred sine partials, each shaped on its own by the filter and a moving phaser comb. Glossy and clean.',
  'The FM synth: operators modulating each other, the classic digital sound of 80s and 90s keyboards and sound cards. Bells, tines and glassy keys.',
  'The wavetable synth: every oscillator reads a morphing wavetable (sine to glass, organ, saw to hollow vowel, square to bell, pulse sweep) and the filter envelope and LFO scan through it.',
  'The phase distortion synth: a cosine read with a bent phase. The envelope bends it from a pure sine into saw, square, pulse and resonant tones, a bright and glassy early-digital sound.',
];

// ------------------------------------------------------------------ controls
function fill(sel, items, value) {
  sel.innerHTML = '';
  items.forEach((t, i) => sel.add(new Option(t, i)));
  if (value !== undefined) sel.value = value;
}
function fillPresets(sel) {
  const keep = sel.value;
  sel.innerHTML = '';
  const groups = {};
  const add = (name, cat) => {
    if (!groups[cat]) { groups[cat] = document.createElement('optgroup'); groups[cat].label = cat; sel.appendChild(groups[cat]); }
    groups[cat].appendChild(new Option(name, name));
  };
  for (const name of (C && C.userPresets) || []) add(name, 'User');
  for (const [name, cat] of L.presets) add(name, cat);
  if (keep) sel.value = keep;
}
let userCount = -1;

function show(state) {
  C = state;
  const s = C.s;
  $('nameBtn').textContent = C.name;
  $('info').textContent = `${L.keys[s.key]} ${L.scales[s.scale]} · ${Math.round(C.bpm)} bpm · ${C.loopSeconds.toFixed(1)} s loop · ${L.scenes[s.scene]}`;
  if (userCount !== C.userPresets.length) {
    userCount = C.userPresets.length;
    for (const id of ['washPreset', 'arpPreset', 'padPreset']) fillPresets($(id));
  }
  $('scene').value = s.scene;
  $('desc').textContent = C.description || '';
  $('prog').value = s.progression;
  const pi = L.progressions.findIndex(p => p.replace('  (pauses)', '') === s.progression);
  $('progPick').value = pi >= 0 ? pi : '';
  $('chordBars').value = s.chordBars;
  $('arpStyle').value = s.arpStyle;
  $('pause').value = Math.round(s.pause * 100);
  $('wash').value = Math.round(s.wash * 100);
  $('noteLength').value = Math.round(s.noteLength * 100);
  $('echo').value = Math.round(s.echo * 100);
  $('arps').value = Math.round(s.arps * 100);
  $('key').value = s.key;
  $('scale').value = s.scale;
  $('bpm').value = Math.round(s.bpm);
  $('synth').value = s.synth;
  $('synthDesc').textContent = SYNTH_DESC[s.synth] || '';
  $('washPreset').value = s.washPreset;
  $('arpPreset').value = s.arpPreset;
  $('padPreset').value = s.padPreset;
  $('space').value = s.space;
  $('atmosphere').value = s.atmosphere;
  $('atmosLevel').value = Math.round(s.atmosLevel * 100);
  for (const [id, on] of [['washBtn', s.washOn], ['arpsBtn', s.arpsOn], ['padBtn', s.padOn], ['loopBtn', s.loop],
                          ['fxBtn', s.fxOn], ['seventhsBtn', s.sevenths]])
    $(id).classList.toggle('on', !!on);
  $('undoBtn').disabled = !C.canUndo;
  $('redoBtn').disabled = !C.canRedo;
  draw();
  saveSoon();
  if (playing) restartPlayback();
}

async function act(fn, ...args) {
  try { show((await call(fn, ...args)).result); }
  catch (err) { status('Something went wrong: ' + err.message, 5000); }
}
const update = (changes) => act('update', JSON.stringify(changes));

function wire() {
  $('diceBtn').onclick = () => act('dice');
  $('newBtn').onclick = () => act('newIdea');
  $('varBtn').onclick = () => act('vary');
  $('undoBtn').onclick = () => act('undo');
  $('redoBtn').onclick = () => act('redo');
  $('scene').onchange = () => act('setScene', +$('scene').value);
  $('progPick').onchange = () => {
    const i = +$('progPick').value, text = L.progressions[i];
    const pauses = text.includes('(pauses)');
    update({ progression: text.replace('  (pauses)', ''), pause: pauses ? Math.max(0.5, C.s.pause) : C.s.pause });
  };
  $('prog').onchange = () => update({ progression: $('prog').value });
  $('chordBars').onchange = () => update({ chordBars: +$('chordBars').value });
  $('arpStyle').onchange = () => update({ arpStyle: +$('arpStyle').value });
  for (const id of ['pause', 'wash', 'noteLength', 'echo', 'arps', 'atmosLevel'])
    $(id).onchange = () => update({ [id]: $(id).value / 100 });
  $('key').onchange = () => update({ key: +$('key').value });
  $('scale').onchange = () => update({ scale: +$('scale').value });
  $('bpm').onchange = () => update({ bpm: +$('bpm').value || C.s.bpm });
  $('synth').onchange = () => update({ synth: +$('synth').value });
  for (const id of ['washPreset', 'arpPreset', 'padPreset']) $(id).onchange = () => update({ [id]: $(id).value });
  $('space').onchange = () => update({ space: +$('space').value });
  $('atmosphere').onchange = () => update({ atmosphere: +$('atmosphere').value });
  const flip = (btn, key) => $(btn).onclick = () => update({ [key]: !C.s[key] });
  flip('washBtn', 'washOn'); flip('arpsBtn', 'arpsOn'); flip('padBtn', 'padOn');
  flip('loopBtn', 'loop'); flip('fxBtn', 'fxOn'); flip('seventhsBtn', 'sevenths');
  document.querySelectorAll('[data-x]').forEach(b => b.onclick = () => exportFile(b.dataset.x, b.textContent.replace('⬇', '').trim()));
  $('nameBtn').onclick = () => {
    const n = prompt('Name this loop (empty = a new dungeon name)', C.name);
    if (n !== null) act('rename', n);
  };
  $('importBtn').onclick = () => $('fileIn').click();
  $('fileIn').onchange = importFile;
  $('playBtn').onclick = togglePlay;
  $('keepBtn').onclick = keepIdea;
  $('shareBtn').onclick = shareIdea;
  window.addEventListener('resize', draw);
}

// ------------------------------------------------------------------ piano roll
const colours = { wash: '#5fe0c7', arps: '#f2c35b', pad: '#9b7be0', grid: '#43382c', text: '#a89880', head: '#ff8a3d' };
function draw() {
  if (!C) return;
  const wrap = $('rollWrap'), cv = $('roll');
  const dpr = window.devicePixelRatio || 1;
  const h = wrap.clientHeight, beats = Math.max(1, C.lengthBeats);
  const ppb = Math.max(wrap.clientWidth / beats, 9);
  const w = Math.max(wrap.clientWidth, Math.ceil(beats * ppb));
  if (cv.width !== Math.round(w * dpr) || cv.height !== Math.round(h * dpr)) {
    cv.width = Math.round(w * dpr); cv.height = Math.round(h * dpr);
    cv.style.width = w + 'px'; cv.style.height = h + 'px';
  }
  const g = cv.getContext('2d');
  g.setTransform(dpr, 0, 0, dpr, 0, 0);
  g.clearRect(0, 0, w, h);
  const top = 22;
  const s = C.s;
  const parts = [[C.pad, colours.pad, s.padOn], [C.wash, colours.wash, s.washOn], [C.arps, colours.arps, s.arpsOn]];
  let lo = 127, hi = 0;
  for (const [notes] of parts) for (const n of notes) { lo = Math.min(lo, n[0]); hi = Math.max(hi, n[0]); }
  if (lo > hi) { lo = 48; hi = 72; }
  lo -= 1; hi += 1;
  const rowH = (h - top - 4) / (hi - lo + 1);
  g.fillStyle = 'rgba(0,0,0,0.18)';
  for (let p = lo; p <= hi; ++p)
    if ([1, 3, 6, 8, 10].includes(p % 12)) g.fillRect(0, top + (hi - p) * rowH, w, rowH);
  const bpb = C.beatsPerBar, bars = Math.ceil(beats / bpb - 1e-6);
  g.font = '11px Georgia, serif';
  g.textBaseline = 'middle';
  for (let bar = 0; bar <= bars; ++bar) {
    const x = bar * bpb * ppb;
    g.fillStyle = colours.grid;
    g.fillRect(x, 0, 1.5, h);
    if (bar < bars && bpb * ppb > 26) { g.fillStyle = colours.text; g.fillText(C.chords[bar] || '', x + 4, top / 2); }
  }
  for (const [notes, colour, on] of parts) {
    g.fillStyle = colour;
    for (const [p, st, len, v] of notes) {
      g.globalAlpha = (0.35 + 0.6 * Math.min(1, v)) * (on ? 1 : 0.2);
      const x = st * ppb, y = top + (hi - p) * rowH;
      g.beginPath();
      g.roundRect ? g.roundRect(x + 0.5, y + 0.5, Math.max(2, len * ppb - 1), Math.max(2, rowH - 1), 2)
                  : g.rect(x + 0.5, y + 0.5, Math.max(2, len * ppb - 1), Math.max(2, rowH - 1));
      g.fill();
    }
  }
  g.globalAlpha = 1;
  if (playing && plan && t0 !== null) {
    const x = clipPosition() / plan.loopSeconds * C.lengthBeats * ppb;
    g.fillStyle = colours.head;
    g.fillRect(x - 1, 0, 2, h);
    if (w > wrap.clientWidth && (x < wrap.scrollLeft || x > wrap.scrollLeft + wrap.clientWidth - 30))
      wrap.scrollLeft = Math.max(0, x - 30);
  }
}

// ------------------------------------------------------------------ playback
// The engine renders the loop in segments of whole bars; the first pass plays them as they arrive (each one's
// reverb tail overlapping the next). Meanwhile they are summed into one buffer whose tail is folded back into
// its start: from the second pass on, that seamless loop plays with AudioBufferSourceNode.loop.
let actx = null, level = null, playing = false;
let plan = null, t0 = null, version = 0, timer = null;
let sources = [], loopBuf = null, loopSrc = null;
function levelGain(peak) {   // the same rule as the engine: half way to -1 dB from a typical pad's -13 dB
  if (!(peak > 0)) return 1;
  const peakDb = 20 * Math.log10(peak);
  const outDb = Math.min(-1, -1 + 0.5 * (peakDb + 13));
  return Math.min(12, Math.max(0.25, Math.pow(10, (outDb - peakDb) / 20)));
}
function setupAudio() {
  actx = new (window.AudioContext || window.webkitAudioContext)();
  level = actx.createGain();
  const lim = actx.createDynamicsCompressor();
  lim.threshold.value = -3; lim.knee.value = 0; lim.ratio.value = 20; lim.attack.value = 0.002; lim.release.value = 0.15;
  level.connect(lim); lim.connect(actx.destination);
}
function clipPosition() {
  if (t0 === null || !plan) return 0;
  const p = actx.currentTime - t0;
  if (!C.s.loop) return Math.min(p, plan.loopSeconds);
  return ((p % plan.loopSeconds) + plan.loopSeconds) % plan.loopSeconds;
}
function stopSources() {
  for (const src of sources) { src.onended = null; try { src.stop(); } catch (e) {} }
  sources = [];
  if (loopSrc) { try { loopSrc.stop(); } catch (e) {} loopSrc = null; }
}
async function prepare() {
  const v = ++version;
  stopSources();
  t0 = null; loopBuf = null;
  plan = (await call('prepareSegments')).result;
  if (v !== version) return;
  const sr = actx.sampleRate;
  let acc = null, accLen = 0, segRate = sr;
  for (let i = 0; i < plan.segments.length; ++i) {
    const r = await call('renderSegment', i);
    if (v !== version) return;
    const n = r.result.frames, rate = segRate = r.result.sampleRate;
    if (!acc) { accLen = Math.ceil((plan.loopSeconds + plan.tail + 1) * rate); acc = [new Float32Array(accLen), new Float32Array(accLen)]; }
    const off = Math.round(plan.segments[i][0] * rate);
    for (let k = 0; k < n && off + k < accLen; ++k) { acc[0][off + k] += r.left[k]; acc[1][off + k] += r.right[k]; }
    if (n === 0) continue;
    const buf = actx.createBuffer(2, n, rate);
    buf.copyToChannel(r.left, 0); buf.copyToChannel(r.right, 1);
    if (i === 0) {
      let peak = 0;
      for (const ch of [r.left, r.right]) for (let j = 0; j < ch.length; ++j) peak = Math.max(peak, Math.abs(ch[j]));
      level.gain.value = levelGain(peak);
      t0 = actx.currentTime + 0.08;
      status('');
    }
    const src = actx.createBufferSource();
    src.buffer = buf;
    src.connect(level);
    const at = t0 + plan.segments[i][0];
    if (at >= actx.currentTime) src.start(at); else src.start(actx.currentTime, actx.currentTime - at);
    if (C.s.loop) src.stop(t0 + plan.loopSeconds);   // the looped buffer carries the tails from here on
    sources.push(src);
  }
  // the seamless loop: fold the tail into the start
  if (!acc) return;
  const rate = segRate;
  const len = Math.round(plan.loopSeconds * rate);
  loopBuf = actx.createBuffer(2, len, rate);
  for (let ch = 0; ch < 2; ++ch) {
    const out = new Float32Array(len);
    for (let k = 0; k < accLen; ++k) out[k % len] += acc[ch][k];
    loopBuf.copyToChannel(out, ch);
  }
  scheduleLoop();
}
function scheduleLoop() {
  if (!playing || !loopBuf || t0 === null || !C.s.loop || loopSrc) return;
  const now = actx.currentTime, len = plan.loopSeconds;
  let n = Math.max(1, Math.ceil((now - t0) / len));
  const at = t0 + n * len;
  loopSrc = actx.createBufferSource();
  loopSrc.buffer = loopBuf;
  loopSrc.loop = true;
  loopSrc.connect(level);
  if (at >= now) loopSrc.start(at); else loopSrc.start(now, (now - t0) % len);
}
function watch() {
  if (!playing || t0 === null || !plan) return;
  if (!C.s.loop && actx.currentTime > t0 + plan.loopSeconds + plan.tail) stopPlayback();
}
async function startPlayback() {
  playing = true;
  $('playBtn').classList.add('on');
  $('playBtn').textContent = '■ Stop';
  status('Conjuring the loop…');
  clearInterval(timer);
  timer = setInterval(watch, 200);
  requestAnimationFrame(tick);
  await prepare();
}
function restartPlayback() { prepare(); }
function stopPlayback() {
  playing = false;
  ++version;
  clearInterval(timer);
  stopSources();
  t0 = null;
  $('playBtn').classList.remove('on');
  $('playBtn').textContent = '▶ Play';
  if ($('status').textContent.startsWith('Conjuring')) status('');
  draw();
}
function togglePlay() {
  if (!actx) setupAudio();
  if (actx.state === 'suspended') actx.resume();
  if (playing) stopPlayback(); else startPlayback();
}
function tick() {
  if (!playing) return;
  draw();
  requestAnimationFrame(tick);
}

// ------------------------------------------------------------------ import, export, keep
const mimeOf = (name) => name.endsWith('.mp3') ? 'audio/mpeg' : name.endsWith('.wav') ? 'audio/wav'
                       : name.endsWith('.zip') ? 'application/zip' : name.endsWith('.mid') ? 'audio/midi'
                       : 'application/octet-stream';
async function exportFile(kind, label) {
  status(`Making ${label}…`);
  try {
    const r = (await call('exportFiles', kind)).result;
    const blob = new Blob([r.bytes], { type: mimeOf(r.name) });
    const a = document.createElement('a');
    a.href = URL.createObjectURL(blob);
    a.download = r.name;
    document.body.appendChild(a);
    a.click();
    a.remove();
    setTimeout(() => URL.revokeObjectURL(a.href), 60000);
    status(`Saved ${r.name}`, 6000);
  } catch (err) {
    status('Export failed: ' + err.message, 6000);
  }
}
async function importFile() {
  const f = $('fileIn').files[0];
  $('fileIn').value = '';
  if (!f) return;
  try {
    const r = (await call('importFile', f.name, await f.arrayBuffer())).result;
    status(r.message, 6000);
    show(r.state);
    if (r.ok && /\.arsynth$/i.test(f.name)) saveUserPresets();
  } catch (err) { status('Import failed: ' + err.message, 6000); }
}
async function saveUserPresets() {
  try { localStorage.setItem('md.userPresets', (await call('userPresetsXml')).result); } catch (e) {}
}

let saveTimer = null;
function saveSoon() {
  clearTimeout(saveTimer);
  saveTimer = setTimeout(async () => {
    try { localStorage.setItem('md.state', (await call('saveState')).result); } catch (e) {}
  }, 800);
}
function keptList() {
  try { return JSON.parse(localStorage.getItem('md.kept') || '[]'); } catch (e) { return []; }
}
function showKept() {
  const box = $('kept');
  box.innerHTML = '';
  for (const [i, k] of keptList().entries()) {
    const row = document.createElement('div');
    const load = document.createElement('button');
    load.textContent = '♪ ' + k.name;
    load.onclick = () => act('loadState', k.xml);
    const del = document.createElement('button');
    del.textContent = '✕';
    del.onclick = () => {
      if (!confirm(`Forget "${k.name}"?`)) return;
      const list = keptList(); list.splice(i, 1);
      localStorage.setItem('md.kept', JSON.stringify(list));
      showKept();
    };
    row.append(load, del);
    box.appendChild(row);
  }
}
async function keepIdea() {
  const xml = (await call('saveState')).result;
  const list = keptList();
  list.unshift({ name: C.name, xml, t: Date.now() });
  try { localStorage.setItem('md.kept', JSON.stringify(list.slice(0, 200))); status(`Kept "${C.name}"`, 3000); }
  catch (e) { status('This device has no room left to keep ideas', 5000); }
  showKept();
}

// ------------------------------------------------------------------ share
// The whole idea travels in the link: #s= holds the saved state, deflated and base64url-encoded.
const b64url = (bytes) => {
  let bin = '';
  for (let i = 0; i < bytes.length; i += 0x8000) bin += String.fromCharCode.apply(null, bytes.subarray(i, i + 0x8000));
  return btoa(bin).replace(/\+/g, '-').replace(/\//g, '_').replace(/=+$/, '');
};
const unb64url = (text) => {
  const bin = atob(text.replace(/-/g, '+').replace(/_/g, '/'));
  const out = new Uint8Array(bin.length);
  for (let i = 0; i < bin.length; ++i) out[i] = bin.charCodeAt(i);
  return out;
};
async function pipe(bytes, stream) {
  return new Uint8Array(await new Response(new Blob([bytes]).stream().pipeThrough(stream)).arrayBuffer());
}
async function shareLink() {
  const xml = new TextEncoder().encode((await call('saveState')).result);
  const base = location.origin + location.pathname;
  if (window.CompressionStream) {
    try { return base + '#s=' + b64url(await pipe(xml, new CompressionStream('deflate-raw'))); } catch (e) {}
  }
  return base + '#x=' + b64url(xml);
}
async function sharedState() {
  const m = /^#([sx])=(.+)$/.exec(location.hash);
  if (!m) return null;
  const bytes = unb64url(m[2]);
  return new TextDecoder().decode(m[1] === 's' ? await pipe(bytes, new DecompressionStream('deflate-raw')) : bytes);
}
async function shareIdea() {
  try {
    const url = await shareLink();
    const text = `🏰 Listen to "${C.name}", a dungeon loop I made in Magic Dungeon (${$('info').textContent}): `;
    const phone = /iPhone|iPad|iPod|Android/i.test(navigator.userAgent) || (navigator.platform === 'MacIntel' && navigator.maxTouchPoints > 1);
    if (phone) location.href = 'sms:?&body=' + encodeURIComponent(text + url);
    else if (navigator.share) await navigator.share({ title: C.name, text, url });
    else { await navigator.clipboard.writeText(text + url); status('Link copied: paste it into a message', 5000); }
  } catch (err) {
    if (err && err.name !== 'AbortError') status('Could not share: ' + err.message, 5000);
  }
}

// ------------------------------------------------------------------ start
(async () => {
  try {
    L = (await call('lists')).result;
    fill($('scene'), L.scenes);
    fill($('progPick'), L.progressions);
    fill($('arpStyle'), L.arpStyles);
    fill($('synth'), L.synths);
    fill($('key'), L.keys);
    fill($('scale'), L.scales);
    fill($('space'), L.spaces);
    fill($('atmosphere'), L.atmospheres);
    const users = localStorage.getItem('md.userPresets');
    if (users) { try { await call('setUserPresets', users); } catch (e) {} }
    let state = (await call('init', 44100, Math.floor(Math.random() * 2147483647))).result;
    const saved = localStorage.getItem('md.state');
    if (saved) { try { state = (await call('loadState', saved)).result; } catch (e) {} }
    let shared = null;
    try { shared = await sharedState(); } catch (e) { status('That shared link is damaged', 6000); }
    if (shared) {
      try { state = (await call('loadState', shared)).result; status(`Opened "${state.name}", shared with you`, 6000); } catch (e) {}
      history.replaceState(null, '', location.pathname);
    }
    C = state;
    for (const id of ['washPreset', 'arpPreset', 'padPreset']) fillPresets($(id));
    userCount = state.userPresets.length;
    wire();
    document.querySelectorAll('button:disabled').forEach(b => b.disabled = false);
    show(state);
    showKept();
  } catch (err) {
    $('info').textContent = 'The engine did not start: ' + err.message;
  }
})();

if ('serviceWorker' in navigator && location.protocol === 'https:')
  navigator.serviceWorker.register('sw.js').catch(() => {});
