# SOK Specification Audit — Traceability Ledger

**Purpose:** map each normative section of `SPECIFICATION.md` to implementation and existing verification evidence so completed checks are not repeated.

**Baseline:** main after v0.1.0 and PRs #235/#238 (2026-12-23). This is an initial traceability inventory, not a declaration that every section has passed exhaustive review. A listed test proves only the cases it exercises.

## Evidence rules

- Stable semantic reference: `src/sok/interpreter.py`, lexer, and parser.
- Python bytecode VM and native C11 runtime are experimental, separate execution paths.
- "Traceable" means implementation and relevant tests are identified; it does not mean all edge cases have passed.
- Record findings with exact test/file and PR/commit evidence. Do not recreate existing tests unless a new gap or regression is identified.

## Section-to-evidence matrix

| Spec section | Subject | Implementation / evidence | State |
|---|---|---|---|
| 1 | Identity | README, package metadata, v0.1.0 release | Release boundary established |
| 2 | Keywords | `src/sok/lexer.py`; `tests/test_sok.py`; `tests/conformance/test_language_contract.py` | Traceable |
| 3 | Variables | Interpreter `Environment`; conformance immutable-binding/scope tests | Traceable |
| 4 | Types | Interpreter value dispatch; mixed-collection and `jinis` conformance | Traceable |
| 5 | Expressions/operators | Parser/evaluator; precedence and short-circuit conformance | Traceable |
| 6 | Conditions | Interpreter `if`; truthiness/scope conformance | Traceable |
| 7 | Loops | Interpreter `while`; loop and outer-mutation conformance | Traceable |
| 8 | Iteration | Interpreter `for`; list/string/empty/immutable-variable conformance | Traceable |
| 9 | Lists | Interpreter list/index/index assignment; conformance mutation/bounds cases | Traceable |
| 10 | Dictionaries | Interpreter dict/index; hashable/duplicate/missing-key conformance | Traceable |
| 11 | Built-ins | `Interpreter.call_builtin`; all-built-ins and invalid-argument conformance | Broad coverage; boundary audit remains |
| 12 | Functions | Interpreter calls/return/closures; recursion and mutable-capture tests | Traceable |
| 13 | Comments | Lexer; comment/statement-separation conformance | Traceable |
| 14 | Blocks/statement endings | Parser; newline, same-line block, grouped-expression tests | Traceable |
| 15 | REPL | `src/sok/__main__.py`; REPL tests in `tests/test_sok.py` | Traceable |
| 16 | Modules | `Interpreter.import_module`; caching/cycle/collision/symlink tests | Traceable; edge review remains |
| 17 | Errors | Lexer/parser/interpreter diagnostics; exact-location tests | Traceable; wording is not stable API |
| 18 | Conformance tests | `tests/conformance/test_language_contract.py` | Suite exists; corpus is not exhaustive proof |
| 19 | Compatibility | `CHANGELOG.md`, release metadata, README | Policy/documentation |
| 20 | Formatter | `src/sok/formatter.py`; `tests/test_formatter.py` | Traceable |
| 21 | Language server | `src/sok/lsp.py`; `tests/test_lsp.py` | Traceable; documented omissions remain |
| 22 | Experimental Python bytecode VM | `src/sok/bytecode.py`; `tests/test_bytecode.py`, `tests/test_bytecode_conformance.py` | Experimental subset only |
| 23 | Experimental native C11 runtime | `runtime/native/`; `NATIVE_RUNTIME_SPEC.md`; `NATIVE_VM_COMPATIBILITY.md`; `tests/test_native_conformance.py`; Native Runtime CI | Experimental; known gaps documented |

## Findings from this pass

1. The specification distinguishes the stable Python reference interpreter from the experimental Python bytecode VM and native C11 runtime. Preserve this boundary.
2. Existing reference conformance tests already cover documented built-ins, invalid argument counts/types, `kana_angka` large-integer precision, half-away-from-zero rounding, logical short-circuiting, module caching/cycles/collisions, and source locations. Do not repeat these checks without a new gap.
3. Native documentation explicitly records binary64 numbers, string/numeric/boolean scalar dictionary keys, unsupported object keys, native insertion order, incomplete Unicode behavior, and the C11 implementation. These are known compatibility boundaries.
4. Gate B1 remains a bounded compiler bootstrap result. This inventory does not prove full-language parity, Gate B2, or a self-hosted runtime.
5. No implementation patch is justified by this traceability-only pass. Continue with targeted edge-case checks and change code only for a reproducible mismatch or a demonstrable missing test.

