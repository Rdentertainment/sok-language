# SOK Self-Hosting Bootstrap Plan

Status: preparation and capability audit; SOK is **not self-hosting**.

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

The native runtime remains the bootstrap substrate until a reproducible chain has been demonstrated. No stage should silently claim full language compatibility when it only supports a subset.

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

### Gate B1 — bootstrap
- The SOK-written compiler compiles its own source.
- The resulting compiler compiles the same source again.
- The bootstrap chain is reproducible, tested, and documented with exact commands and artifacts.

Only after Gate B1 passes should the project describe that compiler version as self-hosting. Full language parity and a stable 1.0 release are separate goals.

## Non-goals for the first milestone

- Replacing the Python reference implementation.
- Rewriting the native VM in SOK.
- Adding AI, robotics, package management, or a new bytecode format.
- Claiming self-hosting based only on a SOK program that shells out to the existing C compiler.

## Development rule

Every stage must have executable tests, documented supported syntax, and explicit failure behavior. Keep the existing implementations available as reference and bootstrap tools until the new stage passes its acceptance gate.
