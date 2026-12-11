#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
TMP=$(mktemp -d); trap 'rm -rf "$TMP"' EXIT
c++ -std=c++11 -O2 tests/clock_display_host.cpp -o "$TMP/clock"; "$TMP/clock"
c++ -std=c++11 -O2 tests/seq_host.cpp -o "$TMP/seq"; "$TMP/seq"
c++ -std=c++11 -O2 tests/dsp_host.cpp -o "$TMP/dsp"; "$TMP/dsp"
c++ -std=c++11 -O2 tests/advanced_host.cpp -o "$TMP/adv"; "$TMP/adv"
c++ -std=c++11 -O2 tests/lock_host.cpp -o "$TMP/lock"; "$TMP/lock"
c++ -std=c++11 -O2 tests/multi_host.cpp -o "$TMP/multi"; "$TMP/multi"
c++ -std=c++11 -O2 tests/song_host.cpp -o "$TMP/song"; "$TMP/song"
python3 tools/generate_patterns.py "$TMP/bank"
c++ -std=c++17 -O2 -Itests/mock -I. DT_Seq.cpp tests/storage_host.cpp -o "$TMP/store"; "$TMP/store" "$TMP/bank"
c++ -std=c++17 -O2 -Itests/mock -I. DT_Seq.cpp tests/multi_song_host.cpp -o "$TMP/multisong"; "$TMP/multisong" "$TMP/bank"
c++ -std=c++17 -O2 -ffunction-sections -fdata-sections -Wl,--gc-sections -Itests/mock -I. DT_Seq.cpp tests/song_rename_host.cpp -o "$TMP/songrename"; "$TMP/songrename" "$TMP/bank"
c++ -std=c++17 -O2 -Itests/mock -I. DT_Seq.cpp tests/song_kit_tempo_host.cpp -o "$TMP/kittempo"; "$TMP/kittempo" "$TMP/bank"
python3 tools/generate_patterns.py "$TMP/livebank"
c++ -std=c++17 -O2 -Itests/mock -I. DT_Seq.cpp tests/live_song_host.cpp -o "$TMP/live"; "$TMP/live" "$TMP/livebank"
python3 tools/generate_patterns.py "$TMP/perfbank"
c++ -std=c++17 -O2 -Itests/mock -I. DT_Seq.cpp tests/live_pattern_host.cpp -o "$TMP/perf"; "$TMP/perf" "$TMP/perfbank"
c++ -std=c++11 -O2 -Itests/mock -I. DT_MidiConfig.cpp tests/midi_auto_host.cpp -o "$TMP/midiauto"; "$TMP/midiauto"
c++ -std=c++11 -O2 -DARDUINO_ARCH_ESP32 -Itests/mock -I. DT_MidiConfig.cpp tests/midi_nvs_host.cpp -o "$TMP/nvs"; "$TMP/nvs"
python3 tools/generate_patterns.py "$TMP/autobank"
c++ -std=c++17 -O2 -Itests/mock -I. DT_Seq.cpp tests/automation_storage_host.cpp -o "$TMP/autostore"; "$TMP/autostore" "$TMP/autobank"
python3 tools/generate_patterns.py "$TMP/clearbank"
c++ -std=c++17 -O2 -Itests/mock -I. DT_Seq.cpp tests/lock_clear_host.cpp -o "$TMP/clearlocks"; "$TMP/clearlocks" "$TMP/clearbank"
c++ -std=c++11 -O2 tests/quality_host.cpp -o "$TMP/quality"; "$TMP/quality"
c++ -std=c++11 -include unistd.h -Itests/mock -I. -fsyntax-only DT_SeqUI.cpp
printf '%s\n' 'PASS: GUI syntax with POSIX sync declaration and limited mock headers (not an LVGL target build)'
python3 tests/seq_gui_layout.py
c++ -std=c++11 -O2 -ffunction-sections -fdata-sections -Wl,--gc-sections -include unistd.h -Itests/mock -I. tests/browse_repeat_host.cpp -o "$TMP/browse"; "$TMP/browse"
c++ -std=c++11 -O2 -ffunction-sections -fdata-sections -Wl,--gc-sections -include unistd.h -Itests/mock -I. tests/page_nav_host.cpp -o "$TMP/pagenav"; "$TMP/pagenav"
python3 tools/generate_patterns.py "$TMP/compactbank"
c++ -std=c++17 -O2 -Itests/mock -I. DT_Seq.cpp tests/compact_storage_host.cpp -o "$TMP/compact"; "$TMP/compact" "$TMP/compactbank"
c++ -std=c++11 -Itests/mock -I. -fsyntax-only DT_UI.cpp
printf '%s\n' 'PASS: MAIN GUI syntax using mock declarations (not target LVGL build)'

c++ -std=c++11 -O2 -ffunction-sections -fdata-sections -Wl,--gc-sections -include unistd.h -Itests/mock -I. tests/cc14_edit_host.cpp -o "$TMP/cc14gui"; "$TMP/cc14gui"

sh tests/run_usb_host.sh
c++ -std=c++17 -O2 -pthread -I. tests/kit_transfer_host.cpp -o "$TMP/transfer"; "$TMP/transfer"
c++ -std=c++17 -O2 -Itests/mock -I. tests/kit_storage_host.cpp -o "$TMP/kitstore"
mkdir -p "$TMP/factory" "$TMP/kitfaults"
python3 - "$TMP/factory" <<'PY2'
import sys,zipfile
with zipfile.ZipFile('factory_library.zip') as z: z.extractall(sys.argv[1])
PY2
c++ -std=c++17 -O2 -Itests/mock -I. DT_Seq.cpp tests/factory_library_host.cpp -o "$TMP/factorycheck"; "$TMP/factorycheck" "$TMP/factory"
"$TMP/kitstore" "$TMP/factory" "$TMP/kitfaults"
