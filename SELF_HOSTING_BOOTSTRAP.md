# SOK Self-Hosting Bootstrap Plan

Status: **Gate B1 PASS (2026-12-23)** for the owner-approved frozen bootstrap compiler subset. The SOK-written compiler is self-hosting within that subset; the native C11 VM/codec remain the trusted execution substrate. Full language parity and a self-hosted runtime are not claimed. SOK 1.0 remains NO-GO until the normative specification audit and final release-candidate gates pass.

This document defines an evidence-based path from the current Python reference implementation and experimental native C11 runtime to a compiler whose front-end and compiler pipeline are implemented in SOK.

## Current starting point

The repository currently has:
- A Python reference lexer, recursive-descent parser, AST, and interpreter.
- An experimental Python-hosted bytecode compiler and VM.
- An independent experimental native C11 lexer, parser, AST-to-bytecode compiler, validator, and VM.
- Native local module loading through `paké`, plus an experimental pure-SOK standard library.

The native runtime is a suitable trusted execution substrate for early bootstrap work. It is not yet a replacement for the Python semantic reference, and it is not itself proof of self-hosting.

## Bootstrap architecture

The intended bootstrap chain is:

1. **Reference stage:** Python and native C11 implementations define and cross-check the existing language subset.
2. **SOK front-end stage:** SOK source implements tokenization and parsing for a deliberately bounded, documented language subset.
3. **SOK compiler stage:** SOK source consumes its own AST representation and emits the existing native VM bytecode format, or a separately versioned compiler IR that the native runtime can execute.
4. **Bootstrap stage:** the trusted native runtime executes the SOK-written compiler to compile the compiler's own source.
5. **Rebuild stage:** the resulting compiler builds the next compiler version. Compare outputs and run the same conformance suite at each stage.

The native runtime remains the bootstrap substrate until a reproducible chain has been demonstrated. No stage should silently claim full language compatibility when it only supports a subset. The native VM may execute the SOK-written compiler and the native codec may serialize its returned descriptor; those services must not perform SOK tokenization, parsing, semantic analysis, or code generation.

## First implementation target: lexer

The first SOK-written compiler component will be `compiler/lexer.sok`.

Its initial contract is intentionally narrow:
- Accept source text as input.
- Produce an ordered list of token records.
- Preserve token kind, lexeme/value, and 1-based line and column.
- Emit a terminal EOF token.
- Recognize whitespace, newlines, comments, identifiers, keywords, integer/decimal literals, quoted strings and escapes, two-character comparisons, and punctuation supported by the current language.
- Return structured lexical error information for invalid characters, malformed numbers, and unterminated strings.
- Avoid depending on parser or evaluator internals.

### Compatibility requirements

The Python reference lexer is the initial behavioral oracle. The SOK lexer must be compared against it using the same source fixtures. The native lexer is a second comparison target, not an unquestioned oracle: known differences must be documented and resolved.

The initial test corpus must cover:
- Every keyword, identifier boundaries, and keyword-prefix identifiers.
- Integers, decimals, and decimal-point boundary cases.
- Single- and double-quoted strings and all supported escapes.
- Comments, blank lines, CR/LF handling, and EOF positions.
- Every operator and punctuation token, including paired operators.
- Invalid characters and unterminated strings.
- Unicode keyword `paké`, Unicode text literals, and Unicode identifier behavior.

### Known design risks to resolve before claiming parity

- The Python lexer uses Python's Unicode-aware `isalpha`, `isalnum`, and `isdigit` behavior. The native lexer currently treats any high-bit UTF-8 byte as identifier continuation and counts columns by UTF-8 code point. These are not guaranteed to be equivalent.
- The native runtime uses C `double` for numeric values, while the Python reference uses Python numeric types. Token numeric conversion may therefore differ for large integers and edge cases.
- String indexing and character iteration must be verified on both execution paths before relying on them for a SOK-written scanner.
- The lexer must not use ad-hoc assumptions about UTF-8 byte offsets versus user-visible character columns.

The first implementation may use a documented subset only if the subset is explicit and tests prove its boundaries. A restricted lexer is a milestone, not a claim of full SOK lexer parity.

## Intermediate bootstrap milestone

The repository contains a bytecode-driven compiler bootstrap and provenance manifest. The current test creates trusted native-host seed artifacts, then rebuilds the complete SOK compiler source inventory through isolated generations:

