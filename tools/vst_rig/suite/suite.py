#!/usr/bin/env python3
"""suite.py: minimal-patch A/B test suite (plugin A vs host engine B).
usage: suite.py [--area X[,Y]] [--match substr] [--jobs 8] [--js render.js] [--tag T]  -> suite/res_T.json + summary lines
Each case: one variable from a neutral base (host/synth.make). Metrics per kind; err = max(|metric diff| / tolerance); pass if err <= 1.
"""
import os, sys, json, argparse, hashlib, time
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(os.path.dirname(HERE), "host")); sys.path.insert(0, os.path.dirname(HERE))
import numpy as np
from multiprocessing import Pool
import ab as abm
from synth import make
SR = 44100
F = lambda n: 440 * 2 ** ((n - 69) / 12)

# ---------------------------------------------------------------- cases
SAW = {6: 1, 8: 0, 13: 100, 15: 11}       # saw, PW 0, cutoff 100, TVF KF 1
SQR = {6: 0, 8: 0, 13: 100, 15: 11}


def C(area, name, kind, p1=None, p2=None, common=None, patch=None, note=60, secs=1.6, hold=None, vel=100, extra=None):
    return dict(area=area, name=name, kind=kind, p1=p1 or {}, p2=p2 or {}, common=common or {}, patch=patch or {}, note=note,
                secs=secs, hold=hold if hold is not None else secs - 0.4, vel=vel, extra=extra or {})


