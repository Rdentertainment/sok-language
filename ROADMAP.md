# SOK Roadmap

This roadmap distinguishes implemented capabilities from experimental work and compatibility gates. The Python interpreter remains the semantic reference until native conformance is demonstrated.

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
- [ ] First tagged release with documented Python/native capability matrix

## 0.8 — Self-hosting
- [x] Audit current compiler architecture and define a staged bootstrap chain and lexer acceptance contract
- [ ] Implement a meaningful part of the SOK compiler front-end in SOK
- [x] Implement first bounded SOK-written lexer and native CLI smoke fixture
- [x] Implement expression parser for operators, calls, indexing and collection literals
- [ ] Expand lexer differential tests against the Python reference lexer
- [x] Extend parser to function declarations and parameters
- [x] Extend parser to conditional statements and loops
- [x] Implement initial SOK-written statement parser for declarations, output, return, assignment, expression statements and blocks
- [x] Parse function declarations and parameter lists in SOK
- [ ] Add AST differential tests against the Python reference parser
- [x] Implement initial SOK-written semantic analysis for bindings, mutability, scopes, and return placement
- [x] Implement initial SOK-written symbolic bytecode generation for core expressions and simple statements
- [x] Generate native-contract symbolic instructions for branches and loops
- [x] Add initial symbolic bytecode structural verification and control-flow worklist analysis
- [x] Add symbolic function prototype metadata and per-function control-flow verification\n- [ ] Generate function prototypes and function bodies from SOK ASTs\n- [ ] Implement native bytecode serialization in SOK
- [ ] Bootstrap compiler stages using the trusted native runtime
- [ ] Verify reproducible self-compilation and document the bootstrap chain

## 1.0 — Stable language
- [ ] Freeze syntax and language semantics through a public compatibility process
- [ ] Versioned specification and installable CLI packages
- [ ] Complete documentation, conformance tests and release policy
- [ ] Explicitly document platform, Unicode, numeric and runtime guarantees

## Long-term research
- [ ] Explore native libraries and safe foreign-function interfaces
- [ ] Explore systems programming and embedded targets
- [ ] Explore AI/robotics integrations through explicit libraries and permissioned hardware interfaces

Self-hosting, AI integration and hardware control are goals, not current capabilities. They must not be described as implemented until independently tested.
