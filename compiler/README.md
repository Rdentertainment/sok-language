# SOK compiler components

This directory contains compiler components implemented in SOK itself.

## Current components

- `lexer.sok`: first bounded SOK-written tokenizer. It returns structured token records and an error value.
- `parser.sok`: first recursive-descent expression parser. It builds dictionary-shaped AST nodes for literals, variables, grouping, unary operators, and binary operators with the language's precedence levels.

Run the smoke fixtures from the repository root:

```sh
make -C runtime/native
runtime/native/build/sok run --stdlib compiler examples/self_hosting_lexer.sok
runtime/native/build/sok run --stdlib compiler examples/self_hosting_parser.sok
```

The native CLI test suite runs both fixtures through `make -C runtime/native test`.

## Parser v1 boundaries

- This parser handles one expression per input string; it does not yet parse statements or blocks.
- Function calls, indexing, list/dictionary literals, and full Python-reference AST shape are not implemented yet.
- Syntax errors are returned as data (`error.message`, `error.line`, `error.column`).
- The AST uses named dictionary fields for now, rather than reproducing the Python parser's Node dataclass exactly.

## Lexer v1 boundaries

- Identifier classification supports ASCII letters, digits, underscore, and the character `é` needed for the reserved keyword `paké`. It does not yet implement Unicode XID_Start/XID_Continue.
- Number conversion uses the current `kana_angka` builtin, so it inherits the runtime's numeric representation and range.
- Token errors are returned as data rather than thrown exceptions.
- This lexer is a first bootstrap component, not yet a drop-in replacement for either existing lexer. Differential coverage and broader Unicode/error parity are required before claiming compatibility.

The bootstrap architecture and acceptance gates are defined in [SELF_HOSTING_BOOTSTRAP.md](../SELF_HOSTING_BOOTSTRAP.md).
