# Dragonfly Hall Reverb (ported)

`d50/hall.h` is a port of the hall algorithm of [Dragonfly Reverb](https://github.com/michaelwillis/dragonfly-reverb)
(commit `faf0322e8d3d44cdf998e19a037aacba25231dcc`, 2026-11-14) to the FM-1's budget. No file of it is copied here: the port rewrites the
parts it uses, and keeps their credits in its header.

| Part | Upstream file | Authors | Licence |
|------|---------------|---------|---------|
| The parameter mapping (Size / 80 and / 10, Diffuse / 140, the early send of 20 %, the hall presets the Tone knob spans) | `plugins/dragonfly-hall-reverb/DSP.cpp`, `DistrhoPluginInfo.h` | Michael Willis, Rob van den Berg | GPL-3.0-or-later |
| The late reverb: eight-line FDN, line lengths, Hadamard mix, modulated allpasses, RT60 per band, input allpasses, spin comb | `common/freeverb/zrev.cpp`, `zrev2.cpp` | Fons Adriaensen (zita-rev1), Teru Kamogashira (freeverb3) | GPL-2.0-or-later |
| The early reflections (preset 1: six taps a side, their gains) | `common/freeverb/earlyref.cpp` | Teru Kamogashira (freeverb3) | GPL-2.0-or-later |

fm1-d50 is GPL-3.0-or-later (`LICENSE`); the GPL-2.0-or-later parts are used under version 3. Simplified against the original (the
header of `d50/hall.h` has the list): 16 kHz internal rate, 16-bit delay lines, mono input, first-order shelves in the loop, unmodulated
input allpasses (seven in one chain, then three a side), the early part without its cross-feed allpasses.
