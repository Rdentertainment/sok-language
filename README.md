# SOK — Sunda Objektif Kreatif

SOK is an experimental, open-source programming language whose syntax is inspired by everyday Sundanese (basa Sunda loma).

**Status:** initial release (0.1.0); the Python reference interpreter is the stable implementation, while the bytecode compiler/VM and native C11 runtime remain experimental.  
**Implementations:** Python reference interpreter, experimental Python bytecode VM, and experimental standalone native C11 runtime  
**Source extension:** `.sok`

## Example

```sok
tulis "Halo dunya!"

tetep ngaran = "KEVO"
robah umur = 24

mun umur >= 18 {
    tulis "Geus dewasa"
} lain {
    tulis "Can dewasa"
}

fungsi tambah(a, b) {
    balikeun a + b
}

tetep hasil = tambah(10, 20)
tulis hasil
```

## Implementations

The Python reference interpreter defines the current language semantics. It supports variables, arithmetic, strings, comparisons, logical operators, conditionals, functions, built-ins, lists, dictionaries, indexing and indexed assignment, `salila` loops, `keur` iteration, output, local modules, formatting, and an initial Language Server Protocol implementation.

The Python-hosted bytecode compiler and VM are a separate experimental execution path. They support a documented subset including control flow, collections, built-ins, functions, recursion, and lexical closures. Unsupported syntax fails explicitly instead of silently falling back to the interpreter.

## Run with Python

Requires Python 3.10 or newer:

```bash
git clone https://github.com/Rdentertainment/sok-language.git
cd sok-language
python -m pip install -e .
sok examples/hello.sok
```

Run the experimental Python bytecode VM:

```bash
sok bytecode examples/bytecode_vm.sok
sok bytecode --disassemble examples/bytecode_functions.sok
```

Format source with `sok format examples/hello.sok`. Start the language server with `sok lsp` (or `sok-lsp`). Start the REPL by running `sok` without a file argument.

Run Python tests:

```bash
python -m unittest discover -s tests -v
```

## Experimental native C11 runtime

The native runtime has its own lexer, parser, AST, bytecode compiler, bytecode validator, stack VM, and standalone CLI. It runs without Python:

```bash
make -C runtime/native clean test
make -C runtime/native
./runtime/native/build/sok run examples/hello.sok
./runtime/native/build/sok run --stdlib stdlib examples/stdlib_demo.sok
```

The native CLI supports the implemented language subset, including literals, variables, assignment, arithmetic and comparison, logical expressions, output, conditionals, loops, functions, positional arguments, closures, return values, lists, dictionaries, indexing, indexed assignment, built-ins, and local module imports with `paké`.

### Standalone bytecode VM

The native build also produces `sok-vm`, a smaller executable that runs precompiled native SOK bytecode (`.sokbc`) without linking the source lexer, parser, or source compiler:

```bash
sok-vm program.sokbc
sok-vm --stdlib ./stdlib-bytecode program.sokbc
```

The VM loads imported modules as `.sokbc` files only. It resolves sibling modules relative to the importing bytecode file and optionally searches the directory passed to `--stdlib`. It does not fall back to `.sok` source files. This executable runs bytecode; it does not compile source code.

The build also provides `sok-compile-vm`. It runs the SOK-written `compiler/compile_native.sok` driver as bytecode inside the standalone VM, supplies source bindings, converts the returned compiler descriptor through the native ABI bridge, and writes a `.sokbc` file:

```bash
# First build compiler modules and the driver as bytecode using the native host.
for module in lexer parser semantic verifier bytecode native pipeline module_interfaces; do
  ./runtime/native/build/sok compile-native --compiler ./compiler \
    "./compiler/$module.sok" "./compiler/$module.sokbc"
done
./runtime/native/build/sok compile-native --compiler ./compiler \
  ./compiler/compile_native.sok ./compiler/compile_native.sokbc

# Then compile source using the bytecode-hosted compiler driver.
./runtime/native/build/sok-compile-vm \
  ./compiler/compile_native.sokbc examples/hello.sok /tmp/hello.sokbc
./runtime/native/build/sok-vm /tmp/hello.sokbc
```

