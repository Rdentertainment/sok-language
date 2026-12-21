#!/bin/sh
set -eu
host_binary="$1"
vm_compiler="$2"
compiler_source="$3"
source_file="$4"
expected_file="$5"
tmp_dir="$(mktemp -d)"
compiler_dir="$tmp_dir/compiler"
cp -R "$compiler_source" "$compiler_dir"
trap 'rm -rf "$tmp_dir"' EXIT HUP INT TERM

# Prepare bytecode artifacts for every compiler module, then build the
# compiler driver itself. The VM-hosted driver must resolve imports as SOKBC.
for module in lexer parser semantic verifier bytecode native pipeline module_interfaces; do
    "$host_binary" compile-native --compiler "$compiler_dir" \
        "$compiler_dir/$module.sok" "$compiler_dir/$module.sokbc"
done
"$host_binary" compile-native --compiler "$compiler_dir" \
    "$compiler_dir/compile_native.sok" "$compiler_dir/compile_native.sokbc"

# Every compiler module must also be reproducible through the standalone VM,
# not only the top-level driver. Existing host artifacts provide the baseline.
for module in lexer parser semantic verifier bytecode native pipeline module_interfaces; do
    "$vm_compiler" "$compiler_dir/compile_native.sokbc" \
        "$compiler_dir/$module.sok" "$compiler_dir/$module.vm.sokbc"
    cmp "$compiler_dir/$module.sokbc" "$compiler_dir/$module.vm.sokbc"
done

"$vm_compiler" "$compiler_dir/compile_native.sokbc" \
    "$source_file" "$tmp_dir/output.sokbc"
actual="$("$host_binary" run-bytecode "$tmp_dir/output.sokbc")"
expected="$(cat "$expected_file")"
if [ "$actual" != "$expected" ]; then
    printf 'VM-hosted compiler output mismatch\nExpected:\n%s\nActual:\n%s\n' \
        "$expected" "$actual" >&2
    exit 1
fi

# Rebuild the compiler driver itself through the standalone VM. Its output
# must match the host-produced driver byte-for-byte, then remain executable
# as the next compiler generation with bytecode-only module resolution.
"$vm_compiler" "$compiler_dir/compile_native.sokbc" \
    "$compiler_dir/compile_native.sok" "$compiler_dir/compile_native.vm.sokbc"
cmp "$compiler_dir/compile_native.sokbc" "$compiler_dir/compile_native.vm.sokbc"

"$vm_compiler" "$compiler_dir/compile_native.vm.sokbc" \
    "$source_file" "$tmp_dir/rebuilt-driver-output.sokbc"
cmp "$tmp_dir/output.sokbc" "$tmp_dir/rebuilt-driver-output.sokbc"

# Failed source compilation must not leave a successful-looking output file.
printf 'tulis (\n' > "$tmp_dir/invalid.sok"
if "$vm_compiler" "$compiler_dir/compile_native.sokbc" \
    "$tmp_dir/invalid.sok" "$tmp_dir/invalid.sokbc" >/dev/null 2>&1; then
    echo "VM-hosted compiler unexpectedly accepted invalid source" >&2
    exit 1
fi
if [ -e "$tmp_dir/invalid.sokbc" ]; then
    echo "VM-hosted compiler wrote bytecode for invalid source" >&2
    exit 1
fi

echo "VM-hosted SOK compiler tests passed"
