#!/bin/sh
set -eu
# Keep SOK-written function compiler diagnostics covered by the native CLI workflow.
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
salin_demo="${14}"
salin_expected="${15}"
balik_demo="${16}"
balik_expected="${17}"
gabung_demo="${18}"
gabung_expected="${19}"
mix_math_demo="${20}"
mix_math_expected="${21}"
mix_text_demo="${22}"
mix_text_expected="${23}"
all_modules_demo="${24}"
all_modules_expected="${25}"
math_sequence_demo="${26}"
math_sequence_expected="${27}"
nested_builtin_demo="${28}"
nested_builtin_expected="${29}"
self_hosting_lexer="${30}"
self_hosting_lexer_expected="${31}"

check_output() {
  label="$1"
  expected_file="$2"
  shift 2
  if ! actual="$("$@" 2>&1)"; then
    printf "%s execution failed:\n%s\n" "$label" "$actual" >&2
    exit 1
  fi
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
check_output "CLI collection copy" "$salin_expected" "$binary" run --stdlib "$stdlib_root" "$salin_demo"
check_output "CLI collection reverse" "$balik_expected" "$binary" run --stdlib "$stdlib_root" "$balik_demo"
check_output "CLI collection concat" "$gabung_expected" "$binary" run --stdlib "$stdlib_root" "$gabung_demo"
check_output "CLI math plus collection" "$mix_math_expected" "$binary" run --stdlib "$stdlib_root" "$mix_math_demo"
check_output "CLI text plus collection" "$mix_text_expected" "$binary" run --stdlib "$stdlib_root" "$mix_text_demo"
check_output "CLI all standard modules" "$all_modules_expected" "$binary" run --stdlib "$stdlib_root" "$all_modules_demo"
check_output "CLI repeated math calls with all modules imported" "$math_sequence_expected" "$binary" run --stdlib "$stdlib_root" "$math_sequence_demo"
check_output "CLI nested user function then builtin" "$nested_builtin_expected" "$binary" run --stdlib "$stdlib_root" "$nested_builtin_demo"
check_output "SOK-written lexer" "$self_hosting_lexer_expected" "$binary" run --stdlib "$(dirname "$self_hosting_lexer")/../compiler" "$self_hosting_lexer"
python3 ../../tests/test_sok_written_lexer.py ./build/sok ../../compiler
check_output "SOK-written expression parser" ../../examples/self_hosting_parser.expected "$binary" run --stdlib ../../compiler ../../examples/self_hosting_parser.sok
check_output "SOK-written import parser and bytecode lowering" ../../examples/self_hosting_imports.expected "$binary" run --stdlib ../../compiler ../../examples/self_hosting_imports.sok
check_output "SOK-written statement parser" ../../examples/self_hosting_statements.expected "$binary" run --stdlib ../../compiler ../../examples/self_hosting_statements.sok
check_output "SOK-written function parser" ../../examples/self_hosting_functions.expected "$binary" run --stdlib ../../compiler ../../examples/self_hosting_functions.sok
check_output "SOK-written control-flow parser" ../../examples/self_hosting_control_flow.expected "$binary" run --stdlib ../../compiler ../../examples/self_hosting_control_flow.sok
check_output "SOK-written if statement newline preservation" ../../examples/self_hosting_if_separator.expected "$binary" run --stdlib ../../compiler ../../examples/self_hosting_if_separator.sok

if "$binary" run "$(dirname "$modules")/missing_import.sok" >/dev/null 2>&1; then
  echo "missing module unexpectedly succeeded" >&2
  exit 1
fi
if "$binary" run --stdlib "$(dirname "$stdlib_dir")/not-a-directory" "$stdlib_main" >/dev/null 2>&1; then
  echo "invalid standard library directory unexpectedly succeeded" >&2
  exit 1
fi

tmp_dir="$(mktemp -d)"
trap 'rm -rf "$tmp_dir"' EXIT HUP INT TERM
mkdir -p "$tmp_dir/project" "$tmp_dir/stdlib"
printf 'tulis "outside"\n' > "$tmp_dir/outside.sok"
printf 'paké kabur\n' > "$tmp_dir/project/main.sok"
ln -s "$tmp_dir/outside.sok" "$tmp_dir/project/kabur.sok"
if "$binary" run "$tmp_dir/project/main.sok" >/dev/null 2>&1; then
  echo "project symlink escape unexpectedly succeeded" >&2
  exit 1
fi
rm "$tmp_dir/project/kabur.sok"
ln -s "$tmp_dir/outside.sok" "$tmp_dir/stdlib/kabur.sok"
if "$binary" run --stdlib "$tmp_dir/stdlib" "$tmp_dir/project/main.sok" >/dev/null 2>&1; then
  echo "standard library symlink escape unexpectedly succeeded" >&2
  exit 1
fi
check_output "SOK-written semantic analyzer" ../../examples/self_hosting_semantic.expected "$binary" run --stdlib ../../compiler ../../examples/self_hosting_semantic.sok
check_output "SOK-written semantic imported-name resolution" ../../examples/self_hosting_semantic_imports.expected "$binary" run --stdlib ../../compiler ../../examples/self_hosting_semantic_imports.sok

# Compile and execute the SOK-written compiler orchestration module itself.
if ! "$binary" compile-native --compiler ../../compiler ../../compiler/pipeline.sok "$tmp_dir/pipeline.sokbc"; then
  echo "SOK-written pipeline did not compile to SOKBC" >&2
  exit 1
fi
if ! "$binary" run-bytecode --stdlib ../../compiler "$tmp_dir/pipeline.sokbc"; then
  echo "compiled SOK-written pipeline did not execute" >&2
  exit 1
fi
check_output "SOK-written bytecode generator" ../../examples/self_hosting_bytecode.expected "$binary" run --stdlib ../../compiler ../../examples/self_hosting_bytecode.sok
check_output "SOK-written native bytecode lowering" ../../examples/self_hosting_native_lowering.expected "$binary" run --stdlib ../../compiler ../../examples/self_hosting_native_lowering.sok
check_output "SOK-written bytecode control flow" ../../examples/self_hosting_bytecode_control_flow.expected "$binary" run --stdlib ../../compiler ../../examples/self_hosting_bytecode_control_flow.sok
check_output "SOK-written end-to-end compiler pipeline" ../../examples/self_hosting_pipeline.expected "$binary" run --stdlib ../../compiler ../../examples/self_hosting_pipeline.sok

check_output "SOK-written integer and float kind preservation" ../../examples/self_hosting_numeric_kind.expected "$binary" run --stdlib ../../compiler ../../examples/self_hosting_numeric_kind.sok
"$binary" compile-native --compiler ../../compiler ../../examples/self_hosting_numeric_kind.sok "$tmp_dir/numeric-kind.sokbc"
check_output "SOK-written numeric kinds through SOKBC v2 and native VM" ../../examples/self_hosting_numeric_kind.expected "$binary" run-bytecode "$tmp_dir/numeric-kind.sokbc"

check_output "SOK-written bytecode verifier" ../../examples/self_hosting_verifier.expected "$binary" run --stdlib ../../compiler ../../examples/self_hosting_verifier.sok

# Exercises the verifier worklist through native CLI execution.
check_output "SOK-written bytecode verifier control-flow worklist" ../../examples/self_hosting_verifier.expected "$binary" run --stdlib ../../compiler ../../examples/self_hosting_verifier.sok

# Build a minimal valid SOKBC v2 program: print "hello", then halt.
python3 - "$tmp_dir/hello.sokbc" <<'PY'
import struct
import sys
path = sys.argv[1]
data = bytearray(b"SOKBC\r\n\x1a")
data += struct.pack("<IIIII", 2, 1, 3, 0, 3)
data += b"\x03" + struct.pack("<I", 5) + b"hello"
data += struct.pack("<III", 1, 0, 0)  # CONST 0
data += struct.pack("<III", 6, 0, 0)  # PRINT
data += struct.pack("<III", 0, 0, 0)  # HALT
for _ in range(3):
    data += struct.pack("<III", 1, 1, 0xffffffff)  # source map without source text
with open(path, "wb") as output:
    output.write(data)
PY
printf 'hello\n' > "$tmp_dir/hello.expected"
check_output "CLI bytecode execution" "$tmp_dir/hello.expected" "$binary" run-bytecode "$tmp_dir/hello.sokbc"

# Compile a source file through the SOK-written pipeline, encode SOKBC v2,
# then execute the resulting file in a fresh native VM process.
"$binary" compile-native --compiler ../../compiler "$smoke" "$tmp_dir/self-hosted.sokbc"
check_output "SOK-written compiler to SOKBC then native VM" "$smoke_expected" "$binary" run-bytecode "$tmp_dir/self-hosted.sokbc"

# Bytecode IMPORT instructions use the same confined, cached module loader as source execution.
mkdir -p "$tmp_dir/bytecode-imports"
printf 'paké helper\ntulis "main"\n' > "$tmp_dir/bytecode-imports/main.sok"
printf 'paké leaf\ntulis "helper"\n' > "$tmp_dir/bytecode-imports/helper.sok"
printf 'tulis "leaf"\n' > "$tmp_dir/bytecode-imports/leaf.sok"
"$binary" compile-native --compiler ../../compiler "$tmp_dir/bytecode-imports/main.sok" "$tmp_dir/bytecode-imports/main.sokbc"
printf 'leaf\nhelper\nmain\n' > "$tmp_dir/bytecode-imports.expected"
check_output "SOKBC nested local module imports" "$tmp_dir/bytecode-imports.expected" "$binary" run-bytecode "$tmp_dir/bytecode-imports/main.sokbc"

mkdir -p "$tmp_dir/bytecode-stdlib"
printf 'paké teks\ntulis "stdlib-loaded"\n' > "$tmp_dir/bytecode-stdlib/main.sok"
"$binary" compile-native --compiler ../../compiler "$tmp_dir/bytecode-stdlib/main.sok" "$tmp_dir/bytecode-stdlib/main.sokbc"
printf 'stdlib-loaded\n' > "$tmp_dir/bytecode-stdlib.expected"
check_output "SOKBC standard library module import" "$tmp_dir/bytecode-stdlib.expected" "$binary" run-bytecode --stdlib ../../stdlib "$tmp_dir/bytecode-stdlib/main.sokbc"

# Source maps retain the actual source line and the bytecode VM reports it on failure.
printf 'tulis "aman"\ntulis [1][2]\n' > "$tmp_dir/source-map.sok"
"$binary" compile-native --compiler ../../compiler "$tmp_dir/source-map.sok" "$tmp_dir/source-map.sokbc"
if diagnostic="$("$binary" run-bytecode "$tmp_dir/source-map.sokbc" 2>&1)"; then
  echo "out-of-range index unexpectedly succeeded" >&2
  exit 1
fi
case "$diagnostic" in
  *"line 2, column "*'tulis [1][2]'*'^'*) ;;
  *)
    printf 'source-aware runtime diagnostic missing expected location:\n%s\n' "$diagnostic" >&2
    exit 1
    ;;
