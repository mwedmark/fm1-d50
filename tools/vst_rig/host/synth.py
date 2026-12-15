"""Synthetic single-element D-50 patches: Upper tone only (WHOLE), one synth partial, everything else neutral."""
import numpy as np

PARTIAL = [36, 50, 11, 0, 0, 1, 0, 0, 0, 7, 0, 0, 7, 100, 0, 3, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 7,
           100, 50, 0, 12, 0, 0, 0, 0, 0, 100, 100, 100, 100, 0, 0, 0, 0, 0, 7]
COMMON = [0] * 10 + [0, 0, 0, 0, 0, 0, 0, 50, 50, 50, 50, 50, 0, 0, 0,
                     0, 50, 0, 0, 0, 50, 0, 0, 0, 50, 0, 0,
                     0, 12, 0, 0, 12, 0, 50, 50, 0, 1, 50]
PB18 = [0, 24, 0, 0, 24, 24, 50, 50, 2, 12, 0, 0, 0, 0, 100, 50, 0, 0, 0]
assert len(PARTIAL) == 54 and len(COMMON) == 48 and len(PB18) == 19


def make(p1=None, p2=None, common=None, patch=None, lower=False):
    """p1/p2/common/patch: dicts {offset: value} over the neutral blocks. Upper only unless lower=True (then DUAL, same tone)."""
    d = bytearray(448)
    P1 = list(PARTIAL); P2 = list(PARTIAL); C = list(COMMON); B = list(PB18)
    for blk, ch in ((P1, p1), (P2, p2), (C, common)):
        for k, v in (ch or {}).items():
            blk[k] = v
    for k, v in (patch or {}).items():
        B[k - 18] = v
    for base in (0, 192):
        d[base:base + 54] = bytes(P1)
        d[base + 64:base + 118] = bytes(P2)
        d[base + 128:base + 176] = bytes(C)
    d[402:421] = bytes(B)
    if lower:
        d[402] = 1
    return bytes(d)


def side_mid(x, t0=0.3, t1=2.8, sr=44100):
    L, R = x[int(t0 * sr):int(t1 * sr)].T
    db = lambda v: 20 * np.log10(max(v, 1e-12))
    return db(np.sqrt(((L - R) ** 2).mean())) - db(np.sqrt(((L + R) ** 2).mean())), float(np.corrcoef(L, R)[0, 1])


def delay_track(sig, ref, f0, sr=44100, hop=64):
    """Delay (ms) of sig behind ref around f0, from the analytic phases of both, band-limited to f0. Sine input wanted."""
    from scipy.signal import butter, sosfiltfilt, hilbert
    sos = butter(4, [f0 * 0.7, f0 * 1.4], btype="band", fs=sr, output="sos")
    a = hilbert(sosfiltfilt(sos, sig)); b = hilbert(sosfiltfilt(sos, ref))
    ph = np.unwrap(np.angle(b * np.conj(a)))
    return ph[::hop] / (2 * np.pi * f0) * 1000, np.abs(a)[::hop]


def sine_fit(tr, sr_tr):
    """Dominant sinusoid in a track: (Hz, amplitude, phase)."""
    t = np.arange(len(tr)) / sr_tr
    tr = tr - tr.mean()
    n = 1 << 18
    S = np.abs(np.fft.rfft(tr * np.hanning(len(tr)), n)); fq = np.fft.rfftfreq(n, 1 / sr_tr)
    b = (fq > 0.1) & (fq < 20)
    f = fq[b][np.argmax(S[b])]
    M = np.c_[np.sin(2 * np.pi * f * t), np.cos(2 * np.pi * f * t)]
    c = np.linalg.lstsq(M, tr, rcond=None)[0]
    return f, float(np.hypot(*c)), float(np.arctan2(c[1], c[0]))