def cases():
    L = []
    # osc: waveform x key, PW sweep
    for w, base in (("saw", SAW), ("sqr", SQR)):
        for n in (24, 36, 48, 60, 72, 84, 96):
            L.append(C("osc", f"{w} n{n}", "static", p1=dict(base), note=n))
        for pw in range(0, 101, 10):
            L.append(C("osc", f"{w} pw{pw} n48", "static", p1={**base, 8: pw}, note=48))
    # coarse / fine / pitch KF
    for co in (12, 24, 48, 60):
        L.append(C("osc", f"saw coarse{co} n60", "static", p1={**SAW, 0: co}))
    for fi in (0, 25, 75, 100):
        L.append(C("osc", f"saw fine{fi} n60", "static", p1={**SAW, 1: fi}))
    for kf, n in ((0, 72), (3, 72), (7, 72), (10, 72), (16, 72), (3, 36)):
        L.append(C("osc", f"saw pkf{kf} n{n}", "static", p1={**SAW, 2: kf}, note=n))
    # tvf static
    for res in (0, 10, 20, 30):
        for cut in range(0, 101, 10):
            for n in (36, 60, 84):
                L.append(C("tvf", f"saw c{cut} r{res} n{n}", "static", p1={**SAW, 13: cut, 14: res}, note=n))
        for cut in (30, 40, 50, 60):
            for kf in (0, 3, 7, 14):
                L.append(C("tvf", f"saw c{cut} r{res} kf{kf} n72", "static", p1={**SAW, 13: cut, 14: res, 15: kf}, note=72))
    for cut in (40, 60):
        for res in (0, 20):
            L.append(C("tvf", f"sqr c{cut} r{res} n48", "static", p1={**SQR, 13: cut, 14: res}, note=48))
    # tvf bias
    for bp, bl in ((27 + 0, 0), (27 + 0, 14), (64 + 27, 0), (64 + 27, 14)):
        for n in (36, 84):
            L.append(C("tvf", f"saw c50 bias{bp}/{bl} n{n}", "static", p1={**SAW, 13: 50, 16: bp, 17: bl}, note=n))
    # tvf envelope: depth, times, levels, velo, kf
    EB = {**SAW, 13: 40, 18: 60, 22: 30, 23: 40, 24: 40, 25: 40, 26: 40, 27: 100, 28: 50, 29: 70, 30: 30, 31: 0}
    for d in (0, 25, 50, 100):
        L.append(C("tvfenv", f"depth{d}", "tvfenv", p1={**EB, 18: d}, secs=3.0, hold=2.0))
    for k in (22, 23, 24, 25):
        for t in (0, 20, 50, 80):
            L.append(C("tvfenv", f"T{k - 21}={t}", "tvfenv", p1={**EB, k: t}, secs=3.0, hold=2.0))
    L.append(C("tvfenv", "T5=60", "tvfenv", p1={**EB, 26: 60}, secs=3.0, hold=1.5))
    for k in (27, 28, 29, 30):
        for v in (0, 100):
            L.append(C("tvfenv", f"L{k - 26}={v}", "tvfenv", p1={**EB, k: v}, secs=3.0, hold=2.0))
    for ev, vel in ((50, 40), (100, 40), (100, 127)):
        L.append(C("tvfenv", f"evelo{ev} v{vel}", "tvfenv", p1={**EB, 19: ev}, secs=3.0, hold=2.0, vel=vel))
    for dk in (0, 4):
        L.append(C("tvfenv", f"depthkf{dk} n84", "tvfenv", p1={**EB, 20: dk}, note=84, secs=3.0, hold=2.0))
    for tk in (2, 4):
        L.append(C("tvfenv", f"timekf{tk} n84", "tvfenv", p1={**EB, 21: tk}, note=84, secs=3.0, hold=2.0))
    # tva envelope & level
    AB = {**SAW, 39: 30, 40: 40, 41: 40, 42: 40, 43: 40, 44: 100, 45: 50, 46: 70, 47: 30, 48: 0}
    for k in (39, 40, 41, 42):
        for t in (0, 20, 50, 70):
            L.append(C("tva", f"T{k - 38}={t}", "env", p1={**AB, k: t}, secs=3.0, hold=2.2))
    for t in (20, 50, 70):
        L.append(C("tva", f"T5={t}", "env", p1={**AB, 43: t}, secs=4.0, hold=1.5))
    for k in (44, 45, 46, 47):
        for v in (0, 100):
            L.append(C("tva", f"L{k - 43}={v}", "env", p1={**AB, k: v}, secs=3.0, hold=2.2))
    for t in (60, 80):   # level 0 reached early, then an empty segment into sustain 0
        L.append(C("tva", f"zero-hold T4={t}", "env", p1={**AB, 40: 50, 44: 40, 45: 0, 46: 0, 47: 0, 42: t}, secs=4.0, hold=3.5))
    L.append(C("tva", "zero-hold T5=45", "env", p1={**AB, 40: 50, 44: 40, 45: 0, 46: 0, 47: 0, 42: 100, 43: 45}, secs=3.0, hold=2.0))
    for lv in (0, 20, 40, 60, 80, 100):
        L.append(C("tva", f"level{lv}", "static", p1={**SAW, 35: lv}))
    for sens, vel in ((50, 40), (75, 40), (100, 40), (100, 127), (0, 100), (25, 64)):
        L.append(C("tva", f"velo{sens} v{vel}", "static", p1={**SAW, 36: sens}, vel=vel))
    for bp, bl in ((27, 0), (27, 6), (64 + 27, 0), (64 + 27, 6)):
        for n in (36, 84):
            L.append(C("tva", f"bias{bp}/{bl} n{n}", "static", p1={**SAW, 37: bp, 38: bl}, note=n))
    for vk in (2, 4):
        L.append(C("tva", f"veltime{vk} v40", "env", p1={**AB, 49: vk}, vel=40, secs=3.0, hold=2.2))
    for tk in (2, 4):
        L.append(C("tva", f"keytime{tk} n84", "env", p1={**AB, 50: tk}, note=84, secs=3.0, hold=2.2))
    # pcm: structure 3 (P+S), partial 1 only
    PCMC = {10: 2, 46: 1}
    for w in range(0, 100, 1):
        L.append(C("pcm", f"wave{w + 1} n60", "pcm", p1={7: w}, common=PCMC, secs=2.0, hold=1.6))
    for w in (0, 10, 32, 50, 75, 99):
        for n in (36, 84):
            L.append(C("pcm", f"wave{w + 1} n{n}", "pcm", p1={7: w}, common=PCMC, note=n, secs=2.0, hold=1.6))
    # lfo: shapes x rates (key sync: the free-running phase differs, the plugin has run 6 s of silence first)
    LS = lambda rt: 8.0 if rt < 40 else 4.0   # shapes x rates to pitch/TVF/TVA, delay, PW
    for sh in range(4):
        for rt in (20, 50, 80):
            L.append(C("lfo", f"pitch sh{sh} r{rt}", "mod", p1={**SAW, 3: 1}, common={22: 60, 25: sh, 26: rt, 28: 1}, secs=LS(rt), hold=LS(rt) - 0.4,
                       extra=dict(what="pitch")))
            L.append(C("lfo", f"tva sh{sh} r{rt}", "mod", p1={**SAW, 51: 0, 52: 60}, common={25: sh, 26: rt, 28: 1}, secs=LS(rt), hold=LS(rt) - 0.4,
                       extra=dict(what="amp")))
            L.append(C("lfo", f"tvf sh{sh} r{rt}", "mod", p1={**SAW, 13: 50, 32: 0, 33: 60}, common={25: sh, 26: rt, 28: 1}, secs=LS(rt),
                       hold=LS(rt) - 0.4, extra=dict(what="bright")))
    for d in (25, 100):
        L.append(C("lfo", f"pitch depth{d}", "mod", p1={**SAW, 3: 1}, common={22: d, 26: 50, 28: 1}, secs=4.0, hold=3.6, extra=dict(what="pitch")))
        L.append(C("lfo", f"tva depth{d}", "mod", p1={**SAW, 52: d}, common={26: 50, 28: 1}, secs=4.0, hold=3.6, extra=dict(what="amp")))
    for d in (25, 50, 75, 100):
        L.append(C("lfo", f"tvf depth{d}", "mod", p1={**SAW, 13: 50, 33: d}, common={26: 50, 28: 1}, secs=4.0, hold=3.6, extra=dict(what="bright")))
    for w, base in (("saw", SAW), ("sqr", SQR)):
        for pw in (0, 40, 80):
            L.append(C("lfo", f"pw {w} base{pw} d100", "mod", p1={**base, 8: pw, 10: 0, 11: 100}, common={26: 20, 28: 1}, note=36, secs=8.0,
                       hold=7.6, extra=dict(what="h1")))
    for dl in (30, 60):
        L.append(C("lfo", f"tva delay{dl}", "mod", p1={**SAW, 52: 60}, common={26: 60, 27: dl, 28: 1}, secs=5.0, hold=4.6,
                   extra=dict(what="amp", onset=1)))
    # pitch envelope
    PE = {13: 30, 14: 40, 15: 40, 16: 40, 17: 0, 18: 100, 19: 30, 20: 50, 21: 50}
    for t in (0, 25, 50):   # panel range 0..50 (the D-50 skips a byte past it, the VST clamps)
        for k in (13, 14, 15):
            L.append(C("penv", f"T{k - 12}={t}", "pitchenv", p1={**SAW, 4: 1}, common={**PE, k: t}, secs=3.0, hold=2.0))
    for k in (17, 18, 19, 21):
        for v in (0, 100):
            L.append(C("penv", f"L{k - 17}={v}", "pitchenv", p1={**SAW, 4: 1}, common={**PE, k: v}, secs=3.0, hold=1.8))
    L.append(C("penv", "negative", "pitchenv", p1={**SAW, 4: 2}, common=PE, secs=3.0, hold=2.0))
    # structures
    for st in range(2):
        for pair in ("saw/saw", "saw/sqr", "sqr/saw"):
            a, b = pair.split("/")
            q1 = dict(SAW if a == "saw" else SQR); q2 = dict(SAW if b == "saw" else SQR); q2[0] = 48   # partial 2 an octave up
            for mute in (3, 2):
                L.append(C("struct", f"S{st + 1} {pair} mute{mute}", "static", p1=q1, p2=q2, common={10: st, 46: mute}))
    for bal in (0, 25, 75, 100):
        L.append(C("struct", f"S1 balance{bal}", "static", p1=SAW, p2={**SQR, 0: 43}, common={10: 0, 46: 3, 47: bal}))
    for st in range(2, 7):
        for mute in (3, 2):
            L.append(C("struct", f"S{st + 1} pcm mute{mute}", "pcm", p1={**SAW, 7: 9}, p2={**SAW, 0: 48, 7: 20}, common={10: st, 46: mute}))
    # patch: output modes, tone balance, dual
    for om in range(4):
        L.append(C("patch", f"outmode{om + 1}", "static", p1=SAW, patch={29: om}))
        L.append(C("patch", f"outmode{om + 1} dual", "static", p1=SAW, patch={18: 1, 29: om, 33: 30, 25: 58}, extra=dict(sep=1)))   # the output modes proper (the FM-1 default mixes them)   # lower +8 c: the tones beat, no random phase
    for tb in (0, 50, 100):
        L.append(C("patch", f"tonebal{tb} dual", "static", p1=SAW, patch={18: 1, 33: tb, 25: 58}))
    # eq
    for lf in (0, 7, 15):
        for g in (0, 6, 18, 24):
            L.append(C("eq", f"low f{lf} g{g - 12}", "bands", p1=SAW, common={37: lf, 38: g}, note=36))
    for hf in (0, 10, 21):
        for q in (0, 4, 8):
            for g in (0, 24):
                L.append(C("eq", f"high f{hf} q{q} g{g - 12}", "bands", p1=SAW, common={39: hf, 40: q, 41: g}, note=36))
    # chorus
    for ct in range(8):
        for rt, dp in ((30, 50), (70, 100)):
            L.append(C("chorus", f"type{ct + 1} r{rt} d{dp}", "chorus", p1=SAW, common={42: ct, 43: rt, 44: dp, 45: 50}, secs=4.0, hold=3.6))
    # reverb: short saw note, full wet balance
    for rt in range(32):
        L.append(C("reverb", f"type{rt + 1}", "reverb", p1={**SAW, 44: 100, 13: 70}, patch={30: rt, 31: 100}, secs=6.0, hold=0.15))
    for bal in (25, 50, 75):
        L.append(C("reverb", f"type1 bal{bal}", "reverb", p1={**SAW, 13: 70}, patch={30: 0, 31: bal}, secs=6.0, hold=0.15))
    return L