esac

# Round-trip a function prototype and CALL through the binary codec/VM path.
python3 - "$tmp_dir/function.sokbc" <<'PY'
import struct
import sys
path = sys.argv[1]
data = bytearray(b"SOKBC\r\n\x1a")
data += struct.pack("<IIIII", 2, 6, 15, 1, 15)
constants = [(3, b"add"), (3, b"a"), (3, b"b"), (3, b"+")]
for tag, value in constants:
    data += bytes([tag]) + struct.pack("<I", len(value)) + value
# Each v2 numeric constant stores its numeric-kind byte after the IEEE-754 payload.
for number in (5.0, 7.0):
    data += bytes([2]) + struct.pack("<d", number) + bytes([0])
instructions = [
    (16, 7, 0), (8, 0, 0), (2, 1, 0), (2, 2, 0),
    (17, 3, 0), (9, 0, 0), (25, 0, 0), (5, 0, 0),
    (3, 0, 0), (2, 0, 0), (1, 4, 0), (1, 5, 0),
    (24, 2, 0), (6, 0, 0), (0, 0, 0)
]
for instruction in instructions:
    data += struct.pack("<III", *instruction)
data += struct.pack("<IIII", 0, 2, 1, 7) + struct.pack("<II", 1, 2)
for _ in instructions:
    data += struct.pack("<III", 1, 1, 0xffffffff)
with open(path, "wb") as output:
    output.write(data)
PY
printf '12\n' > "$tmp_dir/function.expected"
check_output "CLI bytecode function prototype execution" "$tmp_dir/function.expected" "$binary" run-bytecode "$tmp_dir/function.sokbc"
printf 'SOKBC' > "$tmp_dir/truncated.sokbc"
if "$binary" run-bytecode "$tmp_dir/truncated.sokbc" >/dev/null 2>&1; then
  echo "truncated bytecode unexpectedly succeeded" >&2
  exit 1
fi
printf 'NOTSOKBC' > "$tmp_dir/invalid-magic.sokbc"
if "$binary" run-bytecode "$tmp_dir/invalid-magic.sokbc" >/dev/null 2>&1; then
  echo "invalid bytecode magic unexpectedly succeeded" >&2
  exit 1
fi
