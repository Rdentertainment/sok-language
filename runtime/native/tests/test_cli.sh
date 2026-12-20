#!/bin/sh
set -eu
binary="$1"
smoke="$2"
smoke_expected="$3"
modules="$4"
modules_expected="$5"
stdlib_main="$6"
stdlib_expected="$7"
stdlib_dir="$8"
shadow_main="$9"
shadow_expected="${10}"
stdlib_demo="${11}"
stdlib_demo_expected="${12}"
stdlib_root="${13}"

check_output() {
  label="$1"
  expected_file="$2"
  shift 2
  actual="$("$@")"
  expected="$(cat "$expected_file")"
  if [ "$actual" != "$expected" ]; then
    printf '%s output mismatch\nExpected:\n%s\nActual:\n%s\n' "$label" "$expected" "$actual" >&2
    exit 1
  fi
}

check_output "CLI smoke" "$smoke_expected" "$binary" run "$smoke"
check_output "CLI module" "$modules_expected" "$binary" run "$modules"
check_output "CLI standard library" "$stdlib_expected" "$binary" run --stdlib "$stdlib_dir" "$stdlib_main"
check_output "CLI local shadowing" "$shadow_expected" "$binary" run --stdlib "$stdlib_dir" "$shadow_main"
check_output "CLI shipped standard library" "$stdlib_demo_expected" "$binary" run --stdlib "$stdlib_root" "$stdlib_demo"

if "$binary" run "$(dirname "$modules")/missing_import.sok" >/dev/null 2>&1; then
  echo "missing module unexpectedly succeeded" >&2
  exit 1
fi
if "$binary" run --stdlib "$(dirname "$stdlib_dir")/not-a-directory" "$stdlib_main" >/dev/null 2>&1; then
  echo "invalid standard library directory unexpectedly succeeded" >&2
  exit 1
fi
