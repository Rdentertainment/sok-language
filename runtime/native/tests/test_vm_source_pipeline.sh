#!/bin/sh
set -eu
binary="$1"
tmp_dir="$(mktemp -d)"
trap 'rm -rf "$tmp_dir"' EXIT HUP INT TERM
compiler_dir="$tmp_dir/compiler"
cp -R ../../compiler "$compiler_dir"
cp ../../runtime/vm.sok "$compiler_dir/vm.sok"
cp ../../runtime/vm_source_pipeline.sok "$compiler_dir/vm_source_pipeline.sok"
cp tests/fixtures/vm_source_pipeline.sok "$compiler_dir/test_vm_source_pipeline.sok"

"$binary" run "$compiler_dir/test_vm_source_pipeline.sok" > "$tmp_dir/output.txt"
python3 - "$tmp_dir/output.txt" "$binary" <<'PY'
from pathlib import Path
import subprocess
import sys

lines = Path(sys.argv[1]).read_text(encoding="utf-8").splitlines()
expected = {
    "arithmetic": ("leres", "run", "kosong", ["5"]),
    "branch": ("leres", "run", "kosong", ["5"]),
    "while": ("leres", "run", "kosong", ["0", "1", "2"]),
    "iterate_list": ("leres", "run", "kosong", ["3", "5", "8"]),
    "iterate_empty_list": ("leres", "run", "kosong", ["9"]),
    "iterate_string_unicode": ("leres", "run", "kosong", ["A", "é", "😀"]),
    "iterate_empty_string": ("leres", "run", "kosong", ["11"]),
    "iterate_function_local_return": ("leres", "run", "kosong", ["7"]),
    "iterate_nested": ("leres", "run", "kosong", ["14", "15", "24", "25"]),
    "iterate_function_call": ("leres", "run", "kosong", ["4", "6", "8"]),
    "iterate_dictionary_unsupported": ("salah", "run", "TYPE_ERROR", ["*"]),
    "list_index": ("leres", "run", "kosong", ["20"]),
    "list_negative_index": ("leres", "run", "kosong", ["30"]),
    "list_store_index": ("leres", "run", "kosong", ["99"]),
    "dictionary_index": ("leres", "run", "kosong", ["8"]),
    "dictionary_duplicate_key": ("leres", "run", "kosong", ["9"]),
    "dictionary_store_index": ("leres", "run", "kosong", ["2"]),
    "unicode_string_index": ("leres", "run", "kosong", ["é"]),
    "unicode_supplementary_index": ("leres", "run", "kosong", ["😀"]),
    "string_negative_index": ("leres", "run", "kosong", ["a"]),
    "list_index_bad_type": ("salah", "run", "INDEX_ERROR", ["6"]),
    "list_index_error_stops": ("salah", "run", "INDEX_ERROR", ["*"]),
    "string_index_bad_type": ("salah", "run", "TYPE_ERROR", ["4"]),
    "dictionary_missing_key": ("salah", "run", "KEY_ERROR", ["6"]),
    "empty_list": ("salah", "run", "INDEX_ERROR", ["*"]),
    "empty_dictionary": ("salah", "run", "KEY_ERROR", ["*"]),
    "list_order": ("leres", "run", "kosong", ["11", "33"]),
    "list_store_negative": ("leres", "run", "kosong", ["44"]),
    "dictionary_bool_number_keys": ("leres", "run", "kosong", ["9", "8"]),
    "string_index_fractional": ("salah", "run", "TYPE_ERROR", ["*"]),
    "list_index_fractional": ("salah", "run", "INDEX_ERROR", ["*"]),
    "string_index_out_of_range": ("salah", "run", "INDEX_ERROR", ["*"]),
    "list_store_out_of_range": ("salah", "run", "INDEX_ERROR", ["*"]),
    "list_store_bad_type": ("salah", "run", "INDEX_ERROR", ["*"]),
    "list_store_error_stops": ("salah", "run", "INDEX_ERROR", ["*"]),
    "dictionary_store_bad_key": ("salah", "run", "TYPE_ERROR", ["*"]),
    "dictionary_bad_key": ("salah", "run", "TYPE_ERROR", ["*"]),
    "dictionary_lookup_bad_key": ("salah", "run", "KEY_ERROR", ["*"]),
    "zero_arg_function": ("leres", "run", "kosong", ["42"]),
    "multi_arg_function": ("leres", "run", "kosong", ["37"]),
    "mutable_parameter": ("leres", "run", "kosong", ["5"]),
    "wrong_arity": ("salah", "run", "ARITY_ERROR", ["4"]),
    "implicit_null_return": ("leres", "run", "kosong", ["kosong"]),
    "nested_call": ("leres", "run", "kosong", ["12"]),
    "recursion": ("leres", "run", "kosong", ["15"]),
    "lexical_closure": ("leres", "run", "kosong", ["7"]),
    "caller_only_binding": ("leres", "run", "kosong", ["7"]),
    "call_depth_limit": ("salah", "run", "CALL_DEPTH_LIMIT", ["10"]),
    "semantic_error": ("salah", "semantic", "SEMANTIC_ERROR", ["-1"]),
    "parse_error": ("salah", "parse", "PARSE_ERROR", ["-1"]),
    "iterate_binding_scope": ("salah", "semantic", "SEMANTIC_ERROR", ["-1"]),
    "iterate_orphan_next": ("salah", "verify", "ITERATOR_UNDERFLOW", ["0"]),
    "iterate_function_orphan_next": ("salah", "verify", "ITERATOR_UNDERFLOW", ["1"]),
    "iterate_depth_join_mismatch": ("salah", "verify", "ITERATOR_MISMATCH", ["4"]),
    "iterate_operand_stack_imbalance": ("salah", "verify", "INVALID_CONTROL_FLOW", ["3"]),
    "iterate_invalid_binding": ("salah", "verify", "INVALID_OPERAND", ["0"]),
    "iterate_out_of_region_target": ("salah", "verify", "INVALID_CONTROL_FLOW", ["0"]),
}
index = 0
seen = []
observed_outputs = {}
while index < len(lines):
    marker = lines[index]
    if not marker.startswith("CASE:"):
        raise SystemExit(f"unexpected output at line {index + 1}: {marker!r}")
    name = marker[5:]
    index += 1
    if name not in expected:
        raise SystemExit(f"unexpected case {name!r}")
    ok, stage, code, values = expected[name]
    actual_ok, actual_stage = lines[index:index + 2]
    index += 2
    if (actual_ok, actual_stage) != (ok, stage):
        raise SystemExit(
            f"{name}: expected status/stage {(ok, stage)!r}, "
            f"got {(actual_ok, actual_stage)!r}"
        )
    actual_code = lines[index]
    index += 1
    if actual_code != code:
        raise SystemExit(f"{name}: expected error_code {code!r}, got {actual_code!r}")
    if ok == "leres":
        count = int(lines[index])
        index += 1
        actual_values = lines[index:index + count]
        index += count
    else:
        actual_values = [lines[index]]
        index += 1
    if values != ["*"] and actual_values != values:
        raise SystemExit(f"{name}: expected values {values!r}, got {actual_values!r}")
    seen.append(name)
    if ok == "leres":
        observed_outputs[name] = actual_values

