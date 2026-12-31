#!/usr/bin/env bash
# Host-side checks only. These tests require no ESPHome install or hardware.
set -euo pipefail
cd "$(dirname "$0")"
work=$(mktemp -d)
trap 'rm -f -- "$work/test" "$work/OpenMeteo.hpp"; rmdir -- "$work"' EXIT
# ESPHome copies this shared header alongside the Pocket display sources.
# Resolve Forecast.hpp from this target, including in the standalone test.
cp ../include/OpenMeteo.hpp "$work/"
for test in tests/*.cpp; do
  "${CXX:-g++}" -std=c++17 -O2 -DPOCKET_TEST_FAST -Wall -Wextra -Werror -Iinclude -I"$work" "$test" -o "$work/test"
  "$work/test"
done
