# SOK 1.0 Compatibility Contract — Proposal

**Status:** proposed release scope; not yet accepted as the final 1.0 contract.  
**Baseline reviewed:** `main` at `6c6f26929caccf31a72389aeff565481e0b9ec5c`, 2026-12-23.

This proposal narrows the first stable release to behavior that has one authoritative implementation and executable conformance tests. It deliberately does not turn experimental execution paths into compatibility promises.

## 1. Normative authority

For SOK 1.0:

1. The root `SPECIFICATION.md` defines language semantics.
2. The Python reference interpreter is the authoritative implementation of those semantics.
3. `tests/conformance/` is the executable language-level acceptance suite. A specification change that changes observable behavior must update the tests and both language editions.
4. The English and Sundanese documentation describe the same contract in separate editions. They must not be mixed on one page.

A behavior not specified or covered by the accepted contract is not automatically a compatibility guarantee.

## 2. Stable language behavior

The proposed stable target is the Python reference interpreter, including:

- bindings, values, operators, truthiness, conditions, loops, functions, lexical closures, lists, dictionaries, and indexing;
- the built-ins listed in `SPECIFICATION.md`, including argument validation and documented return behavior;
- local `paké` module loading, caching, cycle rejection, export collision rejection, and project-root confinement;
- the documented REPL, formatter, and initial LSP capabilities.

The Python reference behavior is the semantic oracle. Error wording, traceback formatting, internal AST structures, and undocumented implementation details are not stable APIs.

### Collections and dictionary ordering

The reference interpreter preserves dictionary insertion order. In the reference target, `konci(dictionary)` and `nilai(dictionary)` return keys and values in that insertion order.

The native C11 runtime currently uses string-only dictionary keys and an unspecified hash-table iteration order. Its `konci` and `nilai` results do not promise Python insertion order. This is an explicit native compatibility limitation; native execution is not part of the proposed stable 1.0 target.

## 3. Execution-target status

| Target | Proposed 1.0 status | Contract |
|---|---|---|
| Python reference interpreter | Stable target | Must satisfy the accepted specification and language conformance suite |
| Python bytecode compiler/VM | Experimental | No complete semantic-parity or bytecode-ABI promise |
| Native C11 source runtime | Experimental | Documented subset only; known numeric, dictionary, Unicode, built-in, display, and diagnostic differences remain |
| Native serialized `.sokbc` VM | Experimental | Format and runtime behavior may change before a separately declared stable ABI |
| SOK compiler bootstrap | Experimental | Does not establish full self-hosting |

A target-specific test passing proves only the tested behavior on that target. It does not establish full language parity.

## 4. Runtime and distribution boundary

- The Python package declares Python 3.10 or newer.
- Current reference-test evidence covers CPython 3.10–3.14 on GitHub-hosted Ubuntu 22.04 and Ubuntu 24.04 x86_64 runners.
- Clean wheel installation is verified on both Ubuntu releases. The exact wheel and source distribution produced by the release build are installed and smoke-tested in clean virtual environments on Ubuntu 24.04.
- Native strict-C11, staged-install, ASan, and UBSan checks run on Ubuntu 24.04; these do not extend the stable Python target's platform promise.
- Windows, macOS, alternate architectures, and other Linux distributions are not verified and are excluded from the proposed SOK 1.0 support matrix.
- The pure-SOK `stdlib/` directory is experimental source code. It is not yet a stable, automatically installed, versioned package.
- `paké` is local module loading, not a package manager. There is no package registry, dependency solver, manifest, or version resolution.

## 5. Self-hosting release requirement

Genuine self-hosting is a mandatory prerequisite for the first stable SOK 1.0 release. This requirement is a project-owner release decision and overrides any earlier proposal to defer self-hosting until after 1.0.

SOK must not be described as self-hosting until every Gate B1 criterion in `SELF_HOSTING_BOOTSTRAP.md` passes. The current six-stage isolated bootstrap and byte-identical fixed-point rebuild are stronger reproducibility evidence. The main-branch provenance artifact now also retains the end-to-end bootstrap log and records CPython, C compiler, platform, and Make versions; its source commit matches the audited main commit. This closes the previous missing-toolchain/log evidence gap, but does not make the proposed contract accepted or change the manifest's `self_hosting: false` status. Stage 5 rebuilds the complete compiler source inventory into Stage 6, and Stage 6 is exercised by the end-to-end compiler, lexer, expression-parser, and statement-parser differential suites; the compiler suite also includes five negative semantic fixtures. These results still do not by themselves satisfy B1: the complete compiler source tree must be compiled by the SOK-written compiler, and that bootstrapped compiler must rebuild the same source tree without Python or C performing compiler-pipeline work. The trusted native VM/runtime may provide execution and low-level serialization services only.

Until B1 passes, package metadata and release status must remain pre-1.0 and no stable tag or release may be published.

## 6. Release acceptance gates

Before this proposal can become the final 1.0 contract:

- [ ] Review and accept the stable-target scope: Python reference interpreter only.
- [ ] Finish the section-by-section audit of every normative statement in `SPECIFICATION.md` against the reference conformance suite.
- [x] Add positive behavior, invalid-arity, and invalid-type tests for all documented built-ins where applicable; expand type and edge-case coverage.
- [x] Define the proposed support matrix as CPython 3.10–3.14 on Ubuntu 22.04/24.04 x86_64 and verify the reference test suite across every entry.
- [x] Verify fenced SOK examples on every English and Sundanese documentation page with the Python reference interpreter.
- [x] Publish the experimental-target boundaries in both language editions.
- [x] Add tag/version-checked wheel and source-distribution packaging, Twine validation, SHA-256 checksums, clean artifact installation tests, and changelog consolidation.
- [x] Keep full native parity as a separate compatibility goal; require genuine self-hosting as a mandatory SOK 1.0 release gate.
- [ ] Pass every Gate B1 self-hosting acceptance criterion in `SELF_HOSTING_BOOTSTRAP.md` before creating the stable release tag.

Until those gates are accepted and verified, this document remains a proposal and SOK 1.0 remains NO-GO.
