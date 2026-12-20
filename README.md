# SOK — Sunda Objektif Kreatif

SOK is an experimental, open-source programming language whose syntax is inspired by everyday Sundanese (basa Sunda loma).

**Status:** early development (0.1.0-dev)  
**Implementation:** Python reference interpreter plus an experimental Python-hosted bytecode VM  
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

## Current implementation

The reference interpreter supports modules with `paké`, variables, arithmetic, strings, comparisons, logical operators, conditionals, user-defined functions, built-ins, return values, lists, dictionaries, indexing and indexed assignment, `salila` loops, `keur` iteration, and output. The formatter and initial LSP are also available.

The experimental bytecode compiler and stack-based VM are a separate execution path. It currently supports:
- Immutable and mutable variables, assignment, output, and scoped conditional branches.
- Arithmetic, comparison, unary, and short-circuit logical expressions.
- `salila` and `keur` loops over lists and strings.
- List and dictionary literals, nested indexing, and list/dictionary element assignment.
- Calls to built-in and user-defined functions, positional parameters, and `balikeun`.
- Recursive calls and lexical closures that retain captured bindings.

Module imports are not yet supported by the VM. Unsupported AST constructs fail explicitly rather than silently falling back to the interpreter. The VM is still implemented in Python; this is not yet a native or self-hosted runtime.

## Run

Requires Python 3.10 or newer. Clone the repository and install it in editable mode:

```bash
git clone https://github.com/Rdentertainment/sok-language.git
cd sok-language
python -m pip install -e .
sok examples/hello.sok
```

Run a program through the experimental bytecode VM with:

```bash
sok bytecode examples/bytecode_vm.sok
```

Inspect the compiler output without executing the program:

```bash
sok bytecode --disassemble examples/bytecode_functions.sok
```

The disassembly displays instruction offsets and the bytecode format version. The VM rejects versioned programs whose format version it does not support. The regular `sok file.sok` command continues to use the reference interpreter. The bytecode command only accepts the documented VM subset.

Format source with `sok format examples/hello.sok`. Start the language server with `sok lsp` (or `sok-lsp`). Start the REPL by running `sok` without a file argument.

Run tests:

```bash
python -m unittest discover -s tests -v
```

## Experimental native C runtime

SOK also has an experimental native C11 execution path. It includes a native lexer, parser, AST, bytecode compiler, bytecode validator, and stack-based VM. The native executable runs without Python:

```bash
make -C runtime/native clean test
make -C runtime/native
./runtime/native/build/sok run examples/hello.sok
```

The native CLI command is `sok run <file.sok>`. It currently supports literals, variables, assignment, arithmetic and comparison, logical expressions, `tulis`, `mun` / `lain`, `salila`, `keur` over lists and strings, functions, positional arguments, closures, `balikeun`, list and dictionary literals, indexing, indexed assignment, and the implemented native built-ins.

This path is experimental and is not yet feature-equivalent to the Python reference interpreter. In particular, `paké` module loading is not implemented in the native compiler, numeric values use C `double`, and dictionary values currently have abbreviated CLI display. The native runtime is not self-hosting.

## Documentation

- [Language specification](SPECIFICATION.md)
- [Roadmap](ROADMAP.md)
- [Contributing](CONTRIBUTING.md)
- [Changelog](CHANGELOG.md)

## License

MIT. See [LICENSE](LICENSE).
