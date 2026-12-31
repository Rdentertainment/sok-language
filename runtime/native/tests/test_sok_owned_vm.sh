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
mkdir -p "$tmp_dir/native-owner"
printf 'paké owner\ntulis owner_value()\ntulis owner_value()\n' > "$tmp_dir/native-owner/main.sok"
printf 'fungsi owner_value() {\n    balikeun 314\n}\n' > "$tmp_dir/native-owner/owner.sok"
"$binary" run "$tmp_dir/native-owner/main.sok" > "$tmp_dir/native-owner-output.txt"

# The host explicitly registers the trusted artifact. The loader falls back to
# it only when no project-local or stdlib vm module shadows it.
mkdir -p "$tmp_dir/trusted-project/trusted-runtime"
printf 'tulis __sok_vm_private_probe()\n' > "$tmp_dir/trusted-project/trusted-runtime/vm.sok"
printf 'paké vm\n' > "$tmp_dir/trusted-project/main.sok"
"$binary" run --trusted-vm "$tmp_dir/trusted-project/trusted-runtime/vm.sok" \
    "$tmp_dir/trusted-project/main.sok" > "$tmp_dir/trusted-output.txt"
test "$(cat "$tmp_dir/trusted-output.txt")" = "SOK_VM_PRIVATE_OK"

# Functions created by the trusted VM retain provenance after import returns.
printf 'fungsi check() {\n    tulis __sok_vm_private_probe()\n}\n' > "$tmp_dir/trusted-project/trusted-runtime/vm.sok"
printf 'paké vm\ncheck()\n' > "$tmp_dir/trusted-project/main.sok"
"$binary" run --trusted-vm "$tmp_dir/trusted-project/trusted-runtime/vm.sok" \
    "$tmp_dir/trusted-project/main.sok" > "$tmp_dir/trusted-function-output.txt"
test "$(cat "$tmp_dir/trusted-function-output.txt")" = "SOK_VM_PRIVATE_OK"

# A trusted VM function must suspend authority while invoking an ordinary callback.
printf 'tetep leaked = __sok_vm_private_probe\nfungsi call_user(callback) {\n    callback()\n}\n' > "$tmp_dir/trusted-project/trusted-runtime/vm.sok"
printf 'paké vm\nfungsi user_callback() { leaked() }\ncall_user(user_callback)\n' > "$tmp_dir/trusted-project/main.sok"
if "$binary" run --trusted-vm "$tmp_dir/trusted-project/trusted-runtime/vm.sok" \
    "$tmp_dir/trusted-project/main.sok" > "$tmp_dir/callback-output.txt" 2> "$tmp_dir/callback-error.txt"; then
    echo "ordinary callback unexpectedly inherited trusted VM authority" >&2
    exit 1
fi

# The private probe is not exported into the importing user's environment.
printf 'paké vm\ntulis __sok_vm_private_probe\n' > "$tmp_dir/trusted-project/main.sok"
if "$binary" run --trusted-vm "$tmp_dir/trusted-project/trusted-runtime/vm.sok" \
    "$tmp_dir/trusted-project/main.sok" > "$tmp_dir/private-export-output.txt" 2> "$tmp_dir/private-export-error.txt"; then
    echo "private VM probe unexpectedly exported to importing module" >&2
    exit 1
fi
printf 'paké vm\n' > "$tmp_dir/trusted-project/main.sok"

# Ordinary modules retain the right to export a user-defined similarly named binding.
mkdir -p "$tmp_dir/user-module"
printf 'paké helper\ntulis __sok_vm_private_probe\n' > "$tmp_dir/user-module/main.sok"
printf 'tetep __sok_vm_private_probe = 123\n' > "$tmp_dir/user-module/helper.sok"
"$binary" run "$tmp_dir/user-module/main.sok" > "$tmp_dir/user-module-output.txt"
test "$(cat "$tmp_dir/user-module-output.txt")" = "123"

# A nested ordinary module does not inherit the VM's private execution context.
printf 'paké helper\n' > "$tmp_dir/trusted-project/trusted-runtime/vm.sok"
printf 'tulis __sok_vm_private_probe()\n' > "$tmp_dir/trusted-project/trusted-runtime/helper.sok"
if "$binary" run --trusted-vm "$tmp_dir/trusted-project/trusted-runtime/vm.sok" \
    "$tmp_dir/trusted-project/main.sok" > "$tmp_dir/nested-output.txt" 2> "$tmp_dir/nested-error.txt"; then
    echo "ordinary nested module unexpectedly received trusted VM context" >&2
    exit 1
