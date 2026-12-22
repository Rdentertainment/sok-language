# SOK Self-Hosting Bootstrap Plan

Status: preparation and capability audit; SOK is **not self-hosting**. Genuine self-hosting is a **mandatory prerequisite for SOK 1.0**; no stable release may be published before Gate B1 passes.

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

The repository already contains a bytecode-driven compiler bootstrap and provenance manifest (PRs #94–#99). The current test compiles compiler modules with a native seed, then uses the SOK bytecode compiler to rebuild them. The strengthened validation isolates each generation's module artifacts: stage 2 imports only stage-1 seed modules, stage 3 imports only stage-2 modules, and stage 4 imports only stage-3 modules. Stage 5 uses the stage-5 bootstrapped driver and imports only stage-4 modules. Every compiler source module and the driver must rebuild to byte-identical SOKBC artifacts across the SOK-built generations. The stage-6 driver must also compile a normal source fixture whose output is executed in a fresh VM process, then pass the 15-program Python-reference compiler differential corpus and the lexer differential corpus through the latest bootstrapped driver. The schema-v4 provenance manifest also records the SHA-256 digest of the exact native C11 runtime executable used for these stages, so the execution substrate is identified by content rather than only by a descriptive label.

The Stage 6 rebuild strengthens the evidence that the bootstrapped compiler can rebuild its complete source tree using only the previous generation's SOKBC module artifacts. This fixed-point result and runtime identity record are strong reproducibility evidence, but they are not by themselves a declaration of full self-hosting or release readiness. The provenance manifest must continue to report `self_hosting: false` until the compiler can rebuild itself through the documented chain and the remaining differential-conformance, runtime-boundary, and release acceptance criteria are independently satisfied.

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

Only after Gate B1 passes should the project describe that compiler version as self-hosting. For this project, Gate B1 is also a mandatory prerequisite for the first stable SOK 1.0 release. Full language parity beyond the explicitly documented self-hosted compiler subset remains a separate compatibility/conformance concern, but the bootstrap subset and compiler must be reliable, reproducible, and sufficient to compile the compiler itself.

## Non-goals for the first milestone

- Replacing the Python reference implementation.
- Rewriting the native VM in SOK.
- Adding AI, robotics, package management, or a new bytecode format.
- Claiming self-hosting based only on a SOK program that shells out to the existing C compiler.

## Development rule

Every stage must have executable tests, documented supported syntax, and explicit failure behavior. Keep the existing implementations available as reference and bootstrap tools until the new stage passes its acceptance gate.
