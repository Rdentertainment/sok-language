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

The first milestone focuses on variables, arithmetic, strings, comparisons, conditionals, functions, return values, and output. The language is experimental; syntax and semantics may change before 1.0.

## Run

Requires Python 3.10 or newer.

```bash
python -m sok examples/hello.sok
```

Or run the test suite:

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
