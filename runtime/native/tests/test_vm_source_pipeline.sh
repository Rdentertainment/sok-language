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
python3 - "$tmp_dir/output.txt" <<'PY'
from pathlib import Path
import sys

lines = Path(sys.argv[1]).read_text(encoding="utf-8").splitlines()
expected = {
    "arithmetic": ("leres", "run", "kosong", ["5"]),
    "branch": ("leres", "run", "kosong", ["5"]),
    "while": ("leres", "run", "kosong", ["0", "1", "2"]),
    "list_index": ("leres", "run", "kosong", ["20"]),
    "list_negative_index": ("leres", "run", "kosong", ["30"]),
    "list_store_index": ("leres", "run", "kosong", ["99"]),
    "dictionary_index": ("leres", "run", "kosong", ["8"]),
    "dictionary_duplicate_key": ("leres", "run", "kosong", ["9"]),
    "dictionary_store_index": ("leres", "run", "kosong", ["2"]),
    "unicode_string_index": ("leres", "run", "kosong", ["é"]),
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
}
index = 0
seen = []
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

if seen != list(expected):
    raise SystemExit(f"VM-S3 source pipeline cases mismatch: {seen!r}")
print("SOK-owned VM-S3B2 source pipeline collection cases passed with existing S3A/S3B1 coverage")
PY
