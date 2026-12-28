# SOK 1.0 Compatibility Contract — Owner-Approved Scope

**Status:** owner-approved compatibility scope; release acceptance gates remain open.  
**Owner approval:** 2026-12-23.  
**Baseline reviewed:** `main` at `6c6f26929caccf31a72389aeff565481e0b9ec5c`, 2026-12-23.
**Native implementation addendum:** later native changes added string/numeric/boolean dictionary keys and insertion-order `konci`/`nilai`; object keys, Unicode parity, and the full stable target remain unsupported. This addendum does not change the owner-approved stable-target scope.

This proposal narrows the first stable release to behavior that has one authoritative implementation and executable conformance tests. It deliberately does not turn experimental execution paths into compatibility promises.

## 1. Normative authority

For SOK 1.0:

1. The root `SPECIFICATION.md` defines language semantics.
2. The Python reference interpreter is the authoritative implementation of those semantics.
3. `tests/conformance/` is the executable language-level acceptance suite. A specification change that changes observable behavior must update the tests and both language editions.
4. The English and Sundanese documentation describe the same contract in separate editions. They must not be mixed on one page.

A behavior not specified or covered by the accepted contract is not automatically a compatibility guarantee.

## 2. Stable language behavior

The approved stable target is the Python reference interpreter, including:

- bindings, values, operators, truthiness, conditions, loops, functions, lexical closures, lists, dictionaries, and indexing;
- the built-ins listed in `SPECIFICATION.md`, including argument validation and documented return behavior;
- local `paké` module loading, caching, cycle rejection, export collision rejection, and project-root confinement;
- the documented REPL, formatter, and initial LSP capabilities.

The Python reference behavior is the semantic oracle. Error wording, traceback formatting, internal AST structures, and undocumented implementation details are not stable APIs.

### Collections and dictionary ordering

The reference interpreter preserves dictionary insertion order. In the reference target, `konci(dictionary)` and `nilai(dictionary)` return keys and values in that insertion order.

The native C11 runtime accepts string, numeric, and boolean scalar dictionary keys, but not object keys. Its `konci` and `nilai` operations preserve native insertion order for supported keys; exact native/Python ordering remains outside the stable target. This is an explicit native compatibility boundary; native execution is not part of the proposed stable 1.0 target.

## 3. Execution-target status

| Target | Proposed 1.0 status | Contract |
|---|---|---|
| Python reference interpreter | Stable target | Must satisfy the accepted specification and language conformance suite |
| Python bytecode compiler/VM | Experimental | No complete semantic-parity or bytecode-ABI promise |
| Native C11 source runtime | Experimental | Documented subset only; known numeric, dictionary, Unicode, built-in, display, and diagnostic differences remain |
| Native serialized `.sokbc` VM | Experimental | Format and runtime behavior may change before a separately declared stable ABI |
| SOK compiler bootstrap | Experimental; self-hosting for the frozen subset | Rebuilds its complete nine-file source tree using SOK-generated compiler modules; native C11 VM/codec remain host services; no full language-parity or stable compiler promise |

A target-specific test passing proves only the tested behavior on that target. It does not establish full language parity.

## 4. Runtime and distribution boundary

- The Python package declares Python 3.10 or newer.
- Current reference-test evidence covers CPython 3.10–3.14 on GitHub-hosted Ubuntu 22.04 and Ubuntu 24.04 x86_64 runners.
- Clean wheel installation is verified on both Ubuntu releases. The exact wheel and source distribution produced by the release build are installed and smoke-tested in clean virtual environments on Ubuntu 24.04.
- Native strict-C11, staged-install, ASan, and UBSan checks run on Ubuntu 24.04; these do not extend the stable Python target's platform promise.
- Windows, macOS, alternate architectures, and other Linux distributions are not verified and are excluded from the approved SOK 1.0 support matrix.
- The pure-SOK `stdlib/` directory is experimental source code. It is not yet a stable, automatically installed, versioned package.
- `paké` is local module loading, not a package manager. There is no package registry, dependency solver, manifest, or version resolution.

## 5. Self-hosting release requirement

Genuine self-hosting is a mandatory prerequisite for the first stable SOK 1.0 release. This requirement is a project-owner release decision and overrides any earlier proposal to defer self-hosting until after 1.0.

Gate B1 passed on 2026-12-23 for the owner-approved frozen bootstrap compiler subset. The six-stage clean-checkout bootstrap rebuilds all nine compiler source files: Stage 1 creates the trusted native seed, and Stages 2–6 use the preceding generation's SOK bytecode modules to rebuild the complete source tree with byte-identical outputs. The Stage 6 compiler passes 15 positive and five negative compiler fixtures, 18 lexer fixtures, 13 expression-parser fixtures, and 10 statement-parser fixtures. The bytecode-only mode and negative source-fallback test confirm that C-host source compilation is unavailable after the trusted seed. C remains responsible for the native VM, codec, CLI orchestration, and descriptor adaptation; Python is used only for the reference-test and provenance harnesses. The manifest records `self_hosting: true` for this bounded SOK-written compiler. This does not promise full language parity, a self-hosted runtime, or a stable compiler/bytecode ABI. The compatibility contract and support matrix are owner-approved, but SOK 1.0 remains NO-GO until the normative `SPECIFICATION.md` audit and final release-candidate gates pass.

