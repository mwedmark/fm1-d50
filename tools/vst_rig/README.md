# vst_rig: the engine against Roland's D-50 plugin

The tools that measured this fork's engine against the Roland D-50 VST3 (Roland Cloud). The plugin is the sound
reference; the v1.06 and v2.10 program EPROMs are the reference for the control laws. Where the two disagree the plugin
wins, and [docs/vst-matching/DISAGREE.md](../../docs/vst-matching/DISAGREE.md) lists those cases. The results are in
[docs/vst-matching/](../../docs/vst-matching/).

You need your own licensed copy of the plugin, and your own D-50 data (`roms/gen/d5_pcm.bin`, see INSTALL.md). Nothing
Roland made is in this folder.

## Layout

The scripts expect to run from `roms/abrig/`, which is git-ignored and keeps the renders, the plugin caches and the
engine builds:

```
mkdir -p roms/abrig && cp -R tools/vst_rig/. roms/abrig/
cd roms/abrig && python3 -m venv venv && venv/bin/pip install -r requirements.txt   # + scipy, pedalboard
```

- `abrig.py`: one patch on the plugin (A) and on an FM-1 over USB (B), recorded, with one metric line (RMS difference,
  harmonics 1-8, pitch wobble, L/R correlation). The plugin ignores SysEx, so the patch is set through its first 311
  parameters, in D-50 byte order. The FM-1 gets the patch by DT1 to its temporary area.
- `host/`: offline A/B. `render.cpp` is the engine of the working tree, built for Node with Emscripten (`host/mk.sh`
  writes `host/render.js`); `ab.py` renders a patch on both sides and caches the plugin's renders by patch hash. The
  other scripts there are probes, fits and regression runs (`reg.sh`, `tests.sh`).
- `suite/suite.py`: the test suite, 648 cases. Each case changes one parameter from a neutral one-partial patch (pure
  saw, pure square, one PCM wave...) and measures what that parameter governs: level, harmonics, envelope times, pitch,
  LFO rate and depth, the effects' impulse responses. `suite.py --area tvf --jobs 8 --tag X` runs a part of it. The
  other scripts in `suite/` are the per-area fits that set the engine's tables.

## Warning: the plugin rewrites its bank library

Every new plugin process may rename the banks in `/Library/Application Support/Roland Cloud/D-50` from `.bin` to
`.bak` and create its own `Initial N` / `N Preset K` banks. Copy that folder away before a run, and put your banks back
after it, with the host (Live etc.) quit: a running plugin keeps its list in memory and writes it back.
