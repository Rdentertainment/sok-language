#!/bin/sh
set -eu
binary="$1"
vm="$2"
program="$3"
tmp_dir="$(mktemp -d)"
trap 'rm -rf "$tmp_dir"' EXIT HUP INT TERM
compiler_dir="$tmp_dir/compiler"
cp -R ../../compiler "$compiler_dir"
cp ../../runtime/vm.sok "$compiler_dir/vm.sok"
cp "$program" "$compiler_dir/test_sok_owned_vm.sok"
"$binary" run "$compiler_dir/test_sok_owned_vm.sok" > "$tmp_dir/output.txt"
python3 - "$tmp_dir/output.txt" "$vm" "$tmp_dir" <<'PY'
from pathlib import Path
import subprocess
import sys

lines = Path(sys.argv[1]).read_text(encoding="utf-8").splitlines()
vm = sys.argv[2]
root = Path(sys.argv[3])
index = 0
cases = 0
negative = 0
while index < len(lines) and lines[index].startswith("CASE:"):
    name = lines[index][5:]
    index += 1
    if index >= len(lines) or lines[index] != "leres":
        raise SystemExit(f"SOK VM failed valid case {name}: {lines[index:index + 2]!r}")
    index += 1
    output_count = int(lines[index])
    index += 1
    output = lines[index:index + output_count]
    if len(output) != output_count:
        raise SystemExit(f"truncated VM output for {name}")
    index += output_count
    if index >= len(lines) or lines[index] != f"BYTECODE:{name}":
        raise SystemExit(f"missing serialized oracle program for {name}")
    index += 1
    if index >= len(lines) or lines[index] != "leres":
        raise SystemExit(f"SOK serializer failed for {name}: {lines[index:index + 2]!r}")
    index += 1
    length = int(lines[index])
    index += 1
    values = [int(value) for value in lines[index:index + length]]
    if len(values) != length or any(value < 0 or value > 255 for value in values):
        raise SystemExit(f"invalid serialized byte sequence for {name}")
    index += length
    artifact = root / f"{name}.sokbc"
    artifact.write_bytes(bytes(values))
    result = subprocess.run(
        [vm, str(artifact)], check=False, capture_output=True,
        text=True, encoding="utf-8"
    )
    expected = "".join(value + "\n" for value in output)
    if result.returncode != 0 or result.stderr or result.stdout != expected:
        raise SystemExit(
            f"native VM parity failed for {name}: expected={expected!r}, "
            f"stdout={result.stdout!r}, stderr={result.stderr!r}, "
            f"status={result.returncode}"
        )
    cases += 1

if index >= len(lines) or lines[index] != "SOK_ONLY:halt_with_stack":
    raise SystemExit(f"missing SOK-only residual-stack HALT fixture: {lines[index:index + 2]!r}")
index += 1
if index >= len(lines) or lines[index] != "leres":
    raise SystemExit("SOK VM rejected HALT with a residual operand stack")
index += 1
if index >= len(lines) or lines[index] != "0":
    raise SystemExit("HALT with residual stack unexpectedly produced output")
index += 1

if index >= len(lines) or lines[index] != "SOK_ONLY:object_identity":
    raise SystemExit(f"missing SOK-only object identity fixture: {lines[index:index + 2]!r}")
index += 1
if index >= len(lines) or lines[index] != "leres":
    raise SystemExit("SOK-only object identity descriptor was rejected")
index += 1
identity_count = int(lines[index])
index += 1
identity_output = lines[index:index + identity_count]
if identity_output != ["leres", "salah", "leres", "salah"]:
    raise SystemExit(
        "object identity equality mismatch: "
        f"expected=['leres', 'salah', 'leres', 'salah'], actual={identity_output!r}"
    )
index += identity_count

if index >= len(lines) or lines[index] != "NATIVE_ONLY:object_identity":
    raise SystemExit(f"missing native-only object identity oracle: {lines[index:index + 2]!r}")
index += 1
if index >= len(lines) or lines[index] != "leres":
    raise SystemExit("SOK serializer rejected native object identity oracle")
index += 1
native_identity_length = int(lines[index])
index += 1
native_identity_values = [int(value) for value in lines[index:index + native_identity_length]]
if len(native_identity_values) != native_identity_length or any(
    value < 0 or value > 255 for value in native_identity_values
):
    raise SystemExit("invalid native object identity byte sequence")
index += native_identity_length
native_identity_artifact = root / "native_object_identity.sokbc"
native_identity_artifact.write_bytes(bytes(native_identity_values))
native_identity_result = subprocess.run(
    [vm, str(native_identity_artifact)], check=False, capture_output=True,
    text=True, encoding="utf-8"
)
expected_identity = "leres\nsalah\nleres\nsalah\n"
if (
    native_identity_result.returncode != 0
    or native_identity_result.stderr
    or native_identity_result.stdout != expected_identity
):
    raise SystemExit(
        "native object identity parity failed: "
        f"expected={expected_identity!r}, "
        f"stdout={native_identity_result.stdout!r}, "
        f"stderr={native_identity_result.stderr!r}, "
        f"status={native_identity_result.returncode}"
    )

expected_negative = {
    "unknown_opcode": 0,
    "bad_constant_index": 0,
    "stack_underflow": 0,
    "binary_underflow": 0,
    "binary_type_error": 2,
    "binary_modulo_zero": 2,
    "binary_division_zero": 2,
    "binary_modulo_infinite_dividend": 2,
    "binary_modulo_infinite_divisor_sign": 2,
    "binary_modulo_nan": 2,
    "binary_add_overflow": 2,
    "invalid_reserved_operand": 0,
    "missing_operand": 0,
    "prototype_not_supported": -1,
    "duplicate_binding": 3,
    "missing_name": 0,
    "immutable_assignment": 3,
    "scope_underflow": 0,
    "invalid_jump_target": 0,
    "nonterminating_loop": 0,
    "invalid_neg_type": 1,
    "unary_underflow": 0,
}
while index < len(lines) and lines[index].startswith("NEGATIVE:"):
    marker = lines[index]
    name = marker[9:]
    index += 1
    if name not in expected_negative:
        raise SystemExit(f"unknown negative fixture {name!r}")
    if lines[index] != "salah":
        raise SystemExit(f"negative fixture {name} was accepted")
    index += 1
    instruction = int(lines[index])
    index += 1
    error = lines[index]
    index += 1
    if instruction != expected_negative[name] or not error:
        raise SystemExit(
            f"negative fixture {name} mismatch: instruction={instruction}, error={error!r}"
        )
    negative += 1




if cases != 9 or negative != len(expected_negative):
    raise SystemExit(f"VM-S2D coverage mismatch: valid={cases}, negative={negative}")
print(f"SOK-owned VM-S2D passed: {cases} scalar native-oracle cases, SOK and native object identity cases, {negative} rejection cases")
PY
