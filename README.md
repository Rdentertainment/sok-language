# SOK — Sunda Objektif Kreatif

SOK is an experimental, open-source programming language whose syntax is inspired by everyday Sundanese (basa Sunda loma).

**Status:** initial release (0.1.0); the Python reference interpreter is the stable implementation, while the bytecode compiler/VM and native C11 runtime remain experimental.  
**Implementations:** Python reference interpreter, experimental Python bytecode VM, and experimental standalone native C11 runtime  
**Source extension:** `.sok`

**Project direction:** [SOK Master Vision](MASTER_VISION.md) — global strategic identity and long-term direction (non-normative; does not change the language specification or implementation contracts).

## Long-term goal: Native self-hosting and language independence

The long-term project goal is for SOK to become an independently implementable and self-hosted programming language: its compiler, bytecode format/codec, virtual machine, command-line tools, interpreter/runtime, and core toolchain should ultimately be implemented in SOK itself, without requiring another programming language to build or execute the SOK toolchain.

Python and C11 are permitted as temporary bootstrap and migration foundations. They are not the final architecture. Replace each dependency only after its SOK implementation has equivalent, tested behavior; do not remove a working bootstrap foundation before its replacement is proven. Operating-system interfaces, system calls, and documented platform ABIs may remain the boundary to the host operating system; using those interfaces is not, by itself, a dependency on another programming language.

### Current verified baseline

- **Gate B1 passed (2026-12-23):** the SOK-written compiler rebuilt its complete nine-file compiler source tree for the owner-approved frozen bootstrap subset.
- Bytecode hashes for all nine compiler modules were identical across Stage 1–6; compiler-driver outputs for Stage 2–6 were also identical.
- Gate B1 proves reproducible bootstrap for that bounded subset. It does not prove full language parity, a fully self-hosted compiler for every SOK feature, or a self-hosted runtime.
- The native C11 VM, bytecode codec, descriptor/ABI bridge, and runtime/CLI host services remain trusted execution substrate.
- The Python reference interpreter remains the stable implementation for the published v0.1.0 release. This release contract is historical and is not retroactively changed by the long-term roadmap.

### Dependency-removal roadmap

The following are roadmap work items, not claims that these gates have already passed. Define measurable acceptance tests and record evidence before marking each item complete.

1. **Preserve the bootstrap baseline.** Keep Stage 6 and Gate B1 reproducible; retain the existing compiler sources, manifests, provenance, and CI evidence.
2. **Specify the native SOK runtime boundary.** Inventory every current C11/Python responsibility, define bytecode and runtime contracts, and identify the minimum host-OS ABI required.
3. **Implement a SOK-owned VM.** Port bytecode execution semantics to SOK, test it against the existing C11 VM and Python reference behavior for the agreed supported subset, and prove deterministic execution.
4. **Implement a SOK-owned bytecode codec.** Read, validate, and write the agreed bytecode format in SOK; verify round trips, malformed-input rejection, and compatibility with existing fixtures.
5. **Move compiler orchestration and CLI into SOK.** Replace C/Python orchestration and descriptor adaptation with SOK implementations, retaining only explicitly documented OS ABI calls where necessary.
6. **Implement the SOK interpreter/runtime in SOK.** Reproduce the stable language semantics incrementally, using differential tests against the Python reference interpreter until parity is demonstrated for the declared scope.
7. **Expand compiler self-hosting.** Extend beyond the frozen Gate B1 subset through an explicitly approved conformance corpus covering lexer, parser, semantic analysis, modules, code generation, and error behavior.
8. **Prove clean-room bootstrap without Python/C11 toolchain dependencies.** Starting from a documented minimal bootstrap artifact, build the SOK compiler/toolchain using SOK-owned components; repeat the build and compare outputs/provenance. The final proof must state any remaining platform/OS ABI dependencies honestly.
9. **Retire temporary implementations only after proof.** Python and C11 implementations may be kept as optional reference/test tools, but they must no longer be required to build or run the production SOK toolchain.

### Progress ledger — avoid duplicate work

