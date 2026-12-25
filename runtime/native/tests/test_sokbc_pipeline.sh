#!/bin/sh
set -eu
binary="$1"
program="$2"
actual="$( "$binary" run "$program" )"
expected="$(printf 'leres\n2\n83\n79\n75\n66\n67\n13\n10\n26\n2\n0\n0\n0\nsalah\nsemantic')"
if [ "$actual" != "$expected" ]; then
    printf 'SOKBC source pipeline mismatch:\nexpected:\n%s\nactual:\n%s\n' "$expected" "$actual" >&2
    exit 1
fi
echo "SOKBC source pipeline tests passed"
