# Release notes, next release: material

Material for the release notes of the next release after 0.95. It describes PR #113
(“Engine measured against Roland's D-50 plugin, new panel pages, HALL reverb, XCHORD mode”, by @xrcstrecords).
The PR is **not merged yet**: rewrite this once it is in, as “What to listen for” in the style of 0.95, and drop whatever did not make it.

Compiled 2026-12-17 from the PR's 95 commits, its description and the diff. Only the figures we measured ourselves have been checked.

## Size

237 files changed (+14,128 / −686 lines): about 6,350 lines of firmware (`d50/`, `fm1base/`, `third_party/`), about 6,600 of tools,
1,055 of documentation.

## 1. D-50 engine: matched against Roland's D-50 VST

The author measured the engine against Roland's D-50 plugin. His suite of 648 small test patches went from 90 passing to 485.
Nothing has been compared against a real D-50.

- **TVF (filter):** envelope depth halved. Ceiling 240, floor 46. Resonance level and edge reworked. Low notes have their top end back, and a slow ramp on high notes is fixed.
- **TVA (level):** velocity range back to 16/16 per the EPROM (soft notes were up to 14 dB too loud). The attack and the segments into and out of zero are also changed.
- **Oscillator:** pulse width narrows down to 1/31. The pulse-width LFO is one-sided, and the saw's polarity is reversed, which fixes the ring-mod sums. Pitch is corrected below note 84 using the `kSynthPitchFix` table.
- **PCM:** Loop19 (wave 95) starts at word 0, and there is a +2.57 dB peak at 13.6 kHz.
- **Chorus:** types 2–8 rebuilt from the plugin's impulse responses. The depth dead zone, rate law and balance crossfade are also changed.
- **Reverb:** rooms and halls fitted to the plugin's impulse responses. Gates and reverse gates reshaped, and slapbacks are now diffuse clusters. Two bugs fixed: a constant −74 dBFS residue that kept the reverb running, and the “Large Room −1.00” bug.
- **EQ:** a cut in the high band is a peaking dip instead of a shelf, and the Q depends on the gain's sign.
- **Other:** P-Mod depth trimmed (it was 9–24 % too deep). An LFO-rate edit via SysEx takes effect immediately.

## 2. Panel and UI

- Big-text pages grouped by function (FX, ENV, …). You choose what to edit: ALL, UPPER or LOWER. The macro knobs are relative and keep each partial's offset.
- A green colour scheme close to the D-50's.
- The home page knobs are U/L balance, partial balance (the joystick), and cutoff and resonance for all partials.
- New pages: **PARTIALS**, where each partial can be turned on or off, and **GLO CLOCK**, with internal BPM or external MIDI clock plus chase and delay sync.
- A filter edit page, with cutoff and resonance on all four partials at once.
- Knob acceleration: fast turns move up to 8 times faster.
- A preset browser with knobs and a grid, and names for the chorus and reverb types.

## 3. Settings and audio path

- **Output MIXED** is the default. Both tones keep their chorus in stereo.
- MIDI channel per part, or both parts on the same channel. Separate mode has its own MIDI page.
- **PRESSURE:** aftertouch from the keys is off by default.
- **USB audio** runs at full level (+9.5 dB relative to the engine), independent of MASTER. MASTER now controls only the speaker.

## 4. New features

- **Voice budget:** it measures render time per voice and limits the number of voices to 80 % of an audio block. In our measurement it set the voice limit to 10 per tone.
- **Dragonfly Hall as reverb type 33** (`d50/hall.h`). It's ported from Dragonfly Hall and runs at 16 kHz in the reverb's memory. It has its own HALL pages, and dumps send it as type 3.
- **XCHORD mode** (REC): the chord engine from the author's fm1-xchord plays the D-50 voices (`fm1base/xchord/`).

## 5. Tools and documentation (no effect on the firmware)

- `tools/vst_rig/`: the A/B rig and the 648-case test suite. This is about 76 % of all changed files.
- **D-50 Banker** (`tools/librarian/`): a D-50 librarian as a web page, with preview in the emulator: <https://mwedmark.github.io/fm1-d50/banker/>.
- `tools/bank_picker/`: an install page that builds the data region in the browser.
- `tools/to_koa.py`: converts SysEx to a bank file for Roland's plugin.
- `docs/vst-matching/`: method, results and the differences between the plugin and the EPROM.
- `fm1base/fm1.toml`: the emulator also gets MIDI.

## Open before release (not for the notes)

- **License:** Dragonfly Hall is GPL-3, but the repository's `LICENSE` is M-VAVE's FM1 APP license. Compiling GPL code into the firmware is likely a license conflict.
- **Hang:** on our FM-1 this firmware has hung three times, needing a power cycle each time. No crash was recorded. The last hang came 32 seconds after a restart, while the FM-1 was only being polled with SysEx cmd 11 every 10 seconds. Cause unknown.
- **CPU load**, Fantasia with eight keys (16 voices), no audio blocks missed: PR #113 69 % (peak 70 %), `main` 64 % (peak 66 %).
- **Size:** the author offers to split the PR (engine, UI, HALL, XCHORD).
- **Unchecked figures:** the author's image size (279,720 B) differs from our build (281,556 B), probably a different fm1-base. The test-suite results have not been reproduced here.
