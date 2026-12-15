#!/usr/bin/env python3
"""Final Battle Story: turns the example MIDI files into style profiles (Web/styles.json).

A profile holds only statistics, never the notes themselves: tempo, metre and metre changes, key and
mode, the form (intro, the sections of the loop, their lengths, which instruments play and how loud),
and for every instrument role (melody, counter melody, accompaniment, pad, bass, timpani, drums,
colour) its instrument, register, dynamics, an onset-probability grid, note lengths, chord sizes and
interval habits, plus the chord-movement statistics. The generator composes new music from these.

    python3 analyse.py <folder with the .mid files> <out.json>
"""
import collections, json, math, os, sys
import mido

STEPS = 12                      # grid steps per beat (16ths and triplets both fit)
SCALES = [  # Arpventcha's Theory::scales(), the ones a key-finder may choose
    (0, "Major (Ionian)", [0, 2, 4, 5, 7, 9, 11]),
    (1, "Natural Minor", [0, 2, 3, 5, 7, 8, 10]),
    (2, "Dorian", [0, 2, 3, 5, 7, 9, 10]),
    (3, "Phrygian", [0, 1, 3, 5, 7, 8, 10]),
    (4, "Lydian", [0, 2, 4, 6, 7, 9, 11]),
    (5, "Mixolydian", [0, 2, 4, 5, 7, 9, 10]),
    (7, "Harmonic Minor", [0, 2, 3, 5, 7, 8, 11]),
]
# Roles chosen by listening to / reading each example (track indices of the MIDI file). The statistics
# of each role come from these tracks only.
ROLES = {
    "Title":     dict(melody=[2], counter=[5], accomp=[0], harmony=[8], bass=[1], timpani=[3], drums=[9], colour=[6, 4, 7]),
    "Map":       dict(melody=[4], counter=[1], accomp=[0], pad=[2], timpani=[3], drums=[5]),
    "Explore":   dict(melody=[1], counter=[6], accomp=[2], harmony=[10], pad=[7], bass=[3], colour=[5]),
    "Tutorial":  dict(melody=[4], counter=[6, 7], accomp=[2, 3], pad=[5], bass=[1], drums=[8]),
    "Character": dict(melody=[3, 5], accomp=[0], pad=[4], bass=[2]),
    "Team":      dict(melody=[7], counter=[3], accomp=[2], harmony=[8, 4], bass=[5, 6]),
    "Barracks":  dict(melody=[2], counter=[6], accomp=[5], pad=[8], colour=[1], drums=[4, 7]),
    "Shop":      dict(melody=[3], counter=[5], accomp=[1], harmony=[4, 6], bass=[2]),
    "Nostalgia": dict(melody=[1], counter=[2], accomp=[4], pad=[5], bass=[3], drums=[6]),
    "Battle 1":  dict(melody=[7], counter=[9], accomp=[3], harmony=[5], pad=[8], bass=[4], timpani=[6], drums=[2]),
    "Battle 2":  dict(melody=[7, 8], counter=[5, 16], accomp=[1], harmony=[14, 15, 13], pad=[9], bass=[2], timpani=[12], drums=[10]),
    "Climax":    dict(melody=[4], counter=[5], accomp=[10], harmony=[2], pad=[7], bass=[9, 8], timpani=[11], drums=[13, 14, 15]),
    "Fanfare":   dict(melody=[0], counter=[1], harmony=[4], bass=[2], timpani=[3], drums=[5]),
}
KEYS = {"Map": (2, 5), "Nostalgia": (4, 0), "Shop": (5, 7), "Explore": (4, 2), "Fanfare": (4, 5),
        "Tutorial": (2, 0), "Barracks": (2, 0), "Team": (2, 1), "Title": (0, 0)}
PITCHED_PERC = {47}             # timpani
COLOUR = {8, 9, 10, 11, 12, 13, 14, 98, 112}   # celesta, glockenspiel, music box, vibes, marimba, xylo, tubular bells ...


