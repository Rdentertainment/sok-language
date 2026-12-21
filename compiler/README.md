# SOK compiler components

This directory contains compiler components implemented in SOK itself.

## Current components

- `lexer.sok`: first bounded SOK-written tokenizer. It returns structured token records and an error value.
- `parser.sok`: recursive-descent expression and initial statement parser. It supports literals, operators, calls, indexing, list/dictionary literals, declarations, output, return, assignment, and nested blocks. AST nodes use named dictionary fields.

Run the smoke fixtures from the repository root:

```sh
make -C runtime/native
runtime/native/build/sok run --stdlib compiler examples/self_hosting_lexer.sok
runtime/native/build/sok run --stdlib compiler examples/self_hosting_parser.sok
runtime/native/build/sok run --stdlib compiler examples/self_hosting_statements.sok
```

The native CLI test suite runs all three fixtures through `make -C runtime/native test`.

## Parser boundaries

- `parse(source)` still parses one expression. `parse_program(source)` parses a program containing declarations, output, return, simple variable assignment, expression statements, and brace-delimited nested blocks.
- Conditional statements, loops, function declarations, parameters, and indexed assignment are not yet implemented.
- AST dictionary schema is an initial SOK-native representation, not yet identical to the Python reference Node dataclass.
- Syntax errors are returned as data (`error.message`, `error.line`, `error.column`).
- Differential AST tests against the Python parser are still required.

## Lexer boundaries

- Identifier classification supports ASCII letters, digits, underscore, and the character `é` needed for the reserved keyword `paké`. It does not yet implement Unicode XID_Start/XID_Continue.
- Number conversion uses the current `kana_angka` builtin, so it inherits the runtime's numeric representation and range.
- Token errors are returned as data rather than thrown exceptions.
- This lexer is a first bootstrap component, not yet a drop-in replacement for either existing lexer. Differential coverage and broader Unicode/error parity are required before claiming compatibility.

The bootstrap architecture and acceptance gates are defined in [SELF_HOSTING_BOOTSTRAP.md](../SELF_HOSTING_BOOTSTRAP.md).
