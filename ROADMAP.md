# SOK Roadmap

## 0.1 — Interpreter foundation
- [x] Public repository and initial language documentation
- [x] Lexer, parser, AST, and reference interpreter
- [x] Variables, output, conditions, functions and return
- [x] Automated language and runtime tests
- [ ] Publish first tagged release

## 0.2 — Language usability
- [x] Loops, lists, dictionaries, indexing and mutation
- [x] Collection, text, math, and conversion built-ins
- [x] Source diagnostics and interactive REPL
- [x] Sundanese logical operators and short-circuit evaluation

## 0.3 — Developer experience
- [x] Formatter, initial Language Server Protocol server, local modules, standard library

## 0.4 — Bytecode VM prototype
- [x] Stack-based bytecode compiler and VM
- [x] Control flow, loops, collections, built-ins, functions, recursion and closures
- [x] Source-aware diagnostics, versioning, disassembly and differential conformance
- [ ] Module imports

## 0.5 — Native runtime
- [x] Draft native runtime contract
- [x] C11 tagged values and owned strings
- [x] Explicit root stack and string mark/sweep GC
- [x] Native mutable lists and object-graph tracing
- [x] Native string-key dictionaries and key/value tracing
- [x] Iterative GC worklist and 20,000-edge deep-graph stress test
- [x] Native lexical environments with parent lookup and nearest-scope assignment
- [x] Native closures retaining shared lexical environments
- [ ] Native VM schema, bytecode validator and diagnostics
- [ ] Native VM execution core, differential conformance, executable and benchmarks

## 0.8 — Self-hosting
- [ ] Implement compiler front-end in SOK
- [ ] Bootstrap and verify reproducible self-compilation

## 1.0 — Stable language
- [ ] Freeze syntax and semantics
- [ ] Versioned specification and installable CLI packages
- [ ] Complete documentation and conformance tests
