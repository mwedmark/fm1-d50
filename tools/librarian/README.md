# librarian: the D-50 banks on this computer and on the FM-1

A web page for the FM-1's D-50, at **<https://mwedmark.github.io/fm1-d50/librarian/>**. It is a static site: no server of its own, nothing
uploaded. Your banks and your D-50 data are read in the browser and stay on your computer. Use Chrome or Edge (Web MIDI with SysEx, the
File System Access API).

- **Library**: pick the folder that holds your D-50 banks (**Bank folder…**). Every bank in it and in its subfolders is listed:
  SysEx bulk dumps (`.syx`), raw 28 672-byte banks, Roland D-50 plugin bank files (`.bin`, and the plugin's renamed `.bak`) and
  the banks inside `.fmd5` data files. A bank found twice is listed once (by its bytes). When the folder has an `index.json`
  (`collect.py` writes one) the page takes the patch names from it instead of reading every file. The browser remembers the folder:
  on the next visit one click (**Open … again**) lets the page read it again. Browsers without the folder picker get a folder
  upload field instead (read in the browser all the same; it is asked for on every visit). A search box looks through patch and
  bank names.
- **D-50 data**: the emulator and the write of banks 2..9 need the samples, from your own `.fmd5` (made by `tools/d50_pack.js`,
  INSTALL.md). Pick it once with **D-50 data…**; the browser keeps it. Without one picked, the newest `.fmd5` in the bank folder
  is used.
- **Preview**: click a patch to hear it, in the FM-1 emulator (the firmware itself, built for the browser) or on the FM-1. The
  patch goes into the temporary area by DT1, then a chord plays; the keyboard below (or the computer's keys A W S E D...) plays
  more.
- **Drag and drop**: patches from the library onto the FM-1's slots, or a whole bank onto one of its bank tabs; `+ bank` and
  `− bank` change how many card banks the FM-1 holds (up to 9, as long as the data region has room; the meter shows it).
- **Send at once** (on by default): each patch dropped on an FM-1 slot goes to the FM-1 straight away, one by one: its bank is
  chosen, the patch's 448 bytes go into the slot by DT1, and a program change plays it. In bank I the FM-1 keeps it (the page reads
  the slot back and clears its amber mark). A card bank (2..9) is kept too by a firmware since #112; with an older one it lasts until
  another bank is chosen, and Write stores it.
- **Write changes to FM-1**: bank I (the internal memory) by DT1, kept in the FM-1's flash; banks 2..9 by writing the data region
  again, the samples and the banks, from the page (fm1-base's resource-region protocol, `web/fm1res.js`; about two minutes, with
  the FM-1 stopped). A card bank the FM-1 has kept itself goes before the data region's, so one that reads back different is then written
  by DT1 as bank I is. Last the page reads the FM-1 back and says whether everything matches.
- **Back up FM-1**: every bank read by RQ1 and saved as SysEx dumps with a `manifest.json` in `FM-1 backups/<date> FM-1/` inside
  the bank folder (the browser asks once for permission to write there). Without a folder the page can write into, the backup is
  downloaded as a `.zip` of the same files; unzip it into `FM-1 backups/` of your bank folder to keep it listed. The library lists
  the backups; **Restore…** stages one in the FM-1 panel, and Write puts it back.

The page finds the FM-1 by a MIDI port name with "FM-1" in it and its device number by asking each of the 16 (RQ1 of one byte).
It counts the FM-1's banks by selecting each in turn (CC 0 + program change): a bank past the last is ignored, so the same bank
comes back.

## Build

```
python3 tools/librarian/build_web.py              # dist/ and d50-librarian.zip (both git-ignored)
python3 tools/librarian/build_web.py --serve      # the same, then serves dist/ on http://127.0.0.1:8653/ for development
```

`dist/` is the whole site: the page (`web/`), `lib/d50banks.js` (from `tools/bank_picker/`), the emulator under `emu/` (a copy of
`fm1base/build/emu/`, built in fm1-base with `python3 tools/build.py ../fm1-d50/fm1base --web`), the icons, `manifest.json` and
`sw.js`, the service worker with this build's version and file list. The build refuses to put any Roland data in it (data files,
data headers, D-50 SysEx). Put `dist/` on any static web host over HTTPS, in a subfolder if you like: every URL in it is relative.

A push to `main` builds it with that commit's emulator and publishes it on GitHub Pages (`.github/workflows/release.yml`), beside the
emulator and the install page. It shares their origin, so D-50 data loaded into the emulator on one page is there on the other too.

## Offline

After the first visit the service worker keeps the page, `d50banks.js` and the emulator, so the page opens and works without a
network, and Chrome or Edge can install it as an app (the install icon in the address bar). A new build has a new version: the
next visit with a network takes it.

`d50-librarian.zip` is the same site in one file, to host elsewhere. Opening its `index.html` straight from the disk (`file://`)
does not work: the page uses ES modules, a service worker and WebAssembly, which browsers allow only from a web server. The hosted
page, installed as an app, is the way to use it offline.

## collect.py (optional)

`collect.py` gathers the D-50 banks on this computer into one bank folder (`roms/banks/`, git-ignored), to pick in the page:

```
python3 tools/librarian/collect.py          # once, and after new banks arrive; then Rescan in the page
```

It looks in the home folder, iCloud Drive and the Roland D-50 plugin's library for SysEx dumps, raw banks, plugin bank files and
`.fmd5` files, keeps each distinct bank once (by its bytes), names it after its best source (an author's folder before a plugin
copy before a numbered staging copy) and writes it as a SysEx dump; `index.json` lists every bank with its patch names and every
place it was found. It copies, never moves. The page does not need it: it reads any folder of banks.

## Test

```
python3 tools/librarian/build_web.py && node tools/librarian/test_librarian_cdp.js
```

The test serves `dist/` itself (127.0.0.1:8652) and drives the page in headless Chrome against a simulated FM-1: D-50 SysEx, bank
select, and the device's side of the data region's write. It copies `roms/banks/` into the browser's private file system as the
picked folder and uses the newest `.fmd5` in `roms/out/` as the D-50 data. It checks the library, the folder kept across a
reload, connect, drag and drop, the write and its read-back, a refused write while the FM-1 plays, backup and restore, the
emulator, the folder upload fallback, the `.zip` backup and the page offline. It prints PASS/FAIL lines.
