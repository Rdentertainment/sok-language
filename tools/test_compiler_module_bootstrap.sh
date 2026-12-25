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
source_commit=$(git rev-parse --verify HEAD)

modules="lexer parser semantic verifier bytecode native pipeline module_interfaces"
all_modules="$modules compile_native"

# Keep the source inventory explicit, but distinguish stable bootstrap
# modules from experimental SOKBC implementation and test fixtures. The
# experimental files must be present and tested, yet must not enter the
# stable compiler's fixed-point bootstrap generation loop.
expected_sources=$(
    {
        printf '%s\n' $all_modules | sed 's/$/.sok/'
        printf '%s\n' sokbc_binary.sok sokbc_pipeline.sok sokbc_serialize.sok vm.sok test_sok_owned_vm.sok test_sokbc_pipeline.sok test_sokbc_source_pipeline_vm.sok test_sokbc_serializer_parity.sok test_sokbc_string_operand_parity.sok test_sokbc_all_opcode_parity.sok
    } | sort
)
actual_sources=$(find "$compiler" -maxdepth 1 -type f -name '*.sok' -printf '%f\n' | sort)
if [ "$actual_sources" != "$expected_sources" ]; then
    echo "compiler source inventory differs from the bootstrap module list" >&2
    printf '%s\n' "$expected_sources" > "$tmp_dir/expected-sources.txt"
    printf '%s\n' "$actual_sources" > "$tmp_dir/actual-sources.txt"
    diff -u "$tmp_dir/expected-sources.txt" "$tmp_dir/actual-sources.txt" || true
    exit 1
fi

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

# Stage 1: create trusted seed artifacts with the native host compiler.
# These are bootstrap inputs only; later generations must not load them.
for module in $modules; do
    echo "bootstrap stage 1: compile seed module $module.sokbc"
    timeout 180s "$binary" compile-native --compiler "$compiler" \
        "$compiler/$module.sok" "$compiler/$module.sokbc"
done

echo "bootstrap stage 1: build seed compiler driver"
timeout 180s "$binary" compile-native --compiler "$compiler" \
    "$compiler/compile_native.sok" "$driver1"

# Execute the seed module artifacts once all compiler dependencies exist.
for module in $modules; do
    echo "bootstrap smoke: execute seed module $module.sokbc"
    timeout 60s "$binary" run-bytecode --stdlib "$compiler" "$compiler/$module.sokbc" >/dev/null
done

# Prove bytecode-only mode never falls back to C-host source compilation.
missing_compiler="$tmp_dir/missing-bytecode-compiler"
cp -R "$compiler" "$missing_compiler"
rm "$missing_compiler/lexer.sokbc"
echo "bootstrap: reject missing bytecode even when source exists"
if timeout 180s "$binary" compile-native --driver-bytecode "$driver1" \
    --bytecode-modules-only --compiler "$missing_compiler" \
    "$missing_compiler/compile_native.sok" "$tmp_dir/should-not-exist.sokbc" \
    >"$tmp_dir/bytecode-only.out" 2>"$tmp_dir/bytecode-only.err"; then
    echo "bytecode-only mode unexpectedly accepted a source-only module" >&2
    exit 1
fi
grep -q "bytecode-only mode: module 'lexer' has no .sokbc artifact" \
    "$tmp_dir/bytecode-only.err"