def load(path):
    m = mido.MidiFile(path)
    tpb = m.ticks_per_beat
    tempos, sigs, notes = [], [], []
    for ti, tr in enumerate(m.tracks):
        tick, prog, on = 0, collections.defaultdict(int), {}
        for msg in tr:
            tick += msg.time
            if msg.type == "set_tempo":
                tempos.append((tick / tpb, mido.tempo2bpm(msg.tempo)))
            elif msg.type == "time_signature":
                sigs.append((tick / tpb, msg.numerator, msg.denominator))
            elif msg.type == "program_change":
                prog[msg.channel] = msg.program
            elif msg.type == "note_on" and msg.velocity > 0:
                on[(msg.channel, msg.note)] = (tick, msg.velocity, prog[msg.channel])
            elif msg.type in ("note_off", "note_on"):
                k = (msg.channel, msg.note)
                if k in on:
                    t0, v, p = on.pop(k)
                    notes.append(dict(track=ti, ch=msg.channel, prog=p, pitch=msg.note,
                                      start=t0 / tpb, len=max(1 / STEPS, (tick - t0) / tpb), vel=v))
    notes.sort(key=lambda n: (n["start"], n["pitch"]))
    return tempos, sigs, notes


def bar_map(sigs, end):
    """Bar start beats and the metre of every bar."""
    s = sorted(set((round(b, 3), n, d) for b, n, d in sigs)) or [(0, 4, 4)]
    if s[0][0] > 0:
        s.insert(0, (0, 4, 4))
    bars, t, i = [], 0.0, 0
    while t < end - 1e-6:
        while i + 1 < len(s) and s[i + 1][0] <= t + 1e-6:
            i += 1
        num, den = s[i][1], s[i][2]
        bpb = num * 4 / den
        if num >= 12 and num % 2 == 0 and den == 4:   # 14/4 is two bars of 7/4
            num, bpb = num // 2, bpb / 2
        bars.append((t, num, den, bpb))
        t += bpb
    return bars


def bar_of(bars, beat):
    lo, hi = 0, len(bars) - 1
    while lo < hi:
        mid = (lo + hi + 1) // 2
        if bars[mid][0] <= beat + 1e-6:
            lo = mid
        else:
            hi = mid - 1
    return lo


def find_key(notes):
    w = [0.0] * 12
    for n in notes:
        w[n["pitch"] % 12] += min(n["len"], 4.0)
    best = None
    for tonic in range(12):
        for idx, name, sc in SCALES:
            pcs = {(tonic + x) % 12 for x in sc}
            score = sum(w[p] for p in pcs) - 1.5 * sum(w[p] for p in range(12) if p not in pcs)
            score += 0.6 * w[tonic] + 0.25 * w[(tonic + 7) % 12] + 0.2 * w[(tonic + sc[2]) % 12]
            if best is None or score > best[0]:
                best = (score, tonic, idx, sc)
    return best[1], best[2], best[3]


def chord_degree(weights, tonic, scale):
    """The diatonic triad (degree 0..6) that best explains a pitch-class weight list."""
    best, bd = -1e9, 0
    n = len(scale)
    for d in range(n):
        tri = [(tonic + scale[(d + k) % n]) % 12 for k in (0, 2, 4)]
        s = 1.6 * weights[tri[0]] + weights[tri[1]] + 0.9 * weights[tri[2]]
        s -= 0.5 * sum(weights[p] for p in range(12) if p not in tri)
        if s > best:
            best, bd = s, d
    return bd


def dedupe(chans):
    """Drops channels that copy another (doubled tracks, left / right pairs, echoes); returns echo info."""
    keys = sorted(chans, key=lambda k: -len(chans[k]))
    kept, echo = [], None
    for k in keys:
        mine = {(round(n["start"] * 4), n["pitch"]) for n in chans[k]}
        dup = False
        for j in kept:
            other = {(round(n["start"] * 4), n["pitch"]) for n in chans[j]}
            for shift in range(0, 9):          # up to two beats late: an echo
                moved = {(s - shift, p) for s, p in mine}
                if len(moved & other) >= 0.8 * max(1, len(mine)):
                    dup = True
                    if shift > 0 and echo is None:
                        vm = sum(n["vel"] for n in chans[k]) / len(chans[k])
                        vo = sum(n["vel"] for n in chans[j]) / len(chans[j])
                        echo = dict(of=j, delay=shift / 4, gain=round(vm / max(1, vo), 2))
                    break
            if dup:
                break
        if not dup:
            kept.append(k)
    return {k: chans[k] for k in kept}, echo


