#!/bin/sh
set -eu
binary="$1"
program="$2"
actual="$( "$binary" run "$program" )"
expected="$(printf '2\n6\n195\n169\n240\n159\n140\n143\n3\n83\n79\n75')"
if [ "$actual" != "$expected" ]; then
    printf 'Raw UTF-8 string byte primitive mismatch:\nexpected:\n%s\nactual:\n%s\n' "$expected" "$actual" >&2
    exit 1
fi
echo "Raw UTF-8 string byte primitive tests passed"