fi

# Project-local vm.sok takes precedence and must not inherit trust from a
# separately registered artifact.
printf 'tulis __sok_vm_private_probe()\n' > "$tmp_dir/trusted-project/vm.sok"
printf 'tulis "untrusted shadow"\n' > "$tmp_dir/trusted-project/trusted-runtime/vm.sok"
if "$binary" run --trusted-vm "$tmp_dir/trusted-project/trusted-runtime/vm.sok" \
    "$tmp_dir/trusted-project/main.sok" > "$tmp_dir/shadow-output.txt" 2> "$tmp_dir/shadow-error.txt"; then
    echo "project-local vm shadow unexpectedly received trusted VM context" >&2
    exit 1
fi

# An alias may be captured by trusted code, but it is unusable after that
# trusted module execution has returned to the ordinary importing program.
rm "$tmp_dir/trusted-project/vm.sok"
printf 'tetep leaked = __sok_vm_private_probe\n' > "$tmp_dir/trusted-project/trusted-runtime/vm.sok"
printf 'paké vm\nleaked()\n' > "$tmp_dir/trusted-project/main.sok"
if "$binary" run --trusted-vm "$tmp_dir/trusted-project/trusted-runtime/vm.sok" \
    "$tmp_dir/trusted-project/main.sok" > "$tmp_dir/alias-output.txt" 2> "$tmp_dir/alias-error.txt"; then
    echo "escaped private VM probe unexpectedly remained callable" >&2
    exit 1
fi

python3 - "$tmp_dir/output.txt" "$vm" "$tmp_dir" "$tmp_dir/native-owner-output.txt" <<'PY'
from pathlib import Path
import subprocess
import sys

lines = Path(sys.argv[1]).read_text(encoding="utf-8").splitlines()
vm = sys.argv[2]
root = Path(sys.argv[3])
native_owner_output = Path(sys.argv[4]).read_text(encoding="utf-8")
if native_owner_output != "314\n314\n":
    raise SystemExit(f"native module-loader closure oracle mismatch: {native_owner_output!r}")
index = 0
cases = 0
negative = 0
while index < len(lines) and lines[index].startswith("CASE:"):
    name = lines[index][5:]
    index += 1
    if index >= len(lines) or lines[index] != "leres":
        raise SystemExit(f"SOK VM failed valid case {name}: {lines[index:index + 2]!r}")
    index += 1
    if index >= len(lines) or lines[index] != "kosong":
        raise SystemExit(f"valid case {name} must return error_code=kosong")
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

if index >= len(lines) or lines[index] != "SOK_ONLY:object_identity":
    raise SystemExit(f"missing SOK-only object identity fixture: {lines[index:index + 2]!r}")
index += 1
if index >= len(lines) or lines[index] != "leres":
    raise SystemExit("SOK-only object identity descriptor was rejected")
index += 1
if index >= len(lines) or lines[index] != "kosong":
    raise SystemExit("SOK-only object identity must return error_code=kosong")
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

if index >= len(lines) or lines[index] != "SOK_ONLY:object_truthiness":
    raise SystemExit(f"missing SOK-only object truthiness fixture: {lines[index:index + 2]!r}")
index += 1
if index >= len(lines) or lines[index] != "leres":
    raise SystemExit("SOK-only object truthiness descriptor was rejected")
index += 1
if index >= len(lines) or lines[index] != "kosong":
    raise SystemExit("SOK-only object truthiness must return error_code=kosong")
index += 1
truthiness_count = int(lines[index])
index += 1
truthiness_output = lines[index:index + truthiness_count]
expected_truthiness = [
    "leres", "leres", "salah", "salah",
    "byte_true", "fungsi_true", "byte_true", "fungsi_true",
]
if truthiness_output != expected_truthiness:
    raise SystemExit(
        "object truthiness mismatch: "
        f"expected={expected_truthiness!r}, actual={truthiness_output!r}"
    )
index += truthiness_count

if index >= len(lines) or lines[index] != "SOK_ONLY:program_bound_closures":
    raise SystemExit(f"missing program-bound closure fixture: {lines[index:index + 2]!r}")
