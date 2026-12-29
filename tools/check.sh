#!/usr/bin/env bash
# The renderer and tests are independent of ESPHome.
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p build/tests
for name in scene weekdays moon notices worker_life weather weather_feed open_meteo clouds winter party alarm lights beat dance codec; do
  "${CXX:-g++}" -std=c++17 -O2 -Wall -Wextra -Werror -Iinclude -Iupstream -Itests "tests/$name.cpp" -o "build/tests/$name"
  "build/tests/$name"
done
