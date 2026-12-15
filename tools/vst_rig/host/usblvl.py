#!/usr/bin/env python3
"""USB level: hardware B (FM-1 USB audio) vs fresh-process plugin A, single note and a 4-note chord.
usage: usblvl.py bank:idx ...   (run from roms/abrig) prints peak dBFS and RMS level B-A per patch and case.
Hardware recording runs in Terminal.app (microphone TCC), one job file with all cases."""
import os, sys, json, time, subprocess, tempfile
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))); sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
import numpy as np, soundfile as sf
import abrig
from ab import HERE, SR
CASES = {"note": [60], "chord": [48, 55, 60, 64]}
VEL, SECS, HOLD = 127, 3.0, 2.0
CACHE = os.path.join(HERE, "cache_lvl")


def plugin(patch, notes):
    import pedalboard, mido
    p = pedalboard.load_plugin(abrig.PLUGIN)
    for name, at in zip(list(p.parameters.keys()), abrig.param_offsets()):
        q = p.parameters[name]; q.raw_value = 1.0; top = int(q.string_value)
        q.raw_value = min(patch[at], top) / top if top else 0.0
    p([], duration=6.0, sample_rate=SR, num_channels=2, reset=False)
    m = [mido.Message("note_on", note=n, velocity=VEL, time=0.05) for n in notes]
    m += [mido.Message("note_off", note=n, velocity=64, time=0.05 + HOLD) for n in notes]
    return p(m, duration=SECS + 0.1, sample_rate=SR, num_channels=2, reset=False).T


def render_a(patch, notes):
    import hashlib
    os.makedirs(CACHE, exist_ok=True)
    f = os.path.join(CACHE, hashlib.sha1(bytes(patch) + str(notes).encode()).hexdigest()[:16] + ".wav")
    if not os.path.exists(f):
        pb = f + ".bin"; open(pb, "wb").write(bytes(patch))
        subprocess.run([sys.executable, os.path.abspath(__file__), "--_ra", pb, f, ",".join(map(str, notes))], check=True,
                       stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        os.remove(pb)
    return sf.read(f)[0]


def record_all(jobs):
    """jobs: [(patch, notes)] -> list of arrays; recorded in one Terminal.app run."""
    d = tempfile.mkdtemp(prefix="usblvl_")
    json.dump([[list(p), n] for p, n in jobs], open(d + "/job.json", "w"))
    open(d + "/r.command", "w").write(f"""#!/bin/bash
'{sys.executable}' '{os.path.abspath(__file__)}' --_rec '{d}' > '{d}/log' 2>&1
touch '{d}/done'
osascript -e 'tell application "Terminal" to close (every window whose name contains "r.command")' >/dev/null 2>&1 &
exit
""")
    os.chmod(d + "/r.command", 0o755)
    subprocess.run(["open", "-g", "-a", "Terminal", d + "/r.command"], check=True)
    t = time.time()
    while not os.path.exists(d + "/done"):
        if time.time() - t > 30 + 8 * len(jobs):
            raise SystemExit("B timed out")
        time.sleep(0.3)
    if not os.path.exists(d + "/0.npy"):
        raise SystemExit("B failed: " + open(d + "/log").read()[-600:])
    return [np.load(f"{d}/{i}.npy") for i in range(len(jobs))]


def _rec(d):
    import sounddevice as sd, mido
    jobs = json.load(open(d + "/job.json"))
    idx = [i for i, x in enumerate(sd.query_devices()) if x["name"] == abrig.INDEV and x["max_input_channels"] >= 2][0]
    out = mido.open_output(abrig.PORT)
    try:
        for i, (patch, notes) in enumerate(jobs):
            for o in range(0, 448, 64):
                out.send(abrig.dt1(o, patch[o:o + 64], 0)); time.sleep(0.03)
            time.sleep(0.4)
            rec = sd.rec(int((SECS + 0.6) * SR), samplerate=SR, channels=2, device=idx, dtype="float32")
            time.sleep(0.3)
            for n in notes:
                out.send(mido.Message("note_on", note=n, velocity=VEL))
            time.sleep(HOLD)
            for n in notes:
                out.send(mido.Message("note_off", note=n, velocity=64))
            sd.wait()
            np.save(f"{d}/{i}.npy", rec)
            time.sleep(0.8)
    finally:
        out.send(mido.Message("program_change", program=0)); out.close()


def rms(x):
    return abrig.db(np.sqrt((x[int(0.1 * SR):int(HOLD * SR)] ** 2).mean()))


if __name__ == "__main__":
    if sys.argv[1] == "--_ra":
        pb, f, notes = sys.argv[2:5]
        sf.write(f, plugin(open(pb, "rb").read(), [int(n) for n in notes.split(",")]), SR, subtype="FLOAT"); sys.exit(0)
    if sys.argv[1] == "--_rec":
        _rec(sys.argv[2]); sys.exit(0)
    jobs, tags = [], []
    for spec in sys.argv[1:]:
        bank, idx = spec.rsplit(":", 1); i = int(idx)
        p = abrig.load_bank(os.path.expanduser(bank))[i * 448:(i + 1) * 448]
        for c, n in CASES.items():
            jobs.append((p, n)); tags.append(f"{i // 8 + 1}{i % 8 + 1} {abrig.patch_name(p)[:14]:14s} {c:5s}")
    B = record_all(jobs)
    worst = -99
    for (p, n), b, tag in zip(jobs, B, tags):
        a = abrig.trim(render_a(p, n), SECS); b = abrig.trim(b, SECS)
        pa, pb = abrig.db(np.abs(a).max()), abrig.db(np.abs(b).max())
        worst = max(worst, pb)
        print(f"{tag} | peak A {pa:6.1f} B {pb:6.1f} | rms B-A {rms(b) - rms(a):+5.1f}", flush=True)
    print(f"B max peak {worst:.1f} dBFS")
