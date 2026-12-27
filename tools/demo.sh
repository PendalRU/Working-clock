#!/usr/bin/env bash
# Render the clock firmware's own frames. No board, Wi-Fi or secrets required.
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p media
work=$(mktemp -d)
trap 'rm -f -- "$work/preview" "$work/palette.png" "$work/clip.gif"; rmdir -- "$work"' EXIT
"${CXX:-g++}" -std=c++17 -Wall -Wextra -O2 -Iinclude -Iupstream tools/preview.cpp -o "$work/preview"

# Two passes keep memory bounded. Disable dithering to preserve flat LED colours.
make_demo() {
  local name=$1
  shift
  local -a read_frames=(-hide_banner -loglevel error -y -f rawvideo -pix_fmt rgb24 -s 640x640 -framerate 20 -i -)
  "$work/preview" "$@" | ffmpeg "${read_frames[@]}" -vf 'palettegen=stats_mode=full' \
    -frames:v 1 -update 1 "$work/palette.png"
  "$work/preview" "$@" | ffmpeg "${read_frames[@]}" -i "$work/palette.png" \
    -filter_complex '[0:v][1:v]paletteuse=dither=none:diff_mode=rectangle' \
    -map_metadata -1 -loop 0 "$work/clip.gif"
  mv "$work/clip.gif" "media/$name.gif"
}

make_demo demo
make_demo delivery 4950 17750 panel 27