def patch_of(c):
    return make(p1=c["p1"], p2=c["p2"], common=c["common"], patch={int(k): v for k, v in c["patch"].items()})


# ---------------------------------------------------------------- metrics
def db(x):
    return 20 * np.log10(np.maximum(np.abs(x), 1e-12))


def rms_db(x):
    return db(np.sqrt(((x - x.mean()) ** 2).mean()))   # AC only: the plugin passes the narrow pulse's DC


HMAX = 14000.0   # the device runs at 32 kHz: its resampler passband ends near 14 kHz, nothing above can match


def harm_db(m, f0, t0, t1, n=32):
    """harmonic power within +/-3 % of k*f0, dB rel. to segment total power"""
    seg = m[int(t0 * SR):int(t1 * SR)]
    P = np.abs(np.fft.rfft(seg * np.hanning(len(seg)))) ** 2
    fr = np.fft.rfftfreq(len(seg), 1 / SR)
    tot = P[fr > 20].sum()
    out = []
    for k in range(1, n + 1):
        hw = min(0.03 * k * f0, 0.45 * f0)   # s32: never past half way to the neighbours (+-3 % reached h(k+-1) from k = 17)
        b = (fr > k * f0 - hw) & (fr < k * f0 + hw)
        out.append(10 * np.log10(P[b].sum() / tot + 1e-14) if b.any() and k * f0 < HMAX else np.nan)
    return np.array(out)


