#!/bin/sh
set -e
cd "$(dirname "$0")"
out=$(mktemp)
trap 'rm -f "$out"' EXIT
"${CXX:-c++}" -std=c++20 -Wall -Wextra -fsanitize=address,undefined test.cpp -o "$out"
"$out"
