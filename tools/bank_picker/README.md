# bank_picker: the install page that builds the D-50 data from your own files

fm1-base's install page writes the firmware. This variant replaces its resource picker with one that builds the D-50
data region in the browser, from files the user chooses: a `.fmd5` (or a region backup) for the samples, plus banks as
D-50 SysEx bulk dumps, raw 64-patch banks (28,672 bytes), Roland D-50 plugin bank files, or other `.fmd5` files. The user
ticks and orders up to 9 banks; a meter shows the room left in the 589,792-byte region. Then the page writes the firmware
and the data (Install), the data only, or downloads the built `.fmd5`. Nothing is uploaded; the page holds no Roland data.

- `d50banks.js`: the formats (FMD5 v3, the region head, SysEx, raw banks, plugin banks), in the browser and under Node.
- `make_picker.py`: the page. Put fm1-base's install page as `base_install.html` (from `tools/ci/make_install_page.py`)
  and the firmware built without data as `firmware/d50-filter.fwsc` (`fm1base/build/d50.fwsc`); it writes
  `install/index.html` and a noindex copy in `web/d50/`.
- `serve.sh`: serves the folder on http://localhost:8650/install/ (Chrome or Edge, for WebMIDI SysEx).
- `test_d50banks.js`, `test_page_cdp.js`: the format tests against `tools/d50_pack.js` and `tools/to_koa.py`, and a
  headless-Chrome run of the page.

`tools/to_koa.py` goes the other way: a SysEx or raw bank to a Roland D-50 plugin bank file (`KoaBankFile00003`, 64
records of 468 bytes: the name, then the 448 bytes in block order UP1 UP2 LP1 LP2 Ucommon Lcommon Patch).