index += 1
if index >= len(lines) or lines[index] != "leres":
    raise SystemExit("program-bound closure execution failed")
index += 1
if index >= len(lines) or lines[index] != "kosong":
    raise SystemExit("program-bound closure must return error_code=kosong")
index += 1
foreign_output_count = int(lines[index])
index += 1
foreign_output = lines[index:index + foreign_output_count]
if foreign_output != ["314", "314"]:
    raise SystemExit(
        f"program-bound closure owner dispatch/snapshot mismatch: {foreign_output!r}"
    )
index += foreign_output_count

for marker, expected_values in [
    ("SOK_ONLY:nested_foreign_calls", ["314"]),
    ("SOK_ONLY:foreign_owner_recursion", ["1"]),
    ("SOK_ONLY:foreign_call_iterator_isolation", ["314", "314"]),
]:
    if index >= len(lines) or lines[index] != marker:
        raise SystemExit(f"missing SOK-only cross-program fixture {marker}: {lines[index:index + 2]!r}")
    index += 1
    if index >= len(lines):
        raise SystemExit(f"{marker} missing execution status")
    ok = lines[index]
    index += 1
    if index >= len(lines):
        raise SystemExit(f"{marker} missing error code")
    error_code = lines[index]
    index += 1
    if marker == "SOK_ONLY:foreign_call_iterator_isolation":
        error_message = lines[index] if index < len(lines) else "<missing>"
        index += 1
        error_instruction = lines[index] if index < len(lines) else "<missing>"
        index += 1
        if ok != "leres":
            raise SystemExit(f"{marker} failed: {error_code}: {error_message} at instruction {error_instruction}")
    elif ok != "leres":
        raise SystemExit(f"{marker} execution failed: {error_code}")
    if error_code != "kosong":
        raise SystemExit(f"{marker} must return error_code=kosong, got {error_code}")
    output_count = int(lines[index])
    index += 1
    output = lines[index:index + output_count]
    if output != expected_values:
        raise SystemExit(f"{marker} output mismatch: expected={expected_values!r}, actual={output!r}")
    index += output_count

