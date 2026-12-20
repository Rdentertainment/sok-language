# SOK Roadmap

## 0.1 — Interpreter foundation
- [x] Public repository and initial language documentation
- [x] Lexer, parser, AST, and reference interpreter
- [x] Variables, output, conditions, functions and return
- [x] Automated language and runtime tests
- [ ] Publish first tagged release

## 0.2 — Language usability
- [x] `salila` and `keur` loops
- [x] Lists, dictionaries, indexing and mutation
- [x] Collection, text, math, and conversion built-ins
- [x] Source diagnostics and interactive REPL
- [x] Sundanese logical operators with precedence and short-circuit evaluation

## 0.3 — Developer experience
- [x] Conservative source formatter
- [x] Initial Language Server Protocol server
- [x] Local module system (`paké`)
- [x] Standard library and language-level conformance tests

## 0.4 — Bytecode VM prototype
- [x] Stack-based bytecode instruction format and compiler
- [x] Variables, assignment, output, expressions and conditional branches
- [x] Short-circuit logical expressions
- [x] `salila` and `keur` loops
- [x] List/dictionary literals, nested indexing and indexed assignment
- [x] Built-in function calls
- [x] User-defined functions, positional parameters and return values
- [x] Recursive calls and lexical closures
- [ ] Module imports
- [x] Source-aware VM runtime diagnostics
- [x] Differential conformance tests between reference interpreter and bytecode VM
- [x] Bytecode format versioning and disassembly tools

## 0.5 — Native runtime
- [x] Draft native runtime contract: value representation, GC ownership, VM frames, errors, modules, and acceptance gates
- [x] Implement initial C11 tagged-value core and runtime-owned string allocation
- [x] Implement explicit root stack and initial string-only mark/sweep GC
- [ ] Add list/dictionary objects and recursive object-graph tracing
- [ ] Implement native VM core in C
- [ ] Implement native runtime errors and diagnostics
- [ ] Build cross-platform native executable
- [ ] Add benchmarks against the reference interpreter

## 0.8 — Self-hosting
- [ ] Implement compiler front-end in SOK
- [ ] Bootstrap compiler using reference/native toolchain
- [ ] Compile the SOK compiler with itself and verify reproducibility

## 1.0 — Stable language
- [ ] Freeze core syntax and semantics
- [ ] Versioned specification
- [ ] Installable CLI packages for supported platforms
- [ ] Complete documentation and conformance tests
