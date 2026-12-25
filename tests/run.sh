#!/usr/bin/env bash
# Prüft Uhr und Zeichencode am PC, ohne Board (braucht nur g++ oder clang++).
set -euo pipefail
cd "$(dirname "$0")/.."
out="$(mktemp -d)"; trap 'rm -rf "$out"' EXIT
"${CXX:-g++}" -std=c++17 -O1 -g -Wall -Wextra -fsanitize=address,undefined -fno-sanitize-recover \
  -o "$out/test" tests/test_clock.cpp src/clock/*.cpp
"$out/test"
