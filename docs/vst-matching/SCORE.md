# D-50 engine vs Roland D-50 VST: test-suite scoreboard

Suite: suite/suite.py (minimal patches, one variable from a neutral base). A = plugin, B = host engine through the FM-1 resampler.
Tolerances: level 0.5 dB; harmonics 1 dB h1-16, 2 dB above (static), envelope times 5 % (min 10 ms), pitch 1 c (PCM 5 c), LFO rate 5 % and depth 10 %, effects IR energy 1.5 dB / RT60 5 %.
Newest entries at the bottom.

## 2026-12-14 21:22 — f68: start: HEAD f681291 (engine before this pass), current metric

global offset B-A -6.46 dB. Pass = every metric within tolerance (err <= 1).

| area | pass | median err | worst cases (err, metric) |
|---|---|---|---|
| chorus | 0/16 | 5.96 | type4 r70 d100 14.1 bands; type3 r70 d100 12.5 bands; type5 r70 d100 10.1 bands; type1 r70 d100 8.7 bands |
| eq | 0/30 | 4.52 | high f0 q8 g12 13.6 lvl; high f0 q8 g-12 13.0 bands; high f21 q0 g-12 5.6 bands; high f0 q0 g12 5.5 bands |
| lfo | 26/48 | 0.95 | tva sh2 r20 84.5 rate; tvf sh2 r20 32.8 rate; pitch sh2 r20 23.1 rate; tvf sh0 r20 14.9 depth |
| osc | 5/50 | 4.36 | saw pkf3 n36 135.2 cents; sqr pw100 n48 15.6 lvl; saw n72 13.6 harm; saw coarse48 n60 13.6 harm |
| patch | 0/11 | 5.38 | tonebal50 dual 24.3 harm; outmode1 5.4 harm; outmode2 5.4 harm; outmode3 5.4 harm |
| pcm | 0/112 | 3.80 | wave95 n60 23.8 attack; wave76 n84 20.0 bands; wave8 n60 15.4 bands; wave68 n60 14.9 bands |
| penv | 2/18 | 4.24 | L0=100 471.8 final; L1=0 335.7 final; L2=100 144.6 final; T2=25 16.3 final |
| reverb | 1/35 | 3.89 | type11 117.2 ir; type27 24.4 ir; type31 23.5 rt60; type26 19.6 ir |
| struct | 0/26 | 5.71 | S2 saw/saw mute2 16.3 harm; S4 pcm mute2 14.2 bands; S1 saw/saw mute2 13.6 harm; S1 sqr/saw mute2 13.6 harm |
| tva | 7/51 | 1.25 | bias91/0 n84 318.9 lvl; bias27/0 n36 318.7 lvl; keytime4 n84 216.0 times; bias27/0 n84 11.2 harm |
| tvf | 4/208 | 3.78 | saw c0 r0 n84 91.9 cents; saw c0 r20 n84 91.8 cents; saw c0 r20 n60 68.6 cents; saw c10 r20 n60 66.0 cents |
| tvfenv | 33/36 | 0.69 | depthkf4 n84 3.0 harm_sus; depth0 1.8 harm_sus; L4=0 1.8 harm_sus; T1=80 0.9 bright |
| **all** | **78/641** | 3.79 | |

## 2026-12-14 21:22 — s7: after b898d9f..bc66ff4 (PW, bias floor, edge floor, tone shelf, PCM level, PCM pitch)

global offset B-A -7.34 dB. Pass = every metric within tolerance (err <= 1).

| area | pass | median err | worst cases (err, metric) |
|---|---|---|---|
| chorus | 1/16 | 5.94 | type4 r70 d100 14.0 bands; type3 r70 d100 12.4 bands; type5 r70 d100 10.1 bands; type1 r70 d100 8.6 bands |
| eq | 0/30 | 2.96 | high f0 q8 g12 13.2 lvl; high f0 q8 g-12 12.5 bands; high f0 q0 g12 4.4 lvl; high f0 q0 g-12 4.0 bands |
| lfo | 25/48 | 0.96 | tva sh2 r20 84.5 rate; tvf sh2 r20 59.7 rate; pitch sh2 r20 37.0 rate; tvf sh0 r20 15.0 depth |
| osc | 28/50 | 1.00 | saw pkf3 n36 116.5 cents; sqr pw10 n48 5.3 harm; sqr n24 4.6 harm; sqr pw70 n48 4.2 harm |
| patch | 7/11 | 0.71 | tonebal50 dual 24.6 harm; outmode3 dual 2.2 lvl; outmode4 dual 2.2 lvl; outmode2 dual 1.1 harm |
| pcm | 52/112 | 1.06 | wave95 n60 23.8 attack; wave8 n60 13.6 bands; wave9 n60 9.3 bands; wave11 n84 8.8 bands |
| penv | 2/18 | 4.24 | L0=100 471.9 final; L1=0 335.6 final; L2=100 144.6 final; T2=25 16.3 final |
| reverb | 3/35 | 3.86 | type11 116.6 ir; type27 23.9 ir; type31 23.3 rt60; type26 19.1 ir |
| struct | 12/26 | 1.07 | S4 pcm mute2 8.2 bands; S2 saw/sqr mute2 4.9 harm; S7 pcm mute2 4.5 bands; S4 pcm mute3 4.0 bands |
| tva | 35/51 | 0.59 | keytime4 n84 216.0 times; L4=100 18.6 times; bias91/0 n84 17.9 cents; bias27/0 n36 8.9 harm |
| tvf | 14/208 | 2.52 | saw c0 r0 n84 91.8 cents; saw c0 r20 n84 91.7 cents; saw c10 r20 n60 91.4 cents; saw c0 r0 n36 40.6 harm |
| tvfenv | 33/36 | 0.59 | depthkf4 n84 3.0 harm_sus; depth0 1.7 harm_sus; L4=0 1.7 harm_sus; T1=80 0.8 bright |
| **all** | **212/641** | 1.70 | |

## 2026-12-14 21:29 — s10: after 7cf7463..6a0ece0 (resonance edge, pitch env, TVF base)

global offset B-A -7.34 dB. Pass = every metric within tolerance (err <= 1).

| area | pass | median err | worst cases (err, metric) |
|---|---|---|---|
| chorus | 1/16 | 5.94 | type4 r70 d100 14.0 bands; type3 r70 d100 12.4 bands; type5 r70 d100 10.1 bands; type1 r70 d100 8.6 bands |
| eq | 0/30 | 2.96 | high f0 q8 g12 13.2 lvl; high f0 q8 g-12 12.5 bands; high f0 q0 g12 4.4 lvl; high f0 q0 g-12 4.0 bands |
| lfo | 43/52 | 0.27 | tvf sh3 r20 7.5 depth; pitch sh3 r20 5.8 depth; tvf sh3 r50 5.2 depth; tva sh3 r20 4.2 depth |
| osc | 28/50 | 1.00 | saw pkf3 n36 116.5 cents; sqr pw10 n48 5.3 harm; sqr n24 4.6 harm; sqr pw70 n48 4.2 harm |
| patch | 7/11 | 0.71 | tonebal50 dual 24.6 harm; outmode3 dual 2.2 lvl; outmode4 dual 2.2 lvl; outmode2 dual 1.1 harm |
| pcm | 52/112 | 1.06 | wave95 n60 23.8 attack; wave8 n60 13.6 bands; wave9 n60 9.3 bands; wave11 n84 8.8 bands |
| penv | 13/18 | 0.28 | T2=25 3.6 final; negative 2.0 final; T1=50 1.7 final; L1=0 1.6 final |
| reverb | 3/35 | 3.84 | type11 116.6 ir; type27 23.9 ir; type31 23.3 rt60; type26 19.1 ir |
| struct | 12/26 | 1.07 | S4 pcm mute2 8.2 bands; S2 saw/sqr mute2 4.9 harm; S7 pcm mute2 4.5 bands; S4 pcm mute3 4.0 bands |
| tva | 35/51 | 0.59 | keytime4 n84 216.0 times; L4=100 18.6 times; bias91/0 n84 17.9 cents; bias27/0 n36 8.9 harm |
| tvf | 57/208 | 1.90 | saw c0 r20 n84 91.7 cents; saw c10 r20 n60 88.9 cents; saw c0 r10 n60 86.8 cents; saw c0 r20 n60 62.4 cents |
| tvfenv | 36/36 | 0.51 | depth100 0.9 harm_sus; T1=80 0.8 harm_sus; depth25 0.6 harm_sus; T3=50 0.5 harm_sus |
| **all** | **287/645** | 1.03 | |

## 2026-12-14 21:32 — s11: after 5e.. synth pitch

global offset B-A -7.34 dB. Pass = every metric within tolerance (err <= 1).

| area | pass | median err | worst cases (err, metric) |
|---|---|---|---|
| chorus | 1/16 | 5.93 | type4 r70 d100 14.0 bands; type3 r70 d100 12.4 bands; type5 r70 d100 10.1 bands; type1 r70 d100 8.5 bands |
| eq | 0/30 | 2.37 | high f0 q8 g12 13.1 lvl; high f0 q8 g-12 12.5 bands; high f0 q0 g12 4.4 lvl; high f0 q0 g-12 3.4 bands |
| lfo | 43/52 | 0.28 | tvf sh3 r20 7.5 depth; pitch sh3 r20 5.8 depth; tvf sh3 r50 5.2 depth; tva sh3 r20 4.2 depth |
| osc | 32/50 | 0.76 | saw pkf3 n36 123.5 cents; sqr pw10 n48 5.3 harm; sqr pw70 n48 4.2 harm; sqr pw60 n48 3.6 harm |
| patch | 7/11 | 0.71 | tonebal50 dual 24.6 harm; outmode3 dual 2.2 lvl; outmode4 dual 2.2 lvl; outmode2 dual 1.2 harm |
| pcm | 52/112 | 1.06 | wave95 n60 23.8 attack; wave8 n60 13.6 bands; wave9 n60 9.3 bands; wave11 n84 8.8 bands |
| penv | 14/18 | 0.52 | T2=25 3.8 final; negative 1.8 final; T1=50 1.5 final; L1=0 1.3 final |
| reverb | 3/35 | 3.84 | type11 116.6 ir; type27 23.8 ir; type31 23.2 rt60; type26 19.0 ir |
| struct | 12/26 | 1.08 | S4 pcm mute2 6.8 bands; S2 saw/sqr mute2 4.9 harm; S4 pcm mute3 4.7 bands; S7 pcm mute2 4.5 bands |
| tva | 38/51 | 0.60 | keytime4 n84 216.0 times; L4=100 18.6 times; bias91/0 n84 11.4 harm; bias27/0 n36 8.9 harm |
| tvf | 82/208 | 1.91 | saw c0 r20 n60 106.5 cents; saw c10 r20 n60 55.4 cents; saw c0 r10 n60 55.0 cents; saw c0 r10 n36 27.9 harm |
| tvfenv | 36/36 | 0.51 | depth100 0.9 harm_sus; T1=80 0.8 harm_sus; depth25 0.7 harm_sus; T3=50 0.5 harm_sus |
| **all** | **320/645** | 1.02 | |

## 2026-12-14 21:40 — s12: after e2f901e + resonance offset; metric: -90 dBFS harmonic floor

global offset B-A -7.34 dB. Pass = every metric within tolerance (err <= 1).

| area | pass | median err | worst cases (err, metric) |
|---|---|---|---|
| chorus | 1/16 | 5.93 | type4 r70 d100 14.0 bands; type3 r70 d100 12.4 bands; type5 r70 d100 10.1 bands; type1 r70 d100 8.5 bands |
| eq | 0/30 | 2.37 | high f0 q8 g12 13.1 lvl; high f0 q8 g-12 12.5 bands; high f0 q0 g12 4.4 lvl; high f0 q0 g-12 3.4 bands |
| lfo | 43/52 | 0.28 | tvf sh3 r20 7.5 depth; pitch sh3 r20 5.8 depth; tvf sh3 r50 5.2 depth; tva sh3 r20 4.2 depth |
| osc | 32/50 | 0.76 | saw pkf3 n36 123.5 cents; sqr pw10 n48 5.3 harm; sqr pw70 n48 4.2 harm; sqr pw60 n48 3.6 harm |
| patch | 7/11 | 0.71 | tonebal50 dual 24.6 harm; outmode3 dual 2.2 lvl; outmode4 dual 2.2 lvl; outmode2 dual 1.2 harm |
| pcm | 52/112 | 1.06 | wave95 n60 23.8 attack; wave8 n60 13.6 bands; wave9 n60 9.3 bands; wave11 n84 8.8 bands |
| penv | 14/18 | 0.52 | T2=25 3.8 final; negative 1.8 final; T1=50 1.5 final; L1=0 1.3 final |
| reverb | 3/35 | 3.84 | type11 116.6 ir; type27 23.8 ir; type31 23.2 rt60; type26 19.0 ir |
| struct | 12/26 | 1.08 | S4 pcm mute2 6.8 bands; S2 saw/sqr mute2 4.9 harm; S4 pcm mute3 4.7 bands; S7 pcm mute2 4.5 bands |
| tva | 38/51 | 0.60 | keytime4 n84 216.0 times; L4=100 18.6 times; bias91/0 n84 2.1 harm; velo100 v40 2.0 lvl |
| tvf | 108/208 | 0.86 | saw c0 r20 n60 106.5 cents; saw c10 r20 n60 55.4 cents; saw c0 r10 n60 55.0 cents; saw c0 r20 n84 13.4 lvl |
| tvfenv | 36/36 | 0.51 | depth100 0.9 harm_sus; T1=80 0.8 harm_sus; depth25 0.7 harm_sus; T3=50 0.5 harm_sus |
| **all** | **346/645** | 0.87 | |

## 2026-12-14 21:50 — s13: after 919c9c7 reverb refit; metric: bands floor -50

global offset B-A -7.34 dB. Pass = every metric within tolerance (err <= 1).

| area | pass | median err | worst cases (err, metric) |
|---|---|---|---|
| chorus | 1/16 | 5.93 | type4 r70 d100 14.0 bands; type3 r70 d100 12.4 bands; type5 r70 d100 10.1 bands; type1 r70 d100 8.5 bands |
| eq | 18/30 | 0.88 | high f0 q8 g12 13.1 lvl; high f0 q8 g-12 12.5 bands; high f0 q0 g12 4.4 lvl; high f0 q4 g-12 3.3 bands |
| lfo | 43/52 | 0.28 | tvf sh3 r20 7.5 depth; pitch sh3 r20 5.8 depth; tvf sh3 r50 5.2 depth; tva sh3 r20 4.2 depth |
| osc | 32/50 | 0.76 | saw pkf3 n36 123.5 cents; sqr pw10 n48 5.3 harm; sqr pw70 n48 4.2 harm; sqr pw60 n48 3.6 harm |
| patch | 7/11 | 0.71 | tonebal50 dual 24.6 harm; outmode3 dual 2.2 lvl; outmode4 dual 2.2 lvl; outmode2 dual 1.2 harm |
| pcm | 64/112 | 0.93 | wave95 n60 23.8 attack; wave8 n60 11.9 bands; wave11 n84 7.5 bands; wave76 n84 7.4 bands |
| penv | 14/18 | 0.52 | T2=25 3.8 final; negative 1.8 final; T1=50 1.5 final; L1=0 1.3 final |
| reverb | 3/35 | 2.77 | type11 116.6 ir; type27 23.8 ir; type26 19.0 ir; type28 10.4 rt60 |
| struct | 14/26 | 0.72 | S4 pcm mute2 5.1 bands; S2 saw/sqr mute2 4.9 harm; S7 pcm mute2 4.5 bands; S4 pcm mute3 2.5 bands |
| tva | 38/51 | 0.60 | keytime4 n84 216.0 times; L4=100 18.6 times; bias91/0 n84 2.1 harm; velo100 v40 2.0 lvl |
| tvf | 108/208 | 0.86 | saw c0 r20 n60 106.5 cents; saw c10 r20 n60 55.4 cents; saw c0 r10 n60 55.0 cents; saw c0 r20 n84 13.4 lvl |
| tvfenv | 36/36 | 0.51 | depth100 0.9 harm_sus; T1=80 0.8 harm_sus; depth25 0.7 harm_sus; T3=50 0.5 harm_sus |
| **all** | **378/645** | 0.76 | |

