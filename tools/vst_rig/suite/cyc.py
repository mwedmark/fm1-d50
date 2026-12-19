"""cyc.py NAME [NAME..]: fold one period of A and B (harmonic fit) for suite cases matching NAME exactly -> t/cyc_<i>.png, prints harmonic table"""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numpy as np
import suite as S
import matplotlib; matplotlib.use("Agg"); import matplotlib.pyplot as plt
SR = 44100
def hfit(m, f0, t0, t1, K):
    seg = m[int(t0*SR):int(t1*SR)]; t = np.arange(len(seg))/SR; w = np.hanning(len(seg))
    return np.array([2*np.sum(seg*w*np.exp(-2j*np.pi*k*f0*t))/w.sum() for k in range(1, K+1)])
def refine(m, f0, t0, t1):
    # h1 phase drift between two halves
    tm = (t0+t1)/2
    a = hfit(m, f0, t0, tm, 1)[0]; b = hfit(m, f0, tm, t1, 1)[0]
    dph = np.angle(b/a); return f0 + dph/(2*np.pi*(tm-t0))
def f0est(m, f0, t0, t1):
    seg = m[int(t0*SR):int(t1*SR)]; N = 1 << 22
    P = np.abs(np.fft.rfft(seg*np.hanning(len(seg)), N)); fr = np.fft.rfftfreq(N, 1/SR)
    b = (fr > f0*0.97) & (fr < f0*1.03); k = np.where(b)[0][np.argmax(P[b])]
    return fr[k]
def cycle(H, n=512):
    ph = np.arange(n)/n; return sum((H[k]*np.exp(2j*np.pi*(k+1)*ph)).real for k in range(len(H)))
def main():
    names = sys.argv[1:]
    L = {c["name"]: c for c in S.cases()}
    for i, nm in enumerate(names):
        c = L[nm]; p = S.patch_of(c)
        A = S.abm.render_a(p, c["note"], c["secs"], c["hold"], c["vel"]).mean(1)
        B = S.abm.render_b(p, c["note"], c["secs"], c["hold"], c["vel"]).mean(1)
        f0 = S.find_f0(A, S.F(c["note"]), 0.3, 1.1); f0 = f0est(A, f0, 0.3, 1.1); fb = f0est(B, f0, 0.3, 1.1)
        K = int(min(15000, SR/2-500)//f0)
        HA, HB = hfit(A, f0, 0.3, 1.1, K), hfit(B, fb, 0.3, 1.1, K)
        # align phases on h1
        HA = HA*np.exp(-1j*np.angle(HA[0])*np.arange(1, K+1)); HB = HB*np.exp(-1j*np.angle(HB[0])*np.arange(1, K+1))
        g = 10**(-7.34/20)  # global offset B-A
        HB = HB/g
        dA, dB = 20*np.log10(np.abs(HA)+1e-9), 20*np.log10(np.abs(HB)+1e-9)
        print(nm, f"f0 {f0:.2f} fB {fb:.2f}")
        print(" k " + " ".join(f"{k:5d}" for k in range(1, min(K, 24)+1)))
        print(" A " + " ".join(f"{x:5.0f}" for x in dA[:24])); print(" B " + " ".join(f"{x:5.0f}" for x in dB[:24]))
        fig, ax = plt.subplots(2, 1, figsize=(10, 7))
        ax[0].plot(cycle(HA), label="A"); ax[0].plot(cycle(HB), label="B", alpha=.7); ax[0].legend(); ax[0].set_title(nm)
        ax[1].plot(np.arange(1, K+1)*f0, dA, ".-", label="A"); ax[1].plot(np.arange(1, K+1)*fb, dB, ".-", label="B"); ax[1].legend(); ax[1].set_ylim(max(dA.max(), dB.max())-80, max(dA.max(), dB.max())+5)
        fig.savefig(f"t/cyc_{i}.png", dpi=70); plt.close(fig)
    

if __name__ == "__main__":
    main()
