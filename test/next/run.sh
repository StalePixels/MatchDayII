#!/bin/sh
# run.sh SCENARIO [PROBE]: starts the program from NextZXOS on an emulated Next, with pinesy-harness.
#
# PINESY_HARNESS         the folder of pinesy-harness
# PINESY_HARNESS_IMAGES  a folder for the SD card images, outside the project
# BUILD                  release (the default) or debug
set -e
: "${PINESY_HARNESS:?is the folder of pinesy-harness}" "${PINESY_HARNESS_IMAGES:?is a folder for SD card images}"
HERE=$(cd "$(dirname "$0")" && pwd)
ROOT=$(cd "$HERE/../.." && pwd)
OUT="$ROOT/build/next"
MAP="$ROOT/build/${BUILD:-release}/tmp/MatchDayII.map"
[ -f "$ROOT/original/Matchday 2.dsk" ] || { echo "original/Matchday 2.dsk is missing"; exit 2; }
mkdir -p "$OUT"
cp "$ROOT/build/${BUILD:-release}/MatchDayII.nex" "$OUT/"
cp "$ROOT/original/Matchday 2.dsk" "$OUT/md.dsk"
# Name, address and section of each variable.
sed -n 's/^\(.*_c_\)\{0,1\}\(_[A-Za-z0-9_]*\) *= \$\([0-9A-F]*\) ; addr, [a-z]*, , [a-z0-9_]*, \([A-Za-z0-9_]*\),.*/\2 \3 \4/p' "$MAP" > "$OUT/symbols"
export NEXT="$OUT" NEXT_SYMBOLS="$OUT/symbols" PINESY_HARNESS_RUNS="$OUT/runs"
[ -z "$2" ] || export PINESY_HARNESS_PROBE="$HERE/$2"
python3 "$PINESY_HARNESS/run.py" "$HERE/$1"
grep -E '^(look|text)' "$OUT"/runs/"$(basename "$1" .scn)"/latest/mame.log || true