if seen != list(expected):
    raise SystemExit(f"VM-S3 source pipeline cases mismatch: {seen!r}")
# Differentially execute identical source snippets through the native CLI
# (native compiler + native VM) and compare observable output with the
# SOK-written parser/compiler/VM pipeline results captured above.
native_cases = {
    "iterate_list": "robah xs = [3, 5, 8]\\nkeur item dina xs { tulis item }",
    "iterate_empty_list": "robah xs = []\\nkeur item dina xs { tulis item }\\ntulis 9",
    "iterate_string_unicode": 'keur hurup dina "Aé😀" { tulis hurup }',
    "iterate_empty_string": 'keur hurup dina "" { tulis hurup }\\ntulis 11',
    "iterate_function_local_return": "fungsi kahiji(xs) { keur item dina xs { balikeun item }\\n balikeun 0 }\\ntulis kahiji([7, 8])",
    "iterate_nested": "robah xs = [1, 2]\\nrobah ys = [4, 5]\\nkeur x dina xs { keur y dina ys { tulis x * 10 + y } }",
    "iterate_function_call": "fungsi dua(x) { balikeun x * 2 }\\nrobah xs = [2, 3, 4]\\nkeur x dina xs { tulis dua(x) }",
    "list_index": "robah xs = [10, 20, 30]\\ntulis xs[1]",
    "list_negative_index": "robah xs = [10, 20, 30]\\ntulis xs[-1]",
    "list_store_negative": "robah xs = [1, 2, 3]\\nxs[-1] = 44\\ntulis xs[2]",
    "list_order": "robah xs = [11, 22, 33]\\ntulis xs[0]\\ntulis xs[2]",
    "dictionary_index": 'robah data = {"a": 7, "b": 8}\\ntulis data["b"]',
    "dictionary_duplicate_key": 'robah data = {"a": 1, "a": 9}\\ntulis data["a"]',
    "dictionary_store_index": 'robah data = {"a": 1}\\ndata["b"] = 2\\ntulis data["b"]',
    "dictionary_bool_number_keys": "robah data = {leres: 5, 1: 9, salah: 7, 0: 8}\\ntulis data[leres]\\ntulis data[0]",
    "unicode_string_index": 'robah text = "café"\\ntulis text[3]',
    "unicode_supplementary_index": 'robah text = "A😀B"\\ntulis text[1]',
}
for name, source in native_cases.items():
    source_path = Path(sys.argv[1]).parent / f"native-differential-{name}.sok"
    source_path.write_text(source.replace("\\n", "\n") + "\n", encoding="utf-8")
    result = subprocess.run(
        [sys.argv[2], "run", str(source_path)], check=False,
        capture_output=True, text=True, encoding="utf-8"
    )
    actual = result.stdout.splitlines()
    expected_output = observed_outputs[name]
    if result.returncode != 0 or result.stderr or actual != expected_output:
        raise SystemExit(
            f"native-vs-SOK differential mismatch for {name}: "
            f"SOK={expected_output!r}, native={actual!r}, "
            f"stderr={result.stderr!r}, status={result.returncode}"
        )


