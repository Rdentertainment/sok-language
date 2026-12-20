#!/bin/sh
set -eu
binary="$1"
smoke="$2"
smoke_expected="$3"
modules="$4"
modules_expected="$5"

actual="$("$binary" run "$smoke")"
expected="$(cat "$smoke_expected")"
if [ "$actual" != "$expected" ]; then
  printf 'CLI smoke output mismatch\nExpected:\n%s\nActual:\n%s\n' "$expected" "$actual" >&2
  exit 1
fi

actual="$("$binary" run "$modules")"
expected="$(cat "$modules_expected")"
if [ "$actual" != "$expected" ]; then
  printf 'CLI module output mismatch\nExpected:\n%s\nActual:\n%s\n' "$expected" "$actual" >&2
  exit 1
fi

if "$binary" run "$(dirname "$modules")/missing_import.sok" >/dev/null 2>&1; then
  echo "missing module unexpectedly succeeded" >&2
  exit 1
fi
