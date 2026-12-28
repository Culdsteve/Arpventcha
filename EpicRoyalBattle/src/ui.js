
$("play").onclick = () => playing && !paused && !useLive ? pause() : play(); $("stop").onclick = stop; $("dice").onclick = roll;
$("prev").onclick = prev; $("next").onclick = next;
$("fade").onclick = () => { S.fadeEnd = !S.fadeEnd; $("fade").setAttribute("aria-pressed", S.fadeEnd); save(); nextSeg = null;
  $("msg").textContent = S.fadeEnd ? "Fade out: each song eases down at its end" + (S.endless ? ", so Endless glides into the next one." : ". Saved MP3s fade out too.") : "";
  if (playing && !paused && !useLive){ startHere(AE.currentTime || 0, null); } };
$("endless").onclick = () => { S.endless = !S.endless; $("endless").setAttribute("aria-pressed", S.endless); save(); nextSeg = null;
  $("msg").textContent = S.endless ? "Endless: when a song ends, the dice roll for the next one. Previous and Next step through them." : "";
  if (playing && !paused && !fading && !useLive) startHere(AE.currentTime || 0, null); };
$("reps").onchange = () => { S.reps = +$("reps").value; nextSeg = null; save(); if (playing && S.endless) prefetch(); };
$("save").onclick = saveMidi; $("mp3").onclick = saveMp3; $("both").onclick = saveBoth;
const randomFor = (k, not) => { const ids = SOUNDS.map((x, i) => PART_CATS[k].includes(x.cat) ? i : -1).filter(i => i >= 0 && i !== not); return ids[Math.floor(Math.random() * ids.length)]; };
$("rndLead").onclick = () => { S.inst[0] = randomFor(0, S.inst[0]); S.inst = S.inst.slice(); syncUI(); save(); restartIfPlaying(); };
$("rndAll").onclick = () => { S.inst = PARTS.map((_, k) => randomFor(k, S.inst[k])); syncUI(); save(); restartIfPlaying(); };
$("again").onclick = () => newCreation(Object.assign(snap(), { seed: rand32(), name: "" }));
$("newChords").onclick = () => { S.cseed = rand32(); if (S.vary < 0.4){ S.vary = 0.6; syncUI(); } rebuild(true); restartIfPlaying(); };
for (const k of ["key","style","jour","len"]) $(k).onchange = () => { S[k] = +$(k).value; rebuild(true); restartIfPlaying(); };
$("vary").oninput = () => { S.vary = +$("vary").value; $("varyV").textContent = Math.round(S.vary * 100) + "%"; rebuild(true); restartIfPlaying(); };
for (let k = 0; k < NP; k++){
  $("inst" + k).onchange = () => { S.inst = S.inst.slice(); S.inst[k] = +$("inst" + k).value; save(); restartIfPlaying(); };
  $("eng" + k).onchange = () => { S.eng = S.eng.slice(); S.eng[k] = +$("eng" + k).value; save(); restartIfPlaying(); };
}
$("sig").onchange = () => { S.sig = +$("sig").value; rebuild(true); restartIfPlaying(); };
$("drums").onclick = () => { S.drums = S.drums === false; $("drums").setAttribute("aria-pressed", S.drums); $("drums").textContent = S.drums ? "Drums on" : "Drums off"; rebuild(true); restartIfPlaying(); };
$("feel").onchange = () => { S.feel = +$("feel").value; rebuild(true); restartIfPlaying(); };
const setBpm = v => { S.bpm = Math.max(60, Math.min(160, Math.round(+v || 115))); $("bpm").value = S.bpm; setDelayTime(); rebuild(true); restartIfPlaying(); };
$("bpm").onchange = () => setBpm($("bpm").value);
$("bpmDn").onclick = () => setBpm(S.bpm - 2); $("bpmUp").onclick = () => setBpm(S.bpm + 2);
$("dens").oninput = () => { S.dens = +$("dens").value; rebuild(true); restartIfPlaying(); };
$("orn").oninput = () => { S.orn = +$("orn").value; rebuild(true); restartIfPlaying(); };