# Compare the structured SOK-owned error_code with the native VM's public
# diagnostic category. The native CLI currently exposes these categories as
# stable diagnostic text rather than a machine-readable error enum.
native_error_cases = {
    "iterate_dictionary_unsupported": (r'robah data = {"a": 1}\nkeur item dina data { tulis item }', "type error"),
    "list_index_bad_type": (r'robah xs = [1, 2]\ntulis xs["x"]', "index error"),
    "list_index_error_stops": (r'robah xs = [1]\ntulis xs[9]\ntulis 777', "index error"),
    "string_index_bad_type": (r'robah text = "abc"\ntulis text["a"]', "type error"),
    "dictionary_missing_key": (r'robah data = {"a": 1}\ntulis data["missing"]', "key error"),
    "empty_list": (r'robah xs = []\ntulis xs[0]', "index error"),
    "empty_dictionary": (r'robah data = {}\ntulis data["missing"]', "key error"),
    "string_index_fractional": (r'robah text = "abc"\ntulis text[1.5]', "type error"),
    "list_index_fractional": (r'robah xs = [1, 2]\ntulis xs[1.5]', "index error"),
    "string_index_out_of_range": (r'robah text = "abc"\ntulis text[9]', "index error"),
    "list_store_out_of_range": (r'robah xs = [1, 2]\nxs[9] = 3', "index error"),
    "list_store_bad_type": (r'robah xs = [1, 2]\nxs["x"] = 3', "index error"),
    "list_store_error_stops": (r'robah xs = [1]\nxs[9] = 3\ntulis 777', "index error"),
    "dictionary_store_bad_key": (r'robah data = {}\ndata[[]] = 3', "type error"),
    "dictionary_bad_key": (r'robah data = {[1]: "bad"}\ntulis data[1]', "type error"),
    "dictionary_lookup_bad_key": (r'robah data = {"a": 1}\ntulis data[[]]', "key error"),
}
for name, (source, expected_error) in native_error_cases.items():
    source_path = Path(sys.argv[1]).parent / f"native-error-{name}.sok"
    source_path.write_text(source.replace("\\n", "\n") + "\n", encoding="utf-8")
    result = subprocess.run(
        [sys.argv[2], "run", str(source_path)], check=False,
        capture_output=True, text=True, encoding="utf-8"
    )
    if result.returncode == 0 or expected_error not in result.stderr.lower():
        raise SystemExit(
            f"native error-category mismatch for {name}: "
            f"expected {expected_error!r}, stderr={result.stderr!r}, "
            f"stdout={result.stdout!r}, status={result.returncode}"
        )
    if result.stdout:
        raise SystemExit(
            f"native continued execution after {name}: stdout={result.stdout!r}"
        )

print("SOK-owned VM-S3C source pipeline cases passed; S3B2 differentials plus S3C list/string/nested/function iteration differentials passed")
PY
