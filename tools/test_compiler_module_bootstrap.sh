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

echo "bootstrap driver: use bytecode driver to rebuild itself"
timeout 180s "$binary" compile-native --driver-bytecode "$driver1" \
    --compiler "$compiler" "$compiler/compile_native.sok" "$driver2"

echo "bootstrap driver: use rebuilt driver for a second generation"
timeout 180s "$binary" compile-native --driver-bytecode "$driver2" \
    --compiler "$compiler" "$compiler/compile_native.sok" "$driver3"

cmp "$driver2" "$driver3"
echo "bootstrap driver: repeated bytecode output is deterministic"

echo "all SOK compiler modules compiled and executed through SOKBC"
