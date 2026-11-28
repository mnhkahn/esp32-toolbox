#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."

test_build="$(mktemp -d)"
trap 'rm -rf "$test_build"' EXIT

python="${PYTHON:-python3}"
compiler="${CXX:-c++}"
"$python" -m unittest discover -s firmware/desk-lamp/tests -v
for check in firmware/arduino/*/test_sketch.py; do
    "$python" "$check"
done

for test in firmware/desk-lamp/tests/*.cc; do
    "$compiler" -std=c++17 -Wall -Wextra -Werror -I components/rf_protocols/src \
        "$test" -o "$test_build/test"
    "$test_build/test"
done
