#!/bin/sh
set -eu
binary="$1"
tmp_dir="$(mktemp -d)"
trap 'rm -rf "$tmp_dir"' EXIT HUP INT TERM
python3 - "$tmp_dir/hello.sokbc" <<'PY'
import struct
import sys
data = bytearray(b"SOKBC\r\n\x1a")
data += struct.pack("<IIIII", 1, 1, 3, 0, 3)
data += b"\x03" + struct.pack("<I", 5) + b"hello"
data += struct.pack("<III", 1, 0, 0)
data += struct.pack("<III", 6, 0, 0)
data += struct.pack("<III", 0, 0, 0)
for _ in range(3):
    data += struct.pack("<III", 1, 1, 0xffffffff)
with open(sys.argv[1], "wb") as output:
    output.write(data)
PY
actual="$("$binary" "$tmp_dir/hello.sokbc")"
[ "$actual" = "hello" ] || {
    printf 'standalone VM output mismatch: %s\n' "$actual" >&2
    exit 1
}
printf 'SOKBC\r\n\032' > "$tmp_dir/invalid.sokbc"
if "$binary" "$tmp_dir/invalid.sokbc" >/dev/null 2>&1; then
    echo "standalone VM accepted invalid bytecode" >&2
    exit 1
fi
"$binary" --help >/dev/null
echo "standalone bytecode VM tests passed"
