#!/bin/sh
set -eu
binary="$1"
program="$2"
actual="$( "$binary" run "$program" )"
expected="$(printf 'leres\n11\n3\n6\n195\n169\n240\n159\n140\n143\nleres\n8\n3\n3\n83\n79\n75\nsalah\nsalah')"
if [ "$actual" != "$expected" ]; then
    printf 'SOK-written SOKBC UTF-8 string constant mismatch:\nexpected:\n%s\nactual:\n%s\n' "$expected" "$actual" >&2
    exit 1
fi
echo "SOK-written SOKBC UTF-8 string constant tests passed"
