# librarian: the D-50 banks on this computer and on the FM-1

A local web page for the FM-1's D-50:

- **Library**: every D-50 bank found on this computer, collected into one folder (`roms/banks/`, git-ignored), with a search over
  patch and bank names.
- **Preview**: click a patch to hear it, in the FM-1 emulator (the firmware itself, built for the browser) or on the FM-1. The
  patch goes into the temporary area by DT1, then a chord plays; the keyboard below (or the computer's keys A W S E D...) plays more.
- **Drag and drop**: patches from the library onto the FM-1's slots, or a whole bank onto one of its bank tabs; `+ bank` and
  `− bank` change how many card banks the FM-1 holds (up to 9, as long as the data region has room; the meter shows it).
- **Write changes to FM-1**: bank I (the internal memory) by DT1, kept in the FM-1's flash; banks 2..9 by writing the data region
  again (the samples from `roms/gen/d5_pcm.bin` and the banks; about two minutes, with the FM-1 stopped). Then the page reads the
  FM-1 back and says whether everything matches.
- **Back up FM-1**: every bank read by RQ1 and saved as SysEx dumps in `roms/banks/FM-1 backups/<date>/` with a manifest. The
  library lists the backups; **Restore…** stages one in the FM-1 panel, and Write puts it back.

## Use

```
python3 tools/librarian/collect.py          # once, and after new banks arrive (the page's Rescan Mac does the same)
python3 tools/librarian/server.py           # then open http://localhost:8651/ in Chrome or Edge (Web MIDI with SysEx)
```

The server needs `mido` for the data region's write (fm1-base's `tools/fm1_resources.py`, found in `../fm1-base` or
`../fm1-base-d50`, or `--base`), and the emulator built with `python3 tools/build.py ../fm1-d50/fm1base --web` in fm1-base
(`fm1base/build/emu/`). The emulator's D-50 data is the newest `.fmd5` in `roms/out/`, put in the first time a preview needs it.

The page finds the FM-1 by a MIDI port name with "FM-1" in it and its device number by asking each of the 16 (RQ1 of one byte).
It counts the FM-1's banks by selecting each in turn (CC 0 + program change): a bank past the last is ignored, so the same bank
comes back. Nothing leaves this computer: the server listens on 127.0.0.1 only.

`collect.py` looks in the home folder, iCloud Drive and the Roland D-50 plugin's library for SysEx dumps, raw banks, plugin bank
files (also the plugin's renamed `.bak`) and `.fmd5` files, keeps each distinct bank once (by its bytes), names it after its best
source (an author's folder before a plugin copy before a numbered staging copy) and writes it as a SysEx dump; `index.json`
lists every bank with its patch names and every place it was found. It copies, never moves.

`test_librarian_cdp.js` drives the page in headless Chrome against a simulated FM-1 (needs the server running).