/* ---------- mixer controls ---------- */
const MIXUI = [
  ...PARTS.map((p, k) => [p + " track", PK[k] + "on", [[PK[k] + "lvl","Level",-24,6,0.5,"dB"],[PK[k] + "pan","Pan",-1,1,0.05,"pan"],
    [PK[k] + "lo","Low (220 Hz)",-12,12,0.5,"dB"],[PK[k] + "hi","High (5 kHz)",-12,12,0.5,"dB"],[PK[k] + "rv","Reverb send",0,200,1,"%"]]]),
  ["Unison (brass, strings, bass)", null, [["uni","Voices",0,7,1,"uni"],["det","Detune",0,50,1,"ct"]]],
  ["Chorus", null, [["chMix","Mix",0,100,1,"%"],["chRate","Rate",0.1,3,0.05,"Hz"],["chDepth","Depth",0,100,1,"%"]]],
  ["Delay", "fx", [["dlMix","Mix",0,100,1,"%"],["dlTime","Time",[[0.25,"1/16"],[0.5,"1/8"],[0.75,"Dotted 1/8"],[1,"1/4"],[1.5,"Dotted 1/4"],[2,"1/2"]]],
    ["dlFb","Feedback",0,90,1,"%"],["dlTone","Tone",500,8000,50,"Hz"]]],
  ["Reverb", null, [["rvMix","Mix",0,200,1,"%"],["rvSize","Size",1,8,0.1,"s"],["rvTone","Tone",800,10000,50,"Hz"]]],
  ["Master: Sweeten", null, [["sw","Amount",0,100,1,"%"],["swMode","Mode",[[0,"A · Warm"],[1,"B · Bright"],[2,"C · Punchy"],[3,"D · Airy"]]]]],
  ["Master: Compressor", "cpOn", [["cpTh","Threshold",-40,0,1,"dB"],["cpRatio","Ratio",1,20,0.5,":1"]]],
  ["Master: Limiter", "lmOn", [["lmCeil","Ceiling",-12,0,0.5,"dB"],["mst","Master level",-24,6,0.5,"dB"]]],
];
const fmtMix = (v, u) => u === "dB" ? (v > 0 ? "+" : "") + v + " dB" : u === "pan" ? (Math.abs(v) < 0.01 ? "Centre" : (v < 0 ? "L " : "R ") + Math.round(Math.abs(v) * 100))
  : u === "uni" ? (v ? v + (v === 1 ? " voice" : " voices") : "Preset's own") : u === "ct" ? v + " cents" : u === "Hz" ? (v >= 1000 ? (v / 1000).toFixed(1) + " kHz" : v + " Hz")
  : u === "%" ? v + "%" : u === "s" ? v + " s" : u === ":1" ? v + ":1" : String(v);
