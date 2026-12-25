#!/bin/sh
set -eu
binary="$1"
vm="$2"
program="$3"
tmp_dir="$(mktemp -d)"
trap 'rm -rf "$tmp_dir"' EXIT HUP INT TERM

"$binary" run "$program" > "$tmp_dir/serialized.txt"
python3 - "$tmp_dir/serialized.txt" "$tmp_dir/program.sokbc" <<'PY'
from pathlib import Path
import sys

output = Path(sys.argv[1]).read_text(encoding="utf-8").splitlines()
if len(output) < 2 or output[0] != "leres":
    raise SystemExit(f"SOK serializer did not report success: {output[:2]!r}")
length = int(output[1])
values = [int(value) for value in output[2:]]
if len(values) != length:
    raise SystemExit(f"serialized length mismatch: header={length}, bytes={len(values)}")
if any(value < 0 or value > 255 for value in values):
    raise SystemExit("serializer emitted a value outside byte range")
data = bytes(values)
if data[:8] != b"SOKBC\\r\\n\\x1a":
    raise SystemExit("serializer emitted invalid SOKBC magic")
Path(sys.argv[2]).write_bytes(data)
PY

actual="$("$vm" "$tmp_dir/program.sokbc")"
expected="5"
if [ "$actual" != "$expected" ]; then
    printf 'SOK-written source pipeline VM output mismatch:\nexpected:\n%s\nactual:\n%s\n' "$expected" "$actual" >&2
    exit 1
fi
echo "SOK-written source pipeline -> SOKBC decoder -> native VM execution passed"
