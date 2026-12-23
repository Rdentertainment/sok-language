# Changelog

All entries below describe the initial SOK 0.1.0 release. SOK remains pre-1.0; only the Python reference interpreter is stable in this release.

## [0.1.0] - 2026-12-23

### Language and reference implementation

- Establish the SOK language identity, draft specification, Python reference interpreter, examples, and automated tests.
- Add logical operators `jeung`, `atawa`, and `teu`, including precedence and short-circuit evaluation.
- Add source locations and caret indicators to lexical, syntax, and runtime diagnostics.
- Add standard library functions for mathematics, text processing, and type conversion.
- Add local `.sok` module imports using `paké`, with caching, collision and cycle detection, and path confinement.

### Experimental bytecode execution

- Add an experimental stack-based bytecode compiler and Python-hosted virtual machine.
- Add `sok bytecode file.sok` for the currently supported VM subset.
- Add automated tests for VM loops, collections, mutability, and built-ins.
- Expand the experimental bytecode VM with `salila` and `keur` loops, list/dictionary literals, nested indexing, indexed assignment, and built-in function calls.
- Add user-defined functions, positional parameters, return values, recursion, and lexical closures to the experimental bytecode VM.
- Add versioned in-memory bytecode programs, VM format-version validation, and a disassembler available through `sok bytecode --disassemble`.
- Add source maps to versioned bytecode programs and include source line, column, and caret context in VM runtime errors.

### Native runtime and modules

- Add an explicit native standard-library search root via `sok run --stdlib DIR file.sok`, with project-local precedence, nested standard-library imports, canonical path confinement, and CLI regression fixtures.
- Correct native runtime documentation to include the implemented `paké` module loader, its cache/cycle/path-confinement behavior, and its current limits.
- Add `stdlib/dasar.sok` and `stdlib/matematika.sok`, plus an executable example and native CLI regression coverage.
- Add `stdlib/koleksi.sok` with list copy, reverse, and concatenation operations, covered by the native standard-library example.
- Add `stdlib/teks.sok` for joining values as text and add symlink-escape regression tests for project and standard-library module roots.
- Add `stdlib/angka.sok` with pure-SOK parity helpers, factorial, prime testing, and Fibonacci sequence generation; extend the native standard-library CLI example to exercise the module.
- Fix native VM iterator stack checks to respect the active call frame's stack base, allowing loop-using functions inside nested call expressions.
- Clarify that math, text, collection, and conversion utilities are built-in functions today; a separately packaged native standard library and configurable search path are future work.

### Compiler and bootstrap experiments

- Define the SOK self-hosting bootstrap architecture, lexer token contract, known compatibility risks, and evidence-based acceptance gates; reserve the `compiler/` workspace for compiler components written in SOK.
- Add the first bounded SOK-written lexer in `compiler/lexer.sok`, with structured token records, line/column tracking, escape decoding, keyword recognition, and a native CLI smoke fixture. Unicode identifier classification and full differential parity remain open.
- Add the first SOK-written expression parser in `compiler/parser.sok`, producing dictionary-shaped ASTs for literals, identifiers, grouping, unary operators, and precedence-aware binary expressions; add a native CLI fixture.
- Extend the SOK-written expression parser with function calls, indexing, list literals, and dictionary literals; expand its native CLI fixture. Statements, full AST parity, and self-hosting remain future work.
- Extend the SOK-written parser with function declarations, parameter lists, and function-body blocks.
- Add an initial SOK-written program parser for variable declarations, output, return, simple assignment, expression statements, and nested brace-delimited blocks. The existing expression-only `parse(source)` API remains available; use `parse_program(source)` for statements.
- Add an initial SOK-written semantic analyzer for lexical bindings, duplicate declarations, immutable assignment, function parameters, loop variables, and return placement.
- Add an initial SOK-written symbolic bytecode generator for core expressions and simple statements.
- Extend SOK-written symbolic bytecode generation to branches and loops, aligned with native VM condition, scope, and iterator operand conventions.

### Tooling and editor support

- Add an initial stdio Language Server Protocol server with live diagnostics, keyword and built-in completion, and hover documentation.

### Documentation, tests, and release engineering

- Maintain separate English and Sundanese documentation editions.
- Add automated execution of fenced SOK examples across all Markdown pages in both language editions using the Python reference interpreter.
- Add bilingual language, standard-library, CLI, implementation-matrix, grammar/opcode/built-in, and compatibility-contract documentation.
- Add native runtime and Python-reference conformance tests, including the native `nilai(dictionary)` built-in.
- Expand CI to CPython 3.10–3.14 on Ubuntu 22.04 and 24.04, with clean wheel-install checks on both distributions.
- Add strict C11, staged native installation, bytecode, uninstall, AddressSanitizer, and UndefinedBehaviorSanitizer CI checks.
- Add separate English and Sundanese documentation-site builds with a language chooser and preview artifact. Public GitHub Pages deployment remains pending repository activation.
- Add a version-checked release workflow for source distributions, wheels, metadata validation, checksums, and GitHub Releases. No SOK 1.0 release has been published.