| Work item | Current status | Evidence / notes |
|---|---|---|
| Python reference interpreter and v0.1.0 release | Complete for the published release contract | Release tag `v0.1.0`; Python reference remains stable implementation |
| SOK-written compiler bootstrap Stage 1–6 | Complete for the bounded Gate B1 subset | Gate B1 passed 2026-12-23; nine compiler modules; identical bytecode hashes across Stage 1–6 |
| Full compiler/language conformance beyond Gate B1 | Incomplete; audit and expansion required | Do not infer full parity from Gate B1 |
| SOK-owned VM | Not yet complete | C11 VM remains trusted substrate |
| SOK-owned bytecode codec | Not yet complete | C11 codec remains trusted substrate |
| SOK-owned CLI/orchestration and descriptor bridge | Not yet complete | Native host services/bridge remain |
| SOK-owned interpreter/runtime | Not yet complete | Python reference and C11 runtime are not yet replaced |
| Clean-room bootstrap without Python/C11 toolchain dependencies | Not yet demonstrated | Requires all replacement components and reproducible evidence |

### Work-control rules

- Before every implementation change, inspect the current `main`, open pull requests, CI results, relevant source/tests, and this ledger. Historical status must be rechecked; do not assume it is still current.
- Do not redo completed work. Extend existing implementations and tests; if a task is already covered, record its evidence and move to the next gap.
- Mark a roadmap item complete only with verifiable code, tests/CI, and commit or pull-request evidence. Keep in-progress, blocked, experimental, and unsupported work distinct.
- Preserve merged work and the Gate B1 baseline. Do not reset or replace the bootstrap chain just to create a new-looking sequence.
- Keep release claims separate from roadmap ambitions. The v0.1.0 Python-reference compatibility contract remains unchanged.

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

```bash
make -C runtime/native install PREFIX=/usr/local
```

On Termux:

```bash
native_prefix="$HOME/.local/sok-native"
make -C runtime/native install PREFIX="$native_prefix"
export PATH="$native_prefix/bin:$PATH"
```

This installs `sok`, `sok-vm`, and `sok-compile-vm` into the selected prefix's `bin` directory. Remove them with the same prefix used for installation: `make -C runtime/native uninstall PREFIX="$native_prefix"` on Termux, or `PREFIX=/usr/local` on a conventional Linux installation.

**Important — do not install the Python and native `sok` commands into the same `bin` directory.** Both distributions use the executable name `sok`; the native install overwrites the Python console script, and native uninstall removes that same path. Keep the Python reference CLI as the default, or install the native tools under a separate prefix, for example `make -C runtime/native install PREFIX="$HOME/.local/sok-native"`, then put `"$HOME/.local/sok-native/bin"` before other SOK paths in `PATH` only when you want the native CLI. `sok-vm` and `sok-compile-vm` have distinct names.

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
- **Terminal:** install the standalone native commands with `make -C runtime/native install PREFIX=/usr/local`. On Termux, use a separate prefix such as `native_prefix="$HOME/.local/sok-native"; make -C runtime/native install PREFIX="$native_prefix"`, then prepend `"$native_prefix/bin"` to `PATH` when you want the native CLI. The executables are installed as `sok`, `sok-vm`, and `sok-compile-vm`.

Editor highlighting does not imply full language-server support. The Python implementation currently provides the broader language feature set; the native runtime remains a documented subset; the SOK-written compiler is self-hosting only for the frozen bootstrap subset, not for the full language.

See [editor setup details](editors/README.md).

## Documentation

Choose one language edition; each page is written entirely in its selected language:

- [English documentation](en/README.md)
- [Pituduh basa Sunda](su/README.md)


- [Language specification](SPECIFICATION.md)
- [Specification audit and evidence ledger](SPECIFICATION_AUDIT.md)
- [Native runtime contract](NATIVE_RUNTIME_SPEC.md)
- [Native VM compatibility inventory](NATIVE_VM_COMPATIBILITY.md)
- [Proposed SOK 1.0 compatibility contract (English)](en/v1-compatibility-contract.md)
- [Usulan kontrak kasaluyuan SOK 1.0 (Basa Sunda)](su/kontrak-kasaluyuan-v1.md)
- [Roadmap](ROADMAP.md)
- [Contributing](CONTRIBUTING.md)
- [Changelog](CHANGELOG.md)

## License

MIT. See [LICENSE](LICENSE).
