# SOK Roadmap

## 0.1 — Interpreter foundation
- [x] Public repository and initial language documentation
- [x] Lexer and token model
- [x] Parser and expression evaluation
- [x] Variables, output, conditions, functions and return
- [x] Expand automated tests and edge-case coverage
- [ ] Publish first tagged release

## 0.2 — Language usability
- [x] `salila` while loops
- [x] `keur` iteration loops
- [x] Lists and dictionaries
- [x] Initial string and collection built-ins (`panjang`, `konci`, `nilai`, `jinis`)
- [x] List mutation and basic text built-ins (`asupkeun`, `cabut`, `gedekeun`, `leutikkeun`, `potong`)
- [x] Line and column diagnostics for lexical and syntax errors
- [x] Runtime error source locations
- [x] Highlighted source-line excerpts with caret indicators
- [x] Interactive REPL (persistent session and multiline blocks)
- [x] Sundanese logical operators with precedence and short-circuit evaluation

## 0.3 — Developer experience
- [x] Initial conservative source formatter (indentation, whitespace, comments and strings preserved)
- [x] Initial Language Server Protocol server (diagnostics, completion, hover)
- [x] Initial local module system (`paké`, path confinement, caching, cycle detection)
- [x] Initial standard library: math, text, and type conversion built-ins\n- [x] Standard library documentation
- [x] Initial language-level conformance test suite

## 0.5 — Runtime maturity
- [ ] Stable AST and runtime interfaces
- [ ] Performance benchmarks
- [ ] Security review for file and process APIs
- [ ] Cross-platform release workflow
- [ ] Expand conformance coverage for every documented grammar and error rule

## 1.0 — Stable language
- [ ] Freeze core syntax and semantics
- [ ] Versioned specification
- [ ] Installable CLI packages
- [ ] Complete documentation and conformance tests

Compiler and bytecode work will be considered only after the interpreter and language semantics are stable.
