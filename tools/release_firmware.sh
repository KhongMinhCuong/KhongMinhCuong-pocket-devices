#!/bin/bash
# usage: tools/release_firmware.sh <path to PocketReef.ino.bin>   (Arduino IDE: Sketch > Export Compiled Binary, or ~/.cache/arduino/sketches/*/PocketReef.ino.bin)
# Copies the app image to firmware/PocketReef/PocketReef.bin and writes version.txt = the build stamp inside it. Then: git add firmware && git commit && git push
set -e
bin=${1:?usage: $0 PocketReef.ino.bin}
d="$(dirname "$0")/../firmware/PocketReef"; mkdir -p "$d"
v=$(grep -aoE 'PRBUILD:[A-Z][a-z]{2} [ 0-9][0-9] [0-9]{4} [0-9:]{8}' "$bin" | head -1 | cut -c9-)
[ -n "$v" ] || { echo "no PRBUILD stamp in $bin (not built from this sketch?)" >&2; exit 1; }
cp "$bin" "$d/PocketReef.bin"; printf '%s' "$v" > "$d/version.txt"; echo "released: $v"
