#!/bin/sh
set -eu
actual="$("$1" run "$2")"
expected="$(cat "$3")"
if [ "$actual" != "$expected" ]; then
  printf 'CLI output mismatch\nExpected:\n%s\nActual:\n%s\n' "$expected" "$actual" >&2
  exit 1
fi
