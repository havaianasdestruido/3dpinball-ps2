#!/bin/sh
# Run from any directory with a host C++ compiler; no PS2 SDK needed.
set -eu
root=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT HUP INT TERM
touch "$tmp/libpad.h" "$tmp/packet.h" "$tmp/kernel.h"
${CXX:-c++} -std=c++11 -Wall -Wextra -I"$tmp" -I"$root/src" "$root/src/partman.cpp" "$root/tests/partman_test.cpp" -o "$tmp/test"
"$tmp/test" "$tmp/test.dat"
