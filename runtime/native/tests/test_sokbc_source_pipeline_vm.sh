#!/bin/sh
set -eu
binary="$1"
vm="$2"
program="$3"
tmp_dir="$(mktemp -d)"
trap 'rm -rf "$tmp_dir"' EXIT HUP INT TERM

"$binary" run "$program" > "$tmp_dir/serialized.txt"
python3 - "$tmp_dir/serialized.txt" "$vm" "$tmp_dir" <<'PY'
from pathlib import Path
import subprocess
import sys

output = Path(sys.argv[1]).read_text(encoding="utf-8").splitlines()
vm = sys.argv[2]
tmp_dir = Path(sys.argv[3])
expected = {
    "arithmetic": "5\n",
    "variables": "5\n",
    "conditional": "7\n",
    "while": "0\n1\n2\n",
    "function": "9\n",
    "list_iteration": "3\n6\n9\n",
    "dictionary_index": "8\n",
    "utf8_string": "Sunda: é🌏\n",
    "utf8_concat": "Sunda 🌏\n",
    "utf8_list_index": "🌏\n",
}
index = 0
completed = 0
while index < len(output):
    marker = output[index]
    if not marker.startswith("CASE:"):
        raise SystemExit(f"unexpected serializer output at line {index + 1}: {marker!r}")
    name = marker[5:]
    index += 1
    if name not in expected:
        raise SystemExit(f"unknown SOKBC fixture case: {name!r}")
    if index >= len(output) or output[index] != "leres":
        raise SystemExit(f"SOK serializer failed for {name}: {output[index:index + 2]!r}")
    index += 1
    if index >= len(output):
        raise SystemExit(f"missing serialized length for {name}")
    length = int(output[index])
    index += 1
    values = [int(value) for value in output[index:index + length]]
    if len(values) != length:
        raise SystemExit(f"serialized length mismatch for {name}: header={length}, bytes={len(values)}")
    if any(value < 0 or value > 255 for value in values):
        raise SystemExit(f"serializer emitted a value outside byte range for {name}")
    data = bytes(values)
    if data[:8] != b"SOKBC\r\n\x1a":
        raise SystemExit(f"serializer emitted invalid SOKBC magic for {name}")
    bytecode = tmp_dir / f"{name}.sokbc"
    bytecode.write_bytes(data)
    executed = subprocess.run(
        [vm, str(bytecode)], check=False, capture_output=True, text=True, encoding="utf-8"
    )
    if executed.returncode != 0:
        raise SystemExit(
            f"native VM failed for {name}: stdout={executed.stdout!r}, stderr={executed.stderr!r}"
        )
    if executed.stderr:
        raise SystemExit(f"unexpected native VM stderr for {name}: {executed.stderr!r}")
    if executed.stdout != expected[name]:
        raise SystemExit(
            f"native VM output mismatch for {name}: expected={expected[name]!r}, actual={executed.stdout!r}"
        )
    index += length
    completed += 1
if completed != len(expected):
    raise SystemExit(f"expected {len(expected)} SOKBC programs, executed {completed}")
print(
    "SOK-written source pipeline -> SOKBC decoder -> native VM execution passed "
    f"({completed} feature fixtures)"
)
PY
