#!/usr/bin/env python3
"""A/B rig: Roland D-50 plugin (A, offline render) vs FM-1 D-50 firmware (B, live record).

A: the D-50 VST3 (the AU does not register on this Mac) through pedalboard. The VST3 takes no SysEx,
   so the patch is set through its parameters: they follow the D-50 patch byte order, names left out,
   and each one's raw value is byte / max (its string value is the byte).
B: the patch goes to the FM-1 as DT1 to the temporary area (00-00-00, no WRITE), the note is played over
   USB MIDI and the "D-50 FM-1" input is recorded. Afterwards a program change to 1-11 reloads it.

usage: abrig.py --bank X.bin|X.syx --patch 0..63 [--note 60 --vel 100 --secs 4 --hold 3 --out dir]
       [--only A|B] [--harm K] [--dev 0]
"""
import argparse, os, sys, time
import numpy as np, mido, soundfile as sf

PLUGIN = "/Library/Audio/Plug-Ins/VST3/Roland/D-50.vst3"
REPO = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))   # the fm1-d50 checkout
PORT = "FM-1"                       # an output port whose name contains this
INDEV = "D-50 FM-1"
SR = 44100
PATCH = 448
CHARS = " ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz1234567890-"


def load_bank(path):
    d = open(path, "rb").read()
    if d[:1] != b"\xf0":
        return d
    mem = {}
    i = 0
    while i < len(d):
        if d[i] != 0xF0:
            i += 1
            continue
        j = d.index(0xF7, i)
        m = d[i:j + 1]
        i = j + 1
        if len(m) < 11 or m[1] != 0x41 or m[3] != 0x14 or m[4] != 0x12:
            continue
        a = m[5] << 14 | m[6] << 7 | m[7]
        for k, b in enumerate(m[8:-2]):
            mem[a + k] = b
    n = max(k for k in mem if k >= 0x8000) - 0x8000 + 1
    return bytes(mem.get(0x8000 + k, 0) for k in range(n))


def patch_name(p):
    return "".join(CHARS[b] if b < 64 else "?" for b in p[384:402]).strip()


def param_offsets():
    off = []
    for base in (0, 64):
        off += [base + i for i in range(54)]
    off += [128 + 10 + i for i in range(38)]
    for base in (192, 256):
        off += [base + i for i in range(54)]
    off += [320 + 10 + i for i in range(38)]
    off += [384 + 18 + i for i in range(19)]
    return off  # 311 parameters, in the plugin's order


def render_a(patch, note, vel, secs, hold):
    import pedalboard
    p = pedalboard.load_plugin(PLUGIN)
    names = list(p.parameters.keys())
    for name, at in zip(names, param_offsets()):
        q = p.parameters[name]
        q.raw_value = 1.0
        top = int(q.string_value)
        v = min(patch[at], top)
        q.raw_value = v / top if top else 0.0
        if int(q.string_value) != v:
            print(f"warn: {name} byte {v} reads {q.string_value}", file=sys.stderr)
    p.reset()
    msgs = [mido.Message("note_on", note=note, velocity=vel, time=0.05),
            mido.Message("note_off", note=note, velocity=64, time=0.05 + hold)]
    a = p(msgs, duration=secs + 0.1, sample_rate=SR, num_channels=2, reset=True)
    return a.T.astype(np.float32)


def dt1(addr, data, dev):
    a = [addr >> 14 & 127, addr >> 7 & 127, addr & 127]
    s = (128 - ((sum(a) + sum(data)) & 127)) & 127
    return mido.Message("sysex", data=[0x41, dev, 0x14, 0x12] + a + list(data) + [s])


def record_b_terminal(patch, note, vel, secs, hold, dev):
    """Microphone access (TCC) is denied to processes under tmux/launchd, so the recording runs in Terminal.app."""
    import json, subprocess, tempfile
    d = tempfile.mkdtemp(prefix="abrig_b_")
    job = os.path.join(d, "job.json")
    json.dump(dict(patch=list(patch), note=note, vel=vel, secs=secs, hold=hold, dev=dev), open(job, "w"))
    cmd = os.path.join(d, "recb.command")
    open(cmd, "w").write(f"""#!/bin/bash
'{sys.executable}' '{os.path.abspath(__file__)}' --_recb '{d}' > '{d}/log' 2>&1
touch '{d}/done'
osascript -e 'tell application "Terminal" to close (every window whose name contains "recb")' >/dev/null 2>&1 &
exit
""")
    os.chmod(cmd, 0o755)
    subprocess.run(["open", "-g", "-a", "Terminal", cmd], check=True)
    t = time.time()
    while not os.path.exists(os.path.join(d, "done")):
        if time.time() - t > secs + 60:
            raise SystemExit("B: Terminal recording timed out")
        time.sleep(0.2)
    f = os.path.join(d, "b.npy")
    if not os.path.exists(f):
        raise SystemExit("B failed: " + open(os.path.join(d, "log")).read()[-500:])
    return np.load(f)


