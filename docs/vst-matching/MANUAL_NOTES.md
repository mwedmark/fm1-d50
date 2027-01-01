# D-50 Advanced/Owner's manual: emulation-relevant statements
Source: archive.org roland_d-50_manual_advanced (OCR, single pass, may be garbled). Adv = Advanced course pages.

- WG always outputs a square; SAW is made by shaping/filtering the square at the TVF stage (Adv p.33).
- PW 0-100 (50 = square in the panel's sense); with SAW at PW 50 the pitch appears to rise one octave (Adv p.35-36).
- PCM: 1-47 one-shot, 48-76 looped, 77-100 loop combinations; one-shot PCM never sustains even with TVA end level 100.
- TVF: low-pass; lowering cutoff approaches a sine, then fades (Adv p.37). Resonance 0-30.
- TVF KF pivot middle C (C4). Figure labels: 3/2, 2, 5/4, 1, 5/8, 1/2, -1/8, -1/2, -1, s1 (+1 cent), s2 (+5 cents).
- TVF bias level -7..+7 (positive raises the KF curve); TVA bias level -12..0 (lower = steeper).
- TVF ENV: depth 0-100, velocity 0-100, KF depth 0-4, KF time 0-4; end level 0 or 100, held until next key.
- TVA level 0: output may be non-zero if the TVA ENV is high. TVA velocity -50..+50.
- P-ENV velocity range 0/1/2 scales the span to +/-1, +/-1.5, +/-2 octaves at +/-50.
- LFO sync: OFF / ON (restart on first key after all released) / KEY (every key, LFO-1 only).
- Ring structures: P2's parameters are forced to match P1 in the ring path (Adv p.5, p.30).
- Bender KEY mode: bend scaled by WG key follow (KF 0 -> no bend).
- EQ: low 63-840 Hz (16 points), high 250 Hz-9.5 kHz (22 points), HQ 0.3-6.0 (9 points), gain -12..+12 dB.
- Chase: with velocity sens 0 repeats hold level instead of decaying.
