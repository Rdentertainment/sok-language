# SOK — Sunda Objektif Kreatif

SOK is an experimental, open-source programming language whose syntax is inspired by everyday Sundanese (basa Sunda loma).

**Status:** early development (0.1.0-dev)  
**Implementation:** Python reference interpreter  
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
- Build a small, testable interpreter before considering bytecode or compilation.
- Welcome contributors while keeping the language specification authoritative.

## Current implementation

The interpreter supports file-based modules with `paké`, variables, arithmetic, strings, comparisons, logical operators (`jeung`, `atawa`, `teu`), conditionals, user-defined functions, built-in functions for collections, text, mathematics, and type conversion (`panjang`, `konci`, `nilai`, `jinis`, `asupkeun`, `cabut`, `gedekeun`, `leutikkeun`, `potong`, `mutlak`, `buleudkeun`, `handap`, `luhur`, `pangluhurna`, `panghandapna`, `rapihkeun`, `ganti`, `aya`, `kana_teks`, `kana_angka`), return values, lists, dictionaries, indexing and indexed assignment, `salila` loops, `keur` iteration, and output. Lexical and syntax diagnostics include source line and column locations. Runtime errors also show the relevant source line and a caret pointing to the reported column. See `examples/` for runnable programs. The language is experimental; syntax and semantics may change before 1.0.

## Run

Requires Python 3.10 or newer. Clone the repository and install it in editable mode:

```bash
git clone https://github.com/Rdentertainment/sok-language.git
cd sok-language
python -m pip install -e .
sok examples/hello.sok
```

Format a source file in place with `sok format examples/hello.sok`. Use `sok format --check examples/hello.sok` in CI to verify formatting without changing the file, or `sok format --stdout examples/hello.sok` to preview the result. The initial formatter normalizes brace-based indentation and trailing whitespace while preserving comments and string contents.\n\nStart the SOK language server for editor integration with `sok lsp` (or `sok-lsp`). The initial LSP supports live lexical/syntax diagnostics, keyword and built-in completion, and hover documentation. Configure your editor to launch `sok lsp` over standard input/output for `.sok` files.

Start the interactive shell (REPL) by running `sok` without a file argument, or use `python -m sok`. Enter `keluar` or `exit` to leave the shell. Multiline blocks are supported. For modules, place `nama_modul.sok` beside the importing file and write `paké nama_modul`; see `examples/modules/`.

Run the test suite:

```bash
python -m unittest discover -s tests -v
```

You can also run the CLI as `python -m sok examples/hello.sok` after installation.

## Documentation

- [Language specification](SPECIFICATION.md)
- [Roadmap](ROADMAP.md)
- [Contributing](CONTRIBUTING.md)
- [Changelog](CHANGELOG.md)

## License

MIT. See [LICENSE](LICENSE).
