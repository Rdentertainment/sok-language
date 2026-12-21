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

echo "all SOK compiler modules compiled and executed through SOKBC"