def peak_freq(m, f, t0, t1, lo=0.95, hi=1.05):
    seg = m[int(t0 * SR):int(t1 * SR)]
    n = 1 << int(np.ceil(np.log2(len(seg) * 4)))
    P = np.abs(np.fft.rfft(seg * np.hanning(len(seg)), n))
    ff = np.fft.rfftfreq(n, 1 / SR)
    b = np.where((ff > f * lo) & (ff < f * hi))[0]
    k = b[np.argmax(P[b])]
    a, bb, c = np.log(P[k - 1:k + 2] + 1e-20)
    d = 0.5 * (a - c) / (a - 2 * bb + c)
    return (k + d) * SR / n


def band_db(m, t0, t1, edges):
    seg = m[int(t0 * SR):int(t1 * SR)]
    P = np.abs(np.fft.rfft(seg * np.hanning(len(seg)))) ** 2
    fr = np.fft.rfftfreq(len(seg), 1 / SR)
    tot = P[fr > 20].sum()
    return np.array([10 * np.log10(P[(fr >= lo) & (fr < hi)].sum() / tot + 1e-14) for lo, hi in zip(edges[:-1], edges[1:])])


THIRD = 25 * 2 ** (np.arange(0, 29) / 3)  # 25 Hz .. 16.1 kHz (B at 32 kHz has nothing above)


def env_db(m, hop=0.005, win=0.01):
    h = int(hop * SR); w = int(win * SR)
    e = np.array([np.sqrt((m[i:i + w] ** 2).mean() + 1e-20) for i in range(0, len(m) - w, h)])
    return db(e)


def cross_times(e, hop=0.005, pk=None, ip=None, sus=None, ref_e=None):
    """attack: times to -20/-6/-1 dB of peak; then after the peak, first times to fall 3/10/20 dB below peak. pk/ip: the
    reference's peak and its place (B is read against A's); a threshold within 2 dB of the reference's sustain (sus) is
    ill-conditioned (a 0.1 dB level difference moves its time by seconds) and left out"""
    pk = e.max() if pk is None else pk; ip = int(np.argmax(e)) if ip is None else ip; out = []
    lm = [e[i] for i in range(1, ip) if e[i] >= e[i - 1] and e[i] > e[i + 1]] if ref_e is None else \
         [ref_e[i] for i in range(1, ip) if ref_e[i] >= ref_e[i - 1] and ref_e[i] > ref_e[i + 1]]
    for th in (-20, -6, -1):
        if any(abs(m - (pk + th)) < 1.5 for m in lm):   # an earlier peak or plateau sits on the threshold: ill-conditioned
            out.append(np.nan); continue
        i = np.argmax(e >= pk + th); out.append(i * hop)
    for th in (-3, -10, -20):
        if sus is not None and abs(sus - (pk + th)) < 2.0:
            out.append(np.nan); continue
        j = np.where(e[ip:] < pk + th)[0]; out.append((ip + j[0]) * hop if len(j) else np.nan)
    return np.array(out)


def hfit(m, f0, t0, t1, n=16, hop=0.1):
    """harmonics h1..n per frame (dB rel. frame total)"""
    return np.array([harm_db(m, f0, t, t + hop, n) for t in np.arange(t0, t1 - hop + 1e-9, hop)])


def centroid_track(m, f0, t0, t1, hop=0.05):
    m = m + 1e-9 * np.sin(np.arange(len(m)))   # silence must not divide by zero
    """brightness: power-weighted mean harmonic number (h1..32) per frame"""
    out = []
    for t in np.arange(t0, t1 - 0.1 + 1e-9, hop):
        h = 10 ** (harm_db(m, f0, t, t + 0.1, 32) / 10); h = np.nan_to_num(h); k = np.arange(1, 33)
        out.append((h * k).sum() / max(h.sum(), 1e-20))
    return np.array(out)


def pitch_track(m, f, t0, t1, hop=0.02, win=0.08, lo=0.95, hi=1.05):
    m = m + 1e-9 * np.sin(np.arange(len(m)))
    return np.array([1200 * np.log2(peak_freq(m, f, t, t + win, lo, hi) / f) for t in np.arange(t0, t1 - win, hop)])


def mod_stats(tr, hop):
    """rate (Hz) from FFT of a track, and p2p depth (5..95 percentile)"""
    x = tr - tr.mean(); n = 1 << 16
    S = np.abs(np.fft.rfft(x * np.hanning(len(x)), n)); fq = np.fft.rfftfreq(n, hop)
    b = (fq > 0.2) & (fq < 25)
    return fq[b][np.argmax(S[b])], np.percentile(tr, 95) - np.percentile(tr, 5)


