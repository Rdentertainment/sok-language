#!/bin/sh
set -eu

if [ "$#" -ne 2 ]; then
    echo "usage: $0 <sok-binary> <compiler-directory>" >&2
    exit 64
fi

binary=$1
compiler=$2
tmp_dir=$(mktemp -d)
trap 'rm -rf "$tmp_dir"' EXIT HUP INT TERM
cp -R "$compiler" "$tmp_dir/compiler"
compiler="$tmp_dir/compiler"

modules="lexer parser semantic verifier bytecode native pipeline module_interfaces"
for module in $modules; do
    source="$compiler/$module.sok"
    output="$tmp_dir/$module.sokbc"
    echo "bootstrap smoke: compile $module.sok"
    timeout 180s "$binary" compile-native --compiler "$compiler" "$source" "$output"
    echo "bootstrap smoke: execute $module.sokbc"
    timeout 60s "$binary" run-bytecode --stdlib "$compiler" "$output" >/dev/null
done

forward_source="../../examples/self_hosting_forward_function.sok"
forward_expected="../../examples/self_hosting_forward_function.expected"
forward_bytecode="$tmp_dir/forward-function.sokbc"
forward_output="$tmp_dir/forward-function.out"
echo "bootstrap smoke: compile parser newline and top-level block fixture"
parser_fixture="$tmp_dir/parser-fixture.sokbc"
parser_output="$tmp_dir/parser-fixture.out"
"$binary" compile-native --compiler "$compiler" ../../examples/self_hosting_if_separator.sok "$parser_fixture"
"$binary" run-bytecode --stdlib "$compiler" "$parser_fixture" > "$parser_output"
printf 'leres\nleres\nleres\nleres\nleres\nleres\n' > "$tmp_dir/parser-fixture.expected"
diff -u "$tmp_dir/parser-fixture.expected" "$parser_output"

echo "bootstrap smoke: verify SOK parser statement AST locations"
positions_fixture="$tmp_dir/statement-positions.sokbc"
positions_output="$tmp_dir/statement-positions.out"
"$binary" compile-native --compiler "$compiler" ../../examples/self_hosting_statement_positions.sok "$positions_fixture"
"$binary" run-bytecode --stdlib "$compiler" "$positions_fixture" > "$positions_output"
diff -u ../../examples/self_hosting_statement_positions.expected "$positions_output"

echo "bootstrap smoke: compile forward function fixture"
"$binary" compile-native --compiler "$compiler" "$forward_source" "$forward_bytecode"
"$binary" run-bytecode --stdlib "$compiler" "$forward_bytecode" > "$forward_output"
diff -u "$forward_expected" "$forward_output"

driver1="$tmp_dir/compile-native-1.sokbc"
driver2="$tmp_dir/compile-native-2.sokbc"
driver3="$tmp_dir/compile-native-3.sokbc"

# Build compiler modules as SOKBC beside their sources. The compiler driver
# should prefer these artifacts and must not invoke the C-host source compiler.
for module in $modules; do
    echo "bootstrap bytecode modules: compile $module.sokbc"
    timeout 180s "$binary" compile-native --compiler "$compiler" \
        "$compiler/$module.sok" "$compiler/$module.sokbc"
done

echo "bootstrap driver: build first compiler bytecode with native host"
timeout 180s "$binary" compile-native --compiler "$compiler" \
    "$compiler/compile_native.sok" "$driver1"

# Prove that bytecode-only mode does not silently fall back to source modules.
missing_compiler="$tmp_dir/missing-bytecode-compiler"
cp -R "$compiler" "$missing_compiler"
rm "$missing_compiler/lexer.sokbc"
echo "bootstrap driver: reject missing bytecode even when source exists"
if timeout 180s "$binary" compile-native --driver-bytecode "$driver1" \
    --bytecode-modules-only --compiler "$missing_compiler" \
    "$missing_compiler/compile_native.sok" "$tmp_dir/should-not-exist.sokbc" \
    >"$tmp_dir/bytecode-only.out" 2>"$tmp_dir/bytecode-only.err"; then
    echo "bytecode-only mode unexpectedly accepted a source-only module" >&2
    exit 1
fi
grep -q "bytecode-only mode: module 'lexer' has no .sokbc artifact" \
    "$tmp_dir/bytecode-only.err"

# Stage 2: use the SOK bytecode compiler to rebuild every compiler module.
# Stage-1 artifacts remain the import set; generated outputs live elsewhere.
stage2="$tmp_dir/stage2"
mkdir "$stage2"
for module in $modules compile_native; do
    source="$compiler/$module.sok"
    output="$stage2/$module.sokbc"
    echo "bootstrap stage 2: compile $module.sok with bytecode-only driver"
    timeout 180s "$binary" compile-native --driver-bytecode "$driver1" \
        --bytecode-modules-only --compiler "$compiler" "$source" "$output"
    if [ "$module" = "compile_native" ]; then
        cmp "$driver1" "$output"
    else
        cmp "$compiler/$module.sokbc" "$output"
    fi
done

echo "bootstrap driver: use bytecode-only driver to rebuild itself"
timeout 180s "$binary" compile-native --driver-bytecode "$driver1" \
    --bytecode-modules-only --compiler "$compiler" \
    "$compiler/compile_native.sok" "$driver2"

echo "bootstrap driver: use rebuilt bytecode-only driver for a second generation"
timeout 180s "$binary" compile-native --driver-bytecode "$driver2" \
    --bytecode-modules-only --compiler "$compiler" \
    "$compiler/compile_native.sok" "$driver3"

cmp "$stage2/compile_native.sokbc" "$driver2"
cmp "$driver2" "$driver3"
echo "bootstrap driver: repeated bytecode output is deterministic"

manifest_output=${SOK_BOOTSTRAP_MANIFEST_OUTPUT:-"$tmp_dir/bootstrap-manifest.json"}
python3 ../../tools/write_bootstrap_manifest.py \
    --compiler-dir "$compiler" \
    --stage1-driver "$driver1" \
    --stage2-dir "$stage2" \
    --stage2-driver "$driver2" \
    --stage3-driver "$driver3" \
    --output "$manifest_output"

echo "all SOK compiler modules compiled and executed through SOKBC"
