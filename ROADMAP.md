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
- [x] Initial string and collection built-ins
- [x] Source diagnostics and interactive REPL
- [x] Sundanese logical operators with precedence and short-circuit evaluation

## 0.3 — Developer experience
- [x] Conservative source formatter
- [x] Initial Language Server Protocol server
- [x] Local module system (`paké`)
- [x] Standard library and language-level conformance tests

## 0.4 — Bytecode VM prototype
- [x] Define an initial stack-based instruction format
- [x] Compile literals, variables, assignments, output, unary/binary expressions
- [x] Compile short-circuit logical expressions
- [x] Compile conditional branches and scoped branch execution
- [x] Add an experimental `sok bytecode` command
- [ ] Expand VM coverage to functions, loops, collections, and built-ins
- [ ] Add bytecode format/versioning and disassembly tools

## 0.5 — Native runtime
- [ ] Specify stable value representation and memory ownership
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
