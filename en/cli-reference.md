# SOK Command-Line Reference

This page lists the current command-line entry points. The Python reference CLI is the recommended learning path. Native commands are experimental and have a narrower compatibility contract.

## Python reference CLI

Install from a source checkout:

```sh
python -m pip install -e .
```

| Command | Purpose |
|---|---|
| `sok file.sok` | Execute a source file with the Python reference interpreter |
| `sok` | Start the interactive REPL |
| `python -m sok file.sok` | Execute a source file through the Python module entry point |
| `python -m sok` | Start the REPL through the Python module entry point |
| `sok bytecode file.sok` | Compile and execute the experimental Python bytecode subset |
| `sok bytecode --disassemble file.sok` | Compile and print the bytecode instructions without executing them |
| `sok format file.sok` | Rewrite a file using the conservative formatter |
| `sok format --check file.sok` | Check formatting without modifying the file |
| `sok format --stdout file.sok` | Print formatted source to standard output |
| `sok lsp` | Start the initial Language Server Protocol server |
| `sok-lsp` | Start the same LSP server through its installed console entry point |

The general `sok` command uses the Python interpreter unless the `bytecode`, `format`, or `lsp` subcommand is selected. The bytecode path is experimental and does not replace the reference interpreter.

## Native C11 CLI

Build from the repository root:

```sh
make -C runtime/native
```

The resulting executables are in `runtime/native/build/`.

| Command | Purpose |
|---|---|
| `sok run file.sok` | Compile and execute source with the standalone native runtime |
| `sok run --stdlib DIR file.sok` | Execute source with an explicit standard-library search directory |
| `sok compile-native --compiler DIR source.sok output.sokbc` | Compile source through the SOK-written compiler driver and write native serialized bytecode |
| `sok run-bytecode file.sokbc` | Execute a serialized native bytecode image |
| `sok run-bytecode --stdlib DIR file.sokbc` | Execute a bytecode image with an explicit bytecode-module search directory |
| `sok-vm [--stdlib DIR] file.sokbc` | Run serialized bytecode using the standalone bytecode-only VM |
| `sok-compile-vm [--stdlib DIR] driver.sokbc source.sok output.sokbc` | Run the experimental SOK-written compiler driver inside the bytecode-only VM |

The native `sok` command does not currently provide a dedicated `--help` or `--version` flag. An invalid invocation prints its supported usage forms and exits with status 64. `sok-vm --help` and `sok-compile-vm --help` print their usage.

### Native installation

Install the native executables:

```sh
make -C runtime/native install PREFIX=/usr/local
```

For a staged installation, useful in packaging and tests:

```sh
make -C runtime/native install DESTDIR=/tmp/sok-stage PREFIX=/usr/local
```

Uninstall with the same prefix and staging root:

```sh
make -C runtime/native uninstall PREFIX=/usr/local
```

On Termux, use a separate prefix, for example `native_prefix="$HOME/.local/sok-native"; make -C runtime/native install PREFIX="$native_prefix"`, and prepend `"$native_prefix/bin"` to `PATH` only when selecting the native CLI. Do not use the general Termux `$PREFIX` if the Python package is installed there, because both install a command named `sok`. The native `stdlib/` source directory is not automatically installed; pass `--stdlib DIR` explicitly.

**Important command-name conflict:** Python and native installations both provide an executable named `sok`. Installing both into the same `bin` directory overwrites the Python CLI, and native uninstall removes that shared path. Keep the Python CLI as the default, or use a separate native prefix, for example `make -C runtime/native install PREFIX="$HOME/.local/sok-native"`, and prepend `"$HOME/.local/sok-native/bin"` to `PATH` only when using the native CLI. `sok-vm` and `sok-compile-vm` do not conflict.

## Exit behavior and diagnostics

- The Python source runner returns a non-zero exit status for source, syntax, or runtime errors.
- The native CLI uses distinct non-zero statuses for invalid usage, source/bytecode errors, and runtime failures; exact diagnostic wording is not a stable API.
- Unsupported bytecode or native language constructs must fail explicitly. Do not assume successful Python execution implies native or bytecode support.

## Stability

The Python reference CLI is the supported development interface for the current pre-1.0 language contract. Python bytecode and all native executables are experimental. No CLI compatibility guarantee has been frozen for SOK 1.0.

## Further reading

- [English getting-started guide](README.md)
- [English language reference](language-reference.md)
- [English implementation matrix](implementation-matrix.md)
- [Native runtime contract](https://github.com/Rdentertainment/sok-language/blob/main/NATIVE_RUNTIME_SPEC.md)
- [Release readiness](https://github.com/Rdentertainment/sok-language/blob/main/RELEASE_READINESS.md)
