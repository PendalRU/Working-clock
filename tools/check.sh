#!/usr/bin/env bash
# Native tests for all three displays. No physical device or HA required.
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p build/tests
for f in tests/*.cpp; do
  name=$(basename "$f" .cpp)
  "${CXX:-g++}" -std=c++17 -O2 -Wall -Wextra -Werror -Iinclude -Iupstream -Itests "$f" -o "build/tests/$name"
  "build/tests/$name"
done
bash quad/check.sh
bash pocket/check.sh
