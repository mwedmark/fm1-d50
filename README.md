# fm1-d50: a Roland D-50 on the M-VAVE FM-1

fm1-d50 turns the M-VAVE FM-1 into a Roland D-50, the 1987 LA synthesizer. It plays the D-50's own patches with the D-50's partial structure,
PCM waves and effects, from the FM-1's keys or over MIDI.

- The sound is [PicoFaceD5](third_party/picofaced5)'s D-50 engine.
- The platform under it is [fm1-base](https://github.com/charlesvestal/fm1-base).

![The D-50's play screen on the FM-1](docs/img/lcd_true_green.png)

**BYOR: Bring Your Own ROM.** fm1-d50 contains no Roland data, and neither does any release or the install page. The D-50's PCM waves and
patch banks come from your own D-50, and you make a data file from them on your own computer. What you bring and do:

- the D-50's **PCM ROM chips** (the two 256 KB chips, or the late boards' one 512 KB chip) and its **program EPROM**, dumped to files;
- **one to six bank dumps** (`.syx`, a D-50 bulk dump of 64 patches each);
- Python 3 and Node.js, and a checkout of this repository, to run two commands that make the data file `d50_fm1base.fmd5`.

The steps, with the chips' CRC-32s, are in [INSTALL.md](INSTALL.md). Without the data file the firmware starts and the screen says `NO D-50 DATA`.

It is a work in progress. This README describes what works now and will grow with it.

## What works

- **The D-50's sound:**
  - 16 voices at 32 kHz, resampled to the FM-1's 44.1 kHz. With every voice held, or the Voices cap reached, a new note takes the oldest held
    note's voice (a D-50 drops the new note).
  - Every key mode (Whole, Dual, Split, Separate and their Solo variants), with the D-50's reverb, chorus and EQ.
  - The CPU runs at 396 MHz. A guard fades a voice out before the audio would drop out, and a voice budget, measured as the patch plays,
    keeps the voices to what fits the time: a big chord played again or changed reuses the last one's voices instead of piling up on
    tails still ringing (which made a click at every chord change, XCHORD's above all). Its cap shows as LIMIT on the screen.
- **Six banks, 384 patches:** the factory card and the PN-D50 card library.
- **Playing:**
  - **Velocity**, from the FM-1's keys.
  - **Aftertouch**, from how hard a held key is pressed.
  - The **bender** and the **modulation**, from MIDI.
  - **Portamento** and the **hold pedal**, with the patch's Portamento Mode and Hold Mode (U, L or both) as on a D-50: in the split and
    separate modes the pedal holds only the tones Hold Mode names.
- **Chase Play:** the D-50's echo of a note from one tone to the other.
- **SysEx:** the D-50's DT1 and RQ1 for the current patch and the bank in RAM, so D-50 editors and librarians can read and send patches.
- **The D-50's display:** the LCD of the original, its play screen as a real D-50 shows it.
  - It comes in two views and three colours, described below.

## The screen

At start the screen shows the D-50's power-on message for two seconds, always in the LCD at true size and whatever view is chosen:
`******  Linear Synthesizer  D-50  ******` above `Roland Corporation`, as in the D-50's Owner's Manual. Then the chosen view
follows.

HOME shows the preset browser: VOICES, CPU and OCT above, the patch number and its name large, and its four knobs' values below.
Hold HOME for 3 seconds to show the D-50's own LCD there instead (folded: each line split in two at column 24); hold it again to hide it.
The LCD is off at first and is saved with SAVE.

![The folded view](docs/img/lcd_folded_green.png)

The edit buttons (EDIT, ENV, LFO, FX, SEQ, GLO) open pages in large text: the page's title at the top, at the right a chip with what the
page edits (ALL, UPPER or LOWER, PATCH, GLOBAL), the four knobs' values in a 2 x 2 grid (K1 top left, K2 top right, K3 bottom left,
K4 bottom right, each with a bar for where it is in its range), and the patch and the page (1/2) at the bottom.

## The panel

| Control | What it does |
| --- | --- |
| Keys | Play; F3 to G5, with velocity and aftertouch |
| OCT − / OCT + | Octave, −2 to +2. The notes of the keys held are released |
| SELECT / PRESET encoders | The patch, through all banks: 1-11 to 6-88 |
| ARP | The D-50's CHASE button: Chase Play on or off |
| REC | XCHORD on or off (below) |
| HOME | The preset browser; held 3 s, the D-50's LCD on or off |
| K1 to K4 | On the preset browser: K1 the tone balance (Upper / Lower, the joystick's Y), K2 the partial balance of both tones (Partial 1 / 2, the joystick's X), K3 the cutoff and K4 the resonance of all four partials. On a page: its values |
| SEL | The edit target: ALL (all four partials, both tones), UPPER or LOWER. Pages of the patch or the settings do not use it |
| EDIT | 1 FILTER: Cutoff, Resonance, Env Depth, Key Follow (TVF). 2 TONE: Tone Balance, Partial Balance, Key Mode, Split Point. 3 PARTIALS: Upper 1, Upper 2, Lower 1, Lower 2 on or off (the tones' Partial Mute) |
| ENV | 1 FILTER ENV, 2 AMP ENV: Attack (T1), Decay (T2 to T4 together), Sustain (the sustain level), Release (T5) |
| LFO | Rate, Delay (LFO-1), Pitch Depth (P-Mod LFO depth), Filter Depth (the TVF's LFO depth) |
| FX | 1 REVERB: Type 1..33 (its name shows while it turns; 33 is Dragonfly Hall, shown in red), Level, Balance, Output Mode. 2 CHORUS: Type, Rate, Depth, Balance. 3 EQ: Low Freq, Low Gain, High Freq, High Gain. 4 EQ Q: High Q. 5 HALL (global, kept with SAVE): Size 10..50 m, Decay 0.2..10 s, Pre-delay 0..100 ms, Tone. 6 HALL 2: Early, Diffuse, Mod. HALL is a port of Dragonfly Hall Reverb (`d50/hall.h`, `third_party/dragonfly-hall/`) as reverb type 33, after the D-50's 32: a patch chooses it with its reverb type (stored in the patch, byte 30 = 32, by the FM-1's own WRITE and save), and the patch's balance and level apply to it as to any type. These two pages set the hall for every patch that uses it. A real D-50 has no type 33, so a dump (RQ1 answer, Bulk Dump.O) sends it as type 3, Large Hall. Saves made with the old global Reverb D-50 / HALL switch still load; the switch is ignored |
| SEQ | CHASE: Mode, Level, Time, Chase on or off |
| GLO | 1 SETUP: Output, Voices, Velocity Curve, Store. 2 MIDI: Channel, Omni, Control, Local. 3 MIDI 2: Separate, Upper Ch, Lower Ch, Pressure. 4 CLOCK: Source, BPM, Chase Sync, Delay Sync. 5 TUNE: Master Tune, Key Transpose. 6 DATA TRANSFER |
| SAVE | Saves the patch, bank, octave, the LCD view, the MIDI settings, Master Tune and Key Transpose and the SETUP page; and the bank, when SysEx changed it and it is not yet saved (below). Held 2 s: WRITE (below) |

A button pressed again steps to its next page, and after the last back to the first. A knob on a partial's or a tone's page moves
the byte in every partial or tone of the target by the same step, each within the D-50's range, so a patch keeps its own balance between
them; the value shown is the target's first partial's (or tone's). All the page edits are edits of the current patch, sent as DT1s, as the
D-50's own: they last until another patch is chosen, SysEx reads them back, and WRITE keeps them with the patch.

**Separate** (GLO, MIDI 2) is the FM-1's own: on, every patch plays as the D-50's SEP key mode (SEP-S for a solo patch), the Upper on
Upper Ch and the Lower on Lower Ch (the FM-1's keys play the Lower; the same channel for both plays both); off (the default), both tones on the basic channel as the patch has them.
Kept with SAVE.

**Pressure** (GLO, MIDI 2, K4): the keys' pressure as the D-50's aftertouch (and channel pressure on TxCH). OFF by default (and for a
setting saved before it): many patches bend or add vibrato with aftertouch, and a resting finger's reading wanders. ON, pressure below
15 % sends nothing and the rest is smoothed. XCHORD never sends it. Kept with SAVE.

**Clock** (GLO, CLOCK) is the FM-1's own, the D-50 has no MIDI sync. Source INT plays at BPM (40 to 240, 120 at first); EXT follows MIDI
clock (24 a quarter note) and goes back to BPM when the clock has stopped for a second. Chase Sync (OFF, 1/4, 1/8, 1/8T, 1/16, 1/16T) sets
Chase Play's step to the division in place of the patch's Chase Time (the CHASE page's Time shows and changes the division then; 32 ms to
4.1 s). Delay Sync sets the echo of the delay reverb types (11 to 14, 20 to 24, 28 to 30: Single Delay, Cross Delay, Delay, Slap Back) to the division, as far
as the delay line reaches, about 380 ms (longer divisions stop there). The preset browser shows the tempo at the right (INT 120, EXT 128).
Kept with SAVE.

**Output** (GLO, SETUP) is the FM-1's own: **MIXED** (the default) plays both tones on both outputs in output modes 2 to 4, where the
D-50 puts the Upper on the right and the Lower on the left; **D-50** keeps the D-50's routing. Mode 1 and a WHOLE patch sound the same in both.
Master Tune goes from 427.5 to 452.6 Hz in 100 steps (440.0 at first), Key Transpose from −12 to +12: the FM-1's keys only, as on a D-50.

## XCHORD

REC turns XCHORD on: [FM1-xchord](https://github.com/xrcstrecords/fm1-xchord)'s chords, scales, HOLD, strum and 16-step sequencer,
with its own pages on the screen (in this firmware's green) and its own panel. Its notes play the D-50 as MIDI in does, on xchord's
channel (EDIT and GLO step it): the basic channel plays the patch (omni on: any channel), and with Separate the Upper's and the Lower's
channels play their tone. They also go out over USB as xchord sends them. REC again turns it off: its notes end, its sequencer stops,
and the keys play the D-50 again.

| Control in XCHORD | What it does |
| --- | --- |
| Keys | xchord's input: SCALE mode a chord a key, WHITE mode the white keys play and the black keys modify, NOTES mode the notes (with the chord they make named); on the SEQUENCER page the white keys are the 16 steps |
| HOME | PERFORMANCE: K1 to K4 send the CC bank's four CCs; HOME again there, the other bank (A / B) |
| SEL | EDIT on or off: a key pressed is selected; K1 to K4 its chord, inversion, octave, sus |
| ENV | CC EDIT, bank A, again bank B: K1 to K4 the CC numbers |
| FX | SETUP (channel, light, strum, screen), VELOCITY, SOUND (SYNC, BPM, the steps' CC; xchord's preview SOUND does nothing here: the D-50 plays), SEQ SETUP (audition) |
| SEQ | The SEQUENCER page on or off |
| PLAY | The sequencer: INT start or stop, EXT arm or disarm (MIDI Start, Continue and Stop then run it) |
| ARP | SCALE, WHITE, NOTES mode |
| LFO | HOLD on or off |
| EDIT / GLO | xchord's MIDI channel down / up |
| OCT − / OCT + | Every chord an octave down / up |
| SELECT | The preset slot (1 to 16) |
| ALGORITHM / PRESET | The root / the scale |
| SAVE | The state into the current preset slot, then the FM-1's settings (the D-50's with xchord's state after them) |
| REC | XCHORD off (xchord's own REC, all notes off, is what leaving does) |

The tempo is the CLOCK page's: SOURCE INT runs xchord's sequencer at BPM, EXT on MIDI clock (it waits for Start once PLAY has armed it).
SYNC and BPM on xchord's SOUND page change the CLOCK page too. xchord keeps its settings, its 16 slots and its sequence by itself while
it runs, but only SAVE (in XCHORD or out of it) writes them; SAVE lights out of XCHORD when they changed. They follow the D-50's 20 bytes
in the settings object, which an older firmware reads as before.

## MIDI

It receives and sends over USB. The **MIDI** page (GLO) has the D-50's settings, kept with SAVE:

- **BasicCH** (K1), 1 to 16, default 1: the channel it plays on with omni off, and its SysEx device ID, as on a D-50 (the device ID is the
  basic channel less one: channel 1 is `00`).
- **Omni** (K2), default ON: ON plays every channel, as before; OFF only the basic channel.
- **Control** (K3), the D-50's MIDI-1 setting, default B.CH: the channel the program change, aftertouch and controllers come on in the
  mono mode (below). B.CH is the basic channel and G.CH the global channel, the one below it. MdeOff ignores Mono and Poly, and choosing it
  ends the mono mode.
- **Local** (K4), default ON, as on a D-50: OFF lets the FM-1's keys only be sent (below), not sound, to play another instrument or a DAW.
  Their aftertouch is only sent too. The encoders then send a program change without changing the patch (the screen says PROG OUT); MIDI
  in plays as ever. CC 122 on the basic channel sets it (0 off, 127 on). Turning it off ends the notes the keys sound.

**What it sends**, as a D-50 does, on the patch's **TxCH** (a patch setting: B, the basic channel, or 1 to 16):

- **The keys:** note-on with velocity and note-off (as velocity 0), moved by Key Transpose. When the last key is released, CC 123 All Notes Off.
- **Aftertouch**, from how hard a held key is pressed.
- **A program change** (0 to 63, in the bank) when a patch is chosen with the encoders, but not when MIDI chose it.
- **When TxCH changes** with a new patch: the held keys' note-offs and All Notes Off on the old channel, then CC 124 Omni Off and CC 127 Poly on the new one.

The joystick (K1, K2) is not sent, as a D-50's is not. The FM-1 has no bender, lever or pedals of its own to send.

**The mono mode** (CC 126 on the basic channel, with omni off), as on a D-50: the value is the number of channels, from the basic channel
up (0 and 9 to 16 give 8, and no further than channel 16). Each channel is a monophonic part of its own, with its own bender, whatever the
patch's key mode is: a new note on a channel ends that channel's last one. It is for a MIDI guitar, a channel a string, or a sequencer
part a channel. With omni on, Mono plays polyphonically. **CC 127 (Poly)** ends it; from then on, the Solo key modes (Whole-S, Dual-S,
Split-US and so on) play polyphonically too, as on a D-50, until Mono or MdeOff. Each turns the notes off. The mode is not kept over a
power cycle (a D-50's is not either); the screen says MONO or POLY.

**The Separate key modes** (SEP and SEP-S), as on a D-50: the FM-1's keys and the basic channel play the patch's Lower tone,
polyphonically. The patch's own SepCH (a patch setting, OFF or 1 to 16) plays the Upper: polyphonically in SEP, one note at a time in SEP-S. Each
tone has its own bender, modulation, aftertouch, portamento and hold pedal. SepCH takes notes, the bender, aftertouch and CC 1, 5, 6, 64, 65,
98 to 101 and 123, but no volume and no program change. As on a D-50, a message on SepCH also goes through the basic channel's test, so with
omni on (or SepCH the basic channel) it plays both tones. With SepCH OFF only the Lower sounds. None of the six banks has such a patch;
a librarian can make one.

| Message | What it does |
| --- | --- |
| Note on and off | Play, with velocity |
| Program change | The patch, 0 to 63, in the bank CC0 chose |
| CC0 | The bank for the next program change, 0 to 5 |
| Pitch bend | The bender, over the patch's range or RPN 0's |
| Channel pressure | Aftertouch |
| CC1 | Modulation |
| CC5, CC65 | Portamento time and switch |
| CC7 | Volume |
| CC64 | Hold pedal |
| CC80 | Chase Play on (64 and up) or off |
| CC81 | The joystick's tone balance (K2, Y): 0 to 127 over 0 to 100, the Upper against the Lower tone. Ours: the D-50 has no controller for it |
| CC82 | The joystick's partial balance (K1, X): 0 to 127 over 0 to 100, of the selected tone (K4). Ours |
| CC100, CC101, CC6, CC38 | RPN 0: the bender range (up to 12). RPN 1, Fine Tuning: Master Tune, as on a D-50, once both data entry bytes have come (the centre is 440.0 Hz, about ±50 cents over half the range; the TUNE/FUNCTION page shows it) |
| CC98, CC99 | An NRPN: the data entries after it are not taken, until the next RPN |
| CC120, CC123 | All sound off, all notes off |
| CC122 | Local, as on a D-50: 0 off, 127 on, on the basic channel (above) |
| Active Sensing (FE) | As on a D-50: after an FE, about 0.7 s with no MIDI at all ends the notes and sets the bender, lever, aftertouch, volume, pedal and RPN back to rest (the screen says SENSING LOST), until the next FE |
| CC124, CC125 | Omni off, omni on, as on a D-50: only on the basic channel and with the value 0. They set the MIDI Channel page's Omni (kept with SAVE) and turn the notes off |
| CC126, CC127 | Mono (the value: the channels) and Poly (value 0), as on a D-50: only on the basic channel, not with Control MdeOff (above) |
| SysEx DT1, RQ1 | Roland, model 14h: the temporary area at 00 00 00 and the internal memory at 02 00 00 (below) |

## SysEx

**The D-50's own** (`F0 41 dev 14 ...`, Roland, model 14h), both ways the D-50's Data Transfer menu has: one-way ("Bulk Dump.O",
"Bulk Load.O") and with the handshake ("Bulk Dump", "Bulk Load").

One-way:

| Message | What it does |
| --- | --- |
| DT1 (`12`) | Writes data at an address; the checksum is checked. |
| RQ1 (`11`) | Reads data from an address; the FM-1 answers with DT1s of up to 256 bytes, one at a time as the computer reads. |

With the handshake (Roland's protocol of the time; not yet tried against a real D-50 or a librarian):

| Message | What the FM-1 does |
| --- | --- |
| WSD (`40`, address, size) | Answers ACK: the computer may send. |
| DAT (`42`, address, data) | Writes the data as a DT1 does and answers ACK; ERR when the checksum is wrong (the computer sends it again). |
| EOD (`45`) | Answers ACK: the transfer is done. |
| RQD (`41`, address, size) | Sends the data as DATs of up to 256 bytes, each after the computer's ACK of the one before, then EOD; RJC when nothing is at that address. |
| ACK (`43`), ERR (`4E`), RJC (`4F`) | From the computer: the next DAT, the last one again, or stop. |

Without D-50 data on the FM-1, WSD and RQD are answered with RJC.

| Address | What it is |
| --- | --- |
| `00 00 00` | The temporary area: the current patch's 448 bytes (upper partial 1 and 2, common, lower partial 1 and 2, common, patch; 64 bytes each). A DT1 or DAT here changes the sound at once. A byte above its parameter's maximum is skipped, as on a D-50 (the rest of the message is written). |
| `02 00 00` | The internal memory: the bank chosen, 448 bytes a patch (64 patches, up to `03 60 00`). Every bank is kept in the flash (below): bank 1 (the screen's I), the D-50's internal memory, and the others (C). Choose the bank first, on the panel or with CC 0 and a program change. |
| `03 60 00` | The reverb data of a bulk dump, to `04 0E 7F` (a nibble a byte: the D-50's reverb types 17 to 32 for its reverb chip). Kept as the D-50 keeps it and sent back, after the patches when the whole memory is asked for (`02 00 00`, size `02 0F 00`), so a librarian's dump read back from the FM-1 is whole. The FM-1's reverb is a model and does not use it. On bank 1 kept in the flash with the patches; on a card until another bank is chosen. |
| Anything else | Taken and ignored. The D-50 has no other area in SysEx: no system area, since its MIDI and function settings are not reachable by SysEx. |

The FM-1 takes and answers only the D-50 messages for its own device ID (the basic channel less one, the MIDI Channel page); it answers
with that ID. A faulty message shows its error on the screen (wrong format, checksum or address).

Where the FM-1 differs from a D-50 (docs/D50-FIRMWARE.md):

- It takes more: the internal memory and the handshake at any time, both ways, where a D-50 takes them only on its Data Transfer screen in
  the direction chosen there, and never answers an RQ1 there. It also takes more than 256 data bytes in one message.
- It is stricter on a wrong checksum: nothing is written, where a D-50 has already written the data.
- It has no Exclu switch (all SysEx is always taken) and no memory protect.
- It has no card memory in SysEx: the D-50's card items of the Data Transfer menu have no counterpart, and the FM-1's other banks (C) are not reachable by address. `02 00 00` is the bank that is chosen.
- It starts a dump itself from the Data Transfer page (below), as the D-50 does from its menu; a computer may also ask for one (RQ1, RQD) at any time.

**Data Transfer** (GLO, the sixth page; K1 the item, SAVE starts it), the D-50's own menu for a librarian that waits for the synth to begin, as D50 Librarian's download does. K1 chooses the item, SAVE starts it (as the D-50's Enter; on this page SAVE does not save the settings), and leaving the page (EDIT, SEL) ends a transfer under way. The items are the D-50's, of the whole internal memory (`02 00 00`: the bank in RAM, with the reverb data once a dump brought them):

| Item | What the FM-1 sends |
| --- | --- |
| Bulk Dump | WSD, then a DAT of 256 bytes on each of the computer's ACKs, then EOD. Start the librarian's receive first, then this. |
| Bulk Load | RQD; the computer answers with its WSD and DATs (any time, they are taken as ever). |
| Bulk Dump.O | DT1s of 256 bytes one-way, the whole memory. Start the librarian's receive first. |
| Bulk Load.O | Nothing: DT1s are taken as ever. |

Bulk Dump and Bulk Dump.O always send the D-50's own size (`02 0F 00`); with no reverb data in the FM-1 (none was ever loaded by a dump) that part goes out as zeros, so a librarian that expects the whole memory takes it. The screen says Complete . when it is done, and Error Reject when the computer gave up (RJC) or asked for something else. Tried with D50 Librarian (one-way only: Bulk Dump.O and Bulk Load.O, issue #51); not against a real D-50. The card items of the D-50's menu have no counterpart.

**Every bank is kept**, as a D-50 keeps its internal memory: what SysEx writes into the bank chosen (the patches at `02 00 00` and the reverb
data) is saved in the flash and is there after a power cycle, an update and new D-50 data. Until its first save a bank is the one of your
data file.

- **Store Auto** (the default): the bank is saved by itself once SysEx has been quiet for 1.5 seconds after its last write into it (and no
  Data Transfer is under way), so a whole dump is saved once. Choosing another bank saves it first. The screen says SAVING, then SAVED and
  Complete . on the LCD. Several banks can be sent after each other, each with its bank select and program change before it: the FM-1 holds
  the computer back while it saves.
- **Store SAVE**: it is saved only when you press SAVE (the SAVE key lights while there is something to save). Choosing another bank first
  loses what was not saved.

Held notes end when a save starts. A save writes beside what the bank had before, so one cut short (the power, a new SysEx write) leaves that.

The banks are packed: six like the D-50's own, each with the reverb data of a dump, take 18 of the 23 flash sectors there are, and a save
needs room for one bank more. Banks that pack much worse may not all fit: the screen then says NO ROOM, and what the bank had before stays. Reset
a bank that you do not need.

**RESET** and **RESET ALL**, the last two items of the Data Transfer page (ours), set the bank chosen, or every bank, back to your data
file's. What was written into it is gone. SAVE asks, and SAVE again within three seconds does it.

Older firmware kept only bank 1. What it kept is still there after the update. Going back to it, it does not see the banks saved since, and
saving bank 1 there writes over some of them.

**Setup** (GLO, the first page): the FM-1's own settings, which a D-50 has not; kept with SAVE. K1 is **Output** (above), K4 **Store**, Auto or
SAVE (above). K2 is **Voices**, the polyphony cap: each tone's voices at most, 1 to 16 (16 at start, the D-50's own: 16 notes in Whole, 8 a
tone in the other key modes). It holds over a program change; voices over a lower cap sound on to their release. The CPU guard, which takes a
voice away when the load is too high, and the voice budget (above) never go above it. K3 is **VCrv**, the velocity curve of the FM-1's keys, -5 to +5 (0 at start, as
measured): + makes a hard strike needed for the top velocities, - reaches them with less. It acts on the 20 sensed keys (F3 to C5); the
top row's keys and MIDI in keep their velocity.

**WRITE**, as the D-50's: **SAVE held 2 seconds** writes the current patch, with its edits (the edit pages', the joystick's, SysEx into the
temporary area `00 00 00`), into its own place in the bank chosen, and the bank is saved in the flash at once, whatever Store is. The screen
says WRITE I-xy (bank 1) or WRITE 2-xy to 6-xy, SAVING, then SAVED, and the LCD Complete . A short press of SAVE saves the settings as before, on its release.

**For measuring** (`F0 7D 'S' 'F' 02 ... F7`, six bytes):

| Command | What it does |
| --- | --- |
| `0B` | Reads the load: where the time goes, the CPU load and its peak, the voices, the cores and the missed audio blocks. |
| `0C bits` | Leaves out the reverb (1), the chorus (2) or the EQ (4), to see what each costs. |
| `0D c` | Reads what SysEx came in: the frames that reached the D-50 and their DT1s, the F0s, F7s and bytes the USB interrupt saw, and which of the internal memory's 136 places of 256 bytes a DT1 began at, both as the app got them and as the interrupt saw them (issue #84). `c` 1 starts the counts again. |
| `0E 00` | Reads the last 32 DT1s that reached the D-50, oldest first: each one's address, number of data bytes and first data byte (issue #51: what a librarian or an editor sends). |

**From the platform** ([fm1-base](https://github.com/charlesvestal/fm1-base)): the update of the firmware and of the D-50 data, backup and restore, and the companion's services. The
[install page](https://mwedmark.github.io/fm1-d50/install/) and fm1-base's tools use them; music software does not need them.

## The D-50 data

The D-50's sound needs its PCM wave ROM, and its patches come from bank dumps (`.syx`). Both are Roland's, so **they are not in this repository and
are never distributed.** Anyone who builds fm1-d50 makes the data from their own ROM and their own banks:

1. `third_party/picofaced5/tools/d5_extract/d5_make_blob.py` makes `d5_pcm.bin` from the ROM.
2. `tools/d50_pack.js` packs it with up to six banks.

```bash
node tools/d50_pack.js roms/gen/d5_pcm.bin roms/out/d50_fm1base.fmd5 --bank bank1.syx --bank bank2.syx
```

A firmware package built with the data is for your own use only.

## Licence

The firmware is GPL-3.0. XCHORD is [FM1-xchord](https://github.com/xrcstrecords/fm1-xchord), GPL-3.0-only. The engine is [PicoFaceD5](https://github.com/Michi71/PicoVintageSynthCollection) by Michi71, GPL-3.0, used with
its author's agreement ([Michi71/PicoVintageSynthCollection#194](https://github.com/Michi71/PicoVintageSynthCollection/issues/194)).
The platform, [fm1-base](https://github.com/charlesvestal/fm1-base) with felucca-bsp, is MPL-2.0. The fm1-base build links no closed
library: Bluetooth, which would need JieLi's closed libraries, is off. The D-50's data is Roland's and is never part of the firmware or
of this repository.

## Building and installing

**[INSTALL.md](INSTALL.md) is the guide for anyone else:** the emulator in the browser, the firmware from the
[install page](https://mwedmark.github.io/fm1-d50/install/), and the firmware with your own D-50 data.

**[D-50 Banker](https://mwedmark.github.io/fm1-d50/banker/)** is a web page for the banks (Chrome or Edge): hear your own D-50 banks in the
emulator, put patches and whole banks on the FM-1, and back up what it has. Nothing is uploaded
([tools/librarian/](tools/librarian/README.md)).

The firmware is built with fm1-base's tools from the `fm1base/` folder and installed over USB with fm1-base's installer. The steps, the flash
layout and the measurements are in [FM1-BASE.md](FM1-BASE.md).

## More

- [D50.md](D50.md): the D-50 as the target, and the plan
- [RESEARCH.md](RESEARCH.md): what was found out about the D-50, with sources
- [FM1-BASE.md](FM1-BASE.md): fm1-base, the build, and the load of every patch
- [docs/vst-matching/](docs/vst-matching/README.md): how the engine was measured against Roland's D-50 plugin, and the scoreboard
- [Issues](https://github.com/mwedmark/fm1-d50/issues): what is being worked on

## What is where

- `fm1base/`: the app on fm1-base (the panel, the screen, MIDI, the resampler), its `fm1.toml` and the emulator page (`web/emu/`).
- `d50/`: the glue between the firmware and the engine (`d50.h`, `d50.cpp`), the bank's unpacking, the libm and std headers the toolchain
  lacks, and the 32 to 44.1 kHz resampling filter (`tools/make_resampler.js` writes it).
- `third_party/picofaced5/`: the engine.
- `fm1base/xchord/`: FM1-xchord's core and app (GPL-3.0-only; `FROM.txt` says from which commit, and what differs), and
  `fm1base/xc_d50.c`, the XCHORD mode around them.
- `tools/`: `d50_pack.js` (the data), `d50_host/` (the engine on a PC: renders and tests), `ci/` (the GitHub build),
  `vst_rig/` (the A/B rig and test suite against the D-50 plugin), `bank_picker/` (an install page that builds the data
  from your own banks), `to_koa.py` (banks to the plugin's bank files), `librarian/` (D-50 Banker, the librarian page: your banks, a preview in
  the emulator, drag and drop onto the FM-1's banks, backup and restore).
- `rescue_tools/`: stock firmware back onto an FM-1 that does not start (`fm1_rescue.py`, with M-VAVE's V15, `FM-1_015.fwsc`).

The repository began as a copy of [fm1-sf2](https://github.com/mwedmark/fm1-sf2), the FM-1's SoundFont player, and the D-50 first ran on
M-VAVE's fm1_open SDK there. That build, the SF2 player and its pages and tools were removed when the D-50 moved to fm1-base; `D50.md` and
`FM1-BASE.md` still describe them where they tell the history.
