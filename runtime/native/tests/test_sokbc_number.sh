#!/bin/sh
set -eu
binary="$1"
program="$2"
actual="$( "$binary" run "$program" )"
expected="$(printf 'leres\nleres\n20\n2\n42\n0\n2\n1.5\n1\nsalah\nsalah')"
if [ "$actual" != "$expected" ]; then
    printf 'SOK-written SOKBC number constant mismatch:\nexpected:\n%s\nactual:\n%s\n' "$expected" "$actual" >&2
    exit 1
fi
echo "SOK-written SOKBC number constant tests passed"
