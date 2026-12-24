#!/bin/sh
set -eu
binary="$1"
bindings_test="$2"
tmp_dir="$(mktemp -d)"
trap 'rm -rf "$tmp_dir"' EXIT HUP INT TERM
python3 - "$tmp_dir" <<'PY'
import struct
import sys
from pathlib import Path
root = Path(sys.argv[1])

def write_program(path, constants, instructions):
    data = bytearray(b"SOKBC\r\n\x1a")
    data += struct.pack("<IIIII", 2, len(constants), len(instructions), 0, len(instructions))
    for value in constants:
        encoded = value.encode("utf-8")
        data += b"\x03" + struct.pack("<I", len(encoded)) + encoded
    for opcode, a, b in instructions:
        data += struct.pack("<III", opcode, a, b)
    for _ in instructions:
        data += struct.pack("<III", 1, 1, 0xffffffff)
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_bytes(data)

def emit(text):
    return [(1, 0, 0), (6, 0, 0), (0, 0, 0)]

# Nested imports and repeated imports exercise relative resolution and caching.
write_program(root / "dependency.sokbc", ["dependency-loaded"], emit("dependency-loaded"))
write_program(root / "library.sokbc", ["dependency", "library-loaded"],
              [(26, 0, 0), (1, 1, 0), (6, 0, 0), (0, 0, 0)])
write_program(root / "main.sokbc", ["library", "root"],
              [(26, 0, 0), (26, 0, 0), (1, 1, 0), (6, 0, 0), (0, 0, 0)])

# Standard-library lookup is explicit and is also bytecode-only.
write_program(root / "stdlib" / "shared.sokbc", ["stdlib-loaded"], emit("stdlib-loaded"))
write_program(root / "stdlib-main.sokbc", ["shared", "stdlib-root"],
              [(26, 0, 0), (1, 1, 0), (6, 0, 0), (0, 0, 0)])

# A source-only sibling must not be accepted as a bytecode module.
(root / "source_only.sok").write_text('tulis "should-not-run"\n', encoding="utf-8")
write_program(root / "source-main.sokbc", ["source_only"], [(26, 0, 0), (0, 0, 0)])

# The public VM entry point can initialize root bindings before execution.
write_program(root / "binding-main.sokbc", ["source_text"], [(2, 0, 0), (6, 0, 0), (0, 0, 0)])

# Explicit byte-file capability is inherited by imported modules.
io_root = root / "io-root"
io_root.mkdir()
(io_root / "input.bin").write_bytes(bytes([0, 65, 255]))
write_program(root / "io-module.sokbc",
              ["baca_file_byte", "input.bin", "tulis_file_byte", "output.bin", "buffer"],
              [(2, 0, 0), (1, 1, 0), (24, 1, 0), (3, 4, 0),
               (2, 2, 0), (1, 3, 0), (2, 4, 0), (24, 2, 0),
               (7, 0, 0), (0, 0, 0)])
write_program(root / "io-main.sokbc", ["io-module"], [(26, 0, 0), (0, 0, 0)])
write_program(root / "io-traversal.sokbc",
              ["baca_file_byte", "../outside.bin"],
              [(2, 0, 0), (1, 1, 0), (24, 1, 0), (7, 0, 0), (0, 0, 0)])

# Symlinks cannot escape the configured project root.
outside = root.parent / "outside.sokbc"
write_program(outside, ["outside"], emit("outside"))
(root / "escape.sokbc").symlink_to(outside)
write_program(root / "escape-main.sokbc", ["escape"], [(26, 0, 0), (0, 0, 0)])
PY
actual="$("$binary" "$tmp_dir/main.sokbc")"
expected="$(printf 'dependency-loaded\nlibrary-loaded\nroot')"
[ "$actual" = "$expected" ] || {
    printf 'nested/cache import output mismatch:\n%s\n' "$actual" >&2
    exit 1
}

actual="$("$binary" --stdlib "$tmp_dir/stdlib" "$tmp_dir/stdlib-main.sokbc")"
expected="$(printf 'stdlib-loaded\nstdlib-root')"
[ "$actual" = "$expected" ] || {
    printf 'stdlib import output mismatch:\n%s\n' "$actual" >&2
    exit 1
}

if "$binary" "$tmp_dir/source-main.sokbc" >"$tmp_dir/source.out" 2>"$tmp_dir/source.err"; then
    echo "standalone VM accepted a source-only module" >&2
    exit 1
fi
grep -q "bytecode-only mode: module 'source_only' has no .sokbc artifact" "$tmp_dir/source.err"

if "$binary" "$tmp_dir/escape-main.sokbc" >"$tmp_dir/escape.out" 2>"$tmp_dir/escape.err"; then
    echo "standalone VM followed a module symlink outside its root" >&2
    exit 1
fi
grep -q "module path escapes configured roots" "$tmp_dir/escape.err"

printf 'SOKBC\r\n\032' > "$tmp_dir/invalid.sokbc"
if "$binary" "$tmp_dir/invalid.sokbc" >/dev/null 2>&1; then
    echo "standalone VM accepted invalid bytecode" >&2
    exit 1
fi
"$bindings_test" "$tmp_dir/binding-main.sokbc"
"$binary" --io-root "$tmp_dir/io-root" "$tmp_dir/io-main.sokbc"
python3 - "$tmp_dir/io-root/output.bin" <<'PY'
from pathlib import Path
import sys
assert Path(sys.argv[1]).read_bytes() == bytes([0, 65, 255])
PY
if "$binary" "$tmp_dir/io-main.sokbc" >"$tmp_dir/io-disabled.out" 2>"$tmp_dir/io-disabled.err"; then
    echo "standalone VM allowed byte file access without --io-root" >&2
    exit 1
fi
if "$binary" --io-root "$tmp_dir/io-root" "$tmp_dir/io-traversal.sokbc" >"$tmp_dir/io-traversal.out" 2>"$tmp_dir/io-traversal.err"; then
    echo "standalone VM accepted a traversal path for byte file access" >&2
    exit 1
fi
"$binary" --help >/dev/null
echo "standalone bytecode VM tests passed"
