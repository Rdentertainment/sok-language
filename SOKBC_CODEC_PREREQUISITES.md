# SOKBC Codec Implementation Prerequisite Audit

Date: 2026-12-24  
Audited baseline: `main` commit `7fda7b3690c70f6b111b4d371117158dbdd13f53`.

Status: capability inventory updated after owner-approved byte-buffer/binary-I/O contract. No byte-buffer implementation or runtime ABI change is included yet.

## Findings

| Capability | Current evidence | Status |
|---|---|---|
| Structured compiler IR | `compiler/bytecode.sok` uses lists and dictionaries | Available |
| Scalar values | Native VM exposes null, boolean, binary64 number, and string | Available; native precision is limited |
| Byte-buffer value | No byte-array/buffer type in the current SOK runtime API | Missing |
| Byte-level operations | No SOK-visible byte read/write, bit extraction, or fixed-width little-endian packing primitives found in current builtins | Missing |
| Binary file I/O | SOKBC file read/write remains in C CLI and codec | Missing from SOK |
| Compiler descriptor | `compiler/pipeline.sok` and `compiler/native.sok` produce structured descriptor data | Implemented |
| Descriptor-to-native conversion | `runtime/native/src/sok_compiler_descriptor.c` traverses SOK values and allocates C tables | C implementation |
| SOKBC v2 encoder/decoder | `runtime/native/src/sok_bytecode_io.c` owns byte serialization and parsing | C implementation |

## Current pipeline

1. SOK-written lexer, parser, semantic analyzer, symbolic bytecode generator, verifier, and lowering produce a structured descriptor.
2. The C compiler driver/descriptor adapter converts that descriptor to `SokBytecodeProgram`.
3. The C SOKBC v2 encoder serializes the program.
4. The C CLI writes the resulting binary file.

This is meaningful SOK-written compiler work, but not a SOK-owned binary codec.

## Why codec implementation cannot safely start yet

- Existing lists and dictionaries are suitable for symbolic IR, not a defined arbitrary-byte container.
- Text strings must not be treated as arbitrary serialized bytes without an explicit byte contract; NUL bytes, invalid UTF-8, and exact byte preservation matter.
- SOK currently has no exposed primitives for little-endian u32/u64 packing or preserving arbitrary binary64 bit patterns.
- SOK currently has no exposed binary file read/write API for independent cross-process tests.

## Approved prerequisite contract

The owner-approved baseline is recorded in `SOK_HOST_BYTE_IO_CONTRACT_PROPOSAL.md`: 
- a dedicated owned byte-buffer object, distinct from text, with 0..255 bytes, zero-based indexed reads, append, explicit clone, and reference semantics;
- 64 MiB hard limit for buffers and whole-file operations;
- bounded whole-file binary reads and atomic-replacement writes;
- stable machine-readable error categories, including allocation failure, bounds, resource limit, and host I/O errors.

The host adapter may provide memory and operating-system file services. It must not parse SOKBC headers, encode records, validate programs, or decide codec errors. Those responsibilities belong in SOK.

The contract is approved for staged implementation. The C codec remains the trusted oracle until the SOK implementation passes byte-for-byte valid-fixture parity, malformed-input rejection tests, and cross-process read/write tests.

## Golden fixture status

PR #263 is merged. `runtime/native/tests/test_bytecode_golden.c` now asserts the C encoder matches a fixed 145-byte SOKBC v2 vector independently of the C decoder round trip. A shared malformed-input fixture corpus is now present under `fixtures/sokbc-v2/` and is exercised by the native fixture harness. Prototype range cases and additional allocation/resource-limit cases remain to be expanded.

## Non-goals

- Do not rerun or reset Gate B1.
- Do not change the SOKBC v2 wire format.
- Do not remove the C codec or descriptor adapter yet.
- Do not claim the native runtime is self-hosted.
- Do not change the stable Python v0.1.0 contract.
