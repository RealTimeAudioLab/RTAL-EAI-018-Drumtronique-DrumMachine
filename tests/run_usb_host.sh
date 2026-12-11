#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
TMP=$(mktemp -d); trap 'rm -rf "$TMP"' EXIT
python3 - "$TMP" <<'PY'
from pathlib import Path
import sys
s=next(Path('.').glob('*.ino')).read_text()
Path(sys.argv[1], 'midi_sketch_section.inc').write_text(s[s.index('static void midiNote('):s.index('static void controlService();')])
PY
c++ -std=c++11 -O2 -Itests/mock -I. -I"$TMP" DT_MidiConfig.cpp tests/usb_midi_host.cpp -o "$TMP/usb_midi"
"$TMP/usb_midi"
