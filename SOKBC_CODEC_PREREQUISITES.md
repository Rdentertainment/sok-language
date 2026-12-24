# SOKBC Codec Implementation Prerequisite Audit

Date: 2026-12-24  
Audited baseline: `main` after PR #279 (merge `7cc41968e73591a2f8196203ea4739fddbf7081a`).

Status: byte-buffer and root-confined binary file capabilities are implemented in the experimental native VM. SOKBC v2 codec logic remains in C.

## Findings

| Capability | Current evidence | Status |
|---|---|---|
| Structured compiler IR | `compiler/bytecode.sok` uses lists and dictionaries | Available |
| Scalar values | Native VM exposes null, boolean, binary64 number, and string | Available; native precision is limited |
| Byte-buffer value | GC-owned native VM object; aliases share mutation; clone is independent | Implemented in experimental native VM |
| Byte-level operations | `jieun_byte`, `panjang_byte`, `baca_byte`, `tambah_byte`, `salin_byte` | Byte storage/read/append available; bitwise and fixed-width packing APIs not yet established |
| Binary file I/O | `baca_file_byte`, `tulis_file_byte`; explicit `--io-root`; root-confined host callbacks | Implemented in experimental native VM/CLI |
| Compiler descriptor | `compiler/pipeline.sok` and `compiler/native.sok` produce structured descriptor data | Implemented |
| Descriptor-to-native conversion | `runtime/native/src/sok_compiler_descriptor.c` traverses SOK values and allocates C tables | C implementation |
| SOKBC v2 encoder/decoder | `runtime/native/src/sok_bytecode_io.c` owns byte serialization and parsing | C implementation |

## Current pipeline

1. SOK-written lexer, parser, semantic analyzer, symbolic bytecode generator, verifier, and lowering produce a structured descriptor.
2. The C compiler driver/descriptor adapter converts that descriptor to `SokBytecodeProgram`.
3. The C SOKBC v2 encoder serializes the program.
4. The C CLI writes the resulting binary file.

This is meaningful SOK-written compiler work, but not a SOK-owned binary codec.

## Remaining codec prerequisites and risks

The byte container and file persistence prerequisites are now available in the experimental native VM. Codec implementation can begin with bounded byte-level readers/writers, but the following must be designed or verified before claiming complete v2 support:

- SOK-level unsigned little-endian u32 helpers, with overflow checks and no reliance on lossy binary64 arithmetic for 32-bit values.
- Exact preservation of all 64 binary64 payload bits, including NaN payloads and signed zero. Current SOK numeric operations are not automatically a safe bit-casting API.
- A deterministic way to construct/inspect all constant kinds and structured bytecode records from SOK, or a documented bridge that does not hide serialization logic in C.
- Decoder bounds checks before count-driven loops/allocations, strict malformed-input errors, and byte offsets.
- Fixture-driven interoperability against the C codec, including cross-process write/read.

The first codec milestone should explicitly define what can be encoded exactly with the currently available SOK primitives. Do not silently normalize binary64 values or narrow the v2 contract.

## Approved prerequisite contract

The owner-approved baseline is recorded in `SOK_HOST_BYTE_IO_CONTRACT_PROPOSAL.md`: 
- a dedicated owned byte-buffer object, distinct from text, with 0..255 bytes, zero-based indexed reads, append, explicit clone, and reference semantics;
- 64 MiB hard limit for buffers and whole-file operations;
- bounded whole-file binary reads and atomic-replacement writes;
- stable machine-readable error categories, including allocation failure, bounds, resource limit, and host I/O errors.

The host adapter may provide memory and operating-system file services. It must not parse SOKBC headers, encode records, validate programs, or decide codec errors. Those responsibilities belong in SOK.

The contract has been implemented in stages: native byte-buffer storage, SOK-visible byte primitives, bounded binary file adapter, and VM capability wiring (PRs #272–#279). The C codec remains the trusted oracle until the SOK implementation passes byte-for-byte valid-fixture parity, malformed-input rejection tests, and cross-process read/write tests.

## Golden fixture status

PR #263 is merged. `runtime/native/tests/test_bytecode_golden.c` now asserts the C encoder matches a fixed 145-byte SOKBC v2 vector independently of the C decoder round trip. A shared malformed-input fixture corpus is now present under `fixtures/sokbc-v2/` and is exercised by the native fixture harness. Prototype range cases and additional allocation/resource-limit cases remain to be expanded.

## Non-goals

- Do not rerun or reset Gate B1.
- Do not change the SOKBC v2 wire format.
- Do not remove the C codec or descriptor adapter yet.
- Do not claim the native runtime is self-hosted.
- Do not change the stable Python v0.1.0 contract.