1. Stage 1: trusted native-host seed bytecode.
2. Stage 2: SOK-written compiler driver with stage-1 module artifacts.
3. Stage 3: stage-2 compiler driver with stage-2 module artifacts.
4. Stage 4: stage-3 compiler driver with stage-3 module artifacts.
5. Stage 5: stage-4 compiler driver with stage-4 module artifacts.
6. Stage 6: stage-5 compiler driver with stage-5 module artifacts.

Every compiler module, including `compile_native.sok`, is rebuilt in each generation. The test compares module artifacts across generations, executes the stage-6 compiler against a normal source fixture in a fresh VM process, and runs the 15-program compiler differential corpus plus the lexer differential corpus through the stage-6 driver. The schema-v5 provenance manifest records source hashes for stages 1–6, the source commit, and the SHA-256 digest of the exact native C11 runtime executable.

The six-stage bootstrap has passed Gate B1 for the owner-approved frozen subset. Stage 1 is the trusted native seed; Stages 2–6 rebuild all nine compiler source files using only the preceding generation's SOK bytecode modules, and every corresponding artifact is byte-identical. The Stage 6 compiler passes the agreed differential suites. The native VM, codec, CLI orchestration, and descriptor adapter remain trusted host services; source review and the bytecode-only negative fallback test confirm that they do not perform compiler front-end, semantic-analysis, verification, or code-generation work after Stage 1. This establishes a self-hosting SOK compiler for the frozen subset, not full language parity or a self-hosted runtime. The manifest therefore reports `self_hosting: true` with an explicit bounded scope.

## Acceptance gates

### Gate L1 — lexer implementation
- `compiler/lexer.sok` is executable by the native runtime.
- It tokenizes the bounded initial subset without Python or C helper code implementing tokenization.
- Its output is deterministic and structured.

### Gate L2 — differential tests
- Shared fixtures are run through the Python lexer and SOK lexer.
- Token kinds, values, and source positions match for all supported fixtures.
- Unsupported cases fail explicitly and are listed.

### Gate P1 — parser
- A SOK-written parser consumes the SOK lexer token records and produces a documented AST.
- AST fixtures match the supported subset's reference AST.

### Gate C1 — compiler
- A SOK-written compiler emits validated bytecode for the supported subset.
- The native VM executes its output and passes shared behavioral tests.

### Gate B1 — self-hosting bootstrap (mandatory SOK 1.0 release gate)
- The SOK-written lexer, parser, and compiler pipeline perform the compiler work; they do not delegate tokenization, parsing, AST construction, code generation, or compilation to Python or C helper implementations.
- The trusted runtime/VM may execute the SOK-written compiler during bootstrap. It may provide execution and low-level runtime services, but may not secretly perform compiler-pipeline stages.
- The SOK-written compiler compiles its complete own source tree (including the lexer, parser, and compiler pipeline) into an executable compiler artifact.
- That bootstrapped compiler compiles the same source tree again without invoking the Python reference compiler or a separate C compiler.
- The bootstrap is reproducible from a clean checkout using documented commands; record source commit IDs, compiler/runtime versions, artifact hashes, and outputs for each stage.
- The bootstrapped compiler passes the agreed shared conformance suite for its documented supported language subset, and differential tests against the Python reference implementation pass for that subset.
- CI runs the bootstrap from a clean environment and verifies the rebuild result (byte-identical output where deterministic, otherwise a documented semantic/artifact equivalence check).
- The English and Basa Sunda documentation both explain the exact supported subset, bootstrap process, and limitations.

**Release policy:** SOK 1.0 is blocked until every B1 criterion above passes. A compiler that only compiles a small demo, calls the Python/C compiler, or depends on prebuilt compiler bytecode without rebuilding the compiler from source does not qualify.

Gate B1 passed on 2026-12-23, so the compiler may be described as self-hosting within the explicitly approved bootstrap subset. Gate B1 remains a mandatory prerequisite for the first stable SOK 1.0 release and is now complete. Full language parity beyond that subset remains a separate compatibility/conformance concern. SOK 1.0 is still blocked by the normative specification audit and final release-candidate gates.

## Non-goals for the first milestone

- Replacing the Python reference implementation.
- Rewriting the native VM in SOK.
- Adding AI, robotics, package management, or a new bytecode format.
- Claiming self-hosting based only on a SOK program that shells out to the existing C compiler.

## Development rule

Every stage must have executable tests, documented supported syntax, and explicit failure behavior. Keep the existing implementations available as reference and bootstrap tools until the new stage passes its acceptance gate.