## Next audit queue

- [x] Arbitrarily large integer handling: `buleudkeun` preserves 400-digit integers (PR #240), and `kana_angka` parses 5,000-digit integer strings exactly without changing CPython's process-global digit limit (PR #242).
- [x] Numeric boundaries: kana_angka rejects non-finite text values; negative-zero conversion and half-away-from-zero rounding are covered; ValueError/OverflowError from numeric built-ins are converted to SOKRuntimeError (PR #246).
- [x] Module loader: nested imports, failed-import retry after correcting module source, shared mutable exports across importing scopes (PR #241), and REPL lookup from the current working directory after prior file execution (PR #244).
- [x] Lexer/parser audit: multiline strings and escaped delimiters are covered; identifier policy is explicitly ASCII letters/underscore/`é` plus ASCII digits, with non-ASCII digits rejected; parser EOF locations are asserted exactly (`tests/test_sok.py`, `tests/conformance/test_language_contract.py`).
- [x] Reference dictionary numeric-key semantics: Python hash/equality merges integer and float keys with equal values, and booleans alias numeric 1/0; a conformance regression test locks insertion position, overwrite value, and lookup behavior. Native C11 now implements scalar string/numeric/boolean key equality and insertion order, while object keys remain unsupported.
- [ ] Compare experimental Python/native bytecode paths only against their explicit contracts; do not infer stable parity.
- [ ] Record exact findings and test evidence here before marking an item complete.

## Work log

- 2026-12-23: Lexer/parser audit confirmed existing executable coverage for multiline strings, escape sequences, identifier character policy, non-ASCII digit rejection, and exact EOF diagnostics. The source specification and both language reference editions now state the identifier policy explicitly.

- 2026-12-23: PR #244 fixed REPL module lookup after file execution by resetting the project root to the current working directory when run() has no source_path; regression test passed on the full CI matrix.
- 2026-12-23: PR #246 completed numeric boundary coverage for non-finite input rejection, negative zero, half-away rounding, and conversion of non-finite math failures into SOK runtime errors; full CI and package smoke checks passed.

- 2026-12-23: PR #240 fixed `buleudkeun` for arbitrarily large integer values; added positive/negative 400-digit reference conformance coverage.
- 2026-12-23: PR #241 added reference conformance tests for nested module imports, retry after failed module initialization, and shared mutable exports across importing scopes. All repository CI checks passed.
- 2026-12-23: PR #242 fixed `kana_angka` parsing beyond CPython's 4,300-digit default conversion limit using bounded-size decimal chunks; added positive/negative 5,000-digit conformance coverage. All repository CI checks passed.

- 2026-12-23: Initial traceability inventory created after reviewing `SPECIFICATION.md`, `src/sok/interpreter.py`, reference conformance tests, native runtime contract, native VM compatibility inventory, and formatter/LSP/bytecode/native tests.

- 2026-12-23: PR #250 aligned two native C11 runtime cases with the stable reference: boolean unary negation and immutable root-scope built-ins, while preserving nested-scope/function shadowing. Native Runtime CI passed strict C11, compiler differential stages, staged install/CLI/uninstall, and ASan/UBSan. This closes only those cases; native runtime remains experimental.

- 2026-12-23: PR #251 aligned experimental native C11 boolean numeric semantics with the stable Python reference for arithmetic, ordering comparisons, modulo, and boolean-number equality. Differential coverage added; all CI checks passed across Ubuntu 22.04/24.04 and CPython 3.10–3.14, package smoke tests, build/reference suite, strict C11, and sanitizer workflow. Release publishing job was skipped. Native runtime remains experimental; numeric precision limits remain open.

- 2026-12-23: Reference dictionary key audit confirmed Python hash/equality semantics for integer/float-equivalent keys and boolean aliases (`leres` = 1, `salah` = 0). Added conformance coverage for duplicate overwrite, insertion position, and numeric lookup. Native C11 remains string-key-only; numeric-key support needs a deliberate hash/equality design before implementation.

- 2026-12-23: PR #252 aligned experimental native dictionary iteration with the stable Python reference for supported string keys. `konci()` and `nilai()` now preserve insertion order, and overwriting an existing key retains its original position. Native unit tests cover hash-table growth and overwrite; end-to-end differential tests cover key/value order and duplicate literal keys. Python 3.10–3.14 matrix, Ubuntu 22.04/24.04 package smoke tests, build/reference suite, and Native Runtime workflow including sanitizer checks passed. Native non-string/hashable dictionary keys remain unsupported; native runtime remains experimental.
