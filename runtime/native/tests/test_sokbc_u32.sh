#!/bin/sh
set -eu
binary="$1"
program="$2"
actual="$("$binary" run "$program")"
expected="$(printf 'leres\nleres\nleres\nleres\nleres\nleres\nleres\n28\n0\n1\n255\n256\n65535\n65536\n4294967295\nsalah\nsalah\nsalah\nsalah\nsalah')"
if [ "$actual" != "$expected" ]; then
    printf 'SOKBC u32 helper output mismatch:\nexpected:\n%s\nactual:\n%s\n' "$expected" "$actual" >&2
    exit 1
fi
echo "SOK-written SOKBC u32 helper tests passed"