def hcmp(hA, hB, floor=-50):
    """per-harmonic error/tolerance (1 dB h1-16, 2 dB above); harmonics where both are below floor are skipped"""
    e = []
    for k, (a, b) in enumerate(zip(hA, hB)):
        if np.isnan(a) or np.isnan(b) or (a < floor and b < floor):
            continue
        a = max(a, floor); b = max(b, floor)
        e.append(abs(b - a) / (1.0 if k < 16 else 2.0))
    return np.array(e) if e else np.zeros(1)


def fund(c):
    """the partial's sounding fundamental: the synth saw sounds an octave over the square (both sides)"""
    p = c["p1"]; f = F(c["note"] + p.get(0, 36) - 36)
    pcm1 = c["common"].get(10, 0) in (2, 3, 5, 6)
    return f * (2 if p.get(6) == 1 and not pcm1 else 1)


def bright_track(m, f0, t0, t1, hop=0.05):
    """brightness: power of h2..h32 over h1, dB, per 100 ms frame"""
    m = m + 1e-9 * np.sin(np.arange(len(m)))
    out = []
    for t in np.arange(t0, t1 - 0.1 + 1e-9, hop):
        h = np.nan_to_num(10 ** (harm_db(m, f0, t, t + 0.1, 32) / 10))
        out.append(min(max(10 * np.log10(h[1:].sum() / max(h[0], 1e-20) + 1e-12), -35.0), 20.0))
    return np.array(out)


