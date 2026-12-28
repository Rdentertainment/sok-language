# SOKBC Codec Implementation Prerequisite Audit

Date: 2026-12-28
Audited baseline: `main` at `ff53793505b93bb9af5e0b7e7511e559ad569056`.

Status: byte-buffer and root-confined binary file capabilities are implemented in the experimental native VM. An experimental SOK-written SOKBC v2 serializer has byte-for-byte parity tests against the C encoder. The SOK decoder and independent validator remain unimplemented; the C decoder/validator are still trusted.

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
| SOKBC v2 serializer | `compiler/sokbc_serialize.sok`, `compiler/sokbc_binary.sok`; parity tests in `compiler/test_sokbc_serializer_parity.sok` and `runtime/native/tests/test_sokbc_serializer_parity.c` | Experimental SOK implementation; shared-fixture parity verified |
| SOKBC v2 decoder/validator | `runtime/native/src/sok_bytecode_io.c`, `runtime/native/src/sok_bytecode.c` | C implementation; SOK replacement remains future work |

## Current pipeline

The established native compile path still uses the C compiler driver/descriptor adapter and C encoder. Separately, `compiler/sokbc_pipeline.sok` runs the SOK-written parser, semantic analyzer, bytecode generator, verifier, and SOK serializer to produce SOKBC v2 bytes. The native C decoder/validator remains the implementation that reads and executes those bytes.

This is a SOK-owned experimental writer, not yet a complete SOK-owned binary codec.

## Remaining codec prerequisites and risks

The byte container and file persistence prerequisites are available in the experimental native VM, and the writer milestone is implemented. The following remain before claiming complete SOK-owned v2 codec support:

- A SOK decoder with bounds checks before count-driven loops/allocations, strict malformed-input errors, and byte offsets.
- Verified preservation of every v2 binary64 payload bit, including NaN payloads and signed zero; numeric operations are not automatically a safe bit-casting API.
- Fixture-driven decoder rejection tests and cross-process interoperability: write with one implementation, read with the other.
- Resource limits and error behavior that match the documented codec contract.

Do not silently normalize binary64 values or narrow the v2 contract while extending the writer or implementing the decoder.

## Approved prerequisite contract

The owner-approved baseline is recorded in `SOK_HOST_BYTE_IO_CONTRACT_PROPOSAL.md`: 
- a dedicated owned byte-buffer object, distinct from text, with 0..255 bytes, zero-based indexed reads, append, explicit clone, and reference semantics;
- 64 MiB hard limit for buffers and whole-file operations;
- bounded whole-file binary reads and atomic-replacement writes;
- stable machine-readable error categories, including allocation failure, bounds, resource limit, and host I/O errors.

The host adapter may provide memory and operating-system file services. It must not parse SOKBC headers, encode records, validate programs, or decide codec errors. Those responsibilities belong in SOK.

The contract has been implemented in stages: native byte-buffer storage, SOK-visible byte primitives, bounded binary file adapter, and VM capability wiring (PRs #272–#279). The SOK writer has since passed its current byte-for-byte shared-fixture parity tests (PRs #294–#305). The C decoder remains trusted until SOK decoding, malformed-input rejection, and cross-process read/write tests pass.

## Golden fixture status

PR #263 is merged. `runtime/native/tests/test_bytecode_golden.c` now asserts the C encoder matches a fixed 145-byte SOKBC v2 vector independently of the C decoder round trip. A shared malformed-input fixture corpus is now present under `fixtures/sokbc-v2/` and is exercised by the native fixture harness. Prototype range cases and additional allocation/resource-limit cases remain to be expanded.

## Non-goals

- Do not rerun or reset Gate B1.
- Do not change the SOKBC v2 wire format.
- Do not remove the C codec or descriptor adapter yet.
- Do not claim the native runtime is self-hosted.
- Do not change the stable Python v0.1.0 contract.