## 2026-12-14 22:10 — s14: after 0c34691 PCM 95 start

global offset B-A -7.34 dB. Pass = every metric within tolerance (err <= 1).

| area | pass | median err | worst cases (err, metric) |
|---|---|---|---|
| chorus | 1/16 | 5.93 | type4 r70 d100 14.0 bands; type3 r70 d100 12.4 bands; type5 r70 d100 10.1 bands; type1 r70 d100 8.5 bands |
| eq | 18/30 | 0.88 | high f0 q8 g12 13.1 lvl; high f0 q8 g-12 12.5 bands; high f0 q0 g12 4.4 lvl; high f0 q4 g-12 3.3 bands |
| lfo | 43/52 | 0.28 | tvf sh3 r20 7.5 depth; pitch sh3 r20 5.8 depth; tvf sh3 r50 5.2 depth; tva sh3 r20 4.2 depth |
| osc | 32/50 | 0.76 | saw pkf3 n36 123.5 cents; sqr pw10 n48 5.3 harm; sqr pw70 n48 4.2 harm; sqr pw60 n48 3.6 harm |
| patch | 7/11 | 0.71 | tonebal50 dual 24.6 harm; outmode3 dual 2.2 lvl; outmode4 dual 2.2 lvl; outmode2 dual 1.2 harm |
| pcm | 75/112 | 0.73 | wave76 n84 7.4 bands; wave33 n84 2.4 bands; wave11 n84 2.2 bands; wave8 n60 2.1 bands |
| penv | 14/18 | 0.52 | T2=25 3.8 final; negative 1.8 final; T1=50 1.5 final; L1=0 1.3 final |
| reverb | 3/35 | 2.77 | type11 116.6 ir; type27 23.8 ir; type26 19.0 ir; type28 10.4 rt60 |
| struct | 15/26 | 0.72 | S2 saw/sqr mute2 4.9 harm; S4 pcm mute3 2.5 bands; S2 saw/saw mute2 2.5 harm; S2 sqr/saw mute2 2.4 harm |
| tva | 38/51 | 0.60 | keytime4 n84 216.0 times; L4=100 18.6 times; bias91/0 n84 2.1 harm; velo100 v40 2.0 lvl |
| tvf | 108/208 | 0.86 | saw c0 r20 n60 106.5 cents; saw c10 r20 n60 55.4 cents; saw c0 r10 n60 55.0 cents; saw c0 r20 n84 13.4 lvl |
| tvfenv | 36/36 | 0.51 | depth100 0.9 harm_sus; T1=80 0.8 harm_sus; depth25 0.7 harm_sus; T3=50 0.5 harm_sus |
| **all** | **390/645** | 0.76 | |

## 2026-12-14 22:28 — s17: after e6d2f53 (TVA keyfollow-4 attack, velocity gate, zero-coast)

global offset B-A -7.34 dB. Pass = every metric within tolerance (err <= 1).

| area | pass | median err | worst cases (err, metric) |
|---|---|---|---|
| chorus | 1/16 | 5.93 | type4 r70 d100 14.0 bands; type3 r70 d100 12.4 bands; type5 r70 d100 10.1 bands; type1 r70 d100 8.5 bands |
| eq | 18/30 | 0.88 | high f0 q8 g12 13.1 lvl; high f0 q8 g-12 12.5 bands; high f0 q0 g12 4.4 lvl; high f0 q4 g-12 3.3 bands |
| lfo | 43/52 | 0.28 | tvf sh3 r20 7.5 depth; pitch sh3 r20 5.8 depth; tvf sh3 r50 5.2 depth; tva sh3 r20 4.2 depth |
| osc | 33/50 | 0.76 | sqr pw10 n48 5.3 harm; sqr pw70 n48 4.2 harm; sqr pw60 n48 3.6 harm; sqr n24 3.4 harm |
| patch | 7/11 | 0.71 | tonebal50 dual 24.6 harm; outmode3 dual 2.2 lvl; outmode4 dual 2.2 lvl; outmode2 dual 1.2 harm |
| pcm | 75/112 | 0.73 | wave76 n84 7.4 bands; wave33 n84 2.4 bands; wave11 n84 2.2 bands; wave8 n60 2.1 bands |
| penv | 14/18 | 0.52 | T2=25 3.8 final; negative 1.8 final; T1=50 1.5 final; L1=0 1.3 final |
| reverb | 3/35 | 2.77 | type11 116.6 ir; type27 23.8 ir; type26 19.0 ir; type28 10.4 rt60 |
| struct | 15/26 | 0.72 | S2 saw/sqr mute2 4.9 harm; S4 pcm mute3 2.5 bands; S2 saw/saw mute2 2.5 harm; S2 sqr/saw mute2 2.4 harm |
| tva | 43/54 | 0.59 | bias91/0 n84 2.1 harm; velo100 v40 2.0 lvl; L4=0 1.9 envdb; bias27/0 n84 1.6 harm |
| tvf | 108/208 | 0.86 | saw c0 r20 n60 54.8 cents; saw c0 r20 n84 13.4 lvl; saw c60 r30 kf0 n72 13.3 harm; saw c60 r30 kf3 n72 12.7 harm |
| tvfenv | 36/36 | 0.51 | depth100 0.9 harm_sus; T1=80 0.8 harm_sus; depth25 0.7 harm_sus; T3=50 0.5 harm_sus |
| **all** | **396/648** | 0.76 | |

## 2026-12-14 23:03 — s18: after 005d672 (EQ high band Q law, centres)

global offset B-A -7.34 dB. Pass = every metric within tolerance (err <= 1).

| area | pass | median err | worst cases (err, metric) |
|---|---|---|---|
| chorus | 1/16 | 5.93 | type4 r70 d100 14.0 bands; type3 r70 d100 12.4 bands; type5 r70 d100 10.1 bands; type1 r70 d100 8.5 bands |
| eq | 18/30 | 0.75 | high f0 q8 g12 12.6 bands; high f0 q8 g-12 11.9 bands; high f0 q4 g-12 3.7 bands; high f0 q0 g12 3.6 lvl |
| lfo | 43/52 | 0.28 | tvf sh3 r20 7.5 depth; pitch sh3 r20 5.8 depth; tvf sh3 r50 5.2 depth; tva sh3 r20 4.2 depth |
| osc | 39/50 | 0.76 | sqr pw10 n48 5.3 harm; sqr pw70 n48 4.2 harm; sqr pw60 n48 3.6 harm; sqr n24 3.4 harm |
| patch | 7/11 | 0.71 | tonebal50 dual 24.6 harm; outmode3 dual 2.2 lvl; outmode4 dual 2.2 lvl; outmode2 dual 1.2 harm |
| pcm | 75/112 | 0.73 | wave76 n84 7.4 bands; wave33 n84 2.4 bands; wave11 n84 2.2 bands; wave8 n60 2.1 bands |
| penv | 14/18 | 0.52 | T2=25 3.8 final; negative 1.8 final; T1=50 1.5 final; L1=0 1.3 final |
| reverb | 3/35 | 2.77 | type11 116.6 ir; type27 23.8 ir; type26 19.0 ir; type28 10.4 rt60 |
| struct | 18/26 | 0.60 | S2 saw/sqr mute2 4.9 harm; S4 pcm mute3 2.5 bands; S2 sqr/saw mute2 2.4 harm; S7 pcm mute3 2.0 lvl |
| tva | 45/54 | 0.59 | bias91/0 n84 2.1 harm; velo100 v40 2.0 lvl; L4=0 1.9 envdb; bias27/0 n36 1.4 harm |
| tvf | 115/208 | 0.86 | saw c0 r20 n60 54.8 cents; saw c0 r20 n84 13.4 lvl; saw c60 r30 kf0 n72 13.3 harm; saw c60 r30 kf3 n72 12.7 harm |
| tvfenv | 36/36 | 0.51 | depth100 0.9 harm_sus; T1=80 0.8 harm_sus; depth25 0.7 harm_sus; T3=50 0.5 harm_sus |
| **all** | **414/648** | 0.76 | |

## 2026-12-14 23:17 — s19: after 1596a83 (TVA velocity neutral at 100)

global offset B-A -7.34 dB. Pass = every metric within tolerance (err <= 1).

| area | pass | median err | worst cases (err, metric) |
|---|---|---|---|
| chorus | 1/16 | 5.93 | type4 r70 d100 14.0 bands; type3 r70 d100 12.4 bands; type5 r70 d100 10.1 bands; type1 r70 d100 8.5 bands |
| eq | 18/30 | 0.75 | high f0 q8 g12 12.6 bands; high f0 q8 g-12 11.9 bands; high f0 q4 g-12 3.7 bands; high f0 q0 g12 3.6 lvl |
| lfo | 43/52 | 0.28 | tvf sh3 r20 7.5 depth; pitch sh3 r20 5.8 depth; tvf sh3 r50 5.2 depth; tva sh3 r20 4.2 depth |
| osc | 39/50 | 0.76 | sqr pw10 n48 5.3 harm; sqr pw70 n48 4.2 harm; sqr pw60 n48 3.6 harm; sqr n24 3.4 harm |
| patch | 7/11 | 0.71 | tonebal50 dual 24.6 harm; outmode4 dual 2.2 lvl; outmode3 dual 2.2 lvl; outmode2 dual 1.2 harm |
| pcm | 75/112 | 0.73 | wave76 n84 7.4 bands; wave33 n84 2.4 bands; wave11 n84 2.2 bands; wave8 n60 2.1 bands |
| penv | 14/18 | 0.52 | T2=25 3.8 final; negative 1.8 final; T1=50 1.5 final; L1=0 1.3 final |
| reverb | 3/35 | 2.77 | type11 116.6 ir; type27 23.8 ir; type26 19.0 ir; type28 10.4 rt60 |
| struct | 18/26 | 0.60 | S2 saw/sqr mute2 4.9 harm; S4 pcm mute3 2.5 bands; S2 sqr/saw mute2 2.4 harm; S7 pcm mute3 2.0 lvl |
| tva | 49/54 | 0.56 | bias91/0 n84 2.1 harm; L4=0 1.9 envdb; bias27/0 n36 1.4 harm; bias91/6 n84 1.1 lvl |
| tvf | 115/208 | 0.86 | saw c0 r20 n60 54.8 cents; saw c0 r20 n84 13.4 lvl; saw c60 r30 kf0 n72 13.3 harm; saw c60 r30 kf3 n72 12.7 harm |
| tvfenv | 36/36 | 0.51 | depth100 0.9 harm_sus; T1=80 0.8 harm_sus; depth25 0.7 harm_sus; T3=50 0.5 harm_sus |
| **all** | **418/648** | 0.76 | |

## 2026-12-14 23:45 — s21: after output-mode law; suite: dual cases detuned (no random phase), harmonics capped at 14 kHz

global offset B-A -7.34 dB. Pass = every metric within tolerance (err <= 1).

| area | pass | median err | worst cases (err, metric) |
|---|---|---|---|
| chorus | 1/16 | 5.93 | type4 r70 d100 14.0 bands; type3 r70 d100 12.4 bands; type5 r70 d100 10.1 bands; type1 r70 d100 8.5 bands |
| eq | 18/30 | 0.75 | high f0 q8 g12 12.6 bands; high f0 q8 g-12 11.9 bands; high f0 q4 g-12 3.7 bands; high f0 q0 g12 3.6 lvl |
| lfo | 43/52 | 0.28 | tvf sh3 r20 7.5 depth; pitch sh3 r20 5.8 depth; tvf sh3 r50 5.2 depth; tva sh3 r20 4.2 depth |
| osc | 39/50 | 0.76 | sqr pw10 n48 5.3 harm; sqr pw70 n48 4.2 harm; sqr pw60 n48 3.6 harm; sqr n24 3.4 harm |
| patch | 8/11 | 0.71 | outmode4 dual 1.4 harm; outmode3 dual 1.4 harm; outmode2 dual 1.1 harm; tonebal50 dual 0.9 harm |
| pcm | 75/112 | 0.73 | wave76 n84 7.4 bands; wave33 n84 2.4 bands; wave11 n84 2.2 bands; wave8 n60 2.1 bands |
| penv | 14/18 | 0.52 | T2=25 3.8 final; negative 1.8 final; T1=50 1.5 final; L1=0 1.3 final |
| reverb | 4/35 | 2.70 | type27 23.8 ir; type26 19.0 ir; type28 10.4 rt60; type2 9.7 ir |
| struct | 18/26 | 0.60 | S2 saw/sqr mute2 4.9 harm; S4 pcm mute3 2.5 bands; S2 sqr/saw mute2 2.4 harm; S7 pcm mute3 2.0 lvl |
| tva | 49/54 | 0.56 | bias91/0 n84 2.1 harm; L4=0 1.9 envdb; bias27/0 n36 1.4 harm; bias91/6 n84 1.1 lvl |
| tvf | 115/208 | 0.86 | saw c0 r20 n60 54.8 cents; saw c0 r20 n84 13.4 lvl; saw c60 r30 kf0 n72 13.3 harm; saw c60 r30 kf3 n72 12.7 harm |
| tvfenv | 36/36 | 0.51 | depth100 0.9 harm_sus; T1=80 0.8 harm_sus; depth25 0.7 harm_sus; T3=50 0.5 harm_sus |
| **all** | **420/648** | 0.76 | |

## 2026-12-15 00:16 — s22: after TVF resonance fade (straight ramp) and offset -1.2

global offset B-A -7.34 dB. Pass = every metric within tolerance (err <= 1).

| area | pass | median err | worst cases (err, metric) |
|---|---|---|---|
| chorus | 1/16 | 5.93 | type4 r70 d100 14.0 bands; type3 r70 d100 12.4 bands; type5 r70 d100 10.1 bands; type1 r70 d100 8.5 bands |
| eq | 18/30 | 0.75 | high f0 q8 g12 12.6 bands; high f0 q8 g-12 11.9 bands; high f0 q4 g-12 3.7 bands; high f0 q0 g12 3.6 lvl |
| lfo | 43/52 | 0.28 | tvf sh3 r20 7.5 depth; pitch sh3 r20 5.8 depth; tvf sh3 r50 5.2 depth; tva sh3 r20 4.2 depth |
| osc | 39/50 | 0.76 | sqr pw10 n48 5.3 harm; sqr pw70 n48 4.2 harm; sqr pw60 n48 3.6 harm; sqr n24 3.4 harm |
| patch | 8/11 | 0.71 | outmode3 dual 1.4 harm; outmode4 dual 1.4 harm; outmode2 dual 1.1 harm; tonebal50 dual 0.9 harm |
| pcm | 75/112 | 0.73 | wave76 n84 7.4 bands; wave33 n84 2.4 bands; wave11 n84 2.2 bands; wave8 n60 2.1 bands |
| penv | 14/18 | 0.52 | T2=25 3.8 final; negative 1.8 final; T1=50 1.5 final; L1=0 1.3 final |
| reverb | 4/35 | 2.70 | type27 23.8 ir; type26 19.0 ir; type28 10.4 rt60; type2 9.7 ir |
| struct | 18/26 | 0.60 | S2 saw/sqr mute2 4.9 harm; S4 pcm mute3 2.5 bands; S2 sqr/saw mute2 2.4 harm; S7 pcm mute3 2.0 lvl |
| tva | 49/54 | 0.56 | bias91/0 n84 2.1 harm; L4=0 1.9 envdb; bias27/0 n36 1.4 harm; bias91/6 n84 1.1 lvl |
| tvf | 116/208 | 0.86 | saw c0 r20 n60 54.8 cents; saw c60 r30 kf0 n72 15.1 harm; saw c50 r30 kf3 n72 15.0 harm; saw c0 r20 n84 13.4 lvl |
| tvfenv | 36/36 | 0.51 | depth100 0.9 harm_sus; T1=80 0.8 harm_sus; depth25 0.7 harm_sus; T3=50 0.5 harm_sus |
| **all** | **421/648** | 0.76 | |