def record_b(patch, note, vel, secs, hold, dev, chunk=64):
    import sounddevice as sd
    idx = [i for i, d in enumerate(sd.query_devices()) if d["name"] == INDEV and d["max_input_channels"] >= 2][0]
    out = mido.open_output([n for n in mido.get_output_names() if PORT in n][0])
    try:
        for o in range(0, PATCH, chunk):
            out.send(dt1(o, patch[o:o + chunk], dev))
            time.sleep(0.03)
        time.sleep(0.3)
        rec = sd.rec(int((secs + 0.6) * SR), samplerate=SR, channels=2, device=idx, dtype="float32")
        time.sleep(0.3)
        out.send(mido.Message("note_on", channel=dev, note=note, velocity=vel))
        time.sleep(hold)
        out.send(mido.Message("note_off", channel=dev, note=note, velocity=64))
        sd.wait()
    finally:
        time.sleep(0.2)
        out.send(mido.Message("program_change", channel=dev, program=0))  # back to 1-11: the temporary area reloads
        out.close()
    return rec


def trim(x, secs):
    """Align to the onset: the first sample above -40 dB of the peak."""
    m = np.abs(x).max(1)
    pk = m.max()
    if pk <= 0:
        return x[:int(secs * SR)]
    s = int(np.argmax(m > pk * 0.01))
    s = max(0, s - int(0.002 * SR))
    y = x[s:s + int(secs * SR)]
    return np.pad(y, ((0, int(secs * SR) - len(y)), (0, 0)))


def db(v):
    return 20 * np.log10(max(v, 1e-12))


def harmonics(m, f0, t0, t1, n=8):
    seg = m[int(t0 * SR):int(t1 * SR)]
    S = np.abs(np.fft.rfft(seg * np.hanning(len(seg)))) * 2 / (len(seg) / 2)
    fr = np.fft.rfftfreq(len(seg), 1 / SR)
    out = []
    for k in range(1, n + 1):
        b = (fr > k * f0 * 0.97) & (fr < k * f0 * 1.03)
        out.append(db(S[b].max()) if b.any() else -240)
    return np.array(out)


def wobble(m, h, t0, t1):
    """pitch3.py: track the peak near harmonic frequency h, cents; vibrato rate and p2p depth."""
    seg = m[int(t0 * SR):int(t1 * SR)]
    n = int(0.12 * SR)
    hop = int(0.02 * SR)
    ce = []
    for i in range(0, len(seg) - n, hop):
        w = seg[i:i + n] * np.hanning(n)
        P = np.abs(np.fft.rfft(w, 8 * n))
        ff = np.fft.rfftfreq(8 * n, 1 / SR)
        b = (ff > h * 0.94) & (ff < h * 1.06)
        ix = np.where(b)[0]
        k = ix[np.argmax(P[b])]
        a, bb, c = np.log(P[k - 1:k + 2] + 1e-12)
        d = 0.5 * (a - c) / (a - 2 * bb + c)
        ce.append(1200 * np.log2((ff[k] + d * (ff[1] - ff[0])) / h))
    ce = np.array(ce)
    if len(ce) < 16:
        return 0.0, 0.0, 0.0
    cs = ce - ce.mean()
    sp = np.abs(np.fft.rfft(cs * np.hanning(len(cs))))
    fq = np.fft.rfftfreq(len(cs), hop / SR)
    bd = (fq > 1.5) & (fq < 15)
    rate = fq[bd][np.argmax(sp[bd])]
    per = int(1 / hop * SR)  # frames per second
    p2p = np.median([np.ptp(ce[i:i + per]) for i in range(0, len(ce) - per + 1, per)] or [np.ptp(ce)])
    return rate, p2p, ce.mean()


