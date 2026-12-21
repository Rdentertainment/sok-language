# Changelog

## Unreleased
- Extend the SOK-written symbolic bytecode generator with `mun` branches, `salila` loops, and `keur ... dina` iteration using patched instruction targets.


## Unreleased\n- Add an initial SOK-written symbolic bytecode generator for core expressions and simple statements.
- Add an initial SOK-written semantic analyzer for lexical bindings, duplicate declarations, immutable assignment, function parameters, loop variables, and return placement.
- Extend the SOK-written parser with `mun`/`lain` conditionals and `salila`/`keur ... dina` loops.

## Unreleased
- Extend the SOK-written parser with function declarations, parameter lists, and function-body blocks.

## Unreleased

- Extend the SOK-written expression parser with function calls, indexing, list literals, and dictionary literals; expand its native CLI fixture. Statements, full AST parity, and self-hosting remain future work.
- Add the first SOK-written expression parser in `compiler/parser.sok`, producing dictionary-shaped ASTs for literals, identifiers, grouping, unary operators, and precedence-aware binary expressions; add a native CLI fixture.
- Add the first bounded SOK-written lexer in `compiler/lexer.sok`, with structured token records, line/column tracking, escape decoding, keyword recognition, and a native CLI smoke fixture. Unicode identifier classification and full differential parity remain open.
- Define the SOK self-hosting bootstrap architecture, lexer token contract, known compatibility risks, and evidence-based acceptance gates; reserve the `compiler/` workspace for compiler components written in SOK.
- Add `stdlib/angka.sok` with pure-SOK parity helpers, factorial, prime testing, and Fibonacci sequence generation; extend the native standard-library CLI example to exercise the module.
- Fix native VM iterator stack checks to respect the active call frame's stack base, allowing loop-using functions inside nested call expressions.
- Add `stdlib/koleksi.sok` with list copy, reverse, and concatenation operations, covered by the native standard-library example.
- Add `stdlib/teks.sok` for joining values as text and add symlink-escape regression tests for project and standard-library module roots.
- Add the first pure-SOK standard-library modules: `dasar.sok` and `matematika.sok`, plus an executable example and native CLI regression coverage.
- Add an explicit native standard-library search root via `sok run --stdlib DIR file.sok`, with project-local precedence, nested standard-library imports, canonical path confinement, and CLI regression fixtures.
- Correct native runtime documentation to include the implemented `paké` module loader, its cache/cycle/path-confinement behavior, and its current limits.
- Clarify that math, text, collection, and conversion utilities are built-in functions today; a separately packaged native standard library and configurable search path are future work.
- Add source maps to versioned bytecode programs and include source line, column, and caret context in VM runtime errors.
- Add versioned in-memory bytecode programs, VM format-version validation, and a disassembler available through `sok bytecode --disassemble`.
- Add user-defined functions, positional parameters, return values, recursion, and lexical closures to the experimental bytecode VM.
- Expand the experimental bytecode VM with `salila` and `keur` loops, list/dictionary literals, nested indexing, indexed assignment, and built-in function calls.
- Add automated tests for VM loops, collections, mutability, and built-ins.
- Add an experimental stack-based bytecode compiler and Python-hosted virtual machine.
- Add `sok bytecode file.sok` for the currently supported VM subset.
- Add initial stdio Language Server Protocol server with live diagnostics, keyword and built-in completion, and hover documentation.
- Add standard library functions for mathematics, text processing, and type conversion.
- Add local `.sok` module imports using `paké`, with caching, collision and cycle detection, and path confinement.
- Add logical operators `jeung`, `atawa`, and `teu`, including precedence and short-circuit evaluation.
- Add source locations and caret indicators to lexical, syntax, and runtime diagnostics.
- Establish SOK language identity, draft specification, Python reference interpreter, examples, and automated tests.


## Unreleased

- Added an initial SOK-written program parser for variable declarations, output, return, simple assignment, expression statements, and nested brace-delimited blocks. The existing expression-only `parse(source)` API remains available; use `parse_program(source)` for statements.