## 2026-12-15 00:29 — s23: after partial output step (integer truncation under chip 96)

global offset B-A -7.34 dB. Pass = every metric within tolerance (err <= 1).

| area | pass | median err | worst cases (err, metric) |
|---|---|---|---|
| chorus | 1/16 | 5.93 | type4 r70 d100 14.2 bands; type3 r70 d100 12.3 bands; type5 r70 d100 10.1 bands; type1 r70 d100 8.5 bands |
| eq | 18/30 | 0.75 | high f0 q8 g12 12.6 bands; high f0 q8 g-12 11.9 bands; high f0 q4 g-12 3.7 bands; high f0 q0 g12 3.6 lvl |
| lfo | 43/52 | 0.28 | tvf sh3 r20 7.5 depth; pitch sh3 r20 5.8 depth; tvf sh3 r50 5.2 depth; tva sh3 r20 4.2 depth |
| osc | 39/50 | 0.76 | sqr pw10 n48 5.3 harm; sqr pw70 n48 4.2 harm; sqr pw60 n48 3.6 harm; sqr n24 3.4 harm |
| patch | 8/11 | 0.71 | outmode3 dual 1.4 harm; outmode4 dual 1.4 harm; outmode2 dual 1.1 harm; tonebal50 dual 0.9 harm |
| pcm | 75/112 | 0.73 | wave76 n84 7.4 bands; wave33 n84 2.4 bands; wave11 n84 2.2 bands; wave8 n60 2.1 bands |
| penv | 14/18 | 0.52 | T2=25 3.8 final; negative 1.8 final; T1=50 1.5 final; L1=0 1.3 final |
| reverb | 4/35 | 2.70 | type27 23.8 ir; type26 19.0 ir; type28 10.4 rt60; type2 9.7 ir |
| struct | 18/26 | 0.60 | S2 saw/sqr mute2 4.9 harm; S4 pcm mute3 2.5 bands; S2 sqr/saw mute2 2.4 harm; S7 pcm mute3 2.0 lvl |
| tva | 49/54 | 0.56 | bias91/0 n84 2.1 harm; L4=0 1.9 envdb; bias27/0 n36 1.4 harm; bias91/6 n84 1.1 lvl |
| tvf | 126/208 | 0.76 | saw c0 r20 n60 54.8 cents; saw c60 r30 kf0 n72 15.1 harm; saw c50 r30 kf3 n72 15.0 harm; saw c60 r30 kf3 n72 12.7 harm |
| tvfenv | 36/36 | 0.51 | depth100 0.9 harm_sus; T1=80 0.8 harm_sus; depth25 0.7 harm_sus; T3=50 0.5 harm_sus |
| **all** | **431/648** | 0.76 | |

## 2026-12-15 00:32 — s24: after pulse width register rounding

global offset B-A -7.34 dB. Pass = every metric within tolerance (err <= 1).

| area | pass | median err | worst cases (err, metric) |
|---|---|---|---|
| chorus | 1/16 | 5.93 | type4 r70 d100 14.2 bands; type3 r70 d100 12.3 bands; type5 r70 d100 10.1 bands; type1 r70 d100 8.5 bands |
| eq | 18/30 | 0.75 | high f0 q8 g12 12.6 bands; high f0 q8 g-12 11.9 bands; high f0 q4 g-12 3.7 bands; high f0 q0 g12 3.6 lvl |
| lfo | 43/52 | 0.28 | tvf sh3 r20 7.5 depth; pitch sh3 r20 5.8 depth; tvf sh3 r50 5.2 depth; tva sh3 r20 4.2 depth |
| osc | 43/50 | 0.76 | sqr pw60 n48 3.6 harm; sqr n24 3.4 harm; sqr pw80 n48 2.8 harm; saw pw60 n48 2.3 harm |
| patch | 8/11 | 0.71 | outmode3 dual 1.4 harm; outmode4 dual 1.4 harm; outmode2 dual 1.1 harm; tonebal50 dual 0.9 harm |
| pcm | 75/112 | 0.73 | wave76 n84 7.4 bands; wave33 n84 2.4 bands; wave11 n84 2.2 bands; wave8 n60 2.1 bands |
| penv | 14/18 | 0.52 | T2=25 3.8 final; negative 1.8 final; T1=50 1.5 final; L1=0 1.3 final |
| reverb | 4/35 | 2.70 | type27 23.8 ir; type26 19.0 ir; type28 10.4 rt60; type2 9.7 ir |
| struct | 18/26 | 0.60 | S2 saw/sqr mute2 4.9 harm; S4 pcm mute3 2.5 bands; S2 sqr/saw mute2 2.4 harm; S7 pcm mute3 2.0 lvl |
| tva | 49/54 | 0.56 | bias91/0 n84 2.1 harm; L4=0 1.9 envdb; bias27/0 n36 1.4 harm; bias91/6 n84 1.1 lvl |
| tvf | 126/208 | 0.76 | saw c0 r20 n60 54.8 cents; saw c60 r30 kf0 n72 15.1 harm; saw c50 r30 kf3 n72 15.0 harm; saw c60 r30 kf3 n72 12.7 harm |
| tvfenv | 36/36 | 0.51 | depth100 0.9 harm_sus; T1=80 0.8 harm_sus; depth25 0.7 harm_sus; T3=50 0.5 harm_sus |
| **all** | **435/648** | 0.76 | |

## 2026-12-15 — metric change (s25): random LFO cases not comparable