function mixChanged(){ save(); setDelayTime(); restartIfPlaying(); }
function buildMixer(){
  let h = '<div class="mixgrid">';
  for (const [title, tog, ctrls] of MIXUI){
    h += `<div class="strip"><h3>${title}${tog ? `<button data-tog="${tog}" aria-pressed="false">On</button>` : ""}</h3>`;
    for (const c of ctrls){
      const [k, label] = c;
      if (Array.isArray(c[2])) h += `<div><label for="mx_${k}">${label}</label><select id="mx_${k}">${c[2].map(([v, t]) => `<option value="${v}">${t}</option>`).join("")}</select></div>`;
      else h += `<div><div class="row"><label for="mx_${k}">${label}</label><span class="val" id="mxv_${k}"></span></div><input id="mx_${k}" type="range" min="${c[2]}" max="${c[3]}" step="${c[4]}"></div>`;
    }
    h += "</div>";
  }
  h += '</div><button id="mixReset">Reset mixer</button>';
  $("mixer").innerHTML = h;
  for (const [, , ctrls] of MIXUI) for (const c of ctrls){
    const k = c[0], el = $("mx_" + k);
    const upd = () => { S.mix[k] = +el.value; if (!Array.isArray(c[2])) $("mxv_" + k).textContent = fmtMix(S.mix[k], c[5]); mixChanged(); };
    if (Array.isArray(c[2])) el.onchange = upd; else el.oninput = upd;
  }
  document.querySelectorAll("[data-tog]").forEach(b => b.onclick = () => {
    const k = b.dataset.tog; if (k === "fx") S.fx = !S.fx; else S.mix[k] = !S.mix[k]; syncMixer(); mixChanged(); });
  $("mixReset").onclick = () => { S.mix = Object.assign({}, MIX0); S.fx = true; syncMixer(); mixChanged(); };
}
function syncMixer(){
  if (!S.mix || !$("mx_flvl")) return;
  for (const [, , ctrls] of MIXUI) for (const c of ctrls){ const k = c[0]; $("mx_" + k).value = S.mix[k]; if (!Array.isArray(c[2])) $("mxv_" + k).textContent = fmtMix(S.mix[k], c[5]); }
  document.querySelectorAll("[data-tog]").forEach(b => { const on = b.dataset.tog === "fx" ? S.fx : !!S.mix[b.dataset.tog]; b.setAttribute("aria-pressed", on); b.textContent = on ? "On" : "Off"; });
}

function start(data){
  let saved = data && data.seed ? data : null;
  if (!saved){ try { saved = JSON.parse(localStorage.getItem("epicRoyalBattle") || "null"); } catch (e) {} }
  if (saved && typeof saved.seed === "number") S = Object.assign(S, saved);
  const okArr = (a, n) => Array.isArray(a) && a.length === NP && a.every(x => Number.isInteger(x) && x >= 0 && x < n);
  if (!okArr(S.inst, SOUNDS.length)) S.inst = DEF_INST.slice();
  if (!okArr(S.eng, ENGINES.length)) S.eng = DEF_ENG.slice();
  if (!(S.key >= 0 && S.key < 12)) S.key = 9;
  S.drums = S.drums !== false;
  if (!(S.jour >= 0 && S.jour < JOURNEYS.length)) S.jour = 0;
  if (!(S.style >= 0 && S.style < STYLES.length)) S.style = 0;
  if (!(S.len >= 0 && S.len < LENGTHS.length)) S.len = 0;
  if (!METERS[S.sig]) S.sig = 4;
  if (!(S.feel >= 0 && S.feel <= FEELS.length)) S.feel = 0;
  if (!(S.reps >= 1 && S.reps <= 4)) S.reps = 1;
  if (typeof S.cseed !== "number") S.cseed = 777;
  S.endless = !!S.endless; S.fadeEnd = !!S.fadeEnd;
  S.mix = Object.assign({}, MIX0, S.mix && typeof S.mix === "object" ? S.mix : {});
  buildMixer(); syncUI(); rebuild(true);
  try { const h = JSON.parse(localStorage.getItem("epicRoyalBattleHist") || "null");
    if (h && Array.isArray(h.hist) && h.hist.length && h.hist.every(x => x && typeof x.seed === "number" && Array.isArray(x.inst))){ hist = h.hist; hi = Math.max(0, Math.min(hist.length - 1, h.hi | 0)); } } catch (e) {}
  if (!hist.length){ hist = [snap()]; hi = 0; }
  hist[hi] = snap(); saveHist(); showCount();
}
window.claude?.hot?.ready ? window.claude.hot.ready(start) : start(window.claude?.hot?.data ?? {});
document.addEventListener("touchend", () => { if (ac && ac.state !== "running" && playing){ const p = ac.resume(); if (p && p.catch) p.catch(() => {}); } }, { passive: true });
if ("serviceWorker" in navigator && location.protocol === "https:" && !window.claude) navigator.serviceWorker.register("sw.js").catch(() => {});
}
</script>
</body>
</html>
