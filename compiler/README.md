# SOK compiler components

This directory contains compiler components implemented in SOK itself.

## Current component

- `lexer.sok`: first bounded SOK-written tokenizer. It returns a dictionary containing an ordered `tokens` list and an `error` value. Each token record contains `kind`, `lexeme`, `value`, `line`, and `column`.

Run the executable smoke fixture from the repository root:

```sh
make -C runtime/native
runtime/native/build/sok run --stdlib compiler examples/self_hosting_lexer.sok
```

The native CLI test suite also runs this fixture through `make -C runtime/native test`.

## Deliberate v1 boundaries

- Identifier classification supports ASCII letters, digits, underscore, and the character `é` needed for the reserved keyword `paké`. It does not yet implement Unicode XID_Start/XID_Continue.
- Number conversion uses the current `kana_angka` builtin, so it inherits the runtime's numeric representation and range.
- Token errors are returned as data (`error.message`, `error.line`, `error.column`) rather than thrown exceptions.
- This lexer is a first bootstrap component, not yet a drop-in replacement for either existing lexer. Differential coverage and broader Unicode/error parity are required before claiming compatibility.

The bootstrap architecture and acceptance gates are defined in [SELF_HOSTING_BOOTSTRAP.md](../SELF_HOSTING_BOOTSTRAP.md).
