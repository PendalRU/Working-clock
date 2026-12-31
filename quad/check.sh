#!/usr/bin/env bash
# Mirror ESPHome's direct includes, which are copied by filename into src/.
set -euo pipefail
cd "$(dirname "$0")/.."
work=build/tests/quad
mkdir -p "$work"
while read -r src; do
  cp "$src" "$work/"
done < <(awk '$1 == "-" && $2 ~ /\.hpp$/ {print $2}' quad/display.yaml)
sed -n '/^      quad::Layout layout;/,$p' quad/display.yaml > "$work/output.inc"
for f in quad/tests/*.cpp pocket/tests/overcast.cpp; do
  testname=$(basename "$f" .cpp)
  "${CXX:-g++}" -std=c++17 -Wall -Wextra -Werror -O2 -I"$work" -Iinclude -Iupstream "$f" -o "$work/$testname"
  if [[ "$testname" == outputs ]]; then
    "$work/$testname" > /dev/null
    echo "Panel output and orientation passed."
  else
    "$work/$testname"
  fi
done
