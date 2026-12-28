# SOK Roadmap

This roadmap distinguishes implemented capabilities from experimental work and compatibility gates. The Python interpreter remains the stable semantic reference for v0.1.0; the native C11 runtime remains experimental.

## 0.1 — Interpreter foundation
- [x] Public repository and initial language documentation
- [x] Lexer, parser, AST, and reference interpreter
- [x] Variables, output, conditions, functions and return
- [x] Automated language and runtime tests
- [x] Publish v0.1.0 (2026-12-23): stable Python reference interpreter; native runtime remains experimental

## 0.2 — Language usability
- [x] Loops, lists, dictionaries, indexing and mutation
- [x] Collection, text, math, and conversion built-ins
- [x] Source diagnostics and interactive REPL
- [x] Sundanese logical operators and short-circuit evaluation

## 0.3 — Developer experience
- [x] Formatter, initial Language Server Protocol server, local modules, and built-in utility functions

## 0.4 — Python bytecode VM
- [x] Stack-based bytecode compiler and VM
- [x] Control flow, collections, built-ins, functions, recursion and closures
- [x] Source-aware diagnostics, versioning, disassembly and differential conformance
- [ ] Expand semantic parity and malformed-bytecode coverage

## 0.5 — Experimental native C11 runtime
- [x] Tagged values, owned strings, mutable lists and string-key dictionaries
- [x] Explicit GC roots, mark/sweep collection and iterative object-graph tracing
- [x] Lexical environments and closures with shared captured bindings
- [x] Native lexer, parser and owned AST
- [x] Native AST-to-bytecode compiler and bytecode validation
- [x] Native stack VM: functions, closures, collections, indexing, loops and built-ins
- [x] Standalone `sok run <file.sok>` CLI without Python
- [x] Local native module loading (`paké`) with caching, cycle detection and project-root confinement
- [x] Strict C11, AddressSanitizer and UndefinedBehaviorSanitizer CI
- [ ] Full semantic parity with the Python reference implementation
- [ ] Complete Unicode identifier, casing and numeric compatibility
- [ ] Full dictionary key/value and display parity

## 0.6 — Native compatibility and hardening
- [x] Initial differential suite runs shared programs on Python and native runtimes
- [x] Native module-loader CLI fixtures cover nested imports, cache reuse and missing modules
- [ ] Expand differential coverage to errors, modules, Unicode and edge cases
- [ ] Close documented differences in numbers, strings, dictionaries, built-ins and error behavior
- [ ] Add malformed-bytecode, allocation-failure, GC-root and adversarial stress tests
- [ ] Add supported-platform CI and reproducible native build instructions
- [ ] Benchmark startup, execution, memory use and large collection workloads
- [x] Add explicit native standard-library search path with project-first resolution and canonical root confinement

## 0.7 — Native developer tooling and distribution
- [ ] Stable native CLI interface and exit-code contract
- [x] Establish initial pure-SOK standard-library source layout with math, text, collection, and number helper modules
- [ ] Define a versioned standard-library layout and module compatibility policy
- [ ] Package and install the native standard library with the runtime
- [ ] Installer/package workflow for supported platforms
- [ ] Native formatter/LSP integration where technically appropriate
- [ ] Versioned bytecode format only after its compatibility contract is frozen
- [ ] Publish a native-runtime/toolchain release after its CLI, compatibility matrix, packaging, and platform gates pass

## 0.8 — Self-hosting compiler
- [x] Audit current compiler architecture and define a staged bootstrap chain and lexer acceptance contract
- [x] Implement a meaningful SOK-written compiler front-end for the frozen Gate B1 subset
- [x] Implement first bounded SOK-written lexer and native CLI smoke fixture
- [x] Implement expression parser for operators, calls, indexing and collection literals
- [x] Expand lexer differential tests against the Python reference lexer for the frozen subset (18 fixtures)
- [x] Extend parser to function declarations and parameters
- [x] Extend parser to conditional statements and loops
- [x] Implement initial SOK-written statement parser for declarations, output, return, assignment, expression statements and blocks
- [x] Parse function declarations and parameter lists in SOK
- [x] Add AST differential tests against the Python reference parser for the frozen subset (13 expression and 10 statement fixtures)
- [x] Implement initial SOK-written semantic analysis for bindings, mutability, scopes, and return placement
- [x] Implement initial SOK-written symbolic bytecode generation for core expressions and simple statements
- [x] Generate native-contract symbolic instructions for branches and loops
- [x] Add initial symbolic bytecode structural verification and control-flow worklist analysis
- [x] Add symbolic function prototype metadata and per-function control-flow verification
- [x] Generate function prototypes and function bodies from SOK ASTs for the frozen subset
- [x] Implement experimental SOKBC v2 bytecode serialization in SOK with byte-for-byte parity tests against the native C encoder (PRs #294–#305)
- [ ] Implement SOKBC v2 decoding and independent malformed-input validation in SOK, including cross-process interoperability tests
- [x] Bootstrap compiler stages using the trusted native runtime (six-stage Gate B1)
- [x] Verify reproducible self-compilation for the owner-approved frozen subset and document the bootstrap chain

Gate B1 passed on 2026-12-23 for the owner-approved frozen compiler subset. The SOK-written compiler rebuilds its complete nine-file source inventory across Stages 2–6 with byte-identical corresponding module artifacts. The native C11 VM, codec, CLI, and descriptor/ABI bridge remain trusted host services. This is bounded compiler self-hosting, not a self-hosted runtime or full language parity.

## 1.0 — Stable language
- [ ] Freeze syntax and language semantics through a public compatibility process
- [ ] Versioned specification and installable CLI packages
- [ ] Complete documentation, conformance tests and release policy
- [ ] Explicitly document platform, Unicode, numeric and runtime guarantees

## Long-term research
- [ ] Explore native libraries and safe foreign-function interfaces
- [ ] Explore systems programming and embedded targets
- [ ] Explore AI/robotics integrations through explicit libraries and permissioned hardware interfaces

Full runtime/toolchain independence, AI integration and hardware control remain future goals. The SOK compiler is self-hosting only within the documented Gate B1 subset; the VM/runtime and native codec/CLI are still implemented in C11.
