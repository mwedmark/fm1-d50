# Matching the engine to Roland's D-50 plugin

This fork's engine changes were measured against the Roland D-50 VST3 (Roland Cloud), set through its parameters, and
checked against the D-50's program EPROMs (v1.06 and v2.10) for the control laws. They are closer approximations of the
D-50 than the upstream engine, as far as the plugin is a faithful D-50; where the plugin and the EPROM disagree, the
plugin wins (DISAGREE.md). The tools are in [tools/vst_rig/](../../tools/vst_rig/).

## Method

- **Simple patches first.** The suite (`tools/vst_rig/suite/suite.py`, 648 cases) starts from one partial with a pure
  saw, a pure square or one PCM wave, everything else neutral, and changes one parameter per case: cutoff, resonance,
  key follow, each envelope time and level, LFO shape, rate and depth, the chorus and reverb types, the EQ bands, the
  structures and output modes.
- **Then factory patches.** Random factory and D-05 patches through `host/ab.py` and the regression scripts, for level
  and harmonic balance over whole patches.
- **Tolerances:** level 0.5 dB; harmonics 1 dB (h1-16), 2 dB above; envelope times 5 % (at least 10 ms); pitch 1 cent
  (PCM 5 cents); LFO rate 5 % and depth 10 %; effects impulse-response energy 1.5 dB and RT60 5 %.
- Each change was kept only if the suite and the factory-patch regression both improved. SCORE.md has every run.

## Result

90 of 648 cases passed at the start, 485 of 648 at the end (run s55):

| area | pass | open |
|---|---|---|
| LFO | 52/52 | |
| P-ENV | 18/18 | |
| TVF envelope | 36/36 | |
| TVA | 50/54 | bias at the extremes |
| oscillator | 48/50 | fine tune up to 1.2 cents off |
| patch / output modes | 9/11 | |
| structures | 20/26 | muted partial 2 in some structures |
| PCM | 89/112 | some waves at high notes |
| TVF | 139/208 | high resonance with key follow |
| EQ | 18/30 | the high band at the narrowest Q |
| reverb | 5/35 | the plugin's held-note ripple (a static comb per note) |
| chorus | 1/16 | per-note comb, free-running phase |

What changed in the engine, in short: the velocity laws (16/16 steps), the one-sided PW LFO, the chorus dead zone,
the EQ peaking cut, the TVF ceiling (240), floor (46) and envelope depth, the PW range, the saw's polarity, the LFO
decode, the small rooms and the gate widths of the reverbs, fitted reverb impulse responses, and per-note pitch
corrections measured on the plugin (`kSynthPitchFix`). The commit messages give each law and its measurement.

## Files

- [SCORE.md](SCORE.md): the scoreboard, every run with its numbers, newest at the bottom.
- [DISAGREE.md](DISAGREE.md): where the plugin and the EPROM differ, and which was kept.
- [MANUAL_NOTES.md](MANUAL_NOTES.md): statements from the D-50 Owner's and Advanced manuals that bear on emulation.
- [../D50-FIRMWARE.md](../D50-FIRMWARE.md): the firmware study.
