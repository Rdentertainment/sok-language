# SOK 1.0 Compatibility Contract — Proposal

**Status:** proposed release scope; not yet accepted as the final 1.0 contract.  
**Baseline reviewed:** `main` after PR #168, 2026-12-22.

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
- Current clean-install and test evidence covers CPython 3.10, 3.11, and 3.12 on the repository's Linux GitHub Actions runner.
- Windows, macOS, other Python versions, alternate architectures, and other Linux distributions are not yet covered by equivalent release CI. They must not be advertised as verified 1.0 platforms until tested.
- The pure-SOK `stdlib/` directory is experimental source code. It is not yet a stable, automatically installed, versioned package.
- `paké` is local module loading, not a package manager. There is no package registry, dependency solver, manifest, or version resolution.

## 5. Self-hosting policy proposal

Full self-hosting is proposed as a separate milestone, not a prerequisite for SOK 1.0. The 1.0 release must describe the existing compiler bootstrap accurately and must not claim that SOK compiles and reproducibly rebuilds its own compiler.

The self-hosting milestone remains open until the acceptance chain in `SELF_HOSTING_BOOTSTRAP.md` passes, including compiling the compiler with itself and reproducing the next compiler build.

## 6. Release acceptance gates

Before this proposal can become the final 1.0 contract:

- [ ] Review and accept the stable-target scope: Python reference interpreter only.
- [ ] Audit every normative statement in `SPECIFICATION.md` against the reference conformance suite.
- [ ] Ensure every built-in has positive, invalid-arity, and invalid-type coverage where applicable.
- [ ] Define the exact supported operating-system, architecture, and Python-version matrix and run clean-install CI for every entry.
- [ ] Verify all English and Sundanese examples against their declared execution target.
- [ ] Publish the experimental-target boundaries in both language editions.
- [ ] Add release packaging, checksums, changelog, release notes, and reproducible artifact verification.
- [ ] Keep self-hosting and full native parity as separately tracked goals unless the project explicitly changes this policy.

Until those gates are accepted and verified, this document remains a proposal and SOK 1.0 remains NO-GO.
