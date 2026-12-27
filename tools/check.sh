#!/usr/bin/env bash
# The renderer and tests are independent of ESPHome.
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p build/tests
for name in scene weekdays moon; do
  "${CXX:-g++}" -std=c++17 -O2 -Wall -Wextra -Werror -Iinclude -Iupstream "tests/$name.cpp" -o "build/tests/$name"
  "build/tests/$name"
done
