#!/usr/bin/env bash
# Four silent scenes, rendered directly from the same headers as crew64.
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p build media
g++ -std=c++17 -Wall -Wextra -Werror -O2 -Iinclude -Iupstream tools/gallery.cpp -o build/party-preview
font=/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf
name() {
  printf 'drawtext=fontfile=%s:text=%s:x=%s-tw/2:y=%s-th/2:fontcolor=%s:fontsize=22' "$font" "$1" "$2" "$3" "$4"
}
labels="$(name Rain 185 25 0x9bd5ff),$(name Snow 521 25 0xc3f5ec),$(name Dance 185 405 0xf6b0d7),$(name 'New Year' 521 405 0xffcf83)"
ff=(ffmpeg -y -hide_banner -loglevel error -filter_threads 1 -filter_complex_threads 1)
raw=(-f rawvideo -pix_fmt rgb24 -s 672x760 -framerate 20 -i -)
# Two passes bound memory use and lock a consistent palette across the loop.
build/party-preview | "${ff[@]}" "${raw[@]}" -an -vf "$labels,palettegen=stats_mode=full" -frames:v 1 -update 1 build/party-preview-palette.png
build/party-preview | "${ff[@]}" "${raw[@]}" -i build/party-preview-palette.png -an \
  -filter_complex "[0:v]$labels[gallery];[gallery][1:v]paletteuse=dither=none:diff_mode=rectangle" -loop 0 media/gallery.gif
