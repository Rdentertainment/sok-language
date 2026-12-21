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
    "$binary" compile-native --compiler "$compiler" "$source" "$output"
    echo "bootstrap smoke: execute $module.sokbc"
    "$binary" run-bytecode --stdlib "$compiler" "$output" >/dev/null
done

echo "all SOK compiler modules compiled and executed through SOKBC"