Until B1 passes, package metadata and release status must remain pre-1.0 and no stable tag or release may be published.

## 6. Release acceptance gates

The owner-approved 1.0 contract retains these release acceptance gates:

- [x] Owner approved the stable-target scope: Python reference interpreter only (2026-12-23).
- [ ] Finish the section-by-section audit of every normative statement in `SPECIFICATION.md` against the reference conformance suite.
- [x] Add positive behavior, invalid-arity, and invalid-type tests for all documented built-ins where applicable; expand type and edge-case coverage.
- [x] Define the approved support matrix as CPython 3.10–3.14 on Ubuntu 22.04/24.04 x86_64 and verify the reference test suite across every entry.
- [x] Verify fenced SOK examples on every English and Sundanese documentation page with the Python reference interpreter.
- [x] Publish the experimental-target boundaries in both language editions.
- [x] Add tag/version-checked wheel and source-distribution packaging, Twine validation, SHA-256 checksums, clean artifact installation tests, and changelog consolidation.
- [x] Keep full native parity as a separate compatibility goal; require genuine self-hosting as a mandatory SOK 1.0 release gate.
- [x] Pass every Gate B1 self-hosting acceptance criterion in `SELF_HOSTING_BOOTSTRAP.md` for the owner-approved frozen compiler subset (2026-12-23).

The compatibility scope is owner-approved and Gate B1 has passed for the frozen compiler subset. SOK 1.0 remains NO-GO until the normative specification audit and final release-candidate gates pass.

## 6. Frozen bootstrap-compiler conformance subset (owner-approved)

This section describes the current **SOK-written bootstrap compiler** subset. It is not a claim that the native C11 runtime or Python bytecode VM is a stable SOK 1.0 target. The overall approved 1.0 stable execution target remains the Python reference interpreter.

### Lexical boundary

The current SOK-written lexer recognizes the documented keywords `tulis`, `tetep`, `robah`, `mun`, `lain`, `salila`, `keur`, `dina`, `fungsi`, `paké`, `balikeun`, `leres`, `salah`, `kosong`, `jeung`, `atawa`, and `teu`; integer and decimal literals; single- and double-quoted strings; comments beginning with `#`; newlines; and the operators and punctuation used by the parser below.

Identifier characters are deliberately restricted to ASCII letters, digits after the first character, underscore, and `é` (needed by `paké`). Full Unicode XID identifier support is not implemented by this bootstrap lexer. String contents may contain Unicode text; this does not imply Unicode identifier parity.

### Expression and statement boundary

The current parser/compiler modules implement this bounded set:

- Literals, variable references, parentheses, unary negation and logical NOT.
- Arithmetic, comparison, equality, and short-circuit logical operators with precedence.
- Function calls, indexing, list literals, and dictionary literals.
- Module imports, immutable and mutable declarations, output statements, expression statements, returns, variable assignment, and indexed assignment.
- Function declarations with parameters, nested blocks, `mun ... lain` branches, `salila` loops, and `keur ... dina` iteration.

The SOK-written semantic pass currently checks lexical name lookup, duplicate declarations in a scope, reassignment of immutable bindings, immutable loop variables, and return placement. It does not infer expression types, validate function-call arity, or prove that every control-flow path returns. Compiler module interfaces are generated for the enumerated compiler modules; this is not general dynamic export discovery for arbitrary project modules.

### Current differential evidence

The CI bootstrap invokes the Stage 6 driver and Stage 6 module tree in bytecode-only mode for these finite suites:

| Suite | Current fixtures | What is compared |
|---|---:|---|
| `tests/test_sok_written_compiler.py` | 15 positive + 5 negative | End-to-end output against the Python reference; selected semantic rejections and diagnostics |
| `tests/test_sok_written_lexer.py` | 18 | Token kinds, lexemes, values, positions, and lexical errors |
| `tests/test_sok_written_parser.py` | 13 | Expression AST structure and parse-error locations |
| `tests/test_sok_written_statements.py` | 10 | Statement/block AST structure and source locations |

The negative compiler fixtures currently cover undefined variables, immutable reassignment, duplicate declarations, return outside a function, and immutable loop-variable reassignment. The test counts describe the current corpus; they do not imply exhaustive grammar or semantic coverage.

### Explicit exclusions and limitations

The bootstrap subset does not claim full Python-reference parity, complete Unicode identifiers, full language grammar, complete static type checking, call-arity validation, control-flow return analysis, arbitrary dynamic module interfaces, stable bytecode ABI, or stable native-runtime behavior. Unsupported syntax and semantic cases must remain explicit failures rather than being silently described as supported.

**Owner decisions recorded (2026-12-23):** the project owner approved this exact subset, its exclusions, and finite fixture inventory as the frozen Gate B1 bootstrap-compiler conformance boundary, and separately approved the SOK 1.0 compatibility contract/support matrix. Gate B1 passed on 2026-12-23 for this bounded compiler subset; the bootstrap manifest records `self_hosting: true` with the scope explicitly limited to the SOK-written compiler. The SOK 1.0 release remains NO-GO until the normative specification audit and final release-candidate gates pass.