def measure(c, A, B, goff):
    """returns dict: err (max normalised), worst (label), details"""
    mA, mB = A.mean(1), B.mean(1)
    kind = c["kind"]; n = c["note"]; f0 = F(n) * (2 ** ((c["p1"].get(0, 36) - 36) / 12) if kind == "static" else 1)
    f0 = F(n) if not c["p1"].get(0) or c["p1"].get(5) == 1 else F(n + c["p1"][0] - 36)
    if c["p1"].get(2) is not None and c["p1"].get(5) != 1:   # pitch keyfollow: rely on peak search around nominal
        pass
    res = {}; errs = {}
    w0, w1 = 0.3, max(0.6, c["hold"])
    if kind == "pcm":   # one-shot waves end early: the window is where A is within 30 dB of its peak
        eA = env_db(mA, 0.005, 0.01); ip = int(np.argmax(eA)); j = np.where(eA[ip:] < eA[ip] - 30)[0]
        tend = (ip + j[0]) * 0.005 if len(j) else c["hold"]
        if tend < 0.6:
            w0, w1 = 0.005, max(tend, 0.05)
    lA, lB = rms_db(mA[int(w0 * SR):int(w1 * SR)]), rms_db(mB[int(w0 * SR):int(w1 * SR)])
    if lA < -100:
        return dict(err=0.0, worst="silent A", lvl=lB - lA, note="A silent")
    dl = lB - lA - goff; res["lvl"] = round(dl, 2)
    if kind in ("static", "pcm", "bands", "chorus"):
        errs["lvl"] = abs(dl) / 0.5
    t0, t1 = 0.3, max(0.6, c["hold"] - 0.05)
    if kind == "pcm" and w0 < 0.3:
        t0, t1 = w0, w1; res["oneshot"] = round(w1, 3)
    if kind == "static":
        # fundamental: search near nominal, allow pitch-kf etc. by locating strongest low peak in A
        fA = find_f0(mA, f0, t0, t1, 3000.0 if c["p1"].get(2) is not None else None); fB = peak_freq(mB, fA, t0, t1) if fA else None
        if fA:
            ce = 1200 * np.log2(fB / fA); res["cents"] = round(ce, 2); errs["cents"] = abs(ce) / 1.0
            hA, hB = harm_db(mA, fA, t0, t1), harm_db(mB, fA, t0, t1)
            hfl = max(-50.0, -90.0 - lA)   # harmonics under -90 dBFS are under the plugin's own spurs: skipped
            e = hcmp(hA, hB, hfl); res["dh"] = [round(float(x), 1) for x in np.nan_to_num(hB - hA)[:16]]
            errs["harm"] = e.max()
            ee = [(abs(max(b, hfl) - max(a, hfl)) / (1.0 if k < 16 else 2.0), k + 1, a, b) for k, (a, b) in enumerate(zip(hA, hB))
                  if not (np.isnan(a) or np.isnan(b) or (a < hfl and b < hfl))]
            if ee:
                w = max(ee); res["hk"] = f"h{w[1]} A {w[2]:.1f} B {w[3]:.1f}"
    elif kind == "pcm" or kind == "bands":
        edges = THIRD
        bA, bB = band_db(mA, t0, t1, edges), band_db(mB, t0, t1, edges)
        bfl = -40.0 if t1 - t0 < 0.2 else -50.0   # a one-shot's short window leaks: its weak bands are the window's, not the wave's
        ok = ((bA > bfl) | (bB > bfl)) & (edges[1:] > 3.0 / max(t1 - t0, 1e-3))   # a band needs three cycles in the window
        tol = np.where(edges[:-1] < 8000, 1.0, 2.0)
        if kind == "pcm" and "oneshot" not in res:   # also the attack window
            aA, aB = band_db(mA, 0.0, 0.15, edges), band_db(mB, 0.0, 0.15, edges)
            oka = (aA > -50) | (aB > -50)
            ea = np.abs(np.maximum(aB, -50) - np.maximum(aA, -50))[oka] / (tol[oka] * 2)   # attack: 2x tolerance
            errs["attack"] = ea.max() if len(ea) else 0
        e = np.abs(np.maximum(bB, bfl) - np.maximum(bA, bfl))[ok] / tol[ok]
        errs["bands"] = e.max() if len(e) else 0
        res["dband_worst_hz"] = float(edges[:-1][ok][np.argmax(e)]) if len(e) else 0
        if kind == "pcm" and c["p1"].get(2, 11) == 11:
            ce = logspec_shift(mA, mB, t0, t1)
            res["cents"] = round(ce, 1); errs["cents"] = abs(ce) / 5.0   # PCM: 5 c (spectral xcorr resolution)
    elif kind in ("env",):
        eA, eB = env_db(mA), env_db(mB)
        kk = min(len(eA), len(eB)); vv = eA[:kk] > eA.max() - 30
        off = float(np.median((eB[:kk] - eA[:kk])[vv]))   # B read on A's scale
        sus = float(np.median(eA[max(0, int(c["hold"] / 0.005) - 30):int(c["hold"] / 0.005) - 2]))
        pk, ip = eA.max(), int(np.argmax(eA))
        tA, tB = cross_times(eA, pk=pk, ip=ip, sus=sus), cross_times(eB - off, pk=pk, ip=ip, sus=sus, ref_e=eA)
        dt = tB - tA; tol = np.maximum(0.05 * np.abs(tA), 0.01)
        e = np.abs(dt) / tol; e = e[~np.isnan(e)]
        errs["times"] = e.max() if len(e) else 0
        res["tA"] = [round(float(x), 3) for x in tA]; res["tB"] = [round(float(x), 3) for x in tB]
        k = min(len(eA), len(eB)); v = (eA[:k] > eA.max() - 30)
        dd = (eB[:k] - eA[:k] - goff)[v]
        errs["envdb"] = np.percentile(np.abs(dd), 90) / 1.0 if v.any() else 0
        res["envdb90"] = round(float(np.percentile(np.abs(dd), 90)), 2) if v.any() else 0
    elif kind == "tvfenv":
        f0 = fund(c); te = min(c["secs"], c["hold"] + 0.8)
        bA, bB = bright_track(mA, f0, 0.0, te), bright_track(mB, f0, 0.0, te)
        k = min(len(bA), len(bB))
        eF = np.array([rms_db(mA[int(t * SR):int((t + 0.1) * SR)]) for t in np.arange(0.0, te - 0.1 + 1e-9, 0.05)])[:k]
        okf = eF > eF.max() - 40
        dd = np.abs(bB[:k] - bA[:k])[okf]
        errs["bright"] = np.percentile(dd, 90) / 1.5
        res["bright90"] = round(float(np.percentile(dd, 90)), 2); res["brightA"] = [round(float(x), 1) for x in bA[:k:4]]
        res["brightB"] = [round(float(x), 1) for x in bB[:k:4]]
        hA, hB = harm_db(mA, f0, 0.5, c["hold"] - 0.05, 16), harm_db(mB, f0, 0.5, c["hold"] - 0.05, 16)
        errs["harm_sus"] = hcmp(hA, hB).max()
    elif kind == "pitchenv":
        tA, tB = pitch_track(mA, fund(c), 0.02, c["hold"], lo=0.3, hi=3.5), pitch_track(mB, fund(c), 0.02, c["hold"], lo=0.3, hi=3.5)
        k = min(len(tA), len(tB)); d = np.abs(tB[:k] - tA[:k]); d = d[np.isfinite(d)]
        errs["pitch"] = np.percentile(d, 90) / 5.0      # 5 c through the transient (time-shift tolerant enough)
        res["p90"] = round(float(np.percentile(d, 90)), 1)
        res["fin"] = round(float(np.nanmedian(tB[k - 10:k] - tA[k - 10:k])), 2)
        # on a ramp still running at the hold (every penv case here) the final difference is the slope times a few ms of timing,
        # which the p90 trajectory term already judges: up to one frame (20 ms) of A's final slope is forgiven (SCORE.md s26);
        # on a settled track the slope is ~0 and the full difference counts
        slope = abs(float(np.nanmedian(tA[k - 3:k]) - np.nanmedian(tA[k - 12:k - 9]))) / 9.0
        res["fin_slope"] = round(slope, 2)
        errs["final"] = max(0.0, abs(res["fin"]) - slope) / 1.0
    elif kind == "mod":
        what = c["extra"]["what"]; hop = 0.02
        st = 1.0 if c["extra"].get("onset") else 0.3
        if what == "pitch":
            tA, tB = pitch_track(mA, fund(c), st, c["hold"], lo=0.7, hi=1.4), pitch_track(mB, fund(c), st, c["hold"], lo=0.7, hi=1.4)
        elif what == "amp":
            tA, tB = env_db(mA, hop, 0.02)[int(st / hop):int(c["hold"] / hop)], env_db(mB, hop, 0.02)[int(st / hop):int(c["hold"] / hop)]
        elif what == "h1":
            f1 = fund(c)
            def h1t(m):
                out = []
                for t in np.arange(st, c["hold"] - 0.08, hop):
                    seg = m[int(t * SR):int((t + 0.08) * SR)]; w = np.hanning(len(seg)); tt = np.arange(len(seg)) / SR
                    p = sum(abs(np.dot(seg * w, np.exp(-2j * np.pi * k * f1 * tt))) ** 2 for k in (1, 2, 3, 4))
                    out.append(10 * np.log10(p + 1e-20))
                return np.array(out)
            tA, tB = h1t(mA), h1t(mB)
        else:
            tA = bright_track(mA, fund(c), st, c["hold"], hop); tB = bright_track(mB, fund(c), st, c["hold"], hop)
        rA, pA = mod_stats(tA, hop); rB, pB = mod_stats(tB, hop)
        res.update(rateA=round(rA, 2), rateB=round(rB, 2), p2pA=round(pA, 2), p2pB=round(pB, 2))
        random_shape = c["common"].get(25) == 3
        errs["rate"] = 0 if random_shape else abs(np.log(rB / rA)) / 0.05
        tol = {"pitch": max(0.1 * pA, 2.0), "amp": max(0.1 * pA, 0.5), "bright": max(0.1 * pA, 0.3), "h1": max(0.1 * pA, 1.0)}[what]
        errs["depth"] = abs(pB - pA) / tol
        if random_shape:   # not comparable: a few random draws per window; statistics checked on 30 s renders instead (SCORE.md s25)
            errs["depth"] = 0.0; res["nc"] = "random"
    elif kind == "chorus":
        for k_, x in (("A", A), ("B", B)):
            s = x[int(0.3 * SR):int(c["hold"] * SR)]
            Lc, Rc = s.T
            res["corr" + k_] = round(float(np.corrcoef(Lc, Rc)[0, 1]), 3)
            res["sm" + k_] = round(rms_db((Lc - Rc) / 2) - rms_db((Lc + Rc) / 2), 2)
        errs["corr"] = abs(res["corrB"] - res["corrA"]) / 0.1
        errs["sm"] = abs(res["smB"] - res["smA"]) / 1.5
        bA, bB = band_db(mA, t0, c["hold"], THIRD), band_db(mB, t0, c["hold"], THIRD)
        ok = (bA > -50) | (bB > -50); tol = np.where(THIRD[:-1] < 8000, 1.5, 3.0)
        errs["bands"] = (np.abs(np.maximum(bB, -50) - np.maximum(bA, -50))[ok] / tol[ok]).max()
    elif kind == "reverb":
        # energy per 20 ms bin, L+R powers, rel. to own early (0-0.1 s) energy; then RT60 by Schroeder
        def bins(x):
            p = (x ** 2).sum(1); h = int(0.02 * SR)
            return 10 * np.log10(np.array([p[i:i + h].sum() for i in range(0, len(p) - h, h)]) + 1e-20)
        eA, eB = bins(A), bins(B)
        k = min(len(eA), len(eB)); ref = eA[:k].max()
        v = eA[:k] > ref - 50
        d = (eB[:k] - eA[:k] - goff)[v]
        errs["ir"] = np.percentile(np.abs(d), 90) / 1.5
        res["ir90"] = round(float(np.percentile(np.abs(d), 90)), 2); res["irmean"] = round(float(d.mean()), 2)
        def rt60(x):
            p = (x ** 2).sum(1)[int((c["hold"] + 0.05) * SR):]
            sch = 10 * np.log10(np.cumsum(p[::-1])[::-1] / p.sum() + 1e-20)
            i5 = np.argmax(sch < -5); i25 = np.argmax(sch < -25)
            return 3 * (i25 - i5) / SR if i25 > i5 else np.nan
        ra, rb = rt60(A), rt60(B); res["rt60A"] = round(ra, 3); res["rt60B"] = round(rb, 3)
        errs["rt60"] = abs(rb / ra - 1) / 0.05 if ra and rb and not np.isnan(ra * rb) else 0
        for k_, x in (("A", A), ("B", B)):
            s = x[int((c["hold"] + 0.2) * SR):int(min(c["secs"] - 0.5, c["hold"] + 2.5) * SR)]
            res["corr" + k_] = round(float(np.corrcoef(*s.T)[0, 1]), 3)
        errs["corr"] = abs(res["corrB"] - res["corrA"]) / 0.2
    err = max(errs.values()) if errs else 0.0
    worst = max(errs, key=errs.get) if errs else ""
    return dict(err=round(float(err), 2), worst=worst, errs={k: round(float(v), 2) for k, v in errs.items()}, **res)


