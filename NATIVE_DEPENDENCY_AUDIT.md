# Native Toolchain Dependency Audit

Audit baseline: `main` commit `17400cbe4506f02cd1922709ee35bd93a7f351ab` (2026-12-24).

Status: **inventory only; no dependency has been removed by this audit**. Gate B1 remains passed for its owner-approved compiler subset. This document does not expand that gate or claim a self-hosted VM/runtime.

## Purpose

Track which parts of the current SOK toolchain are implemented in SOK, which still depend on C11, and which host tools are needed to build or test them. The long-term objective is to remove implementation dependencies on other programming languages from the compiler, VM, codec, CLI, interpreter/runtime, and core toolchain. Operating-system services and a documented platform ABI may remain the host boundary.

## Current dependency inventory

| Component | Current implementation / dependency | Current status |
|---|---|---|
| Language reference interpreter | Python package under `src/sok/` | Stable v0.1.0 reference implementation; not a native-independent implementation |
| Python bytecode compiler and VM | Python implementation under `src/sok/bytecode.py` | Experimental; still Python-hosted |
| SOK-written compiler pipeline | `compiler/*.sok` (lexer, parser, semantic analysis, symbolic bytecode, verifier, native lowering, pipeline) | Self-hosting only within the frozen Gate B1 subset |
| Native VM and value model | C11 under `runtime/native/src/` | Trusted bootstrap/runtime substrate; not self-hosted |
| Native bytecode codec | C11 encoder/decoder in `runtime/native/src/sok_bytecode_io.c` | Not implemented in SOK |
| Native CLI and module loader | C11 orchestration in `runtime/native/src/sok_main.c` and related modules | Not implemented in SOK |
| Compiler-to-native descriptor bridge | SOK produces the compiler descriptor; C adapter converts it to the native ABI and invokes the C codec | Mixed implementation; C adapter remains |
| Native build | `make`, a C compiler selected by `CC` (default `cc`), C11 flags, system headers, libc and `libm` | Requires a C toolchain to rebuild native binaries |
| Native locale-independent decimal parsing | GNU libc locale API: `newlocale`, `strtod_l`, `freelocale` | Host-library extension; current native target is Ubuntu 22.04/24.04 |
| Native tests | Make recipes, shell test scripts, and Python test/bootstrap helpers | Test/development dependency; not all required by an already-built runtime binary |
| Python package distribution | `pyproject.toml`, setuptools, Python >=3.10 | Distribution path for the stable Python reference interpreter |

## Build-time versus runtime dependencies

These categories must not be conflated:

1. **Native build-time dependencies:** GNU Make, a C11 compiler, C system headers, libc development files, and the math library. The current native Makefile builds all native executables from C sources.
2. **Native runtime host services:** standard C library allocation, strings, streams, math, file metadata/path resolution, and GNU locale functions. These are currently reached from C implementation code.
3. **Test/bootstrap dependencies:** shell scripts and Python helpers are invoked by the native test target. For example, `check-compiler-interfaces` invokes Python, and the bootstrap test uses repository scripts to produce provenance evidence. This does not mean every invocation of the already-built `sok` executable requires Python.
4. **Stable reference distribution:** the v0.1.0 Python package intentionally requires Python >=3.10. This stable release contract is separate from the experimental native runtime and the long-term self-hosting objective.

The native CI workflow currently builds/tests the C11 runtime on Ubuntu 24.04. The general Python/package workflow tests Ubuntu 22.04 and 24.04 with CPython 3.10–3.14. Do not interpret the Python matrix as proof of a native C runtime matrix.

## What Gate B1 proves—and does not prove

Gate B1 proves that the SOK-written compiler source inventory can rebuild itself across the accepted six-stage bootstrap for the owner-approved frozen subset, with matching module artifacts and the recorded native runtime identity.

It does **not** remove or replace:
- the C11 VM and value/GC implementation;
- the C11 SOKBC encoder/decoder;
- the C descriptor/ABI adapter;
- the C CLI, filesystem/module loader, and host orchestration;
- the C compiler and native build system needed to rebuild that substrate.

Keep the existing Gate B1 evidence intact. This audit is not a request to rerun or reset the bootstrap.

## Migration order proposed for future owner review

The order below is a dependency-aware proposal, not an approved new release gate.

### A. Freeze observable contracts before replacing implementations

For each component, define input/output formats, error behavior, resource ownership, versioning, and conformance fixtures. Keep the Python reference and existing C implementation as differential oracles only where their known limitations are documented.

### B. Move the bytecode codec into SOK

Implement SOKBC v2 encoding/decoding in SOK using explicit byte operations. Require byte-for-byte output parity with the C codec for valid fixtures, rejection parity for malformed/truncated inputs, and independent cross-process round trips. Keep the C codec as the trusted host implementation until the SOK codec passes.

### C. Isolate the host boundary

Define a small, versioned host ABI for operations that genuinely belong to the operating system boundary (console I/O, file access, path handling, process exit, and allocation as required). Keep platform-specific code behind adapters. Do not let the host adapter tokenize, parse, analyze, compile, verify, or serialize SOK programs.

A documented OS syscall/platform ABI may remain. The goal is to eliminate C-language implementation logic from SOK's compiler/runtime, not to pretend an executable can run without an operating system or hardware ABI.

### D. Bootstrap SOK-owned runtime components

Implement the value model, collections, memory management, and VM in SOK, hosted initially by the existing C VM. Compare behavior against the reference interpreter and native C VM over explicit fixtures. Then demonstrate that the SOK VM can execute the SOK-written compiler and rebuild its own source within a documented subset.

Do not retire the C VM until the SOK VM has equivalent tested behavior for the declared supported scope, including errors, memory safety/resource limits, module behavior, and bytecode validation.

### E. Move CLI and module orchestration into SOK

Implement command dispatch, argument parsing, diagnostics, module resolution, and project-root confinement in SOK on top of the host ABI. Keep filesystem access in the narrow platform adapter; keep language/compiler policy in SOK.

### F. Prove C-toolchain-independent rebuilds

Document two separate proofs:
- **Bootstrap proof:** how the first trusted SOK toolchain is produced from the existing C-hosted substrate.
- **Steady-state proof:** starting from an already bootstrapped SOK compiler/runtime, build and test the SOK toolchain in a clean environment with no C compiler, Make, or Python installed.

A successful steady-state proof must identify every input artifact and hash, and must not quietly invoke a C compiler or Python helper. A clean checkout alone is not enough if it still downloads or executes a prebuilt hidden C helper.

## Audit rules

- Do not delete or weaken Gate B1 artifacts/tests.
- Do not label C11 components as SOK merely because SOK source calls their APIs.
- Do not count the operating-system ABI as a programming-language dependency.
- Do not remove a bootstrap dependency until its SOK replacement passes equivalent conformance and clean-environment tests.
- Keep stable Python v0.1.0 guarantees separate from experimental native-runtime claims.
- Any new gate, architecture change, or production behavior change requires explicit owner approval.

## Immediate next audit targets

1. Map every public C API in `runtime/native/include/` to its implementation and callers.
2. Map each C module to the host services it consumes, distinguishing language semantics from OS-facing services.
3. Define SOKBC v2 codec conformance fixtures that can be shared by C and SOK implementations.
4. Identify the smallest host ABI needed by the current VM and CLI without moving compiler logic into that boundary.
