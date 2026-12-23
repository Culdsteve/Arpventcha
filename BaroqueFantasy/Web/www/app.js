// Baroque Fantasy Web: the page. The engine (WebAssembly, in worker.js) composes, renders and exports;
// this file draws the piano roll, plays the rendered audio and keeps ideas in localStorage.
'use strict';
const $ = (id) => document.getElementById(id);

// ------------------------------------------------------------------ workers
// One worker owns the idea; for playback a few helpers rebuild the same piece from its saved state
// (the composer always writes the same piece from the same settings) and render segments in parallel.
function makeWorker(onCount) {
  const w = new Worker('worker.js');
  let nextId = 1;
  const waiting = new Map();
  w.onmessage = (e) => {
    const p = waiting.get(e.data.id);
    waiting.delete(e.data.id);
    if (onCount) onCount(-1);
    if (!p) return;
    if (e.data.error) p.reject(new Error(e.data.error)); else p.resolve(e.data);
  };
  return {
    state: null,
    call(fn, ...args) {
      return new Promise((resolve, reject) => {
        const id = nextId++;
        waiting.set(id, { resolve, reject });
        if (onCount) onCount(1);
        w.postMessage({ id, fn, args });
      });
    },
  };
}
let pending = 0;
const main = makeWorker((d) => {
  const was = pending;
  pending += d;
  if (was === 0 && pending > 0) setBusy(true);
  if (pending === 0) setBusy(false);
});
const call = (fn, ...args) => main.call(fn, ...args);
let helpers = null;
function helperPool() {
  if (!helpers) {
    const n = Math.min(3, Math.max(1, (navigator.hardwareConcurrency || 2) - 1));
    helpers = [];
    for (let i = 0; i < n; ++i) {
      const h = makeWorker(null);
      h.ready = h.call('init', 44100, 1);
      helpers.push(h);
    }
  }
  return helpers;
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
let C = null;      // the current idea (JSON from the engine)

const colours = { melody: '#ffd36e', magic: '#c9a7ff', continuo: '#6f8fe0', bass: '#9be0b4', drums: '#e05a47',
                  grid: '#45366a', text: '#a99cc8', head: '#ffe7a3', section: '#d8b45a' };

// ------------------------------------------------------------------ controls
function fill(sel, items, value) {
  sel.innerHTML = '';
  items.forEach((t, i) => sel.add(new Option(t, i)));
  if (value !== undefined) sel.value = value;
}
/** Fills a select from [name, group] pairs, one optgroup per group. */
function fillGroups(sel, pairs, value) {
  sel.innerHTML = '';
  const groups = {};
  pairs.forEach(([name, group], i) => {
    if (!groups[group]) { groups[group] = document.createElement('optgroup'); groups[group].label = group; sel.appendChild(groups[group]); }
    groups[group].appendChild(new Option(name, i));
  });
  if (value !== undefined) sel.value = value;
}
function presetSelect() {
  const sel = document.createElement('select');
  const groups = {};
  for (const [name, cat] of L.presets) {
    if (!groups[cat]) { groups[cat] = document.createElement('optgroup'); groups[cat].label = cat; sel.appendChild(groups[cat]); }
    groups[cat].appendChild(new Option(name, name));
  }
  return sel;
}
let partsKey = '';
function showParts() {
  const key = C.form + ':' + C.parts.map(p => p.id).join(',');
  const box = $('parts');
  if (key !== partsKey) {
    partsKey = key;
    box.innerHTML = '';
    for (const p of C.parts) {
      const row = document.createElement('div');
      row.className = 'part';
      const btn = document.createElement('button');
      btn.className = 'toggle';
      btn.id = 'part_' + p.id;
      btn.innerHTML = `<span class="dot" style="background:${colours[p.id]}"></span>${p.name}`;
      btn.onclick = () => { const q = C.parts.find(x => x.role === p.role); act('setPart', p.role, !q.on); };
      row.appendChild(btn);
      if (p.id === 'drums') {
        const d = document.createElement('div');
        d.className = 'desc';
        d.textContent = 'Battle-drum kit';
        row.appendChild(d);
      } else {
        const sel = presetSelect();
        sel.id = 'sound_' + p.id;
        sel.onchange = () => act('setPartSound', p.role, sel.value);
        row.appendChild(sel);
      }
      box.appendChild(row);
    }
  }
  for (const p of C.parts) {
    $('part_' + p.id).classList.toggle('on', !!p.on);
    if ($('sound_' + p.id)) $('sound_' + p.id).value = p.sound;
  }
  const lg = $('legend');
  lg.innerHTML = '';
  for (const p of C.parts) {
    if (!p.notes.length) continue;
    const s = document.createElement('span');
    s.style.color = colours[p.id];
    s.style.opacity = p.on ? 1 : 0.4;
    s.textContent = (p.id === 'drums' ? '▮ ' : '■ ') + p.name;
    lg.appendChild(s);
  }
}

function show(idea) {
  C = idea;
  $('nameBtn').textContent = C.name;
  const modeName = C.mode === 1 ? ' · ' + (C.sectionNames[C.section] || '').replace(/^\d+\. /, '') : '';
  $('info').textContent = `${L.forms[C.form]} · ${L.keys[C.key]} ${L.scales[C.scale]} · ${Math.round(C.bpm)} bpm · ${C.sigText}${modeName}`;
  $('form').value = C.form;
  $('formDesc').textContent = C.formDescription || '';
  $('mode').value = C.mode;
  fill($('section'), C.sectionNames, C.section);
  $('sectionLabel').style.display = C.mode === 0 ? 'none' : '';
  $('magic').value = C.magic;
  $('magicDesc').textContent = C.magicDescription || '';
  $('density').value = Math.round(C.density * 100);
  $('range').value = Math.round(C.range * 100);
  $('rest').value = Math.round(C.rest * 100);
  $('key').value = C.key;
  $('scale').value = C.scale;
  $('bpm').value = Math.round(C.bpm);
  $('sigText').value = C.sigText;
  $('formText').textContent = 'Sections: ' + C.formText;
  $('loopBtn').classList.toggle('on', !!C.loop);
  $('fxBtn').classList.toggle('on', !!C.fxOn);
  $('synth').value = C.synth || 0;
  $('synthDesc').textContent = SYNTH_DESC[C.synth || 0] || '';
  showParts();
  $('undoBtn').disabled = !C.canUndo;
  $('redoBtn').disabled = !C.canRedo;
  draw();
  saveSoon();
  if (playing) restartPlayback();
}

const SYNTH_DESC = [
  'Arcana models the real thing: plucked strings, organ pipes, bows and reeds, struck bells, with a magic layer of shimmer and sparkle.',
  'Aether is granular: every note is a cloud of tiny overlapping grains, slightly detuned and spread across the stereo field, some an octave or a twelfth up. The same instruments, softer and more dreamlike.',
];

async function act(fn, ...args) {
  try { show((await call(fn, ...args)).result); }
  catch (err) { status('Something went wrong: ' + err.message, 5000); }
}

function knobs() {
  act('setKnobs', $('density').value / 100, $('range').value / 100, $('rest').value / 100);
}
function context() {
  act('setContext', +$('key').value, +$('scale').value, +$('bpm').value || C.bpm);
}

function wire() {
  $('diceBtn').onclick = () => act('dice');
  $('newBtn').onclick = () => act('generateNew', true);
  $('varBtn').onclick = () => act('variation');
  $('undoBtn').onclick = () => act('undo');
  $('redoBtn').onclick = () => act('redo');
  $('form').onchange = () => act('setForm', +$('form').value);
  $('mode').onchange = () => act('setMode', +$('mode').value);
  $('magic').onchange = () => act('setMagic', +$('magic').value);
  $('section').onchange = () => act('setSection', +$('section').value);
  for (const id of ['density', 'range', 'rest']) $(id).onchange = knobs;
  for (const id of ['key', 'scale', 'bpm']) $(id).onchange = context;
  $('loopBtn').onclick = () => act('setFx', C.fxOn, !C.loop);
  $('fxBtn').onclick = () => act('setFx', !C.fxOn, C.loop);
  $('synth').onchange = () => act('setSynth', +$('synth').value);
  document.querySelectorAll('[data-t]').forEach(b => b.onclick = () => act('transform', b.dataset.t));
  document.querySelectorAll('[data-x]').forEach(b => b.onclick = () => exportFile(b.dataset.x, b.textContent.replace('⬇', '').trim()));
  $('nameBtn').onclick = () => {
    const n = prompt('Name this piece (empty = a new name)', C.name);
    if (n !== null) act('rename', n);
  };
  $('playBtn').onclick = togglePlay;
  $('keepBtn').onclick = keepIdea;
  $('shareBtn').onclick = shareIdea;
  window.addEventListener('resize', draw);
}

// ------------------------------------------------------------------ piano roll
function draw() {
  if (!C) return;
  const wrap = $('rollWrap'), cv = $('roll');
  const dpr = window.devicePixelRatio || 1;
  const h = wrap.clientHeight, beats = Math.max(1, C.lengthBeats);
  const ppb = Math.max(wrap.clientWidth / beats, C.lengthBeats > 64 ? 14 : 22);
  const w = Math.max(wrap.clientWidth, Math.ceil(beats * ppb));
  if (cv.width !== Math.round(w * dpr) || cv.height !== Math.round(h * dpr)) {
    cv.width = Math.round(w * dpr); cv.height = Math.round(h * dpr);
    cv.style.width = w + 'px'; cv.style.height = h + 'px';
  }
  const g = cv.getContext('2d');
  g.setTransform(dpr, 0, 0, dpr, 0, 0);
  g.clearRect(0, 0, w, h);
  const top = 36;
  const pitched = C.parts.filter(p => p.id !== 'drums');
  const drums = C.parts.find(p => p.id === 'drums');
  const lane = drums && drums.notes.length ? 16 : 0;
  let lo = 127, hi = 0;
  for (const p of pitched) for (const n of p.notes) { lo = Math.min(lo, n[0]); hi = Math.max(hi, n[0]); }
  if (lo > hi) { lo = 48; hi = 72; }
  lo -= 1; hi += 1;
  const rowH = (h - top - 4 - lane) / (hi - lo + 1);
  g.fillStyle = 'rgba(0,0,0,0.14)';
  for (let p = lo; p <= hi; ++p)
    if ([1, 3, 6, 8, 10].includes(p % 12)) g.fillRect(0, top + (hi - p) * rowH, w, rowH);
  g.font = '11px -apple-system, sans-serif';
  g.textBaseline = 'middle';
  // bars, sections and chords
  for (const [start] of C.bars) {
    g.fillStyle = colours.grid;
    g.fillRect(start * ppb, 18, 1, h - 18);
  }
  for (const [label, start, bars] of C.sections) {
    const x = start * ppb;
    g.fillStyle = colours.section;
    g.fillRect(x, 0, 2, h);
    g.font = 'bold 12px -apple-system, sans-serif';
    g.fillText(label, x + 5, 9);
  }
  g.font = '11px -apple-system, sans-serif';
  g.fillStyle = colours.text;
  let lastX = -100;
  for (const [start, name] of C.chords) {
    const x = start * ppb;
    if (x - lastX < 26) continue;
    g.fillText(name, x + 4, 27);
    lastX = x;
  }
  const drawNotes = (notes, colour, alpha) => {
    g.fillStyle = colour;
    for (const [p, s, len, v] of notes) {
      g.globalAlpha = (0.4 + 0.6 * Math.min(1, v)) * alpha;
      const x = s * ppb, y = top + (hi - p) * rowH;
      g.fillRect(x + 0.5, y + 0.5, Math.max(2, len * ppb - 1), Math.max(2, rowH - 1));
    }
    g.globalAlpha = 1;
  };
  const order = ['continuo', 'bass', 'magic', 'melody'];
  for (const id of order) {
    const p = pitched.find(q => q.id === id);
    if (p) drawNotes(p.notes, colours[id], p.on ? (id === 'melody' ? 1 : id === 'magic' ? 0.8 : 0.65) : 0.15);
  }
  if (lane) {
    g.fillStyle = colours.drums;
    for (const [p, s, len, v] of drums.notes) {
      const hh = 3 + 10 * Math.min(1, v);
      g.globalAlpha = (0.5 + 0.5 * Math.min(1, v)) * (drums.on ? 1 : 0.25);
      g.fillRect(s * ppb, h - 2 - hh, 2, hh);
    }
    g.globalAlpha = 1;
  }
  if (playing && plan && t0 !== null) {
    const beat = clipPosition() / plan.clipSeconds * C.lengthBeats;
    const x = beat * ppb;
    g.fillStyle = colours.head;
    g.fillRect(x - 1, 0, 2, h);
    if (w > wrap.clientWidth && (x < wrap.scrollLeft || x > wrap.scrollLeft + wrap.clientWidth - 30))
      wrap.scrollLeft = Math.max(0, x - 30);
  }
}

// ------------------------------------------------------------------ playback
// The engine renders the piece in segments of whole bars; each is scheduled at its time, its reverb tail
// overlapping the next one. Segments render on several workers at once; looping schedules them again.
let actx = null, out = null, level = null, playing = false;
let plan = null, segBufs = [], t0 = null, version = 0, timer = null;
let live = [];
let done = new Set();
// Auto-level: half of the way to -1 dB peak from -13 dB (same rule as levelGain in FbsWeb.cpp).
function levelGain(peak) {
  if (!(peak > 0)) return 1;
  const peakDb = 20 * Math.log10(peak);
  const outDb = Math.min(-1, -1 + 0.5 * (peakDb + 13));
  return Math.min(12, Math.max(0.25, Math.pow(10, (outDb - peakDb) / 20)));
}
function setupAudio() {
  actx = new (window.AudioContext || window.webkitAudioContext)();
  level = actx.createGain();
  out = actx.createDynamicsCompressor();
  out.threshold.value = -3; out.knee.value = 0; out.ratio.value = 20; out.attack.value = 0.002; out.release.value = 0.15;
  level.connect(out); out.connect(actx.destination);
}
function clipPosition() {
  if (t0 === null || !plan) return 0;
  const p = actx.currentTime - t0;
  return ((p % plan.clipSeconds) + plan.clipSeconds) % plan.clipSeconds;
}
function stopSources() {
  for (const l of live) { l.src.onended = null; try { l.src.stop(); } catch (e) {} }
  live = []; done = new Set();
}
async function prepare(fromPosition) {
  const v = ++version;
  stopSources();
  t0 = null; segBufs = [];
  plan = (await call('prepareSegments')).result;
  const xml = (await call('saveState')).result;
  if (v !== version) return;
  const n = plan.segments.length;
  const pos = fromPosition % plan.clipSeconds;
  let first = plan.segments.findIndex(([a, b]) => pos >= a && pos < b);
  if (first < 0) first = 0;
  const queue = [];
  for (let k = 0; k < n; ++k) queue.push((first + k) % n);
  const firstIndex = queue[0];
  const got = (i, r) => {
    if (v !== version) return;
    let buf = null;
    if (r.result.frames > 0) {
      buf = actx.createBuffer(2, r.result.frames, r.result.sampleRate);
      buf.copyToChannel(r.left, 0);
      buf.copyToChannel(r.right, 1);
      if (i === firstIndex) {
        let peak = 0;
        for (const ch of [r.left, r.right]) for (let j = 0; j < ch.length; ++j) peak = Math.max(peak, Math.abs(ch[j]));
        level.gain.value = Math.min(2, levelGain(peak));
      }
    }
    segBufs[i] = buf || 'empty';
    if (i === firstIndex) { t0 = actx.currentTime + 0.05 - pos; status(''); }
    schedule();
  };
  // the main worker starts at once; the helpers join as soon as they hold the same piece
  const run = async (w, sync) => {
    if (sync) {
      await w.ready;
      if (w.state !== xml) { await w.call('loadState', xml); await w.call('prepareSegments'); w.state = xml; }
    }
    while (queue.length && v === version) {
      const i = queue.shift();
      const r = await w.call('renderSegment', i);
      got(i, r);
    }
  };
  const jobs = [run(main, false)];
  if (n > 1) for (const h of helperPool()) jobs.push(run(h, true).catch(() => {}));
  await Promise.all(jobs);
}
function schedule() {
  if (!playing || t0 === null || !plan) return;
  const now = actx.currentTime, horizon = now + 1.2, len = plan.clipSeconds;
  const loop = !!C.loop;
  const nNow = Math.max(0, Math.floor((now - t0) / len));
  if (done.size > 400) done = new Set([...done].filter(k => +k.split(':')[0] >= nNow - 1));
  if (!loop && now > t0 + len + plan.tail) { stopPlayback(); return; }
  for (let n = nNow; n <= nNow + 1; ++n) {
    if (!loop && n > 0) break;
    plan.segments.forEach(([a], i) => {
      const buf = segBufs[i], key = n + ':' + i;
      if (!buf || buf === 'empty' || done.has(key)) return;
      const at = t0 + n * len + a;
      if (at > horizon || at + buf.duration <= now) return;
      done.add(key);
      const src = actx.createBufferSource();
      src.buffer = buf;
      src.connect(level);
      const entry = { src };
      src.onended = () => { live = live.filter(l => l !== entry); };
      if (at >= now) src.start(at); else src.start(now, now - at);
      live.push(entry);
    });
  }
}
async function startPlayback() {
  playing = true;
  $('playBtn').classList.add('on');
  $('playBtn').textContent = '■ Stop';
  status('Rendering…');
  clearInterval(timer);
  timer = setInterval(schedule, 100);
  requestAnimationFrame(tick);
  await prepare(0);
}
function restartPlayback() { prepare(clipPosition()); }
function stopPlayback() {
  playing = false;
  ++version;
  clearInterval(timer);
  stopSources();
  t0 = null;
  $('playBtn').classList.remove('on');
  $('playBtn').textContent = '▶ Play';
  if ($('status').textContent === 'Rendering…') status('');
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

// ------------------------------------------------------------------ export, keep, restore
const mimeOf = (name) => name.endsWith('.mp3') ? 'audio/mpeg' : name.endsWith('.wav') ? 'audio/wav'
                       : name.endsWith('.zip') ? 'application/zip' : 'audio/midi';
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

let saveTimer = null;
function saveSoon() {
  clearTimeout(saveTimer);
  saveTimer = setTimeout(async () => {
    try { localStorage.setItem('bqm.state', (await call('saveState')).result); } catch (e) {}
  }, 800);
}
function keptList() {
  try { return JSON.parse(localStorage.getItem('bqm.kept') || '[]'); } catch (e) { return []; }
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
      localStorage.setItem('bqm.kept', JSON.stringify(list));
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
  try { localStorage.setItem('bqm.kept', JSON.stringify(list.slice(0, 200))); status(`Kept "${C.name}"`, 3000); }
  catch (e) { status('This device has no room left to keep ideas', 5000); }
  showKept();
}

// ------------------------------------------------------------------ share
// The settings (and an edited melody) travel in the link: #s= holds the saved state, deflated and
// base64url-encoded (#x= when the browser cannot compress). Nothing is uploaded anywhere.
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
    const text = `🎵 Listen to "${C.name}", a ${L.forms[C.form]} I made in Baroque Fantasy: `;
    const phone = /iPhone|iPad|iPod|Android/i.test(navigator.userAgent) || (navigator.platform === 'MacIntel' && navigator.maxTouchPoints > 1);
    if (phone) {
      location.href = 'sms:?&body=' + encodeURIComponent(text + url);
    } else if (navigator.share) {
      await navigator.share({ title: C.name, text, url });
    } else {
      await navigator.clipboard.writeText(text + url);
      status('Link copied: paste it into a message', 5000);
    }
  } catch (err) {
    if (err && err.name !== 'AbortError') status('Could not share: ' + err.message, 5000);
  }
}

// ------------------------------------------------------------------ start
(async () => {
  try {
    L = (await call('lists')).result;
    fill($('form'), L.forms);
    fill($('synth'), L.synths);
    fillGroups($('magic'), L.magic);
    fill($('mode'), L.modes);
    fill($('key'), L.keys);
    fill($('scale'), L.scales);
    let idea = (await call('init', 44100, Math.floor(Math.random() * 2147483647))).result;
    const saved = localStorage.getItem('bqm.state');
    if (saved) { try { idea = (await call('loadState', saved)).result; } catch (e) {} }
    let shared = null;
    try { shared = await sharedState(); } catch (e) { status('That shared link is damaged', 6000); }
    if (shared) {
      try {
        idea = (await call('loadState', shared)).result;
        status(`Opened "${idea.name}", shared with you`, 6000);
      } catch (e) {}
      history.replaceState(null, '', location.pathname);
    }
    wire();
    document.querySelectorAll('button:disabled').forEach(b => b.disabled = false);
    show(idea);
    showKept();
  } catch (err) {
    $('info').textContent = 'The engine did not start: ' + err.message;
  }
})();

if ('serviceWorker' in navigator) navigator.serviceWorker.register('sw.js').catch(() => {});