# Stage 2: the seed compiler rebuilds every compiler module. The resulting
# bytecode artifacts form an isolated import tree for the next generation.
stage2="$tmp_dir/stage2"
stage2_compiler="$stage2/compiler"
mkdir -p "$stage2_compiler"
cp "$compiler"/*.sok "$stage2_compiler/"
for module in $all_modules; do
    echo "bootstrap stage 2: rebuild $module.sok using seed SOK compiler"
    timeout 180s "$binary" compile-native --driver-bytecode "$driver1" \
        --bytecode-modules-only --compiler "$compiler" \
        "$compiler/$module.sok" "$stage2_compiler/$module.sokbc"
done

# Stage 3: use only stage-2 bytecode modules while rebuilding the complete
# compiler source tree. No stage-1 module artifact is on this import path.
stage3="$tmp_dir/stage3"
stage3_compiler="$stage3/compiler"
mkdir -p "$stage3_compiler"
cp "$compiler"/*.sok "$stage3_compiler/"
for module in $all_modules; do
    echo "bootstrap stage 3: rebuild $module.sok using stage-2 compiler"
    timeout 180s "$binary" compile-native --driver-bytecode "$stage2_compiler/compile_native.sokbc" \
        --bytecode-modules-only --compiler "$stage2_compiler" \
        "$compiler/$module.sok" "$stage3_compiler/$module.sokbc"
    cmp "$stage2_compiler/$module.sokbc" "$stage3_compiler/$module.sokbc"
done

# Stage 4: repeat the complete rebuild with stage-3 artifacts as the only
# compiler-module import set. This checks the fixed point across generations.
stage4="$tmp_dir/stage4"
stage4_compiler="$stage4/compiler"
mkdir -p "$stage4_compiler"
cp "$compiler"/*.sok "$stage4_compiler/"
for module in $all_modules; do
    echo "bootstrap stage 4: rebuild $module.sok using stage-3 compiler"
    timeout 180s "$binary" compile-native --driver-bytecode "$stage3_compiler/compile_native.sokbc" \
        --bytecode-modules-only --compiler "$stage3_compiler" \
        "$compiler/$module.sok" "$stage4_compiler/$module.sokbc"
    cmp "$stage3_compiler/$module.sokbc" "$stage4_compiler/$module.sokbc"
done

# Stage 5: the stage-4 bootstrapped compiler must rebuild the complete source
# inventory again while importing only stage-4 artifacts. This exercises the
# resulting compiler, not merely a hash comparison between earlier outputs.
stage5="$tmp_dir/stage5"
stage5_compiler="$stage5/compiler"
mkdir -p "$stage5_compiler"
cp "$compiler"/*.sok "$stage5_compiler/"
for module in $all_modules; do
    echo "bootstrap stage 5: rebuild $module.sok using stage-4 bootstrapped compiler"
    timeout 180s "$binary" compile-native --driver-bytecode "$stage4_compiler/compile_native.sokbc" \
        --bytecode-modules-only --compiler "$stage4_compiler" \
        "$compiler/$module.sok" "$stage5_compiler/$module.sokbc"
    cmp "$stage4_compiler/$module.sokbc" "$stage5_compiler/$module.sokbc"
done

# Stage 6: the stage-5 compiler must rebuild the complete source tree again,
# importing only stage-5 artifacts. This directly exercises the compiler
# produced by the preceding bootstrap generation as the next build driver.
stage6="$tmp_dir/stage6"
stage6_compiler="$stage6/compiler"
mkdir -p "$stage6_compiler"
cp "$compiler"/*.sok "$stage6_compiler/"
for module in $all_modules; do
    echo "bootstrap stage 6: rebuild $module.sok using stage-5 bootstrapped compiler"
    timeout 180s "$binary" compile-native --driver-bytecode "$stage5_compiler/compile_native.sokbc" \
        --bytecode-modules-only --compiler "$stage5_compiler" \
        "$compiler/$module.sok" "$stage6_compiler/$module.sokbc"
    cmp "$stage5_compiler/$module.sokbc" "$stage6_compiler/$module.sokbc"
done

# Execute the final stage-6 compiler against a normal source program, then
# execute its output in a fresh VM process.
stage6_fixture="$tmp_dir/stage6-compiler-smoke.sokbc"
timeout 180s "$binary" compile-native --driver-bytecode "$stage6_compiler/compile_native.sokbc" \
    --bytecode-modules-only --compiler "$stage6_compiler" \
    "$forward_source" "$stage6_fixture"
timeout 60s "$binary" run-bytecode "$stage6_fixture" > "$tmp_dir/stage6-compiler-smoke.out"
diff -u "$forward_expected" "$tmp_dir/stage6-compiler-smoke.out"

# Run both differential corpora through the final stage-6 compiler.
echo "bootstrap: run compiler differential corpus through stage-6 bootstrapped driver"
SOK_COMPILER_DRIVER_BYTECODE="$stage6_compiler/compile_native.sokbc" \
SOK_COMPILER_MODULE_DIR="$stage6_compiler" \
    python3 ../../tests/test_sok_written_compiler.py

echo "bootstrap: run lexer differential corpus through stage-6 bootstrapped driver"
SOK_COMPILER_DRIVER_BYTECODE="$stage6_compiler/compile_native.sokbc" \
SOK_COMPILER_MODULE_DIR="$stage6_compiler" \
    python3 ../../tests/test_sok_written_lexer.py "$binary" "$compiler"

echo "bootstrap: run expression parser differential corpus through stage-6 bootstrapped driver"
SOK_COMPILER_DRIVER_BYTECODE="$stage6_compiler/compile_native.sokbc" \
SOK_COMPILER_MODULE_DIR="$stage6_compiler" \
    python3 ../../tests/test_sok_written_parser.py "$binary" "$compiler"

echo "bootstrap: run statement parser differential corpus through stage-6 bootstrapped driver"
SOK_COMPILER_DRIVER_BYTECODE="$stage6_compiler/compile_native.sokbc" \
SOK_COMPILER_MODULE_DIR="$stage6_compiler" \
    python3 ../../tests/test_sok_written_statements.py "$binary" "$compiler"

echo "bootstrap: stage-2 through stage-6 compiler trees are byte-identical; stage-6 compiler, lexer, expression-parser, and statement-parser differential corpora passed"
manifest_output=${SOK_BOOTSTRAP_MANIFEST_OUTPUT:-"$tmp_dir/bootstrap-manifest.json"}
python3 ../../tools/write_bootstrap_manifest.py \
    --compiler-dir "$compiler" \
    --runtime-binary "$binary" \
    --source-commit "$source_commit" \
    --stage1-driver "$driver1" \
    --stage2-dir "$stage2_compiler" \
    --stage3-dir "$stage3_compiler" \
    --stage4-dir "$stage4_compiler" \
    --stage5-dir "$stage5_compiler" \
    --stage6-dir "$stage6_compiler" \
    --stage2-driver "$stage2_compiler/compile_native.sokbc" \
    --stage3-driver "$stage3_compiler/compile_native.sokbc" \
    --stage4-driver "$stage4_compiler/compile_native.sokbc" \
    --stage5-driver "$stage5_compiler/compile_native.sokbc" \
    --stage6-driver "$stage6_compiler/compile_native.sokbc" \
    --output "$manifest_output"

echo "compiler fixed-point bootstrap verified across five SOK-built generations"
