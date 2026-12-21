#!/bin/sh
set -eu
binary="$1"
tmp_dir="$(mktemp -d)"
trap 'rm -rf "$tmp_dir"' EXIT HUP INT TERM
python3 - "$tmp_dir" <<'PY'
import struct
import sys
from pathlib import Path
root = Path(sys.argv[1])

def write_program(path, constants, instructions):
    data = bytearray(b"SOKBC\r\n\x1a")
    data += struct.pack("<IIIII", 1, len(constants), len(instructions), 0, len(instructions))
    for value in constants:
        encoded = value.encode("utf-8")
        data += b"\x03" + struct.pack("<I", len(encoded)) + encoded
    for opcode, a, b in instructions:
        data += struct.pack("<III", opcode, a, b)
    for _ in instructions:
        data += struct.pack("<III", 1, 1, 0xffffffff)
    path.write_bytes(data)

# The imported module prints once; repeated imports are cached by the VM loader.
write_program(root / "library.sokbc", ["module-loaded"],
              [(1, 0, 0), (6, 0, 0), (0, 0, 0)])
write_program(root / "main.sokbc", ["library", "root"],
              [(26, 0, 0), (1, 1, 0), (6, 0, 0), (0, 0, 0)])
PY
actual="$("$binary" "$tmp_dir/main.sokbc")"
expected="$(printf 'module-loaded\nroot')"
[ "$actual" = "$expected" ] || {
    printf 'standalone VM import output mismatch:\n%s\n' "$actual" >&2
    exit 1
}
printf 'SOKBC\r\n\032' > "$tmp_dir/invalid.sokbc"
if "$binary" "$tmp_dir/invalid.sokbc" >/dev/null 2>&1; then
    echo "standalone VM accepted invalid bytecode" >&2
    exit 1
fi
"$binary" --help >/dev/null
echo "standalone bytecode VM tests passed"