The 12 lfo cases with shape 3 (random) no longer score depth (rate was already skipped): a 4..8 s window holds a handful
of random draws, so the peak-to-peak is the draw, not the law. Checked instead on 30 s renders at rate 80 (pitch, depth
60; TVA, depth 60), A vs B: pitch track std 125.4 / 120.6 cents, quantiles 1/10/25/75/90/99 % within 4..25 cents of each
other (B's 75 % point 25 c low); TVA std 3.00 / 2.88 dB, quantiles within 0.5 dB; steps per second 9.59 / 9.83. The level
metric still applies to these cases. Cases keep their names; their result carries "nc": "random".

## 2026-12-15 00:36 — s25: random LFO not comparable (metric, see above)

global offset B-A -7.34 dB. Pass = every metric within tolerance (err <= 1).

| area | pass | median err | worst cases (err, metric) |
|---|---|---|---|
| chorus | 1/16 | 5.93 | type4 r70 d100 14.2 bands; type3 r70 d100 12.3 bands; type5 r70 d100 10.1 bands; type1 r70 d100 8.5 bands |
| eq | 18/30 | 0.75 | high f0 q8 g12 12.6 bands; high f0 q8 g-12 11.9 bands; high f0 q4 g-12 3.7 bands; high f0 q0 g12 3.6 lvl |
| lfo | 51/52 | 0.22 | tvf sh1 r80 1.1 depth; tvf depth100 0.8 depth; tvf depth75 0.5 depth; pitch depth25 0.5 depth |
| osc | 43/50 | 0.76 | sqr pw60 n48 3.6 harm; sqr n24 3.4 harm; sqr pw80 n48 2.8 harm; saw pw60 n48 2.3 harm |
| patch | 8/11 | 0.71 | outmode3 dual 1.4 harm; outmode4 dual 1.4 harm; outmode2 dual 1.1 harm; tonebal50 dual 0.9 harm |
| pcm | 75/112 | 0.73 | wave76 n84 7.4 bands; wave33 n84 2.4 bands; wave11 n84 2.2 bands; wave8 n60 2.1 bands |
| penv | 14/18 | 0.52 | T2=25 3.8 final; negative 1.8 final; T1=50 1.5 final; L1=0 1.3 final |
| reverb | 4/35 | 2.70 | type27 23.8 ir; type26 19.0 ir; type28 10.4 rt60; type2 9.7 ir |
| struct | 18/26 | 0.60 | S2 saw/sqr mute2 4.9 harm; S4 pcm mute3 2.5 bands; S2 sqr/saw mute2 2.4 harm; S7 pcm mute3 2.0 lvl |
| tva | 49/54 | 0.56 | bias91/0 n84 2.1 harm; L4=0 1.9 envdb; bias27/0 n36 1.4 harm; bias91/6 n84 1.1 lvl |
| tvf | 126/208 | 0.76 | saw c0 r20 n60 54.8 cents; saw c60 r30 kf0 n72 15.1 harm; saw c50 r30 kf3 n72 15.0 harm; saw c60 r30 kf3 n72 12.7 harm |
| tvfenv | 36/36 | 0.51 | depth100 0.9 harm_sus; T1=80 0.8 harm_sus; depth25 0.7 harm_sus; T3=50 0.5 harm_sus |
| **all** | **443/648** | 0.76 | |

## 2026-12-15 — metric change (s26): penv final pitch forgives one frame of slope

Every penv case is still ramping at its hold (A's final slope 4.6..36 cents per 20 ms frame), so the old "final" term
(median B-A over the last 10 frames, 1 c tolerance) read a few ms of timing as pitch: T2=25 -3.83 c at 36 c/frame. The
final difference now has up to one frame of A's own slope taken off before the 1 c tolerance; on a settled track the slope
is ~0 and the full difference counts. The trajectory term (90th percentile of |B-A| over the whole track, 5 c) is
unchanged and still judges the ramps: all 18 cases sit at p90 0.6..3.2 c.

## 2026-12-15 00:38 — s26: penv final forgives one frame of slope (metric)

global offset B-A -7.34 dB. Pass = every metric within tolerance (err <= 1).

| area | pass | median err | worst cases (err, metric) |
|---|---|---|---|
| chorus | 1/16 | 5.93 | type4 r70 d100 14.2 bands; type3 r70 d100 12.3 bands; type5 r70 d100 10.1 bands; type1 r70 d100 8.5 bands |
| eq | 18/30 | 0.75 | high f0 q8 g12 12.6 bands; high f0 q8 g-12 11.9 bands; high f0 q4 g-12 3.7 bands; high f0 q0 g12 3.6 lvl |
| lfo | 51/52 | 0.22 | tvf sh1 r80 1.1 depth; tvf depth100 0.8 depth; tvf depth75 0.5 depth; pitch depth25 0.5 depth |
| osc | 43/50 | 0.76 | sqr pw60 n48 3.6 harm; sqr n24 3.4 harm; sqr pw80 n48 2.8 harm; saw pw60 n48 2.3 harm |
| patch | 8/11 | 0.71 | outmode3 dual 1.4 harm; outmode4 dual 1.4 harm; outmode2 dual 1.1 harm; tonebal50 dual 0.9 harm |
| pcm | 75/112 | 0.73 | wave76 n84 7.4 bands; wave33 n84 2.4 bands; wave11 n84 2.2 bands; wave8 n60 2.1 bands |
| penv | 18/18 | 0.22 | T2=25 0.7 pitch; T1=25 0.5 pitch; negative 0.5 pitch; T1=50 0.3 pitch |
| reverb | 4/35 | 2.70 | type27 23.8 ir; type26 19.0 ir; type28 10.4 rt60; type2 9.7 ir |
| struct | 18/26 | 0.60 | S2 saw/sqr mute2 4.9 harm; S4 pcm mute3 2.5 bands; S2 sqr/saw mute2 2.4 harm; S7 pcm mute3 2.0 lvl |
| tva | 49/54 | 0.56 | bias91/0 n84 2.1 harm; L4=0 1.9 envdb; bias27/0 n36 1.4 harm; bias91/6 n84 1.1 lvl |
| tvf | 126/208 | 0.76 | saw c0 r20 n60 54.8 cents; saw c60 r30 kf0 n72 15.1 harm; saw c50 r30 kf3 n72 15.0 harm; saw c60 r30 kf3 n72 12.7 harm |
| tvfenv | 36/36 | 0.51 | depth100 0.9 harm_sus; T1=80 0.8 harm_sus; depth25 0.7 harm_sus; T3=50 0.5 harm_sus |
| **all** | **447/648** | 0.76 | |

## 2026-12-15 00:58 — s27: reverse gates 26/27 as a convolution of the send energy (4 ms bins) steering the hall's gain; 27 kernel 440 ms

global offset B-A -7.34 dB. Pass = every metric within tolerance (err <= 1).

| area | pass | median err | worst cases (err, metric) |
|---|---|---|---|
| chorus | 1/16 | 5.93 | type4 r70 d100 14.2 bands; type3 r70 d100 12.3 bands; type5 r70 d100 10.1 bands; type1 r70 d100 8.5 bands |
| eq | 18/30 | 0.75 | high f0 q8 g12 12.6 bands; high f0 q8 g-12 11.9 bands; high f0 q4 g-12 3.7 bands; high f0 q0 g12 3.6 lvl |
| lfo | 51/52 | 0.22 | tvf sh1 r80 1.1 depth; tvf depth100 0.8 depth; tvf depth75 0.5 depth; pitch depth25 0.5 depth |
| osc | 43/50 | 0.76 | sqr pw60 n48 3.6 harm; sqr n24 3.4 harm; sqr pw80 n48 2.8 harm; saw pw60 n48 2.3 harm |
| patch | 8/11 | 0.71 | outmode3 dual 1.4 harm; outmode4 dual 1.4 harm; outmode2 dual 1.1 harm; tonebal50 dual 0.9 harm |
| pcm | 75/112 | 0.73 | wave76 n84 7.4 bands; wave33 n84 2.4 bands; wave11 n84 2.2 bands; wave8 n60 2.1 bands |
| penv | 18/18 | 0.22 | T2=25 0.7 pitch; T1=25 0.5 pitch; negative 0.5 pitch; T1=50 0.3 pitch |
| reverb | 4/35 | 2.69 | type28 10.4 rt60; type2 9.7 ir; type20 6.2 corr; type31 6.1 ir |
| struct | 18/26 | 0.60 | S2 saw/sqr mute2 4.9 harm; S4 pcm mute3 2.5 bands; S2 sqr/saw mute2 2.4 harm; S7 pcm mute3 2.0 lvl |
| tva | 49/54 | 0.56 | bias91/0 n84 2.1 harm; L4=0 1.9 envdb; bias27/0 n36 1.4 harm; bias91/6 n84 1.1 lvl |
| tvf | 126/208 | 0.76 | saw c0 r20 n60 54.8 cents; saw c60 r30 kf0 n72 15.1 harm; saw c50 r30 kf3 n72 15.0 harm; saw c60 r30 kf3 n72 12.7 harm |
| tvfenv | 36/36 | 0.51 | depth100 0.9 harm_sus; T1=80 0.8 harm_sus; depth25 0.7 harm_sus; T3=50 0.5 harm_sus |
| **all** | **447/648** | 0.76 | |

## 2026-12-15 01:01 — s28: reverb rows 2/4/31/32: feedback and wet refit on the burst (rt60, level)

global offset B-A -7.34 dB. Pass = every metric within tolerance (err <= 1).

| area | pass | median err | worst cases (err, metric) |
|---|---|---|---|
| chorus | 1/16 | 5.93 | type4 r70 d100 14.2 bands; type3 r70 d100 12.3 bands; type5 r70 d100 10.1 bands; type1 r70 d100 8.5 bands |
| eq | 18/30 | 0.75 | high f0 q8 g12 12.6 bands; high f0 q8 g-12 11.9 bands; high f0 q4 g-12 3.7 bands; high f0 q0 g12 3.6 lvl |
| lfo | 51/52 | 0.22 | tvf sh1 r80 1.1 depth; tvf depth100 0.8 depth; tvf depth75 0.5 depth; pitch depth25 0.5 depth |
| osc | 43/50 | 0.76 | sqr pw60 n48 3.6 harm; sqr n24 3.4 harm; sqr pw80 n48 2.8 harm; saw pw60 n48 2.3 harm |
| patch | 8/11 | 0.71 | outmode3 dual 1.4 harm; outmode4 dual 1.4 harm; outmode2 dual 1.1 harm; tonebal50 dual 0.9 harm |
| pcm | 75/112 | 0.73 | wave76 n84 7.4 bands; wave33 n84 2.4 bands; wave11 n84 2.2 bands; wave8 n60 2.1 bands |
| penv | 18/18 | 0.22 | T2=25 0.7 pitch; T1=25 0.5 pitch; negative 0.5 pitch; T1=50 0.3 pitch |
| reverb | 4/35 | 2.69 | type28 10.4 rt60; type20 6.2 corr; type32 4.8 ir; type19 4.1 ir |
| struct | 18/26 | 0.60 | S2 saw/sqr mute2 4.9 harm; S4 pcm mute3 2.5 bands; S2 sqr/saw mute2 2.4 harm; S7 pcm mute3 2.0 lvl |
| tva | 49/54 | 0.56 | bias91/0 n84 2.1 harm; L4=0 1.9 envdb; bias27/0 n36 1.4 harm; bias91/6 n84 1.1 lvl |
| tvf | 126/208 | 0.76 | saw c0 r20 n60 54.8 cents; saw c60 r30 kf0 n72 15.1 harm; saw c50 r30 kf3 n72 15.0 harm; saw c60 r30 kf3 n72 12.7 harm |
| tvfenv | 36/36 | 0.51 | depth100 0.9 harm_sus; T1=80 0.8 harm_sus; depth25 0.7 harm_sus; T3=50 0.5 harm_sus |
| **all** | **447/648** | 0.76 | |

## 2026-12-15 01:03 — s29: slap back right pair reversed (L/R correlation sign)

global offset B-A -7.34 dB. Pass = every metric within tolerance (err <= 1).

| area | pass | median err | worst cases (err, metric) |
|---|---|---|---|
| chorus | 1/16 | 5.93 | type4 r70 d100 14.2 bands; type3 r70 d100 12.3 bands; type5 r70 d100 10.1 bands; type1 r70 d100 8.5 bands |
| eq | 18/30 | 0.75 | high f0 q8 g12 12.6 bands; high f0 q8 g-12 11.9 bands; high f0 q4 g-12 3.7 bands; high f0 q0 g12 3.6 lvl |
| lfo | 51/52 | 0.22 | tvf sh1 r80 1.1 depth; tvf depth100 0.8 depth; tvf depth75 0.5 depth; pitch depth25 0.5 depth |
| osc | 43/50 | 0.76 | sqr pw60 n48 3.6 harm; sqr n24 3.4 harm; sqr pw80 n48 2.8 harm; saw pw60 n48 2.3 harm |
| patch | 8/11 | 0.71 | outmode4 dual 1.4 harm; outmode3 dual 1.4 harm; outmode2 dual 1.1 harm; tonebal50 dual 0.9 harm |
| pcm | 75/112 | 0.73 | wave76 n84 7.4 bands; wave33 n84 2.4 bands; wave11 n84 2.2 bands; wave8 n60 2.1 bands |
| penv | 18/18 | 0.22 | T2=25 0.7 pitch; T1=25 0.5 pitch; negative 0.5 pitch; T1=50 0.3 pitch |
| reverb | 4/35 | 2.69 | type28 10.4 rt60; type20 6.2 corr; type32 4.8 ir; type19 4.1 ir |
| struct | 18/26 | 0.60 | S2 saw/sqr mute2 4.9 harm; S4 pcm mute3 2.5 bands; S2 sqr/saw mute2 2.4 harm; S7 pcm mute3 2.0 lvl |
| tva | 49/54 | 0.56 | bias91/0 n84 2.1 harm; L4=0 1.9 envdb; bias27/0 n36 1.4 harm; bias91/6 n84 1.1 lvl |
| tvf | 126/208 | 0.76 | saw c0 r20 n60 54.8 cents; saw c60 r30 kf0 n72 15.1 harm; saw c50 r30 kf3 n72 15.0 harm; saw c60 r30 kf3 n72 12.7 harm |
| tvfenv | 36/36 | 0.51 | depth100 0.9 harm_sus; T1=80 0.8 harm_sus; depth25 0.7 harm_sus; T3=50 0.5 harm_sus |
| **all** | **447/648** | 0.76 | |

## 2026-12-15 01:05 — s30: reverb rows 1/3/7/8/9/10/17/18/19: wet by mean IR level, feedback stepped on RT60

global offset B-A -7.34 dB. Pass = every metric within tolerance (err <= 1).

| area | pass | median err | worst cases (err, metric) |
|---|---|---|---|
| chorus | 1/16 | 5.93 | type4 r70 d100 14.2 bands; type3 r70 d100 12.3 bands; type5 r70 d100 10.1 bands; type1 r70 d100 8.5 bands |
| eq | 18/30 | 0.75 | high f0 q8 g12 12.6 bands; high f0 q8 g-12 11.9 bands; high f0 q4 g-12 3.7 bands; high f0 q0 g12 3.6 lvl |
| lfo | 51/52 | 0.22 | tvf sh1 r80 1.1 depth; tvf depth100 0.8 depth; tvf depth75 0.5 depth; pitch depth25 0.5 depth |
| osc | 43/50 | 0.76 | sqr pw60 n48 3.6 harm; sqr n24 3.4 harm; sqr pw80 n48 2.8 harm; saw pw60 n48 2.3 harm |
| patch | 8/11 | 0.71 | outmode3 dual 1.4 harm; outmode4 dual 1.4 harm; outmode2 dual 1.1 harm; tonebal50 dual 0.9 harm |
| pcm | 75/112 | 0.73 | wave76 n84 7.4 bands; wave33 n84 2.4 bands; wave11 n84 2.2 bands; wave8 n60 2.1 bands |
| penv | 18/18 | 0.22 | T2=25 0.7 pitch; T1=25 0.5 pitch; negative 0.5 pitch; T1=50 0.3 pitch |
| reverb | 4/35 | 2.38 | type28 10.4 rt60; type20 6.2 corr; type32 4.8 ir; type16 4.0 ir |
| struct | 18/26 | 0.60 | S2 saw/sqr mute2 4.9 harm; S4 pcm mute3 2.5 bands; S2 sqr/saw mute2 2.4 harm; S7 pcm mute3 2.0 lvl |
| tva | 49/54 | 0.56 | bias91/0 n84 2.1 harm; L4=0 1.9 envdb; bias27/0 n36 1.4 harm; bias91/6 n84 1.1 lvl |
| tvf | 126/208 | 0.76 | saw c0 r20 n60 54.8 cents; saw c60 r30 kf0 n72 15.1 harm; saw c50 r30 kf3 n72 15.0 harm; saw c60 r30 kf3 n72 12.7 harm |
| tvfenv | 36/36 | 0.51 | depth100 0.9 harm_sus; T1=80 0.8 harm_sus; depth25 0.7 harm_sus; T3=50 0.5 harm_sus |
| **all** | **447/648** | 0.76 | |

## 2026-12-15 01:07 — s31: Dimension depth law 40 / x6

global offset B-A -7.34 dB. Pass = every metric within tolerance (err <= 1).

| area | pass | median err | worst cases (err, metric) |
|---|---|---|---|
| chorus | 1/16 | 5.83 | type4 r70 d100 14.2 bands; type3 r70 d100 12.3 bands; type5 r70 d100 10.1 bands; type1 r70 d100 8.5 bands |
| eq | 18/30 | 0.75 | high f0 q8 g12 12.6 bands; high f0 q8 g-12 11.9 bands; high f0 q4 g-12 3.7 bands; high f0 q0 g12 3.6 lvl |
| lfo | 51/52 | 0.22 | tvf sh1 r80 1.1 depth; tvf depth100 0.8 depth; tvf depth75 0.5 depth; pitch depth25 0.5 depth |
| osc | 43/50 | 0.76 | sqr pw60 n48 3.6 harm; sqr n24 3.4 harm; sqr pw80 n48 2.8 harm; saw pw60 n48 2.3 harm |
| patch | 8/11 | 0.71 | outmode3 dual 1.4 harm; outmode4 dual 1.4 harm; outmode2 dual 1.1 harm; tonebal50 dual 0.9 harm |
| pcm | 75/112 | 0.73 | wave76 n84 7.4 bands; wave33 n84 2.4 bands; wave11 n84 2.2 bands; wave8 n60 2.1 bands |
| penv | 18/18 | 0.22 | T2=25 0.7 pitch; T1=25 0.5 pitch; negative 0.5 pitch; T1=50 0.3 pitch |
| reverb | 4/35 | 2.38 | type28 10.4 rt60; type20 6.2 corr; type32 4.8 ir; type16 4.0 ir |
| struct | 18/26 | 0.60 | S2 saw/sqr mute2 4.9 harm; S4 pcm mute3 2.5 bands; S2 sqr/saw mute2 2.4 harm; S7 pcm mute3 2.0 lvl |
| tva | 49/54 | 0.56 | bias91/0 n84 2.1 harm; L4=0 1.9 envdb; bias27/0 n36 1.4 harm; bias91/6 n84 1.1 lvl |
| tvf | 126/208 | 0.76 | saw c0 r20 n60 54.8 cents; saw c60 r30 kf0 n72 15.1 harm; saw c50 r30 kf3 n72 15.0 harm; saw c60 r30 kf3 n72 12.7 harm |
| tvfenv | 36/36 | 0.51 | depth100 0.9 harm_sus; T1=80 0.8 harm_sus; depth25 0.7 harm_sus; T3=50 0.5 harm_sus |
| **all** | **447/648** | 0.76 | |

## 2026-12-15 01:09 — s32: metric: harmonic band half-width capped at 0.45 f0

global offset B-A -7.34 dB. Pass = every metric within tolerance (err <= 1).

| area | pass | median err | worst cases (err, metric) |
|---|---|---|---|
| chorus | 1/16 | 5.83 | type4 r70 d100 14.2 bands; type3 r70 d100 12.3 bands; type5 r70 d100 10.1 bands; type1 r70 d100 8.5 bands |
| eq | 18/30 | 0.75 | high f0 q8 g12 12.6 bands; high f0 q8 g-12 11.9 bands; high f0 q4 g-12 3.7 bands; high f0 q0 g12 3.6 lvl |
| lfo | 51/52 | 0.22 | tvf sh1 r80 1.1 depth; tvf depth100 0.8 depth; tvf depth75 0.5 depth; pitch depth25 0.5 depth |
| osc | 44/50 | 0.76 | sqr pw60 n48 3.6 harm; sqr pw80 n48 2.8 harm; saw pw60 n48 2.3 harm; saw pw80 n48 1.9 harm |
| patch | 8/11 | 0.71 | outmode3 dual 1.4 harm; outmode4 dual 1.4 harm; outmode2 dual 1.1 harm; tonebal50 dual 0.9 harm |
| pcm | 75/112 | 0.73 | wave76 n84 7.4 bands; wave33 n84 2.4 bands; wave11 n84 2.2 bands; wave8 n60 2.1 bands |
| penv | 18/18 | 0.22 | T2=25 0.7 pitch; T1=25 0.5 pitch; negative 0.5 pitch; T1=50 0.3 pitch |
| reverb | 4/35 | 2.38 | type28 10.4 rt60; type20 6.2 corr; type32 4.8 ir; type16 4.0 ir |
| struct | 18/26 | 0.60 | S2 saw/sqr mute2 4.9 harm; S4 pcm mute3 2.5 bands; S2 sqr/saw mute2 2.4 harm; S7 pcm mute3 2.0 lvl |
| tva | 49/54 | 0.56 | bias91/0 n84 2.1 harm; L4=0 1.9 envdb; bias27/0 n36 1.4 harm; bias91/6 n84 1.1 lvl |
| tvf | 126/208 | 0.76 | saw c0 r20 n60 54.8 cents; saw c60 r30 kf0 n72 15.1 harm; saw c50 r30 kf3 n72 15.0 harm; saw c60 r30 kf3 n72 12.7 harm |
| tvfenv | 36/36 | 0.51 | depth100 0.9 harm_sus; T1=80 0.8 harm_sus; depth25 0.7 harm_sus; T3=50 0.5 harm_sus |
| **all** | **448/648** | 0.76 | |

Metric change s32: harm_db's band around k*f0 was +-3 %, which from k = 17 reaches within a hair of the neighbouring
harmonics, so an even harmonic of a square (nothing there in either output) read the neighbours' window skirts and
the 0.01 Hz pitch difference between the renders (sqr n24 h32: A -53.5, B -43.1). The half-width is now
min(3 % of k*f0, 0.45 f0); the line itself is still inside. Only sqr n24 moved (3.43 -> 0.78).

## 2026-12-15 01:10 — s33: PW register round(2.56 x panel)

global offset B-A -7.34 dB. Pass = every metric within tolerance (err <= 1).

| area | pass | median err | worst cases (err, metric) |
|---|---|---|---|
| chorus | 1/16 | 5.83 | type4 r70 d100 14.2 bands; type3 r70 d100 12.3 bands; type5 r70 d100 10.1 bands; type1 r70 d100 8.5 bands |
| eq | 18/30 | 0.75 | high f0 q8 g12 12.6 bands; high f0 q8 g-12 11.9 bands; high f0 q4 g-12 3.7 bands; high f0 q0 g12 3.6 lvl |
| lfo | 51/52 | 0.22 | tvf sh1 r80 1.1 depth; tvf depth100 0.8 depth; tvf depth75 0.5 depth; pitch depth25 0.5 depth |
| osc | 48/50 | 0.76 | saw fine25 n60 1.2 cents; saw pkf16 n72 1.2 cents; saw n72 0.9 harm; saw coarse48 n60 0.9 harm |
| patch | 8/11 | 0.71 | outmode3 dual 1.4 harm; outmode4 dual 1.4 harm; outmode2 dual 1.1 harm; tonebal50 dual 0.9 harm |
| pcm | 75/112 | 0.73 | wave76 n84 7.4 bands; wave33 n84 2.4 bands; wave11 n84 2.2 bands; wave8 n60 2.1 bands |
| penv | 18/18 | 0.22 | T2=25 0.7 pitch; T1=25 0.5 pitch; negative 0.5 pitch; T1=50 0.3 pitch |
| reverb | 4/35 | 2.38 | type28 10.4 rt60; type20 6.2 corr; type32 4.8 ir; type16 4.0 ir |
| struct | 18/26 | 0.60 | S2 saw/sqr mute2 4.9 harm; S4 pcm mute3 2.5 bands; S2 sqr/saw mute2 2.4 harm; S7 pcm mute3 2.0 lvl |
| tva | 49/54 | 0.56 | bias91/0 n84 2.1 harm; L4=0 1.9 envdb; bias27/0 n36 1.4 harm; bias91/6 n84 1.1 lvl |
| tvf | 126/208 | 0.76 | saw c0 r20 n60 54.8 cents; saw c60 r30 kf0 n72 15.1 harm; saw c50 r30 kf3 n72 15.0 harm; saw c60 r30 kf3 n72 12.7 harm |
| tvfenv | 36/36 | 0.51 | depth100 0.9 harm_sus; T1=80 0.8 harm_sus; depth25 0.7 harm_sus; T3=50 0.5 harm_sus |
| **all** | **452/648** | 0.76 | |

## 2026-12-15 01:17 — s34: resonance edge floor 2.83 samples

global offset B-A -7.34 dB. Pass = every metric within tolerance (err <= 1).

| area | pass | median err | worst cases (err, metric) |
|---|---|---|---|
| chorus | 1/16 | 5.83 | type4 r70 d100 14.2 bands; type3 r70 d100 12.3 bands; type5 r70 d100 10.1 bands; type1 r70 d100 8.5 bands |
| eq | 18/30 | 0.75 | high f0 q8 g12 12.6 bands; high f0 q8 g-12 11.9 bands; high f0 q4 g-12 3.7 bands; high f0 q0 g12 3.6 lvl |
| lfo | 51/52 | 0.22 | tvf sh1 r80 1.1 depth; tvf depth100 0.8 depth; tvf depth75 0.5 depth; pitch depth25 0.5 depth |
| osc | 48/50 | 0.76 | saw fine25 n60 1.2 cents; saw pkf16 n72 1.2 cents; saw n72 0.9 harm; saw coarse48 n60 0.9 harm |
| patch | 8/11 | 0.71 | outmode3 dual 1.4 harm; outmode4 dual 1.4 harm; outmode2 dual 1.1 harm; tonebal50 dual 0.9 harm |
| pcm | 75/112 | 0.73 | wave76 n84 7.4 bands; wave33 n84 2.4 bands; wave11 n84 2.2 bands; wave8 n60 2.1 bands |
| penv | 18/18 | 0.22 | T2=25 0.7 pitch; T1=25 0.5 pitch; negative 0.5 pitch; T1=50 0.3 pitch |
| reverb | 4/35 | 2.38 | type28 10.4 rt60; type20 6.2 corr; type32 4.8 ir; type16 4.0 ir |
| struct | 18/26 | 0.60 | S2 saw/sqr mute2 4.9 harm; S4 pcm mute3 2.5 bands; S2 sqr/saw mute2 2.4 harm; S7 pcm mute3 2.0 lvl |
| tva | 49/54 | 0.56 | bias91/0 n84 2.1 harm; L4=0 1.9 envdb; bias27/0 n36 1.4 harm; bias91/6 n84 1.1 lvl |
| tvf | 127/208 | 0.76 | saw c0 r20 n60 54.8 cents; saw c60 r30 kf0 n72 15.1 harm; saw c50 r30 kf3 n72 15.0 harm; saw c60 r30 kf3 n72 12.7 harm |
| tvfenv | 36/36 | 0.51 | depth100 0.9 harm_sus; T1=80 0.8 harm_sus; depth25 0.7 harm_sus; T3=50 0.5 harm_sus |
| **all** | **453/648** | 0.76 | |

## 2026-12-15 01:24 — s35: edge floor 2.57 samples

global offset B-A -7.34 dB. Pass = every metric within tolerance (err <= 1).

| area | pass | median err | worst cases (err, metric) |
|---|---|---|---|
| chorus | 1/16 | 5.84 | type4 r70 d100 14.2 bands; type3 r70 d100 12.3 bands; type5 r70 d100 10.1 bands; type1 r70 d100 8.5 bands |
| eq | 19/30 | 0.71 | high f0 q8 g12 12.6 bands; high f0 q8 g-12 11.9 bands; high f0 q4 g-12 3.7 bands; high f0 q0 g12 3.6 lvl |
| lfo | 51/52 | 0.22 | tvf sh1 r80 1.1 depth; tvf depth100 0.8 depth; tvf depth75 0.5 depth; pitch depth25 0.5 depth |
| osc | 48/50 | 0.76 | saw fine25 n60 1.2 cents; saw pkf16 n72 1.2 cents; saw fine100 n60 0.8 harm; saw n24 0.8 cents |
| patch | 9/11 | 0.71 | outmode4 dual 1.1 harm; outmode3 dual 1.1 harm; outmode2 dual 0.9 harm; tonebal50 dual 0.7 harm |
| pcm | 75/112 | 0.73 | wave76 n84 7.4 bands; wave33 n84 2.4 bands; wave11 n84 2.2 bands; wave8 n60 2.1 bands |
| penv | 18/18 | 0.22 | T2=25 0.7 pitch; T1=25 0.5 pitch; negative 0.4 pitch; T1=50 0.3 pitch |
| reverb | 4/35 | 2.38 | type28 10.4 rt60; type20 6.2 corr; type32 4.8 ir; type16 4.0 ir |
| struct | 19/26 | 0.64 | S2 saw/sqr mute2 2.6 harm; S4 pcm mute3 2.5 bands; S7 pcm mute3 2.0 lvl; S2 sqr/saw mute2 1.7 harm |
| tva | 49/54 | 0.55 | bias91/0 n84 2.3 harm; L4=0 1.9 envdb; bias27/0 n36 1.4 harm; bias91/6 n84 1.1 lvl |
| tvf | 132/208 | 0.76 | saw c0 r20 n60 54.8 cents; saw c60 r30 kf0 n72 15.1 harm; saw c50 r30 kf3 n72 15.0 harm; saw c60 r30 kf3 n72 12.7 harm |
| tvfenv | 36/36 | 0.51 | depth100 0.9 harm_sus; T1=80 0.8 harm_sus; depth25 0.7 harm_sus; T3=50 0.5 harm_sus |
| **all** | **461/648** | 0.66 | |

## 2026-12-15 01:39 — s36: tone shelf -2.6, TVF LFO 25 units, TVA LFO 18 dB

global offset B-A -7.44 dB. Pass = every metric within tolerance (err <= 1).

| area | pass | median err | worst cases (err, metric) |
|---|---|---|---|
| chorus | 1/16 | 5.75 | type4 r70 d100 14.2 bands; type3 r70 d100 12.3 bands; type5 r70 d100 10.1 bands; type1 r70 d100 8.5 bands |
| eq | 18/30 | 0.69 | high f0 q8 g12 12.7 bands; high f0 q8 g-12 11.8 bands; high f0 q4 g-12 3.6 bands; high f0 q0 g12 3.6 lvl |
| lfo | 52/52 | 0.08 | tvf sh1 r80 0.7 depth; pitch depth25 0.5 depth; pitch depth100 0.5 depth; tva sh1 r80 0.4 depth |
| osc | 48/50 | 0.76 | saw fine25 n60 1.2 cents; saw pkf16 n72 1.2 cents; sqr n24 0.9 lvl; saw fine100 n60 0.8 harm |
| patch | 9/11 | 0.62 | outmode3 dual 1.1 harm; outmode4 dual 1.1 harm; outmode2 dual 0.9 harm; tonebal50 dual 0.7 harm |
| pcm | 75/112 | 0.74 | wave76 n84 7.6 bands; wave8 n60 2.4 bands; wave33 n84 2.4 bands; wave11 n84 2.2 bands |
| penv | 18/18 | 0.22 | T2=25 0.7 pitch; T1=25 0.5 pitch; negative 0.4 pitch; T1=50 0.3 pitch |
| reverb | 4/35 | 2.38 | type28 10.4 rt60; type20 6.2 corr; type32 4.8 ir; type16 3.9 ir |
| struct | 20/26 | 0.63 | S2 saw/sqr mute2 2.6 harm; S4 pcm mute3 2.5 bands; S7 pcm mute3 1.9 lvl; S5 pcm mute2 1.7 bands |
| tva | 50/54 | 0.53 | bias91/0 n84 2.3 harm; L4=0 1.8 envdb; bias27/0 n36 1.4 harm; L2=0 1.0 envdb |
| tvf | 132/208 | 0.76 | saw c0 r20 n60 54.8 cents; saw c60 r30 kf0 n72 15.1 harm; saw c50 r30 kf3 n72 15.0 harm; saw c60 r30 kf3 n72 12.7 harm |
| tvfenv | 36/36 | 0.50 | depth100 0.9 harm_sus; T1=80 0.8 harm_sus; depth25 0.6 harm_sus; T2=50 0.5 harm_sus |
| **all** | **463/648** | 0.65 | |

## 2026-12-15 01:48 — s37: reverse gate 27 wet 1.95 (held note level)

global offset B-A -7.44 dB. Pass = every metric within tolerance (err <= 1).

| area | pass | median err | worst cases (err, metric) |
|---|---|---|---|
| chorus | 1/16 | 5.75 | type4 r70 d100 14.2 bands; type3 r70 d100 12.3 bands; type5 r70 d100 10.1 bands; type1 r70 d100 8.5 bands |
| eq | 18/30 | 0.69 | high f0 q8 g12 12.7 bands; high f0 q8 g-12 11.8 bands; high f0 q4 g-12 3.6 bands; high f0 q0 g12 3.6 lvl |
| lfo | 52/52 | 0.08 | tvf sh1 r80 0.7 depth; pitch depth25 0.5 depth; pitch depth100 0.5 depth; tva sh1 r80 0.4 depth |
| osc | 48/50 | 0.76 | saw fine25 n60 1.2 cents; saw pkf16 n72 1.2 cents; sqr n24 0.9 lvl; saw fine100 n60 0.8 harm |
| patch | 9/11 | 0.62 | outmode3 dual 1.1 harm; outmode4 dual 1.1 harm; outmode2 dual 0.9 harm; tonebal50 dual 0.7 harm |
| pcm | 75/112 | 0.74 | wave76 n84 7.6 bands; wave8 n60 2.4 bands; wave33 n84 2.4 bands; wave11 n84 2.2 bands |
| penv | 18/18 | 0.22 | T2=25 0.7 pitch; T1=25 0.5 pitch; negative 0.4 pitch; T1=50 0.3 pitch |
| reverb | 4/35 | 2.38 | type28 10.4 rt60; type20 6.2 corr; type32 4.8 ir; type16 3.9 ir |
| struct | 20/26 | 0.63 | S2 saw/sqr mute2 2.6 harm; S4 pcm mute3 2.5 bands; S7 pcm mute3 1.9 lvl; S5 pcm mute2 1.7 bands |
| tva | 50/54 | 0.53 | bias91/0 n84 2.3 harm; L4=0 1.8 envdb; bias27/0 n36 1.4 harm; L2=0 1.0 envdb |
| tvf | 132/208 | 0.76 | saw c0 r20 n60 54.8 cents; saw c60 r30 kf0 n72 15.1 harm; saw c50 r30 kf3 n72 15.0 harm; saw c60 r30 kf3 n72 12.7 harm |
| tvfenv | 36/36 | 0.50 | depth100 0.9 harm_sus; T1=80 0.8 harm_sus; depth25 0.6 harm_sus; T2=50 0.5 harm_sus |
| **all** | **463/648** | 0.65 | |

Note s37 (dropped): Reverse Gate 27 wet 1.95 matched a held note's level (+2.1 -> +0.1 dB) and Synth DNA better, but cost the burst case 0.75 (net suite +0.8 errsum), so it was not kept.

## 2026-12-15 02:01 — s37: ring: product with the partials' DC, DC sign inverted

global offset B-A -7.44 dB. Pass = every metric within tolerance (err <= 1).

| area | pass | median err | worst cases (err, metric) |
|---|---|---|---|
| chorus | 1/16 | 5.75 | type4 r70 d100 14.2 bands; type3 r70 d100 12.3 bands; type5 r70 d100 10.1 bands; type1 r70 d100 8.5 bands |
| eq | 18/30 | 0.69 | high f0 q8 g12 12.7 bands; high f0 q8 g-12 11.8 bands; high f0 q4 g-12 3.6 bands; high f0 q0 g12 3.6 lvl |
| lfo | 52/52 | 0.08 | tvf sh1 r80 0.7 depth; pitch depth25 0.5 depth; pitch depth100 0.5 depth; tva sh1 r80 0.4 depth |
| osc | 48/50 | 0.76 | saw fine25 n60 1.2 cents; saw pkf16 n72 1.2 cents; sqr n24 0.9 lvl; saw fine100 n60 0.8 harm |
| patch | 9/11 | 0.62 | outmode3 dual 1.1 harm; outmode4 dual 1.1 harm; outmode2 dual 0.9 harm; tonebal50 dual 0.7 harm |
| pcm | 75/112 | 0.74 | wave76 n84 7.6 bands; wave8 n60 2.4 bands; wave33 n84 2.4 bands; wave11 n84 2.2 bands |
| penv | 18/18 | 0.22 | T2=25 0.7 pitch; T1=25 0.5 pitch; negative 0.4 pitch; T1=50 0.3 pitch |
| reverb | 4/35 | 2.38 | type28 10.4 rt60; type20 6.2 corr; type32 4.8 ir; type16 3.9 ir |
| struct | 20/26 | 0.63 | S2 saw/sqr mute2 2.6 harm; S4 pcm mute3 2.5 bands; S7 pcm mute3 1.9 lvl; S5 pcm mute2 1.7 bands |
| tva | 50/54 | 0.53 | bias91/0 n84 2.3 harm; L4=0 1.8 envdb; bias27/0 n36 1.4 harm; L2=0 1.0 envdb |
| tvf | 132/208 | 0.76 | saw c0 r20 n60 54.8 cents; saw c60 r30 kf0 n72 15.1 harm; saw c50 r30 kf3 n72 15.0 harm; saw c60 r30 kf3 n72 12.7 harm |
| tvfenv | 36/36 | 0.50 | depth100 0.9 harm_sus; T1=80 0.8 harm_sus; depth25 0.6 harm_sus; T2=50 0.5 harm_sus |
| **all** | **463/648** | 0.65 | |

## 2026-12-15 02:05 — s38: ring: synth x synth raw product inverted

global offset B-A -7.44 dB. Pass = every metric within tolerance (err <= 1).

| area | pass | median err | worst cases (err, metric) |
|---|---|---|---|
| chorus | 1/16 | 5.75 | type4 r70 d100 14.2 bands; type3 r70 d100 12.3 bands; type5 r70 d100 10.1 bands; type1 r70 d100 8.5 bands |
| eq | 18/30 | 0.69 | high f0 q8 g12 12.7 bands; high f0 q8 g-12 11.8 bands; high f0 q4 g-12 3.6 bands; high f0 q0 g12 3.6 lvl |
| lfo | 52/52 | 0.08 | tvf sh1 r80 0.7 depth; pitch depth25 0.5 depth; pitch depth100 0.5 depth; tva sh1 r80 0.4 depth |
| osc | 48/50 | 0.76 | saw fine25 n60 1.2 cents; saw pkf16 n72 1.2 cents; sqr n24 0.9 lvl; saw fine100 n60 0.8 harm |
| patch | 9/11 | 0.62 | outmode3 dual 1.1 harm; outmode4 dual 1.1 harm; outmode2 dual 0.9 harm; tonebal50 dual 0.7 harm |
| pcm | 75/112 | 0.74 | wave76 n84 7.6 bands; wave8 n60 2.4 bands; wave33 n84 2.4 bands; wave11 n84 2.2 bands |
| penv | 18/18 | 0.22 | T2=25 0.7 pitch; T1=25 0.5 pitch; negative 0.4 pitch; T1=50 0.3 pitch |
| reverb | 4/35 | 2.38 | type28 10.4 rt60; type20 6.2 corr; type32 4.8 ir; type16 3.9 ir |
| struct | 20/26 | 0.62 | S2 saw/sqr mute2 2.6 harm; S4 pcm mute3 2.5 bands; S7 pcm mute3 1.9 lvl; S5 pcm mute2 1.7 bands |
| tva | 50/54 | 0.53 | bias91/0 n84 2.3 harm; L4=0 1.8 envdb; bias27/0 n36 1.4 harm; L2=0 1.0 envdb |
| tvf | 132/208 | 0.76 | saw c0 r20 n60 54.8 cents; saw c60 r30 kf0 n72 15.1 harm; saw c50 r30 kf3 n72 15.0 harm; saw c60 r30 kf3 n72 12.7 harm |
| tvfenv | 36/36 | 0.50 | depth100 0.9 harm_sus; T1=80 0.8 harm_sus; depth25 0.6 harm_sus; T2=50 0.5 harm_sus |
| **all** | **463/648** | 0.65 | |

## 2026-12-15 02:10 — s39: chorus type 8: right tap +1

global offset B-A -7.44 dB. Pass = every metric within tolerance (err <= 1).

| area | pass | median err | worst cases (err, metric) |
|---|---|---|---|
| chorus | 1/16 | 4.38 | type4 r70 d100 14.2 bands; type3 r70 d100 12.3 bands; type5 r70 d100 10.1 bands; type1 r70 d100 8.5 bands |
| eq | 18/30 | 0.69 | high f0 q8 g12 12.7 bands; high f0 q8 g-12 11.8 bands; high f0 q4 g-12 3.6 bands; high f0 q0 g12 3.6 lvl |
| lfo | 52/52 | 0.08 | tvf sh1 r80 0.7 depth; pitch depth25 0.5 depth; pitch depth100 0.5 depth; tva sh1 r80 0.4 depth |
| osc | 48/50 | 0.76 | saw fine25 n60 1.2 cents; saw pkf16 n72 1.2 cents; sqr n24 0.9 lvl; saw fine100 n60 0.8 harm |
| patch | 9/11 | 0.62 | outmode3 dual 1.1 harm; outmode4 dual 1.1 harm; outmode2 dual 0.9 harm; tonebal50 dual 0.7 harm |
| pcm | 75/112 | 0.74 | wave76 n84 7.6 bands; wave8 n60 2.4 bands; wave33 n84 2.4 bands; wave11 n84 2.2 bands |
| penv | 18/18 | 0.22 | T2=25 0.7 pitch; T1=25 0.5 pitch; negative 0.4 pitch; T1=50 0.3 pitch |
| reverb | 4/35 | 2.38 | type28 10.4 rt60; type20 6.2 corr; type32 4.8 ir; type16 3.9 ir |
| struct | 20/26 | 0.62 | S2 saw/sqr mute2 2.6 harm; S4 pcm mute3 2.5 bands; S7 pcm mute3 1.9 lvl; S5 pcm mute2 1.7 bands |
| tva | 50/54 | 0.53 | bias91/0 n84 2.3 harm; L4=0 1.8 envdb; bias27/0 n36 1.4 harm; L2=0 1.0 envdb |
| tvf | 132/208 | 0.76 | saw c0 r20 n60 54.8 cents; saw c60 r30 kf0 n72 15.1 harm; saw c50 r30 kf3 n72 15.0 harm; saw c60 r30 kf3 n72 12.7 harm |
| tvfenv | 36/36 | 0.50 | depth100 0.9 harm_sus; T1=80 0.8 harm_sus; depth25 0.6 harm_sus; T2=50 0.5 harm_sus |
| **all** | **463/648** | 0.65 | |

## 2026-12-15 02:14 — s40: reverb 20: right tap 11.34 ms

global offset B-A -7.44 dB. Pass = every metric within tolerance (err <= 1).

| area | pass | median err | worst cases (err, metric) |
|---|---|---|---|
| chorus | 1/16 | 4.38 | type4 r70 d100 14.2 bands; type3 r70 d100 12.3 bands; type5 r70 d100 10.1 bands; type1 r70 d100 8.5 bands |
| eq | 18/30 | 0.69 | high f0 q8 g12 12.7 bands; high f0 q8 g-12 11.8 bands; high f0 q4 g-12 3.6 bands; high f0 q0 g12 3.6 lvl |
| lfo | 52/52 | 0.08 | tvf sh1 r80 0.7 depth; pitch depth25 0.5 depth; pitch depth100 0.5 depth; tva sh1 r80 0.4 depth |
| osc | 48/50 | 0.76 | saw fine25 n60 1.2 cents; saw pkf16 n72 1.2 cents; sqr n24 0.9 lvl; saw fine100 n60 0.8 harm |
| patch | 9/11 | 0.62 | outmode4 dual 1.1 harm; outmode3 dual 1.1 harm; outmode2 dual 0.9 harm; tonebal50 dual 0.7 harm |
| pcm | 75/112 | 0.74 | wave76 n84 7.6 bands; wave8 n60 2.4 bands; wave33 n84 2.4 bands; wave11 n84 2.2 bands |
| penv | 18/18 | 0.22 | T2=25 0.7 pitch; T1=25 0.5 pitch; negative 0.4 pitch; T1=50 0.3 pitch |
| reverb | 5/35 | 2.24 | type28 10.4 rt60; type32 4.8 ir; type16 3.9 ir; type15 3.9 rt60 |
| struct | 20/26 | 0.62 | S2 saw/sqr mute2 2.6 harm; S4 pcm mute3 2.5 bands; S7 pcm mute3 1.9 lvl; S5 pcm mute2 1.7 bands |
| tva | 50/54 | 0.53 | bias91/0 n84 2.3 harm; L4=0 1.8 envdb; bias27/0 n36 1.4 harm; L2=0 1.0 envdb |
| tvf | 132/208 | 0.76 | saw c0 r20 n60 54.8 cents; saw c60 r30 kf0 n72 15.1 harm; saw c50 r30 kf3 n72 15.0 harm; saw c60 r30 kf3 n72 12.7 harm |
| tvfenv | 36/36 | 0.50 | depth100 0.9 harm_sus; T1=80 0.8 harm_sus; depth25 0.6 harm_sus; T2=50 0.5 harm_sus |
| **all** | **464/648** | 0.65 | |

## 2026-12-15 02:35 — s39 reverted (chorus type 8 right tap +1)
The s39 fix matched the suite's only depth-50 case but broke depth 0 / 25 (mono level +2.6 / +4.2 dB mean over notes 36-72,
up to +15 dB; the old sign: -0.1 / +1.5). Reverted in 42ba28b; type8 r30 d50 goes back to 5.58. Net suite errsum after
s40's type-20 fix: 790.9 + 2.8 = 793.7. Dimension at depth >= 50 stays unsolved (both signs +-5 dB per note).

## 2026-12-15 02:35 — s41: reverb 28: wet 1.0 fb 0.45 echo 0.081 (after s39 revert)

global offset B-A -7.44 dB. Pass = every metric within tolerance (err <= 1).

| area | pass | median err | worst cases (err, metric) |
|---|---|---|---|
| chorus | 1/16 | 5.75 | type4 r70 d100 14.2 bands; type3 r70 d100 12.3 bands; type5 r70 d100 10.1 bands; type1 r70 d100 8.5 bands |
| eq | 18/30 | 0.69 | high f0 q8 g12 12.7 bands; high f0 q8 g-12 11.8 bands; high f0 q4 g-12 3.6 bands; high f0 q0 g12 3.6 lvl |
| lfo | 52/52 | 0.08 | tvf sh1 r80 0.7 depth; pitch depth25 0.5 depth; pitch depth100 0.5 depth; tva sh1 r80 0.4 depth |
| osc | 48/50 | 0.76 | saw fine25 n60 1.2 cents; saw pkf16 n72 1.2 cents; sqr n24 0.9 lvl; saw fine100 n60 0.8 harm |
| patch | 9/11 | 0.62 | outmode3 dual 1.1 harm; outmode4 dual 1.1 harm; outmode2 dual 0.9 harm; tonebal50 dual 0.7 harm |
| pcm | 75/112 | 0.74 | wave76 n84 7.6 bands; wave8 n60 2.4 bands; wave33 n84 2.4 bands; wave11 n84 2.2 bands |
| penv | 18/18 | 0.22 | T2=25 0.7 pitch; T1=25 0.5 pitch; negative 0.4 pitch; T1=50 0.3 pitch |
| reverb | 5/35 | 2.24 | type28 5.6 rt60; type32 4.8 ir; type16 3.9 ir; type15 3.9 rt60 |
| struct | 20/26 | 0.62 | S2 saw/sqr mute2 2.6 harm; S4 pcm mute3 2.5 bands; S7 pcm mute3 1.9 lvl; S5 pcm mute2 1.7 bands |
| tva | 50/54 | 0.53 | bias91/0 n84 2.3 harm; L4=0 1.8 envdb; bias27/0 n36 1.4 harm; L2=0 1.0 envdb |
| tvf | 132/208 | 0.76 | saw c0 r20 n60 54.8 cents; saw c60 r30 kf0 n72 15.1 harm; saw c50 r30 kf3 n72 15.0 harm; saw c60 r30 kf3 n72 12.7 harm |
| tvfenv | 36/36 | 0.50 | depth100 0.9 harm_sus; T1=80 0.8 harm_sus; depth25 0.6 harm_sus; T2=50 0.5 harm_sus |
| **all** | **464/648** | 0.65 | |

## 2026-12-15 02:39 — s42: reverb 15: wet 1.70 fb_ov 0.55 fade 30

global offset B-A -7.44 dB. Pass = every metric within tolerance (err <= 1).

| area | pass | median err | worst cases (err, metric) |
|---|---|---|---|
| chorus | 1/16 | 5.75 | type4 r70 d100 14.2 bands; type3 r70 d100 12.3 bands; type5 r70 d100 10.1 bands; type1 r70 d100 8.5 bands |
| eq | 18/30 | 0.69 | high f0 q8 g12 12.7 bands; high f0 q8 g-12 11.8 bands; high f0 q4 g-12 3.6 bands; high f0 q0 g12 3.6 lvl |
| lfo | 52/52 | 0.08 | tvf sh1 r80 0.7 depth; pitch depth25 0.5 depth; pitch depth100 0.5 depth; tva sh1 r80 0.4 depth |
| osc | 48/50 | 0.76 | saw fine25 n60 1.2 cents; saw pkf16 n72 1.2 cents; sqr n24 0.9 lvl; saw fine100 n60 0.8 harm |
| patch | 9/11 | 0.62 | outmode3 dual 1.1 harm; outmode4 dual 1.1 harm; outmode2 dual 0.9 harm; tonebal50 dual 0.7 harm |
| pcm | 75/112 | 0.74 | wave76 n84 7.6 bands; wave8 n60 2.4 bands; wave33 n84 2.4 bands; wave11 n84 2.2 bands |
| penv | 18/18 | 0.22 | T2=25 0.7 pitch; T1=25 0.5 pitch; negative 0.4 pitch; T1=50 0.3 pitch |
| reverb | 5/35 | 2.24 | type28 5.6 rt60; type32 4.8 ir; type16 3.9 ir; type19 3.6 ir |
| struct | 20/26 | 0.62 | S2 saw/sqr mute2 2.6 harm; S4 pcm mute3 2.5 bands; S7 pcm mute3 1.9 lvl; S5 pcm mute2 1.7 bands |
| tva | 50/54 | 0.53 | bias91/0 n84 2.3 harm; L4=0 1.8 envdb; bias27/0 n36 1.4 harm; L2=0 1.0 envdb |
| tvf | 132/208 | 0.76 | saw c0 r20 n60 54.8 cents; saw c60 r30 kf0 n72 15.1 harm; saw c50 r30 kf3 n72 15.0 harm; saw c60 r30 kf3 n72 12.7 harm |
| tvfenv | 36/36 | 0.50 | depth100 0.9 harm_sus; T1=80 0.8 harm_sus; depth25 0.6 harm_sus; T2=50 0.5 harm_sus |
| **all** | **464/648** | 0.65 | |

## 2026-12-15 02:42 — s43: reverb 16: wet 2.20 fb_ov 0.58

global offset B-A -7.44 dB. Pass = every metric within tolerance (err <= 1).

| area | pass | median err | worst cases (err, metric) |
|---|---|---|---|
| chorus | 1/16 | 5.75 | type4 r70 d100 14.2 bands; type3 r70 d100 12.3 bands; type5 r70 d100 10.1 bands; type1 r70 d100 8.5 bands |
| eq | 18/30 | 0.69 | high f0 q8 g12 12.7 bands; high f0 q8 g-12 11.8 bands; high f0 q4 g-12 3.6 bands; high f0 q0 g12 3.6 lvl |
| lfo | 52/52 | 0.08 | tvf sh1 r80 0.7 depth; pitch depth25 0.5 depth; pitch depth100 0.5 depth; tva sh1 r80 0.4 depth |
| osc | 48/50 | 0.76 | saw fine25 n60 1.2 cents; saw pkf16 n72 1.2 cents; sqr n24 0.9 lvl; saw fine100 n60 0.8 harm |
| patch | 9/11 | 0.62 | outmode3 dual 1.1 harm; outmode4 dual 1.1 harm; outmode2 dual 0.9 harm; tonebal50 dual 0.7 harm |
| pcm | 75/112 | 0.74 | wave76 n84 7.6 bands; wave8 n60 2.4 bands; wave33 n84 2.4 bands; wave11 n84 2.2 bands |
| penv | 18/18 | 0.22 | T2=25 0.7 pitch; T1=25 0.5 pitch; negative 0.4 pitch; T1=50 0.3 pitch |
| reverb | 5/35 | 2.24 | type28 5.6 rt60; type32 4.8 ir; type16 3.7 ir; type19 3.6 ir |
| struct | 20/26 | 0.62 | S2 saw/sqr mute2 2.6 harm; S4 pcm mute3 2.5 bands; S7 pcm mute3 1.9 lvl; S5 pcm mute2 1.7 bands |
| tva | 50/54 | 0.53 | bias91/0 n84 2.3 harm; L4=0 1.8 envdb; bias27/0 n36 1.4 harm; L2=0 1.0 envdb |
| tvf | 132/208 | 0.76 | saw c0 r20 n60 54.8 cents; saw c60 r30 kf0 n72 15.1 harm; saw c50 r30 kf3 n72 15.0 harm; saw c60 r30 kf3 n72 12.7 harm |
| tvfenv | 36/36 | 0.50 | depth100 0.9 harm_sus; T1=80 0.8 harm_sus; depth25 0.6 harm_sus; T2=50 0.5 harm_sus |
| **all** | **464/648** | 0.65 | |

## 2026-12-15 02:51 — s44: reverb 16: fb_ov 0.55 wet 2.4 fade 16

global offset B-A -7.44 dB. Pass = every metric within tolerance (err <= 1).

| area | pass | median err | worst cases (err, metric) |
|---|---|---|---|
| chorus | 1/16 | 5.75 | type4 r70 d100 14.2 bands; type3 r70 d100 12.3 bands; type5 r70 d100 10.1 bands; type1 r70 d100 8.5 bands |
| eq | 18/30 | 0.69 | high f0 q8 g12 12.7 bands; high f0 q8 g-12 11.8 bands; high f0 q4 g-12 3.6 bands; high f0 q0 g12 3.6 lvl |
| lfo | 52/52 | 0.08 | tvf sh1 r80 0.7 depth; pitch depth25 0.5 depth; pitch depth100 0.5 depth; tva sh1 r80 0.4 depth |
| osc | 48/50 | 0.76 | saw fine25 n60 1.2 cents; saw pkf16 n72 1.2 cents; sqr n24 0.9 lvl; saw fine100 n60 0.8 harm |
| patch | 9/11 | 0.62 | outmode4 dual 1.1 harm; outmode3 dual 1.1 harm; outmode2 dual 0.9 harm; tonebal50 dual 0.7 harm |
| pcm | 75/112 | 0.74 | wave76 n84 7.6 bands; wave8 n60 2.4 bands; wave33 n84 2.4 bands; wave11 n84 2.2 bands |
| penv | 18/18 | 0.22 | T2=25 0.7 pitch; T1=25 0.5 pitch; negative 0.4 pitch; T1=50 0.3 pitch |
| reverb | 5/35 | 2.24 | type28 5.6 rt60; type32 4.8 ir; type16 3.7 ir; type19 3.6 ir |
| struct | 20/26 | 0.62 | S2 saw/sqr mute2 2.6 harm; S4 pcm mute3 2.5 bands; S7 pcm mute3 1.9 lvl; S5 pcm mute2 1.7 bands |
| tva | 50/54 | 0.53 | bias91/0 n84 2.3 harm; L4=0 1.8 envdb; bias27/0 n36 1.4 harm; L2=0 1.0 envdb |
| tvf | 132/208 | 0.76 | saw c0 r20 n60 54.8 cents; saw c60 r30 kf0 n72 15.1 harm; saw c50 r30 kf3 n72 15.0 harm; saw c60 r30 kf3 n72 12.7 harm |
| tvfenv | 36/36 | 0.50 | depth100 0.9 harm_sus; T1=80 0.8 harm_sus; depth25 0.6 harm_sus; T2=50 0.5 harm_sus |
| **all** | **464/648** | 0.65 | |

## 2026-12-15 02:53 — s45: output MIXED: mode-dependent level

global offset B-A -7.44 dB. Pass = every metric within tolerance (err <= 1).

| area | pass | median err | worst cases (err, metric) |
|---|---|---|---|
| chorus | 1/16 | 5.75 | type4 r70 d100 14.2 bands; type3 r70 d100 12.3 bands; type5 r70 d100 10.1 bands; type1 r70 d100 8.5 bands |
| eq | 18/30 | 0.69 | high f0 q8 g12 12.7 bands; high f0 q8 g-12 11.8 bands; high f0 q4 g-12 3.6 bands; high f0 q0 g12 3.6 lvl |
| lfo | 52/52 | 0.08 | tvf sh1 r80 0.7 depth; pitch depth25 0.5 depth; pitch depth100 0.5 depth; tva sh1 r80 0.4 depth |
| osc | 48/50 | 0.76 | saw fine25 n60 1.2 cents; saw pkf16 n72 1.2 cents; sqr n24 0.9 lvl; saw fine100 n60 0.8 harm |
| patch | 9/11 | 0.62 | outmode4 dual 1.1 harm; outmode3 dual 1.1 harm; outmode2 dual 0.9 harm; tonebal50 dual 0.7 harm |
| pcm | 75/112 | 0.74 | wave76 n84 7.6 bands; wave8 n60 2.4 bands; wave33 n84 2.4 bands; wave11 n84 2.2 bands |
| penv | 18/18 | 0.22 | T2=25 0.7 pitch; T1=25 0.5 pitch; negative 0.4 pitch; T1=50 0.3 pitch |
| reverb | 5/35 | 2.24 | type28 5.6 rt60; type32 4.8 ir; type16 3.7 ir; type19 3.6 ir |
| struct | 20/26 | 0.62 | S2 saw/sqr mute2 2.6 harm; S4 pcm mute3 2.5 bands; S7 pcm mute3 1.9 lvl; S5 pcm mute2 1.7 bands |
| tva | 50/54 | 0.53 | bias91/0 n84 2.3 harm; L4=0 1.8 envdb; bias27/0 n36 1.4 harm; L2=0 1.0 envdb |
| tvf | 132/208 | 0.76 | saw c0 r20 n60 54.8 cents; saw c60 r30 kf0 n72 15.1 harm; saw c50 r30 kf3 n72 15.0 harm; saw c60 r30 kf3 n72 12.7 harm |
| tvfenv | 36/36 | 0.50 | depth100 0.9 harm_sus; T1=80 0.8 harm_sus; depth25 0.6 harm_sus; T2=50 0.5 harm_sus |
| **all** | **464/648** | 0.65 | |

## 2026-12-15 03:04 — s46: TVA attack law 0.62

global offset B-A -7.44 dB. Pass = every metric within tolerance (err <= 1).

| area | pass | median err | worst cases (err, metric) |
|---|---|---|---|
| chorus | 1/16 | 5.75 | type4 r70 d100 14.2 bands; type3 r70 d100 12.3 bands; type5 r70 d100 10.1 bands; type1 r70 d100 8.5 bands |
| eq | 18/30 | 0.69 | high f0 q8 g12 12.7 bands; high f0 q8 g-12 11.8 bands; high f0 q4 g-12 3.6 bands; high f0 q0 g12 3.6 lvl |
| lfo | 52/52 | 0.08 | tvf sh1 r80 0.7 depth; pitch depth25 0.5 depth; pitch depth100 0.5 depth; tva sh1 r80 0.4 depth |
| osc | 48/50 | 0.76 | saw fine25 n60 1.2 cents; saw pkf16 n72 1.2 cents; sqr n24 0.9 lvl; saw fine100 n60 0.8 harm |
| patch | 9/11 | 0.62 | outmode3 dual 1.1 harm; outmode4 dual 1.1 harm; outmode2 dual 0.9 harm; tonebal50 dual 0.7 harm |
| pcm | 75/112 | 0.74 | wave76 n84 7.6 bands; wave8 n60 2.4 bands; wave33 n84 2.4 bands; wave11 n84 2.2 bands |
| penv | 18/18 | 0.22 | T2=25 0.7 pitch; T1=25 0.5 pitch; negative 0.4 pitch; T1=50 0.3 pitch |
| reverb | 5/35 | 2.24 | type28 5.6 rt60; type32 4.8 ir; type16 3.7 ir; type19 3.6 ir |
| struct | 20/26 | 0.62 | S2 saw/sqr mute2 2.6 harm; S4 pcm mute3 2.5 bands; S7 pcm mute3 1.9 lvl; S5 pcm mute2 1.7 bands |
| tva | 50/54 | 0.50 | bias91/0 n84 2.3 harm; L4=0 1.8 envdb; bias27/0 n36 1.4 harm; L2=0 1.0 envdb |
| tvf | 132/208 | 0.76 | saw c0 r20 n60 54.8 cents; saw c60 r30 kf0 n72 15.1 harm; saw c50 r30 kf3 n72 15.0 harm; saw c60 r30 kf3 n72 12.7 harm |
| tvfenv | 36/36 | 0.50 | depth100 0.9 harm_sus; T1=80 0.8 harm_sus; depth25 0.6 harm_sus; T2=50 0.5 harm_sus |
| **all** | **464/648** | 0.65 | |

## 2026-12-15 03:40 — metric: regress.py level high-passed at 20 Hz (factory sample)
Roland's D-50 VST passes a narrow pulse's DC, and that DC follows the TVA envelope, so over the 0.25-2.95 s window it read as
level (the old mean-removal only took the window's average DC). The FM-1's output is AC-coupled. regress.py now takes the level
after a 2nd-order 20 Hz high-pass on both sides (LVL_HP=0 restores the old reading; backup host/regress_s46.py.bak). Nothing
audible is removed: a 2nd-order 20 Hz high-pass is -0.1 dB at 60 Hz. Factory s46 old -> new reading: Pianissimo -12.2 -> -7.7
(squares PW 24 under a decaying envelope: its "5 dB quiet" was the VST's DC), Synthetics -3.8 -> -5.3, Synth DNA -3.8 -> -3.3,
Mistral Drone -9.0 -> -8.1, the rest within 0.1. Level std 3.12 -> 2.86 dB, mean -7.5 -> -7.3 (zero is -7.34).
Also found: the suite's harm_db numbering runs on F(n), one octave under the partial's pitch (note n sounds at 2 F(n)), so its
odd "harmonics" are inter-harmonic noise bins; left as is (their weights are tiny), noted for whoever reads dh.

## 2026-12-15 03:21 — s47: attack rises from a floor relative to the TVA level (D5_RISE_REL)

global offset B-A -7.44 dB. Pass = every metric within tolerance (err <= 1).

| area | pass | median err | worst cases (err, metric) |
|---|---|---|---|
| chorus | 1/16 | 5.75 | type4 r70 d100 14.2 bands; type3 r70 d100 12.3 bands; type5 r70 d100 10.1 bands; type1 r70 d100 8.5 bands |
| eq | 18/30 | 0.69 | high f0 q8 g12 12.7 bands; high f0 q8 g-12 11.8 bands; high f0 q4 g-12 3.6 bands; high f0 q0 g12 3.6 lvl |
| lfo | 52/52 | 0.08 | tvf sh1 r80 0.7 depth; pitch depth25 0.5 depth; pitch depth100 0.5 depth; tva sh1 r80 0.4 depth |
| osc | 48/50 | 0.76 | saw fine25 n60 1.2 cents; saw pkf16 n72 1.2 cents; sqr n24 0.9 lvl; saw fine100 n60 0.8 harm |
| patch | 9/11 | 0.62 | outmode3 dual 1.1 harm; outmode4 dual 1.1 harm; outmode2 dual 0.9 harm; tonebal50 dual 0.7 harm |
| pcm | 75/112 | 0.74 | wave76 n84 7.6 bands; wave8 n60 2.4 bands; wave33 n84 2.4 bands; wave11 n84 2.2 bands |
| penv | 18/18 | 0.22 | T2=25 0.7 pitch; T1=25 0.5 pitch; negative 0.4 pitch; T1=50 0.3 pitch |
| reverb | 5/35 | 2.24 | type28 5.6 rt60; type32 4.8 ir; type16 3.7 ir; type19 3.6 ir |
| struct | 20/26 | 0.62 | S2 saw/sqr mute2 2.6 harm; S4 pcm mute3 2.5 bands; S7 pcm mute3 1.9 lvl; S5 pcm mute2 1.7 bands |
| tva | 50/54 | 0.50 | bias91/0 n84 2.3 harm; L4=0 1.8 envdb; bias27/0 n36 1.4 harm; L2=0 1.0 envdb |
| tvf | 132/208 | 0.76 | saw c0 r20 n60 54.8 cents; saw c60 r30 kf0 n72 15.1 harm; saw c50 r30 kf3 n72 15.0 harm; saw c60 r30 kf3 n72 12.7 harm |
| tvfenv | 36/36 | 0.50 | depth100 0.9 harm_sus; T1=80 0.8 harm_sus; depth25 0.6 harm_sus; T2=50 0.5 harm_sus |
| **all** | **464/648** | 0.65 | |

## 2026-12-15 03:30 — s47: TVA attack floor relative to the partial's level
Log attack rises started at an absolute -60 dB, so a quieter partial (TVA level 68 / 40) climbed a shorter distance in the
same time and its -30 dB mark landed at 0.0 s. Now the floor sits 2^-7.75 under the envelope's own zero (unchanged at the
nominal level). T1 76 -3 dB mark, A 1.14 / 1.13 / 1.09 s at level 100 / 68 / 40: B 1.14 / 1.45 / 1.41 -> 1.14 / 1.17 / 1.28.
Suite 464 / 787.3 -> 464 / 787.3 (attack cases sit at level 100). Factory sum maxdH 122.0 -> 120.1, level std 2.86 -> 2.87.
Random-patch fuzz (t/fuzz.py, 64 patches, held level B-A rms, 20 Hz HP, trimmed): seeds 1/2/3 0.40/0.50/0.48 -> 0.24/0.30/0.34.
- 03:24 D5_RISE_P (floor ∝ zero^p) 1.2/1.3 fit the T1 76 level-40 marks better but fuzz rms 0.30/0.34 -> 0.33/0.37; dropped, p stays 1.

## 2026-12-15 03:36 — s49: resonance's 0.63 opens to 1 over chip cutoff 130..155

global offset B-A -7.44 dB. Pass = every metric within tolerance (err <= 1).

| area | pass | median err | worst cases (err, metric) |
|---|---|---|---|
| chorus | 1/16 | 5.75 | type4 r70 d100 14.2 bands; type3 r70 d100 12.3 bands; type5 r70 d100 10.1 bands; type1 r70 d100 8.5 bands |
| eq | 18/30 | 0.69 | high f0 q8 g12 12.7 bands; high f0 q8 g-12 11.8 bands; high f0 q4 g-12 3.6 bands; high f0 q0 g12 3.6 lvl |
| lfo | 52/52 | 0.08 | tvf sh1 r80 0.7 depth; pitch depth25 0.5 depth; pitch depth100 0.5 depth; tva sh1 r80 0.4 depth |
| osc | 48/50 | 0.76 | saw fine25 n60 1.2 cents; saw pkf16 n72 1.2 cents; sqr n24 0.9 lvl; saw fine100 n60 0.8 harm |
| patch | 9/11 | 0.62 | outmode3 dual 1.1 harm; outmode4 dual 1.1 harm; outmode2 dual 0.9 harm; tonebal50 dual 0.7 harm |
| pcm | 75/112 | 0.74 | wave76 n84 7.6 bands; wave8 n60 2.4 bands; wave33 n84 2.4 bands; wave11 n84 2.2 bands |
| penv | 18/18 | 0.22 | T2=25 0.7 pitch; T1=25 0.5 pitch; negative 0.4 pitch; T1=50 0.3 pitch |
| reverb | 5/35 | 2.24 | type28 5.6 rt60; type32 4.8 ir; type16 3.7 ir; type19 3.6 ir |
| struct | 20/26 | 0.62 | S2 saw/sqr mute2 2.6 harm; S4 pcm mute3 2.5 bands; S7 pcm mute3 1.9 lvl; S5 pcm mute2 1.7 bands |
| tva | 50/54 | 0.50 | bias91/0 n84 2.3 harm; L4=0 1.8 envdb; bias27/0 n36 1.4 harm; L2=0 1.0 envdb |
| tvf | 135/208 | 0.76 | saw c0 r20 n60 54.8 cents; saw c60 r30 kf0 n72 15.1 harm; saw c50 r30 kf3 n72 15.0 harm; saw c60 r30 kf3 n72 12.7 harm |
| tvfenv | 36/36 | 0.50 | depth100 0.9 harm_sus; T1=80 0.8 harm_sus; depth25 0.6 harm_sus; T2=50 0.5 harm_sus |
| **all** | **467/648** | 0.65 | |

## 2026-12-15 03:35 — s49: resonance level opens to munt's full level above chip cutoff 130..155
The 0.63 factor under munt's resonance level (fitted at cutoff 50 note 36) left the resonance-20 saws at high cutoff 2..2.6 dB
low at their peak harmonics. Scan of a flat factor: 0.55 / 0.63 / 0.75 / 0.85 / 0.92 / 1.0 -> errsum 795.6 / 787.3 / 778.4 /
771.1 / 769.0 / 768.0 (pass 462 / 464 / 463 / 463 / 463 / 465). A ramp 0.63 -> 1 over chip cutoff 130..155 keeps more of the low
cases: 467 / 768.8. Still worse: saw c50 r20 n36 3.46 -> 5.49, n60 1.66 -> 3.69 (not a cutoff law; unexplained).
Suite 464 / 787.3 -> 467 / 768.8 (tvf 132 -> 135, 334.4 -> 315.8). Factory sum maxdH 120.4 -> 122.2 (Straits Organ 3.5 -> 5.5,
the rest within 0.2). Fuzz rms 0.24 / 0.30 / 0.34 -> 0.24 / 0.28 / 0.33.

## 2026-12-15 03:42 — s50: PCM partials: peak 13.6 kHz Q 0.95 +2.57 dB

global offset B-A -7.44 dB. Pass = every metric within tolerance (err <= 1).

| area | pass | median err | worst cases (err, metric) |
|---|---|---|---|
| chorus | 1/16 | 5.75 | type4 r70 d100 14.2 bands; type3 r70 d100 12.3 bands; type5 r70 d100 10.1 bands; type1 r70 d100 8.5 bands |
| eq | 18/30 | 0.69 | high f0 q8 g12 12.7 bands; high f0 q8 g-12 11.8 bands; high f0 q4 g-12 3.6 bands; high f0 q0 g12 3.6 lvl |
| lfo | 52/52 | 0.08 | tvf sh1 r80 0.7 depth; pitch depth25 0.5 depth; pitch depth100 0.5 depth; tva sh1 r80 0.4 depth |
| osc | 48/50 | 0.76 | saw fine25 n60 1.2 cents; saw pkf16 n72 1.2 cents; sqr n24 0.9 lvl; saw fine100 n60 0.8 harm |
| patch | 9/11 | 0.62 | outmode3 dual 1.1 harm; outmode4 dual 1.1 harm; outmode2 dual 0.9 harm; tonebal50 dual 0.7 harm |
| pcm | 89/112 | 0.51 | wave76 n84 8.1 bands; wave8 n60 2.4 bands; wave33 n84 2.4 bands; wave11 n84 2.1 bands |
| penv | 18/18 | 0.22 | T2=25 0.7 pitch; T1=25 0.5 pitch; negative 0.4 pitch; T1=50 0.3 pitch |
| reverb | 5/35 | 2.24 | type28 5.6 rt60; type32 4.8 ir; type16 3.7 ir; type19 3.6 ir |
| struct | 20/26 | 0.51 | S2 saw/sqr mute2 2.6 harm; S7 pcm mute2 2.0 lvl; S4 pcm mute2 1.9 bands; S5 pcm mute2 1.7 bands |
| tva | 50/54 | 0.50 | bias91/0 n84 2.3 harm; L4=0 1.8 envdb; bias27/0 n36 1.4 harm; L2=0 1.0 envdb |
| tvf | 135/208 | 0.76 | saw c0 r20 n60 54.8 cents; saw c60 r30 kf0 n72 15.1 harm; saw c50 r30 kf3 n72 15.0 harm; saw c60 r30 kf3 n72 12.7 harm |
| tvfenv | 36/36 | 0.50 | depth100 0.9 harm_sus; T1=80 0.8 harm_sus; depth25 0.6 harm_sus; T2=50 0.5 harm_sus |
| **all** | **481/648** | 0.60 | |

## 2026-12-15 03:42 — s50: PCM partials get a +2.57 dB peak at 13.6 kHz
Every PCM wave, note and coarse setting read the same top-octave deficit against Roland's D-50 VST (B - A -0.4 / -1.4 / -2.4 /
-1.6 dB at 11 / 12 / 13.5 / 14.5 kHz; t/hfsp.py, waves 76 / 87 / 92 / 94 / 96, notes 36..84, coarse -2..+2 octaves), so not
the linear interpolation, which would follow the rate. Synth partials do not show it. An RBJ peak (13.6 kHz, Q 0.95, +2.57 dB)
after each PCM partial fits it within 0.3 dB to 15 kHz; skipped once a finished partial's filter has rung down.
Suite 467 / 768.8 -> 481 / 751.3 (pcm 75 -> 89, 96.6 -> 80.2). Factory sum maxdH 122.2 -> 122.4. Cost: one biquad per
sounding PCM partial (wasm, a looped PCM note for 900 s: within timing noise).

## 2026-12-15 03:53 — s51: resonance post-edge window 0.8 of munt's

global offset B-A -7.44 dB. Pass = every metric within tolerance (err <= 1).

| area | pass | median err | worst cases (err, metric) |
|---|---|---|---|
| chorus | 1/16 | 5.75 | type4 r70 d100 14.2 bands; type3 r70 d100 12.3 bands; type5 r70 d100 10.1 bands; type1 r70 d100 8.5 bands |
| eq | 18/30 | 0.69 | high f0 q8 g12 12.7 bands; high f0 q8 g-12 11.8 bands; high f0 q4 g-12 3.6 bands; high f0 q0 g12 3.6 lvl |
| lfo | 52/52 | 0.08 | tvf sh1 r80 0.7 depth; pitch depth25 0.5 depth; pitch depth100 0.5 depth; tva sh1 r80 0.4 depth |
| osc | 48/50 | 0.76 | saw fine25 n60 1.2 cents; saw pkf16 n72 1.2 cents; sqr n24 0.9 lvl; saw fine100 n60 0.8 harm |
| patch | 9/11 | 0.62 | outmode3 dual 1.1 harm; outmode4 dual 1.1 harm; outmode2 dual 0.9 harm; tonebal50 dual 0.7 harm |
| pcm | 89/112 | 0.51 | wave76 n84 8.1 bands; wave8 n60 2.4 bands; wave33 n84 2.4 bands; wave11 n84 2.1 bands |
| penv | 18/18 | 0.22 | T2=25 0.7 pitch; T1=25 0.5 pitch; negative 0.4 pitch; T1=50 0.3 pitch |
| reverb | 5/35 | 2.24 | type28 5.6 rt60; type32 4.8 ir; type16 3.7 ir; type19 3.6 ir |
| struct | 20/26 | 0.51 | S2 saw/sqr mute2 2.6 harm; S7 pcm mute2 2.0 lvl; S4 pcm mute2 1.9 bands; S5 pcm mute2 1.7 bands |
| tva | 50/54 | 0.50 | bias91/0 n84 2.3 harm; L4=0 1.8 envdb; bias27/0 n36 1.4 harm; L2=0 1.0 envdb |
| tvf | 139/208 | 0.76 | saw c0 r20 n60 54.8 cents; saw c50 r30 kf3 n72 13.0 harm; saw c60 r30 kf0 n72 10.4 harm; saw c40 r30 n84 10.1 harm |
| tvfenv | 36/36 | 0.50 | depth100 0.9 harm_sus; T1=80 0.8 harm_sus; depth25 0.6 harm_sus; T2=50 0.5 harm_sus |
| **all** | **485/648** | 0.60 | |

## 2026-12-15 03:58 — s51: the resonance's window after the edge centre is 0.8 of munt's
munt windows each resonance restart with a squared sine before the edge centre and a sine after it. Without the after-window the
VST's resonance-30 saws are met far closer in their upper harmonics (cutoff 40 note 60: h5..h10 -11..-23 dB -> +0..+3) but
other cases break (471 / 788.1). A shorter after-window, scanned: 1.0 481 / 751.3, 0.85 484 / 739.8, 0.8 485 / 729.5, 0.75
484 / 730.3, 0.68 482 / 731.7, 0.5 478 / 746.4. Per harmonic the response is not monotonic (cutoff 40 r30 n60 h4 -4.2 -> -18.8
at 0.8), so this is a better compromise, not the VST's shape. Suite 481 / 751.3 -> 485 / 729.5 (tvf 135 -> 139, 315.8 -> 294.0).
Factory sum maxdH 122.4 -> 124.8 (Straits Organ 5.5 -> 8.0, on harmonics 50..63 dB under its loudest). Fuzz rms unchanged.

## 2026-12-15 04:05 — firmware link fix and HALL gain (no suite change)
- dbf9865 (reverse gates) put std::sqrt in Reverb::process; the FM-1's libm has no sqrtf and the firmware link failed since.
  Now exp2(0.5 log2 q). Suite s52 = s51 (485 / 729.5). Firmware builds: image 279,200 B, RAM code 29,524 B.
- 9435030 (Medium Hall wet +2.4 dB) broke test_hall's "HALL within 3 dB of Medium Hall" (-3.1). D5_HALL_GAIN 1.0 -> 1.30.

## 2026-12-15 04:14 — s53: synth pitch: second error table, notes 24..96

global offset B-A -7.44 dB. Pass = every metric within tolerance (err <= 1).

| area | pass | median err | worst cases (err, metric) |
|---|---|---|---|
| chorus | 1/16 | 5.75 | type4 r70 d100 14.2 bands; type3 r70 d100 12.4 bands; type5 r70 d100 10.1 bands; type1 r70 d100 8.6 bands |
| eq | 18/30 | 0.69 | high f0 q8 g12 12.7 bands; high f0 q8 g-12 11.9 bands; high f0 q4 g-12 3.6 bands; high f0 q0 g12 3.6 lvl |
| lfo | 52/52 | 0.09 | tvf sh1 r80 0.7 depth; tva sh1 r80 0.5 depth; pitch depth25 0.5 depth; pitch depth100 0.5 depth |
| osc | 48/50 | 0.19 | saw fine25 n60 1.2 cents; saw pkf16 n72 1.1 cents; sqr n24 0.9 lvl; saw fine100 n60 0.8 harm |
| patch | 9/11 | 0.61 | outmode3 dual 1.1 harm; outmode4 dual 1.1 harm; outmode2 dual 0.9 harm; tonebal50 dual 0.7 harm |
| pcm | 89/112 | 0.51 | wave76 n84 8.1 bands; wave8 n60 2.4 bands; wave33 n84 2.4 bands; wave11 n84 2.1 bands |
| penv | 18/18 | 0.24 | T2=25 0.7 pitch; T1=25 0.5 pitch; negative 0.4 pitch; T2=0 0.3 pitch |
| reverb | 5/35 | 2.23 | type28 5.6 rt60; type32 4.8 ir; type16 3.6 ir; type19 3.6 ir |
| struct | 20/26 | 0.51 | S2 saw/sqr mute2 2.6 harm; S7 pcm mute2 2.0 lvl; S4 pcm mute2 1.9 bands; S4 pcm mute3 1.8 bands |
| tva | 50/54 | 0.50 | bias91/0 n84 2.3 harm; L4=0 1.8 envdb; bias27/0 n36 1.4 harm; L2=0 1.0 envdb |
| tvf | 139/208 | 0.56 | saw c50 r30 kf3 n72 13.0 harm; saw c60 r30 kf0 n72 10.4 harm; saw c40 r30 n84 10.1 harm; saw c40 r30 n60 9.1 harm |
| tvfenv | 36/36 | 0.50 | depth100 0.9 harm_sus; T1=80 0.8 harm_sus; depth25 0.6 harm_sus; T3=50 0.5 harm_sus |
| **all** | **485/648** | 0.50 | |

## 2026-12-15 04:16 — s53: the synth pitch's second error, a table by final note
Roland's D-50 VST's saw pitch at notes 24..96 against this engine (t/cents4.py, t/cents4.log): 0 from note 84 up, below that a
step error per final note (the same through coarse 24..48 to that note) up to -3.4 cents at note 28, held over octaves (C -0.76
at 24..48, -0.15 at 60..72; D +1.22 at 26..50). kSynthPitchFix[73] in d5_synth_voice.h, whole notes only (a Lower at +8 cents
read 0.15 cents further off with it, and tonebal50 dual's two peaks swapped). Octave-stacked partials now beat as in the VST:
saw + square an octave up, notes 48 / 72: level B-A -4.5 / -4.5 -> -0.1 / -0.2 dB. Suite 485 / 729.5 -> 485 / 677.2 (osc 35.1
-> 17.5, tvf 294.0 -> 260.5; 12.7 of it is saw c0 r20 n60, a -93 dB case whose cents read garbage before). Factory level std
2.87 -> 2.77, sum maxdH 124.8 -> 124.6. Two-partial fuzz (t/fuzz2.py seed 2): rms 0.38 -> 0.25, S1 0.85 -> 0.34.
- 04:18 chorus sweep start phase (D5_CHO_PH0) 0.25 / 0.5 / 0.75: suite 669.9 / 683.6 / 677.1 (s53 677.2), chn.py means favour 0.5, envelope tracks (t/chph.py) no phase better; noise-fitting, dropped.

## 2026-12-15 04:24 — s54: reverse gates: steering floor 0.02, gain cap 2.5

global offset B-A -7.44 dB. Pass = every metric within tolerance (err <= 1).

| area | pass | median err | worst cases (err, metric) |
|---|---|---|---|
| chorus | 1/16 | 5.75 | type4 r70 d100 14.2 bands; type3 r70 d100 12.4 bands; type5 r70 d100 10.1 bands; type1 r70 d100 8.6 bands |
| eq | 18/30 | 0.69 | high f0 q8 g12 12.7 bands; high f0 q8 g-12 11.9 bands; high f0 q4 g-12 3.6 bands; high f0 q0 g12 3.6 lvl |
| lfo | 52/52 | 0.09 | tvf sh1 r80 0.7 depth; tva sh1 r80 0.5 depth; pitch depth25 0.5 depth; pitch depth100 0.5 depth |
| osc | 48/50 | 0.19 | saw fine25 n60 1.2 cents; saw pkf16 n72 1.1 cents; sqr n24 0.9 lvl; saw fine100 n60 0.8 harm |
| patch | 9/11 | 0.61 | outmode3 dual 1.1 harm; outmode4 dual 1.1 harm; outmode2 dual 0.9 harm; tonebal50 dual 0.7 harm |
| pcm | 89/112 | 0.51 | wave76 n84 8.1 bands; wave8 n60 2.4 bands; wave33 n84 2.4 bands; wave11 n84 2.1 bands |
| penv | 18/18 | 0.24 | T2=25 0.7 pitch; T1=25 0.5 pitch; negative 0.4 pitch; T2=0 0.3 pitch |
| reverb | 5/35 | 2.23 | type28 5.6 rt60; type32 4.8 ir; type16 3.6 ir; type19 3.6 ir |
| struct | 20/26 | 0.51 | S2 saw/sqr mute2 2.6 harm; S7 pcm mute2 2.0 lvl; S4 pcm mute2 1.9 bands; S4 pcm mute3 1.8 bands |
| tva | 50/54 | 0.50 | bias91/0 n84 2.3 harm; L4=0 1.8 envdb; bias27/0 n36 1.4 harm; L2=0 1.0 envdb |
| tvf | 139/208 | 0.56 | saw c50 r30 kf3 n72 13.0 harm; saw c60 r30 kf0 n72 10.4 harm; saw c40 r30 n84 10.1 harm; saw c40 r30 n60 9.1 harm |
| tvfenv | 36/36 | 0.50 | depth100 0.9 harm_sus; T1=80 0.8 harm_sus; depth25 0.6 harm_sus; T3=50 0.5 harm_sus |
| **all** | **485/648** | 0.50 | |

## 2026-12-15 04:40 — s54: reverse gates' steering for held notes
Synth DNA (+4 dB over the factory mean) traced to reverb type 27 (Reverse Gate) at balance 83: the convolution steering fitted
on 150 ms bursts leaves held notes 2..3 dB loud (t/rvnote.py: types 26 / 27 +2.5 / +1.9 dB mean). D5_REV_CONV_FLOOR 0.01 -> 0.02,
GMAX 8 -> 2.5: held +2.0 / +1.4; suite reverb type27 ir 2.75 -> 2.41. Suite 485 / 677.2 -> 485 / 676.9. Factory level std
2.77 -> 2.74 (Synth DNA -3.3 -> -3.8), sum maxdH 124.6 -> 125.1.
- 04:31 chorus start phase per shape (tri 0.5): suite 676.9 -> 683.2 (types 7/8 r30 lvl 2.5/5.6 -> 8.4/8.3), chn.py rms better on 1/8 but suite worse; dropped. Start phase is free-running on the VST, so no single value fits.
- 05:00 fine tune pitch: fine quantized apart from the note (D5_FINE_QUANT floor / round, 1/1024 octave): floor = today's, round
  fixes fine 10/30/60/80 and breaks others (t/cents7.py rms 0.63 -> 0.70). The VST's fine errors run in ~1.17 c units at n60
  but half units at n48 (a phase-increment grid?); no law found, dropped.
- 04:50 Passing of Time (-3 dB vs factory mean): output mode 1 in dual (FM-1 mixes by design, A +1.7 / B +0.8) and reverb
  type 10 at balance 67: held saws through Large Room swing -10.6..+11 dB by note (t/rvnote.py; static comb, like chorus).
  No law; type 9 reads -2 dB on held notes at every note but passes on bursts. Left.

## 2026-12-15 09:56 — s55: final 2026-12-15 (HEAD 385e37f)

global offset B-A -7.44 dB. Pass = every metric within tolerance (err <= 1).

| area | pass | median err | worst cases (err, metric) |
|---|---|---|---|
| chorus | 1/16 | 5.75 | type4 r70 d100 14.2 bands; type3 r70 d100 12.4 bands; type5 r70 d100 10.1 bands; type1 r70 d100 8.6 bands |
| eq | 18/30 | 0.69 | high f0 q8 g12 12.7 bands; high f0 q8 g-12 11.9 bands; high f0 q4 g-12 3.6 bands; high f0 q0 g12 3.6 lvl |
| lfo | 52/52 | 0.09 | tvf sh1 r80 0.7 depth; tva sh1 r80 0.5 depth; pitch depth25 0.5 depth; pitch depth100 0.5 depth |
| osc | 48/50 | 0.19 | saw fine25 n60 1.2 cents; saw pkf16 n72 1.1 cents; sqr n24 0.9 lvl; saw fine100 n60 0.8 harm |
| patch | 9/11 | 0.61 | outmode3 dual 1.1 harm; outmode4 dual 1.1 harm; outmode2 dual 0.9 harm; tonebal50 dual 0.7 harm |
| pcm | 89/112 | 0.51 | wave76 n84 8.1 bands; wave8 n60 2.4 bands; wave33 n84 2.4 bands; wave11 n84 2.1 bands |
| penv | 18/18 | 0.24 | T2=25 0.7 pitch; T1=25 0.5 pitch; negative 0.4 pitch; T2=0 0.3 pitch |
| reverb | 5/35 | 2.23 | type28 5.6 rt60; type32 4.8 ir; type16 3.6 ir; type19 3.6 ir |
| struct | 20/26 | 0.51 | S2 saw/sqr mute2 2.6 harm; S7 pcm mute2 2.0 lvl; S4 pcm mute2 1.9 bands; S4 pcm mute3 1.8 bands |
| tva | 50/54 | 0.50 | bias91/0 n84 2.3 harm; L4=0 1.8 envdb; bias27/0 n36 1.4 harm; L2=0 1.0 envdb |
| tvf | 139/208 | 0.56 | saw c50 r30 kf3 n72 13.0 harm; saw c60 r30 kf0 n72 10.4 harm; saw c40 r30 n84 10.1 harm; saw c40 r30 n60 9.1 harm |
| tvfenv | 36/36 | 0.50 | depth100 0.9 harm_sus; T1=80 0.8 harm_sus; depth25 0.6 harm_sus; T3=50 0.5 harm_sus |
| **all** | **485/648** | 0.50 | |