def global_offset(js):
    """B-A level of a plain square at note 48 below 3 kHz: the one constant between the two outputs"""
    ref = C("ref", "sqr n48", "static", p1=dict(SQR), note=48)
    _, A0, B0 = run_case((ref, js))
    def lv(x):
        seg = x.mean(1)[int(0.3 * SR):int(1.15 * SR)]
        P = np.abs(np.fft.rfft(seg * np.hanning(len(seg)))) ** 2; fr = np.fft.rfftfreq(len(seg), 1 / SR)
        return 10 * np.log10(P[(fr > 20) & (fr < 3000)].sum())
    return lv(B0) - lv(A0)


def find_f0(m, f0, t0, t1, hi=None):
    """partials can be detuned / keyfollowed: take the strongest of the spectrum below 4*f0 and back off to the fundamental"""
    seg = m[int(t0 * SR):int(t1 * SR)]
    P = np.abs(np.fft.rfft(seg * np.hanning(len(seg))))
    fr = np.fft.rfftfreq(len(seg), 1 / SR)
    b = (fr > max(f0 * 0.2, 25)) & (fr < (hi or f0 * 5))
    if not b.any() or P[b].max() <= 0:
        return None
    # fundamental: lowest peak in range within 30 dB of the max of that range
    pm = P[b].max(); idx = np.where(b & (P > pm * 0.03))[0]
    k = idx[0]
    while k + 1 < len(P) and P[k + 1] > P[k]:
        k += 1
    return peak_freq(m, fr[k], t0, t1)


