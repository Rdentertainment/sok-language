#!/bin/sh
set -eu
sok_binary="$1"
sok_program="$2"
c_fixture="$3"

actual="$( "$sok_binary" run "$sok_program" )"
actual_header="$(printf '%s\n' "$actual" | sed -n '1,2p')"
length="$(printf '%s\n' "$actual" | sed -n '2p')"
expected="$(printf 'leres\n%s\n' "$length"; "$c_fixture")"

if [ "$actual_header" != "$(printf 'leres\n%s' "$length")" ] || [ "$actual" != "$expected" ]; then
    printf 'SOKBC serializer/C codec parity mismatch:\nexpected:\n%s\nactual:\n%s\n' "$expected" "$actual" >&2
    exit 1
fi

echo "SOKBC serializer/C codec full-byte parity passed (prototype, constants, source maps)"
