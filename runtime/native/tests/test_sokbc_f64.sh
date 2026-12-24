#!/bin/sh
set -eu
binary="$1"
program="$2"
actual="$("$binary" run "$program")"
expected="$(printf 'leres\nleres\n16\n1.5\n-2.25\nsalah\nsalah\nsalah\nsalah')"
if [ "$actual" != "$expected" ]; then
    printf 'SOKBC f64 helper output mismatch:\nexpected:\n%s\nactual:\n%s\n' "$expected" "$actual" >&2
    exit 1
fi
echo "SOK-written SOKBC binary64 helper tests passed"
