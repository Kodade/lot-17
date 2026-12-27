#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")/.."
out=$(mktemp -d)
trap 'rm -rf "$out"' EXIT
"${CXX:-c++}" -std=c++20 -O2 -Wall -Wextra -Werror -I Source/Lot17 \
  Tests/EarthworksTests.cpp Source/Lot17/Earthworks.cpp -o "$out/earthworks"
"$out/earthworks"