expected_negative = {
    "unknown_opcode": 0,
    "invalid_descriptor": -1,
    "unsupported_version": -1,
    "invalid_constants_table": -1,
    "invalid_prototypes_table": -1,
    "invalid_instruction_record": 0,
    "invalid_opcode_type": 0,
    "missing_halt": 0,
    "bad_constant_index": 0,
    "stack_underflow": 0,
    "binary_underflow": 0,
    "binary_type_error": 2,
    "binary_unknown_operator": 2,
    "binary_modulo_zero": 2,
    "binary_division_zero": 2,
    "binary_modulo_infinite_dividend": 2,
    "binary_modulo_infinite_divisor_sign": 2,
    "binary_modulo_nan": 2,
    "binary_add_overflow": 2,
    "invalid_reserved_operand": 0,
    "missing_operand": 0,
    "invalid_prototype_overlap": 0,
    "invalid_prototype_index": 0,
    "function_branch_escape": 3,
    "function_fallthrough": 0,
    "return_outside_function": 0,
    "duplicate_binding": 3,
    "missing_name": 0,
    "immutable_assignment": 3,
    "scope_underflow": 0,
    "invalid_jump_target": 0,
    "nonterminating_loop": 0,
    "invalid_neg_type": 1,
    "unary_underflow": 0,
    "missing_closure_owner": 1,
    "invalid_closure_prototype_index": 1,
    "invalid_closure_prototype_range": 1,
    "invalid_closure_owner": 1,
    "forged_owner_marker": 1,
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
    error_code = lines[index]
    index += 1
    error = lines[index]
    index += 1
    expected_error_codes = {
        "unknown_opcode": "INVALID_OPCODE",
        "invalid_descriptor": "INVALID_DESCRIPTOR",
        "unsupported_version": "UNSUPPORTED_VERSION",
        "invalid_constants_table": "INVALID_TABLE",
        "invalid_prototypes_table": "INVALID_PROTOTYPE",
        "invalid_instruction_record": "INVALID_INSTRUCTION",
        "invalid_opcode_type": "INVALID_OPCODE",
        "missing_halt": "INVALID_CONTROL_FLOW",
        "bad_constant_index": "INVALID_CONSTANT",
        "stack_underflow": "STACK_UNDERFLOW",
        "binary_underflow": "STACK_UNDERFLOW",
        "binary_type_error": "TYPE_ERROR",
        "binary_unknown_operator": "TYPE_ERROR",
        "binary_modulo_zero": "ARITHMETIC_ERROR",
        "binary_division_zero": "ARITHMETIC_ERROR",
        "binary_modulo_infinite_dividend": "ARITHMETIC_ERROR",
        "binary_modulo_infinite_divisor_sign": "ARITHMETIC_ERROR",
        "binary_modulo_nan": "ARITHMETIC_ERROR",
        "binary_add_overflow": "ARITHMETIC_ERROR",
        "invalid_reserved_operand": "INVALID_OPERAND",
        "missing_operand": "INVALID_OPERAND",
        "invalid_prototype_overlap": "INVALID_PROTOTYPE",
        "invalid_prototype_index": "INVALID_PROTOTYPE",
        "function_branch_escape": "INVALID_CONTROL_FLOW",
        "function_fallthrough": "INVALID_PROTOTYPE",
        "return_outside_function": "INVALID_CONTROL_FLOW",
        "duplicate_binding": "DUPLICATE_BINDING",
        "missing_name": "NAME_ERROR",
        "immutable_assignment": "IMMUTABLE_ASSIGNMENT",
        "scope_underflow": "SCOPE_ERROR",
        "invalid_jump_target": "INVALID_TARGET",
        "nonterminating_loop": "EXECUTION_LIMIT",
        "invalid_neg_type": "TYPE_ERROR",
        "unary_underflow": "STACK_UNDERFLOW",
        "missing_closure_owner": "INVALID_CLOSURE",
        "invalid_closure_prototype_index": "INVALID_PROTOTYPE",
        "invalid_closure_prototype_range": "INVALID_CLOSURE_OWNER",
        "invalid_closure_owner": "INVALID_CLOSURE_OWNER",
        "forged_owner_marker": "INVALID_CLOSURE_OWNER",
    }
    if (
        instruction != expected_negative[name]
        or error_code != expected_error_codes[name]
        or not error
    ):
        raise SystemExit(
            f"negative fixture {name} mismatch: instruction={instruction}, error_code={error_code!r}, error={error!r}"
        )
    negative += 1




expected_sok_only = {
    "stack_growth_loop": "STACK_MISMATCH",
    "scope_limit": "SCOPE_LIMIT",
    "static_unreachable_underflow": "STACK_UNDERFLOW",
    "static_stack_mismatch": "STACK_MISMATCH",
    "function_stack_underflow": "STACK_UNDERFLOW",
    "function_stack_mismatch": "STACK_MISMATCH",
    "function_return_extra_stack": "INVALID_CONTROL_FLOW",
}
expected_sok_only_instruction = {
    "stack_growth_loop": 0,
    "scope_limit": 0,
    "static_unreachable_underflow": 2,
    "static_stack_mismatch": 5,
    "function_stack_underflow": 1,
    "function_stack_mismatch": 6,
    "function_return_extra_stack": 3,
}
sok_only_negative = 0
while index < len(lines) and lines[index].startswith("SOK_ONLY_NEGATIVE:"):
    name = lines[index][18:]
    index += 1
    if name not in expected_sok_only:
        raise SystemExit(f"unknown SOK-only negative fixture {name!r}")
    if lines[index] != "salah":
        raise SystemExit(f"SOK-only negative fixture {name} was accepted")
    index += 1
    instruction = int(lines[index])
    index += 1
    error_code = lines[index]
    index += 1
    error = lines[index]
    index += 1
    if instruction != expected_sok_only_instruction[name] or error_code != expected_sok_only[name] or not error:
        raise SystemExit(
            f"SOK-only negative fixture {name} mismatch: "
            f"instruction={instruction}, error_code={error_code!r}, error={error!r}"
        )
    sok_only_negative += 1

if cases != 8 or negative != len(expected_negative) or sok_only_negative != len(expected_sok_only):
    raise SystemExit(f"VM-S2D coverage mismatch: valid={cases}, negative={negative}, SOK-only={sok_only_negative}")
print(f"SOK-owned VM-S3D1 passed: {cases} scalar native-oracle cases, SOK and native object identity cases, {negative} rejection cases, {sok_only_negative} SOK-only resource-limit cases")
PY
