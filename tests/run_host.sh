#!/bin/sh
set -eu
ROOT=$(CDPATH= cd -- "$(dirname "$0")/.." && pwd)
WORK=$(mktemp -d); trap 'rm -rf "$WORK"' EXIT
cp -R "$ROOT/firmware/RTAL_DRUMTRONIQUE_V1_0_2_FINAL/." "$WORK/"
cp -R "$ROOT/tests" "$ROOT/tools" "$WORK/"
cp "$ROOT/sd_card_content/RTAL_DRUMTRONIQUE_V1_0_0_FACTORY_LIBRARY_FINAL.zip" "$WORK/factory_library.zip"
cd "$WORK"
sh tests/run_suite.sh