def stats(ns, bars, active_bars):
    starts = sorted({round(n["start"], 3) for n in ns})
    poly = len(ns) / max(1, len(starts))
    lens = sorted(n["len"] for n in ns)
    pitches = sorted(n["pitch"] for n in ns)
    vels = [n["vel"] for n in ns]
    mean_v = sum(vels) / len(vels)
    var = sum((v - mean_v) ** 2 for v in vels) / len(vels)
    # top line intervals
    top = {}
    for n in ns:
        k = round(n["start"], 3)
        top[k] = max(top.get(k, 0), n["pitch"])
    line = [top[k] for k in sorted(top)]
    ints = collections.Counter(max(-12, min(12, b - a)) for a, b in zip(line, line[1:]))
    tot = max(1, sum(ints.values()))
    return dict(
        notes=len(ns), poly=round(poly, 2),
        lenMedian=round(lens[len(lens) // 2], 3),
        lo=pitches[len(pitches) // 10], hi=pitches[(len(pitches) * 9) // 10], mid=pitches[len(pitches) // 2],
        vel=round(mean_v / 127, 3), velSpread=round(math.sqrt(var) / 127, 3),
        perBar=round(len(starts) / max(1, active_bars), 2),
        variety=len(set(p % 12 for p in pitches)),
        repeatRatio=round(ints.get(0, 0) / tot, 3),
        stepRatio=round(sum(ints.get(i, 0) for i in (-2, -1, 1, 2)) / tot, 3),
        intervals={str(i): round(c / tot, 3) for i, c in sorted(ints.items())},
        line=line,
    )


def onset_grid(ns, bars, main_bpb):
    """Share of bars in the main metre that have an onset at each 1/STEPS beat. A part that only plays
    in bars of another metre falls back to all its bars, positions folded into one main-metre bar."""
    slots = int(round(main_bpb * STEPS))
    for strict in (True, False):
        per = collections.defaultdict(set)
        used = set()
        for n in ns:
            bi = bar_of(bars, n["start"])
            if strict and abs(bars[bi][3] - main_bpb) > 1e-6:
                continue
            used.add(bi)
            s = int(round((n["start"] - bars[bi][0]) * STEPS)) % slots
            per[s].add(bi)
        if used:
            nb = len(used)
            return [round(len(per[s]) / nb, 3) for s in range(slots)]
    return [0] * slots


def classify(chans, st, n_bars):
    roles = {}
    left = dict(st)
    for k in list(left):
        if k[1] == 9:
            roles.setdefault("drums", []).append(k); left.pop(k)
        elif chans[k][0]["prog"] in PITCHED_PERC:
            roles.setdefault("timpani", []).append(k); left.pop(k)
    for k in list(left):
        if chans[k][0]["prog"] in COLOUR and st[k]["perBar"] < 2.5:
            roles.setdefault("colour", []).append(k); left.pop(k)
    if not left:
        return roles
    # bass: lowest register line
    low = min(left, key=lambda k: st[k]["mid"])
    if st[low]["mid"] < 52:
        roles["bass"] = [low]; left.pop(low)
    # melody: a singing line in the middle / upper register with variety
    def melodic(k):
        s = st[k]
        return (s["variety"] * 2 + s["stepRatio"] * 12 - s["repeatRatio"] * 10 - (s["poly"] - 1) * 6
                + min(s["mid"], 80) / 8 - abs(s["perBar"] - 3) * 0.8 + math.log(1 + s["notes"]))
    if left:
        mel = max(left, key=melodic)
        roles["melody"] = [mel]; left.pop(mel)
    # accompaniment: busy, repeating figures; pad: long notes / chords
    for k in sorted(left, key=lambda k: -st[k]["perBar"]):
        s = st[k]
        if s["lenMedian"] >= 1.5 or (s["poly"] >= 2.2 and s["perBar"] <= 3):
            roles.setdefault("pad", []).append(k)
        elif s["perBar"] >= 3.5 and "accomp" not in roles:
            roles["accomp"] = [k]
        elif "counter" not in roles and s["variety"] >= 5 and s["mid"] >= 55:
            roles["counter"] = [k]
        elif "accomp" not in roles:
            roles["accomp"] = [k]
        elif "bass" not in roles and s["mid"] < 55:
            roles["bass"] = [k]
        else:
            roles.setdefault("pad", []).append(k)
    return roles


def analyse(path):
    tempos, sigs, notes = load(path)
    end = max(n["start"] + n["len"] for n in notes)
    bars = bar_map(sigs, end)
    n_bars = len(bars)
    main = collections.Counter((b[1], b[2] if b[1] * 4 / b[2] == b[3] else b[2]) for b in bars).most_common(1)[0][0]
    main_bpb = next(b[3] for b in bars if (b[1], b[2]) == main or b[1] == main[0])
    # tempo: weighted by beats
    tl = sorted(tempos) or [(0, 120)]
    tw = collections.Counter()
    for i, (b, bpm) in enumerate(tl):
        nxt = tl[i + 1][0] if i + 1 < len(tl) else end
        tw[round(bpm)] += max(0, nxt - b)
    bpm = tw.most_common(1)[0][0]
    slow = [round(b) for b, t in tl if t < bpm * 0.97]

    pitched = [n for n in notes if n["ch"] != 9]
    name = os.path.splitext(os.path.basename(path))[0]
    tonic, scale_idx, scale = find_key([n for n in pitched if n["prog"] not in PITCHED_PERC])
    if name in KEYS:
        tonic, scale_idx = KEYS[name]
        scale = next(sc for i, _, sc in SCALES if i == scale_idx)

    chans = collections.defaultdict(list)
    for n in notes:
        chans[(n["track"], n["ch"])].append(n)
    chans = {k: v for k, v in chans.items() if len(v) >= 4}
    by_track = collections.defaultdict(list)
    for k in chans:
        by_track[k[0]].append(k)
    roles, echo = {}, None
    for r, tracks in ROLES[name].items():
        ks = [k for t in tracks for k in by_track.get(t, [])]
        if ks:
            roles[r] = ks
    if len(roles.get("melody", [])) > 1:            # a second melody track that copies it late is an echo
        sub, echo = dedupe({k: chans[k] for k in roles["melody"]})
        roles["melody"] = list(sub)
    st = {}
    for k, ns in chans.items():
        ab = len({bar_of(bars, n["start"]) for n in ns})
        st[k] = stats(ns, bars, ab)

    # ---- form: bar fingerprints, the loop, phrases and their labels
    fp = [collections.Counter() for _ in bars]
    lines = [k for r in ("melody", "counter", "bass") for k in roles.get(r, [])]
    for n in (n for k in lines for n in chans[k]):
        bi = bar_of(bars, n["start"])
        fp[bi][(round((n["start"] - bars[bi][0]) * 4), n["pitch"])] += 1

    def sim(a, b):
        if not fp[a] and not fp[b]:
            return 1.0
        inter = sum((fp[a] & fp[b]).values())
        uni = sum((fp[a] | fp[b]).values())
        return inter / max(1, uni)

    best = (0, 0, n_bars)        # matches, start, length: the longest stretch that comes back (nearly) whole
    for lag in range(8, n_bars // 2 + 1):
        m = [1 if (sim(i, i + lag) > 0.4 or (not fp[i] and not fp[i + lag])) else 0 for i in range(n_bars - lag)]
        if len(m) < lag:
            continue
        acc = sum(m[:lag])
        for st0 in range(0, len(m) - lag + 1):
            if st0:
                acc += m[st0 + lag - 1] - m[st0 - 1]
            if acc >= 0.8 * lag and lag >= best[2] * (1 if best[0] else 0):
                best = (acc, st0, lag)
                break
    periodic = False
    if best[0] >= 6:
        s0, L = best[1], best[2]
        rest = [1 if sim(i, i + L) > 0.4 else 0 for i in range(s0, n_bars - L)]
        periodic = len(rest) > 0 and sum(rest) >= 0.7 * len(rest)
    if periodic:
        body_start, body_len = best[1], best[2]
    else:
        body_start, body_len = 0, n_bars
    # intro: leading bars before the loop (silence trimmed)
    first_note_bar = bar_of(bars, min(n["start"] for n in notes))
    intro = list(range(first_note_bar, body_start))
    body = list(range(body_start, min(n_bars, body_start + body_len)))
    ending = list(range(body_start + body_len * max(1, (n_bars - body_start) // max(1, body_len)), n_bars))

    phrase_bars = 4 if main_bpb >= 4 else 8 if main_bpb < 3.5 else 4
    if bpm >= 180 and main_bpb <= 3:
        phrase_bars = 8

    def phrases(bar_list):
        """Chunks of phrase_bars bars; a run of bars in another metre is a phrase of its own."""
        out, cur = [], []
        def flush():
            nonlocal cur
            if cur:
                if out and len(cur) < max(2, phrase_bars // 2) and abs(bars[cur[0]][3] - main_bpb) < 1e-6:
                    out[-1] += cur
                else:
                    out.append(cur)
            cur = []
        for b in bar_list:
            odd = abs(bars[b][3] - main_bpb) > 1e-6
            if cur and odd != (abs(bars[cur[-1]][3] - main_bpb) > 1e-6):
                flush()
            cur.append(b)
            if len(cur) >= (8 if odd else phrase_bars):
                flush()
        flush()
        return out

    def phrase_sim(p, q):
        n = min(len(p), len(q))
        return sum(sim(p[i], q[i]) for i in range(n)) / max(len(p), len(q))

    role_keys = {r: ks for r, ks in roles.items()}
    def active(ph):
        out, inten = [], 0.0
        for r, ks in role_keys.items():
            cnt, vel = 0, 0
            for k in ks:
                for n in chans[k]:
                    if ph[0] <= bar_of(bars, n["start"]) <= ph[-1]:
                        cnt += 1; vel += n["vel"]
            sparse = r in ("colour", "drums", "timpani", "pad") or st[ks[0]]["perBar"] < 2
            if cnt >= (1 if sparse else max(1, len(ph) // 2)):
                out.append(r)
                inten += vel / 127
        return sorted(out), inten

    labels, reps = [], []
    sections = []
    for kind, bl in (("intro", intro), ("body", body), ("ending", ending)):
        for ph in phrases(bl):
            if kind == "body":
                lab = None
                for i, rp in enumerate(reps):
                    if phrase_sim(ph, rp) > 0.35:
                        lab = chr(65 + i); break
                if lab is None:
                    reps.append(ph); lab = chr(64 + len(reps))
            else:
                lab = "Intro" if kind == "intro" else "Ending"
            act, inten = active(ph)
            # chords: per bar (two per bar when the harmony moves inside long bars)
            degs = []
            for b in ph:
                halves = 2 if bars[b][3] >= 4 else 1
                for h in range(halves):
                    a0 = bars[b][0] + h * bars[b][3] / halves
                    a1 = a0 + bars[b][3] / halves
                    w = [0.0] * 12
                    for n in pitched:
                        if n["prog"] in PITCHED_PERC:
                            continue
                        o = min(a1, n["start"] + n["len"]) - max(a0, n["start"])
                        if o > 0:
                            w[n["pitch"] % 12] += o * (1.5 if n["pitch"] < 55 else 1.0)
                    degs.append(chord_degree(w, tonic, scale) if sum(w) > 0 else (degs[-1] if degs else 0))
            sections.append(dict(label=lab, bars=[[bars[b][1], bars[b][2]] if abs(bars[b][3] - main_bpb) > 1e-6 else 0 for b in ph],
                                 roles=act, intensity=round(inten / max(1, len(ph)), 2), chords=degs))
    # the bars after the last full pass are mostly the loop starting again: keep one short ending
    endings = [x for x in sections if x["label"] == "Ending"]
    if endings:
        last = endings[-1]
        last["bars"] = last["bars"][-4:]
        sections = [x for x in sections if x["label"] != "Ending"] + [last]
    # intensity normalised 0..1
    mx = max((s["intensity"] for s in sections), default=1) or 1
    for s in sections:
        s["intensity"] = round(s["intensity"] / mx, 2)

    # ---- chord statistics (Markov) over the whole piece
    trans = [[0] * 7 for _ in range(7)]
    start = [0] * 7
    changes, total = 0, 0
    for s in sections:
        c = s.pop("chords")
        if c:
            start[c[0]] += 1
        for a, b in zip(c, c[1:]):
            trans[a][b] += 1
            total += 1
            changes += a != b
        s["startDeg"], s["endDeg"] = (c[0], c[-1]) if c else (0, 0)
    chords_per_bar = 2 if main_bpb >= 4 else 1
    harm = dict(trans=trans, start=start, changeRate=round(changes / max(1, total), 2), perBar=chords_per_bar)

    # ---- per role
    rp = {}
    for r, ks in roles.items():
        k = max(ks, key=lambda k: len(chans[k]))
        ns = [n for kk in ks for n in chans[kk]]
        s = st[k]
        prog = collections.Counter(n["prog"] for n in chans[k]).most_common(1)[0][0]
        d = dict(program=prog if r != "drums" else -1, lo=s["lo"], hi=s["hi"], mid=s["mid"],
                 vel=s["vel"], velSpread=s["velSpread"], poly=s["poly"], lenMedian=s["lenMedian"],
                 perBar=s["perBar"], grid=onset_grid(chans[k], bars, main_bpb))
        legato = []
        srt = sorted(chans[k], key=lambda n: n["start"])
        for a, b in zip(srt, srt[1:]):
            ioi = b["start"] - a["start"]
            if ioi > 0.05:
                legato.append(min(1.5, a["len"] / ioi))
        d["legato"] = round(sorted(legato)[len(legato) // 2], 2) if legato else 0.9
        if r in ("melody", "counter", "accomp", "bass"):
            d["intervals"] = s["intervals"]
            d["stepRatio"], d["repeatRatio"] = s["stepRatio"], s["repeatRatio"]
        if r == "drums":
            keys = collections.Counter(n["pitch"] for n in ns)
            d["kit"] = {}
            for key, cnt in keys.most_common(6):
                kn = [n for n in ns if n["pitch"] == key]
                d["kit"][str(key)] = dict(grid=onset_grid(kn, bars, main_bpb),
                                          vel=round(sum(n["vel"] for n in kn) / len(kn) / 127, 2))
        if r == "accomp":
            line = s["line"]
            ups = sum(1 for a, b in zip(line, line[1:]) if b > a)
            downs = sum(1 for a, b in zip(line, line[1:]) if b < a)
            d["arpUp"] = round(ups / max(1, ups + downs), 2)
            d["span"] = max(7, min(24, s["hi"] - s["lo"]))
        if echo and k == echo["of"]:
            d["echo"] = dict(delay=echo["delay"], gain=echo["gain"])
        rp[r] = d
    return dict(name=name, bpm=bpm, slowAt=len(slow) > 0, sig=list(main), key=tonic, scale=scale_idx,
                phraseBars=phrase_bars, sections=sections, harmony=harm, roles=rp)


if __name__ == "__main__":
    folder, out = sys.argv[1], sys.argv[2]
    order = ["Title", "Map", "Explore", "Tutorial", "Character", "Team", "Barracks", "Shop",
             "Nostalgia", "Battle 1", "Battle 2", "Climax", "Fanfare"]
    styles = [analyse(os.path.join(folder, n + ".mid")) for n in order if os.path.exists(os.path.join(folder, n + ".mid"))]
    with open(out, "w") as f:
        json.dump(styles, f, separators=(",", ":"))
    for s in styles:
        print(f"{s['name']:10} {s['bpm']:4} bpm {s['sig'][0]}/{s['sig'][1]} key {s['key']} scale {s['scale']} "
              f"form {' '.join(x['label'] + str(len(x['bars'])) for x in s['sections'])}")
        for r, d in s["roles"].items():
            print(f"    {r:8} prog {d['program']:3} reg {d['lo']}-{d['hi']} vel {d['vel']} perBar {d['perBar']} poly {d['poly']} len {d['lenMedian']}"
                  + (f" echo {d['echo']}" if 'echo' in d else ""))