Imported compiler modules must already have matching `.sokbc` artifacts beside the driver. The VM-hosted compiler does not fall back to compiler source files. The SOK-written compiler has passed Gate B1 for the owner-approved frozen subset: it rebuilds its complete nine-file compiler source tree. The native C11 VM, bytecode codec, descriptor bridge, and runtime services remain the trusted execution substrate; this is not a claim of full language parity or a self-hosted runtime.

Install the native executables:

```sh
make -C runtime/native install PREFIX=/usr/local
```

On Termux:

```sh
make -C runtime/native install PREFIX="$PREFIX"
```

This installs `sok`, `sok-vm`, and `sok-compile-vm` into the selected prefix's `bin` directory. Remove them with `make -C runtime/native uninstall PREFIX="$PREFIX"` (or use `PREFIX=/usr/local` on a conventional Linux installation).

### Native module loading

For `paké nama_modul`, the native CLI resolves `nama_modul.sok` relative to the source file containing the import. Resolution is canonicalized and confined to the directory containing the entry-point source file. Successful modules are cached, repeated imports reuse the cached exports, circular imports are rejected, and conflicting exported names fail rather than overwrite existing bindings.

The native loader currently accepts one ASCII identifier as a module name. By default it resolves sibling modules only. Pass `--stdlib DIR` to enable a second, explicit search root: the importing file's directory is checked first, then `DIR`. Modules imported from the standard library can import sibling standard-library modules. Both roots are canonicalized and enforced after symlink resolution. The standard-library directory is opt-in; there is no implicit global search path.

This is not yet a package manager: there is no registry, dependency solver, package manifest, or version resolution.

## Compatibility boundary

The native runtime is experimental and is not yet feature-equivalent to the Python reference implementation. Native numbers use C `double`, native dictionaries currently accept string keys only, and Unicode behavior is incomplete. Some built-ins and error/display behavior also differ. The native runtime itself remains implemented in C11 and is not self-hosted; the SOK-written compiler pipeline is self-hosting only for the frozen bootstrap subset.

The language exposes core math, text, collection, and conversion operations as built-ins (for example `mutlak`, `rapihkeun`, and `kana_angka`). The repository also includes an initial pure-SOK native standard library under `stdlib/`. Its modules include `matematika.sok`, `teks.sok`, `koleksi.sok`, and shared helpers in `dasar.sok`. Use `sok run --stdlib stdlib file.sok` to import it. Automatic installation, versioned compatibility guarantees, and package distribution remain future work.

## Editor support

- **Visual Studio Code:** language extension source in [editors/vscode](editors/vscode) registers `.sok`, syntax highlighting, bracket/comment behavior, indentation, and snippets.
- **Acode (Android):** installable plugin source in [acode-plugin](acode-plugin); package it with `python tools/package_acode.py` to create `dist/sok-language-acode.zip`, then install that ZIP from Acode's plugin manager.
- **Terminal:** install the standalone native commands with `make -C runtime/native install PREFIX=/usr/local`. On Termux, use `make -C runtime/native install PREFIX="$PREFIX"`. The executables are installed as `sok` and `sok-vm`.

Editor highlighting does not imply full language-server support. The Python implementation currently provides the broader language feature set; the native runtime remains a documented subset; the SOK-written compiler is self-hosting only for the frozen bootstrap subset, not for the full language.

See [editor setup details](editors/README.md).

## Documentation

Choose one language edition; each page is written entirely in its selected language:

- [English documentation](en/README.md)
- [Pituduh basa Sunda](su/README.md)


- [Language specification](SPECIFICATION.md)
- [Native runtime contract](NATIVE_RUNTIME_SPEC.md)
- [Native VM compatibility inventory](NATIVE_VM_COMPATIBILITY.md)
- [Proposed SOK 1.0 compatibility contract (English)](en/v1-compatibility-contract.md)
- [Usulan kontrak kasaluyuan SOK 1.0 (Basa Sunda)](su/kontrak-kasaluyuan-v1.md)
- [Roadmap](ROADMAP.md)
- [Contributing](CONTRIBUTING.md)
- [Changelog](CHANGELOG.md)

## License

MIT. See [LICENSE](LICENSE).
