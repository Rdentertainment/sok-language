#!/bin/sh
set -eu
binary="$1"
program="$2"
actual="$( "$binary" run "$program" )"
expected="$(printf 'leres\nleres\nleres\n42\n0\n0\n4294967295\n1\n1\n0\n2\n3\n6\n195\n169\n240\n159\n140\n143\nsalah\nsalah\nsalah\nsalah\nsalah\nsalah')"
if [ "$actual" != "$expected" ]; then
    printf 'SOK-written SOKBC source-map mismatch:\nexpected:\n%s\nactual:\n%s\n' "$expected" "$actual" >&2
    exit 1
fi
echo "SOK-written SOKBC source-map tests passed"
