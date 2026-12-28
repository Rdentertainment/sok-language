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
python3 - "$program" "$compiler_dir" <<'PY'
from pathlib import Path
import sys

source = Path(sys.argv[1]).read_text(encoding="utf-8")
compiler_dir = Path(sys.argv[2])

scalar_marker = 'robah scalar ='
minimum_marker = 'robah minimum_subnormal ='
object_marker = 'robah object_identity ='
negative_marker = 'expect_failure("invalid_neg_type"'

# Run the monolithic fixture in isolated native processes. This preserves the
# complete expected coverage while preventing case accumulation from exhausting
# the sandbox or CI runner.
scalar_start = source.index(scalar_marker)
minimum_start = source.index(minimum_marker)
object_start = source.index(object_marker)
negative_start = source.index(negative_marker)
header = source[:scalar_start]

core = header + source[scalar_start:minimum_start]
numeric = header + source[minimum_start:object_start]
objects = header + source[object_start:negative_start]

infinite_marker = 'robah infinite_buffer ='
sok_only_marker = 'fungsi expect_sok_only_failure'
infinite_start = source.index(infinite_marker)
sok_only_start = source.index(sok_only_marker)
negative_setup = '''
robah infinite_buffer = jieun_byte()
tambah_byte(infinite_buffer, 0)
tambah_byte(infinite_buffer, 0)
tambah_byte(infinite_buffer, 0)
tambah_byte(infinite_buffer, 0)
tambah_byte(infinite_buffer, 0)
tambah_byte(infinite_buffer, 0)
tambah_byte(infinite_buffer, 240)
tambah_byte(infinite_buffer, 127)
robah infinite_value = baca_f64_byte(infinite_buffer, 0)

robah nan_buffer = jieun_byte()
tambah_byte(nan_buffer, 1)
tambah_byte(nan_buffer, 0)
tambah_byte(nan_buffer, 0)
tambah_byte(nan_buffer, 0)
tambah_byte(nan_buffer, 0)
tambah_byte(nan_buffer, 0)
tambah_byte(nan_buffer, 248)
tambah_byte(nan_buffer, 127)
robah nan_value = baca_f64_byte(nan_buffer, 0)

robah finite_buffer = jieun_byte()
tambah_byte(finite_buffer, 255)
tambah_byte(finite_buffer, 255)
tambah_byte(finite_buffer, 255)
tambah_byte(finite_buffer, 255)
tambah_byte(finite_buffer, 255)
tambah_byte(finite_buffer, 255)
tambah_byte(finite_buffer, 239)
tambah_byte(finite_buffer, 127)
robah finite_large_value = baca_f64_byte(finite_buffer, 0)
'''
reserved_marker = 'expect_failure("invalid_reserved_operand"'
modulo_marker = 'expect_failure("binary_modulo_infinite_dividend"'
binary_marker = 'expect_failure("binary_type_error"'
underflow_marker = 'expect_failure("binary_underflow"'
reserved_start = source.index(reserved_marker)
modulo_start = source.index(modulo_marker)
binary_start = source.index(binary_marker)
underflow_start = source.index(underflow_marker)
jump_marker = 'expect_failure("invalid_jump_target"'
unknown_marker = 'expect_failure("unknown_opcode"'
stack_marker = 'expect_failure("stack_underflow"'
jump_start = source.index(jump_marker)
unknown_start = source.index(unknown_marker)
stack_start = source.index(stack_marker)
negative_basic_unary = header + source[negative_start:jump_start]
negative_basic_control = header + source[jump_start:unknown_start]
negative_basic_stack = header + source[unknown_start:underflow_start]
negative_basic_stack_binary = header + source[underflow_start:binary_start]
negative_basic_binary = header + source[binary_start:infinite_start] + negative_setup + source[modulo_start:reserved_start]
negative_basic_descriptor = header + source[reserved_start:sok_only_start]
negative_sok_only = header + source[sok_only_start:]

for name, content in (
    ("core", core),
    ("numeric", numeric),
    ("objects", objects),
    ("negative_basic_unary", negative_basic_unary),
    ("negative_basic_control", negative_basic_control),
    ("negative_basic_stack", negative_basic_stack),
    ("negative_basic_stack_binary", negative_basic_stack_binary),
    ("negative_basic_binary", negative_basic_binary),
    ("negative_basic_descriptor", negative_basic_descriptor),
    ("negative_sok_only", negative_sok_only),
):
    (compiler_dir / f"sok_owned_vm_{name}.sok").write_text(content, encoding="utf-8")
PY
: > "$tmp_dir/output.txt"
for fixture in core numeric objects negative_basic_unary negative_basic_control negative_basic_stack negative_basic_stack_binary negative_basic_binary negative_basic_descriptor negative_sok_only; do
    echo "SOK-owned VM fixture: $fixture" >&2
    "$binary" run "$compiler_dir/sok_owned_vm_${fixture}.sok" >> "$tmp_dir/output.txt"
done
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
negative_names = []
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
    negative_names.append(name)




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
    missing_negative = sorted(set(expected_negative) - set(negative_names))
    raise SystemExit(
        f"VM-S2D coverage mismatch: valid={cases}, negative={negative}, "
        f"SOK-only={sok_only_negative}, missing-negative={missing_negative}"
    )
print(f"SOK-owned VM-S2D passed: {cases} scalar native-oracle cases, SOK and native object identity cases, {negative} rejection cases, {sok_only_negative} SOK-only resource-limit cases")
PY
