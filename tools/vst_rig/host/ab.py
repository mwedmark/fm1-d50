#!/usr/bin/env python3
"""Offline A/B: Roland plugin (A, cached by patch hash) vs host render of the working-tree engine (B, host/render.js).
usage: ab.py --bank X --patch N [--note 60 --secs 4]   or import: ab(patch_bytes, note, secs) -> (A, B) at 44.1 kHz
"""
import os, sys, hashlib, subprocess, argparse, tempfile
import numpy as np, soundfile as sf
from scipy.signal import resample_poly
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.dirname(HERE))
import abrig  # noqa
FMD5 = os.path.expanduser(abrig.REPO + "/roms/out/d50_d05.fmd5")
CACHE = os.path.join(HERE, "cache4")  # cache/: renders without the flush (stale lines)
SR = 44100


_PLUG = None


def render_a_flushed(patch, note, vel, secs, hold, flush=6.0):
    """abrig.render_a, but the plugin's delay lines are flushed first: p.reset() leaves the reverb/chorus lines holding the
    previous render (echoes ahead of the note). One instance per process; params set, silence rendered, then the note."""
    global _PLUG
    import pedalboard, mido
    if _PLUG is None:
        _PLUG = pedalboard.load_plugin(abrig.PLUGIN)
    p = _PLUG
    for name, at in zip(list(p.parameters.keys()), abrig.param_offsets()):
        q = p.parameters[name]
        q.raw_value = 1.0
        top = int(q.string_value)
        v = min(patch[at], top)
        q.raw_value = v / top if top else 0.0
    p([], duration=flush, sample_rate=SR, num_channels=2, reset=False)
    msgs = [mido.Message("note_on", note=note, velocity=vel, time=0.05),
            mido.Message("note_off", note=note, velocity=64, time=0.05 + hold)]
    a = p(msgs, duration=secs + 0.1, sample_rate=SR, num_channels=2, reset=False)
    return a.T.astype(np.float32)


def render_a(patch, note=60, secs=4.0, hold=None, vel=100, trim=True):
    hold = hold if hold is not None else max(0.5, secs - 1)
    os.makedirs(CACHE, exist_ok=True)
    k = hashlib.sha1(bytes(patch) + (f"{note},{secs},{hold},{vel}" + ("" if trim else "raw")).encode()).hexdigest()[:16]
    f = os.path.join(CACHE, k + ".wav")
    if os.environ.get("NOCACHE") or not os.path.exists(f):
        # one fresh process per render: within a process the plugin keeps its oscillator phases and delay lines from the
        # last render (a second identical render comes out inverted), across fresh processes it is bit-identical
        pb = f + f".{os.getpid()}.bin"; ft = f + f".{os.getpid()}.wav"
        open(pb, "wb").write(bytes(patch))
        subprocess.run([sys.executable, os.path.abspath(__file__), "--_ra", pb, ft, str(note), str(vel), str(secs), str(hold),
                        "0" if trim else "1"], check=True, stderr=subprocess.DEVNULL, stdout=subprocess.DEVNULL)
        os.remove(pb); os.replace(ft, f)
    return sf.read(f)[0]


def render_b(patch, note=60, secs=4.0, hold=None, vel=100, raw=False, trim=True):
    hold = hold if hold is not None else max(0.5, secs - 1)
    d = tempfile.mkdtemp()
    pb, wb = os.path.join(d, "p.bin"), os.path.join(d, "b.wav")
    open(pb, "wb").write(bytes(patch))
    subprocess.run(["node", os.path.join(HERE, os.environ.get("RJS", "render.js")), FMD5, pb, str(note), str(vel), str(secs + 0.3), str(hold), wb],
                   check=True, stderr=subprocess.DEVNULL)
    x, sr = sf.read(wb)
    if raw:
        return x
    y = to44(x)
    return abrig.trim(y, secs) if trim else y


_RT = None


def dev_resample(x):
    """32 kHz -> 44.1 kHz as the FM-1 does it (fm1base/app.c, d50/resample_table.inc: 12-tap Kaiser sinc, 256 phases, Q14)"""
    global _RT
    if _RT is None:
        import re
        s = open(os.path.expanduser(abrig.REPO + "/d50/resample_table.inc")).read()
        _RT = np.array([[int(v) for v in r.split(",")] for r in re.findall(r"\{([-\d,]+)\}", s)], dtype=np.float64) / 16384.0
    n_out = int(len(x) * 44100 / 32000)
    t = np.arange(n_out) * (32000 / 44100)
    n = np.floor(t).astype(np.int64); p = np.floor((t - n) * 256).astype(np.int64)
    xp = np.pad(x, ((5, 7), (0, 0)))
    y = np.zeros((n_out, x.shape[1]))
    for k in range(12):
        y += _RT[p, k][:, None] * xp[n + k]
    return y


def to44(x):
    return resample_poly(x, 441, 320, axis=0) if os.environ.get("POLYRS") else dev_resample(x)


def ab(patch, note=60, secs=4.0, hold=None, vel=100):
    return render_a(patch, note, secs, hold, vel), render_b(patch, note, secs, hold, vel)


if __name__ == "__main__":
    if sys.argv[1:2] == ["--_ra"]:
        pb, f, note, vel, secs, hold, raw = sys.argv[2:9]
        x = render_a_flushed(open(pb, "rb").read(), int(note), int(vel), float(secs), float(hold))
        sf.write(f, x if raw == "1" else abrig.trim(x, float(secs)), SR, subtype="FLOAT")
        sys.exit(0)
    ap = argparse.ArgumentParser()
    ap.add_argument("--bank", default=os.path.expanduser(abrig.REPO + "/roms/d05/bin/D05-U1.bin"))
    ap.add_argument("--patch", type=int, nargs="+", default=[0, 1, 2, 3])
    ap.add_argument("--note", type=int, default=60)
    ap.add_argument("--secs", type=float, default=4.0)
    ap.add_argument("--harm", type=int, default=0)
    a = ap.parse_args()
    bank = abrig.load_bank(a.bank)
    for p in a.patch:
        pt = bank[p * 448:(p + 1) * 448]
        A, B = ab(pt, a.note, a.secs)
        hold = max(0.5, a.secs - 1)
        print(f"{p // 8 + 1}{p % 8 + 1} {abrig.patch_name(pt)}: " + abrig.metrics(A, B, a.note, hold, a.harm))
