#!/bin/sh
set -eu
binary="$1"
program="$2"
actual="$( "$binary" run "$program" )"
expected="$(printf 'leres\n177\n83\n79\n75\n66\n67\n13\n10\n26\n2\n3\n5\n0\n5\n3\n4\n110\n101\n2\n0\n2\n1\n1\n1\n0\n7\n1\n2\n1\n7\n0\n1\n1\n255\n0\n0\n255\nsalah\nsalah\nsalah\nsalah\nleres\n136\n1\n1\n3\n83\n75\n1\n2\n3\n2\n1\n0\n3\n1\n6\n195\n169\n240\n159\n140\n143\nsalah\nsalah\nsalah\nsalah\nsalah\nsalah\nsalah\nsalah\nsalah\nsalah\nsalah')"
if [ "$actual" != "$expected" ]; then
    printf 'SOK-written SOKBC serializer mismatch:\nexpected:\n%s\nactual:\n%s\n' "$expected" "$actual" >&2
    exit 1
fi
echo "SOK-written SOKBC serializer tests passed"
