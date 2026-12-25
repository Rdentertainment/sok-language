#!/bin/sh
set -eu
sok_binary="$1"
sok_program="$2"
c_fixture="$3"

actual="$( "$sok_binary" run "$sok_program" )"
expected="$(printf 'leres\n177\n'; "$c_fixture")"

if [ "$actual" != "$expected" ]; then
    printf 'SOKBC serializer/C codec parity mismatch:\nexpected:\n%s\nactual:\n%s\n' "$expected" "$actual" >&2
    exit 1
fi

echo "SOKBC serializer/C codec full-byte parity passed"
