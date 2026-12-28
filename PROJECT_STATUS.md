# SOK Project Status

**Last audited:** 2026-12-28
**Current main commit:** `ff53793505b93bb9af5e0b7e7511e559ad569056`
**Package version:** `0.1.0`

This page is the short-lived source of truth for implementation status. Detailed
historical audits remain in `RELEASE_READINESS.md`, `SPECIFICATION_AUDIT.md`,
and the design documents, but this page decides what is current.

## Stability layers

| Layer | Status | Meaning |
|---|---|---|
| Python reference interpreter | Reference-supported for v0.1.0 | Semantic authority for the documented stable surface |
| Python bytecode VM | Experimental | In-memory format v1; selected subset, differential conformance |
| Native C11 runtime | Experimental | Standalone source runtime and CLI; not feature-equivalent to Python |
| Native `.sokbc` VM | Experimental | Format v2; validated images only; no source fallback |
| SOK-written compiler bootstrap | Passing Gate B1 for the frozen subset | Reproducible self-compilation of the approved compiler inventory only |
| SOK-owned VM/codec migration | In progress | SOK implementations are explicit migrations, not replacements yet |

## Current implementation status

- The Python reference interpreter is the broadest implementation and the stable
  semantic authority for the published v0.1.0 contract.
- The native C11 runtime supports binary64 numbers, string/numeric/boolean
  dictionary keys, text and collection operations, closures, modules, and a
  standalone bytecode VM.
- Native object dictionary keys remain unsupported. Unicode normalization,
  identifier/category rules, all built-ins, and complete diagnostics remain
  narrower than Python.
- The SOK-written compiler bootstrap passed Gate B1 for the owner-approved
  frozen subset. It does not prove full language parity or a self-hosted runtime.
- An experimental SOK-written SOKBC v2 serializer exists with byte-for-byte
  parity tests against the native C encoder. SOK-written decoding and
  independent validation remain incomplete.
- SOK 1.0 is not frozen. Its normative specification, full conformance corpus,
  final platform matrix, native distribution, and complete release gates remain
  open.

## Current priorities

1. Use `SPECIFICATION.md` and executable conformance tests as the Python
   semantic contract.
2. Correct and minimize stale documentation claims whenever implementation
   behavior changes.
3. Stabilize native VM tests and split the large SOK-owned VM fixture if needed.
4. Add SOKBC v2 decoding, independent validation, malformed-input parity, and
   cross-process interoperability.
5. Expand native/Python conformance one supported feature at a time.
6. Package native binaries and standard-library data for supported platforms.
7. Extend compiler self-hosting beyond Gate B1 only after each gate has
   measurable acceptance criteria and provenance.

## Evidence

- Python suite: `python -m unittest discover -s tests -v`
- Native suite: `make -C runtime/native clean test`
- Native strict/ASan/UBSan CI: `.github/workflows/native-runtime.yml`
- Documentation build: `sh scripts/build-docs-site.sh <output>`
- Gate B1/bootstrap: `tools/test_compiler_module_bootstrap.sh`
- SOKBC parity:
  `runtime/native/tests/test_sokbc_serializer_parity.sh`