def metrics(A, B, note, hold, harm):
    f0 = 440 * 2 ** ((note - 69) / 12)
    t0, t1 = 0.25, max(0.6, hold - 0.05)
    res = {}
    for k, x in (("A", A), ("B", B)):
        m = x.mean(1)
        r = np.sqrt((m[int(t0 * SR):int(t1 * SR)] ** 2).mean())
        h = harmonics(m, f0, t0, t1) - db(r)  # relative to the segment's own RMS
        L, R = x[int(t0 * SR):int(t1 * SR)].T
        corr = float(np.corrcoef(L, R)[0, 1]) if L.std() > 0 and R.std() > 0 else float("nan")
        sm = db(np.sqrt((((L - R) / 2) ** 2).mean())) - db(np.sqrt((((L + R) / 2) ** 2).mean()))
        if harm:
            hk = harm
        else:
            hk = int(np.argmax(h)) + 1
        res[k] = dict(rms=db(r), h=h, corr=corr, sm=sm, hk=hk, pk=db(np.abs(x).max()))
    hk = harm or res["A"]["hk"]
    for k, x in (("A", A), ("B", B)):
        res[k]["wob"] = wobble(x.mean(1), hk * f0, t0, t1)
    d = res["B"]["h"] - res["A"]["h"]
    wa, wb = res["A"]["wob"], res["B"]["wob"]
    return (f"dRMS(B-A) {res['B']['rms'] - res['A']['rms']:+.1f}dB | dH1-8(B-A) "
            + " ".join(f"{v:+.1f}" for v in d)
            + f" | wob h{hk} A {wa[0]:.2f}Hz {wa[1]:.1f}c B {wb[0]:.2f}Hz {wb[1]:.1f}c (mean A {wa[2]:+.1f}c B {wb[2]:+.1f}c)"
            + f" | LRcorr A {res['A']['corr']:.2f} B {res['B']['corr']:.2f}"
            + f" | S/M A {res['A']['sm']:+.1f}dB B {res['B']['sm']:+.1f}dB | Bpeak {res['B']['pk']:.1f}dBFS")


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--bank", required=True)
    ap.add_argument("--patch", type=int, required=True, help="0..63 (0 = 1-11, 3 = 1-14)")
    ap.add_argument("--note", type=int, default=60)
    ap.add_argument("--vel", type=int, default=100)
    ap.add_argument("--secs", type=float, default=4.0)
    ap.add_argument("--hold", type=float, default=None, help="note length, default secs-1")
    ap.add_argument("--out", required=True)
    ap.add_argument("--only", choices=["A", "B"])
    ap.add_argument("--harm", type=int, default=0, help="harmonic for wobble, default the strongest of A")
    ap.add_argument("--dev", type=int, default=0, help="FM-1 basic channel 0..15 (also the SysEx device ID)")
    ap.add_argument("--terminal", type=int, default=-1, help="record B through Terminal.app (default: unless already in it)")
    ap.add_argument("--_recb", help=argparse.SUPPRESS)
    if "--_recb" in sys.argv:
        import json
        d = sys.argv[sys.argv.index("--_recb") + 1]
        j = json.load(open(os.path.join(d, "job.json")))
        np.save(os.path.join(d, "b.npy"), record_b(bytes(j["patch"]), j["note"], j["vel"], j["secs"], j["hold"], j["dev"]))
        return
    a = ap.parse_args()
    if a.terminal < 0:
        a.terminal = int(os.environ.get("TERM_PROGRAM") != "Apple_Terminal")
    hold = a.hold if a.hold is not None else max(0.5, a.secs - 1)
    bank = load_bank(a.bank)
    patch = bank[a.patch * PATCH:(a.patch + 1) * PATCH]
    assert len(patch) == PATCH, "no such patch"
    os.makedirs(a.out, exist_ok=True)
    tag = f"{a.patch // 8 + 1}{a.patch % 8 + 1}"
    if a.only != "B":
        A = trim(render_a(patch, a.note, a.vel, a.secs, hold), a.secs)
        sf.write(os.path.join(a.out, "A.wav"), A, SR, subtype="FLOAT")
    if a.only != "A":
        B = trim((record_b_terminal if a.terminal else record_b)(patch, a.note, a.vel, a.secs, hold, a.dev), a.secs)
        sf.write(os.path.join(a.out, "B.wav"), B, SR, subtype="FLOAT")
    if a.only:
        x = A if a.only == "A" else B
        print(f"{tag} {patch_name(patch)}: {a.only} peak {db(np.abs(x).max()):.1f}dBFS")
        return
    print(f"{tag} {patch_name(patch)}: " + metrics(A, B, a.note, hold, a.harm))


if __name__ == "__main__":
    main()