def logspec_shift(mA, mB, t0, t1):
    def ls(m):
        seg = m[int(t0 * SR):int(t1 * SR)]
        P = np.abs(np.fft.rfft(seg * np.hanning(len(seg)))) ** 2; fr = np.fft.rfftfreq(len(seg), 1 / SR)
        g = 50 * 2 ** (np.arange(0, 1200 * 8) / 1200)   # 1-cent grid 50 Hz..12.8 kHz
        return np.log(np.interp(g, fr, P) + 1e-12 * P.max())
    a, b = ls(mA), ls(mB); a -= a.mean(); b -= b.mean()
    best = max(range(-100, 101), key=lambda s: np.dot(a[100:-100], np.roll(b, -s)[100:-100]))
    return float(best)


# ---------------------------------------------------------------- run
def run_case(args):
    c, js = args
    os.environ["RJS"] = js
    if (c.get("extra") or {}).get("sep"): os.environ["SEPARATE"] = "1"
    else: os.environ.pop("SEPARATE", None)
    p = patch_of(c)
    try:
        A = abm.render_a(p, c["note"], c["secs"], c["hold"], c["vel"])
        B = abm.render_b(p, c["note"], c["secs"], c["hold"], c["vel"])
        return c, A, B
    except Exception as e:
        return c, None, repr(e)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--area", default=""); ap.add_argument("--match", default=""); ap.add_argument("--jobs", type=int, default=8)
    ap.add_argument("--js", default="render.js"); ap.add_argument("--tag", default="cur"); ap.add_argument("--v", action="store_true")
    a = ap.parse_args()
    L = cases()
    if a.area:
        L = [c for c in L if c["area"] in a.area.split(",")]
    if a.match:
        L = [c for c in L if any(m in c["area"] + " " + c["name"] for m in a.match.split("|"))]
    # global level offset from the reference case (saw n60, everything neutral)
    goff = global_offset(a.js)
    out = []
    t = time.time()
    with Pool(a.jobs) as pool:
        for c, A, B in pool.imap_unordered(run_case, [(c, a.js) for c in L]):
            if A is None:
                r = dict(err=99, worst="render: " + str(B))
            else:
                try:
                    r = measure(c, A, B, goff)
                except Exception as e:
                    r = dict(err=99, worst="measure: " + repr(e)[:80])
            r.update(area=c["area"], name=c["name"])
            out.append(r)
            if a.v:
                print(f"{c['area']:7s} {c['name']:28s} err {r['err']:6.2f} {r['worst']}", flush=True)
    out.sort(key=lambda r: (r["area"], -r["err"]))
    json.dump(dict(goff=goff, res=out, t=time.strftime("%Y-%m-%d %H:%M")), open(os.path.join(HERE, f"res_{a.tag}.json"), "w"), indent=0)
    areas = sorted(set(r["area"] for r in out))
    print(f"goff {goff:+.2f} dB  {len(out)} cases  {time.time() - t:.0f} s")
    for ar in areas:
        rs = [r for r in out if r["area"] == ar]; np_ = sum(r["err"] <= 1 for r in rs)
        print(f"{ar:7s} {np_:4d}/{len(rs):4d} pass  median err {np.median([r['err'] for r in rs]):.2f}")
    tot = sum(r["err"] <= 1 for r in out); print(f"TOTAL {tot}/{len(out)}")


if __name__ == "__main__":
    main()
