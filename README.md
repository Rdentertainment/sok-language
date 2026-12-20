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

## Goals

- Make programming approachable through familiar Sundanese keywords.
- Keep semantics explicit, consistent, and documented.
- Build a small, testable language implementation before native compilation.
- Welcome contributors while keeping the language specification authoritative.

## Current implementation

The reference interpreter supports modules with `paké`, variables, arithmetic, strings, comparisons, logical operators (`jeung`, `atawa`, `teu`), conditionals, functions, built-ins, return values, lists, dictionaries, indexing and indexed assignment, `salila` loops, `keur` iteration, and output. Lexical, syntax, and runtime diagnostics include source locations. The formatter and initial LSP are also available.

An experimental bytecode compiler and stack-based VM have been added as a separate execution path. The prototype currently supports literals, variable declarations and assignment, output, unary/binary operations, short-circuit logic, and `mun`/`lain` branches. It does not yet support functions, loops, collections, modules, or built-ins. This VM is still implemented in Python; it is an architectural milestone, not a native or self-hosted runtime.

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

The bytecode command intentionally rejects language features not yet implemented by the VM. The regular `sok file.sok` command continues to use the complete reference interpreter.

Format a source file with `sok format examples/hello.sok`. Use `sok format --check examples/hello.sok` to verify formatting, or `sok format --stdout examples/hello.sok` to preview it.

Start the language server with `sok lsp` (or `sok-lsp`). The initial LSP supports live lexical/syntax diagnostics, keyword and built-in completion, and hover documentation. Configure an editor to launch `sok lsp` over standard input/output for `.sok` files.

Start the interactive shell (REPL) by running `sok` without a file argument, or use `python -m sok`. Enter `keluar` or `exit` to leave the shell. For modules, place `nama_modul.sok` beside the importing file and write `paké nama_modul`; see `examples/modules/`.

Run the test suite:

```bash
python -m unittest discover -s tests -v
```

## Documentation

- [Language specification](SPECIFICATION.md)
- [Roadmap](ROADMAP.md)
- [Contributing](CONTRIBUTING.md)
- [Changelog](CHANGELOG.md)

## License

MIT. See [LICENSE](LICENSE).
