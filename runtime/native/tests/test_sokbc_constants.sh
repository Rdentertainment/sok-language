#!/bin/sh
set -eu
binary="$1"
program="$2"
actual="$( "$binary" run "$program" )"
expected="$(printf 'leres\nleres\nleres\n5\n0\n1\n0\n1\n1\nsalah\nsalah')"
if [ "$actual" != "$expected" ]; then
    printf 'SOK-written SOKBC constant record mismatch:\nexpected:\n%s\nactual:\n%s\n' "$expected" "$actual" >&2
    exit 1
fi
echo "SOK-written SOKBC null/boolean constant tests passed"
