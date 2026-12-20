# Changelog

## Unreleased

- Add initial stdio Language Server Protocol server with live diagnostics, keyword and built-in completion, and hover documentation.


- Add standard library functions for mathematics, text processing, and type conversion.
- Add local `.sok` module imports using `paké`. Modules resolve relative to the entry-point directory, export top-level bindings, cache after first execution, reject name collisions and circular imports, and cannot escape the project directory through path traversal or symlinks.

- Add logical operators `jeung` (AND), `atawa` (OR), and `teu` (NOT), including precedence and short-circuit evaluation.

- Show the relevant source line and caret indicator with runtime errors.

- Add source line and column locations to runtime errors, including undefined variables and failing arithmetic operations.

- Add line and column diagnostics for unknown characters, unterminated strings, and syntax errors.

- Establish SOK language identity and draft 0.1 specification.
- Add initial Python reference interpreter.
- Add examples and automated tests.
- Add `keur item dina koleksi { ... }` iteration over lists and strings.
- Add dictionary literals, key lookup, nested values, and key assignment.
- Convert missing dictionary keys and invalid dictionary keys into SOK runtime errors.
- Add immutable built-ins: `panjang`, `konci`, `nilai`, and `jinis`.
- Add list mutation built-ins: `asupkeun` and `cabut`.
- Add text built-ins: `gedekeun`, `leutikkeun`, and `potong`.
