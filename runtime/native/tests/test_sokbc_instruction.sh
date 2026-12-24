#!/bin/sh
set -eu
binary="$1"
program="$2"
actual="$( "$binary" run "$program" )"
expected="$(printf 'leres\nleres\n24\n0\n0\n0\n1\n2\n1\nsalah\nsalah\nsalah\nsalah\nsalah')"
if [ "$actual" != "$expected" ]; then
    printf 'SOK-written SOKBC instruction mismatch:\nexpected:\n%s\nactual:\n%s\n' "$expected" "$actual" >&2
    exit 1
fi
echo "SOK-written SOKBC instruction tests passed"
