#!/bin/sh
# Local D-50 flasher: the install page with the bank picker (make_picker.py), served on localhost only.
cd "$(dirname "$0")" && echo "Open http://localhost:8650/install/ in Chrome or Edge" && exec python3 -m http.server 8650 --bind 127.0.0.1
