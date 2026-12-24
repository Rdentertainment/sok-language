# SOK Byte-Buffer and Binary-I/O Host Contract Proposal

Date: 2026-12-24

Status: **proposal for owner review; not approved for implementation**.

This document proposes the smallest boundary that would let SOK-written code implement the SOKBC v2 encoder and decoder without delegating serialization logic to C. It does not change the language, native ABI, runtime, bytecode format, release contract, or Gate B1.

## Design objective

SOK must own:
- SOKBC header and record parsing/serialization;
- little-endian u32 and binary64 bit-pattern packing/unpacking;
- constant, instruction, prototype, and source-map validation;
- codec error classification and byte offsets;
- module and compiler policy.

The host may provide only:
- storage for arbitrary bytes;
- bounded binary file input/output;
- ordinary OS path/file operations when a later module-loader milestone needs them.

The host must not expose codec operations such as encode/decode/validate SOKBC, compiler-descriptor conversion, or a generic C-call escape hatch.

## Proposed capability A: byte sequence

Introduce a dedicated byte-sequence value, distinct from text strings. Text strings must not be used as arbitrary binary storage: byte sequences can contain NUL and invalid UTF-8 and must preserve every byte exactly.

Required observable semantics:
1. Each element is an unsigned byte in the range 0..255.
2. Length is an exact non-negative integer bounded by the implementation resource limit.
3. Indexed reads are zero-based and fail explicitly when out of range.
4. Append accepts exactly one byte and fails explicitly for values outside 0..255.
5. The sequence preserves embedded zero bytes and arbitrary byte values.
6. Text conversion is explicit; no implicit UTF-8 decoding or normalization.
7. Ownership and mutation/aliasing semantics must be specified before implementation. The preferred initial model is an owned mutable builder with deterministic append behavior, but this remains an owner decision.

No u16/u32/u64, endian, floating-point bit-cast, SOKBC record, or codec operations should be provided by the host. SOK code must implement those algorithms using byte-level operations.

## Proposed capability B: binary file I/O

Minimal initial operations:
- read a file as raw bytes, subject to an explicit maximum byte count;
- write an exact byte sequence to a file, without text encoding, newline conversion, or NUL termination;
- return explicit success/error results that distinguish at least not-found, permission, I/O failure, and resource-limit failure.

The host must not interpret the file as SOKBC. It must not validate, decode, encode, or rewrite the contents.

The first codec milestone can use whole-file bounded reads/writes. Streaming I/O, seek, append mode, directory enumeration, and atomic replacement are not prerequisites for proving the first codec and should be considered separately.

## Resource and failure contract

Before implementation, owner and maintainers must decide:
- maximum byte-buffer size and maximum file read size;
- whether a failed append/write can leave a partially modified buffer/file;
- whether file writes are direct or atomic-replace;
- exact error representation and whether error messages are stable API;
- byte-buffer mutation/aliasing and lifetime rules;
- whether allocation failure is catchable by SOK code or terminates the operation.

Regardless of representation:
- all bounds must be checked before access or allocation;
- no partial decode may be accepted as a valid image;
- malformed input must return a codec-level error from SOK, not a host error;
- host I/O errors must remain distinguishable from malformed-format errors.

## Suggested staged implementation

1. Approve the byte-sequence semantics and bounded binary file contract.
2. Add conformance tests for byte values 0, 1, 127, 128, 254, 255, embedded NUL, out-of-range access, and configured size limits.
3. Implement the smallest byte-sequence storage primitive and binary file adapter in the native trusted substrate. Do not add codec logic there.
4. Implement SOKBC v2 encoder in SOK and compare byte-for-byte with the fixed golden vector and valid fixture corpus.
5. Implement SOKBC v2 decoder in SOK and test all valid and malformed fixtures against the native decoder/validator oracle.
6. Add cross-process tests: native writes/SOK reads and SOK writes/native reads.
7. Only after parity, begin moving CLI/module orchestration and later runtime subsystems.

This sequence does not remove the C runtime. It creates a narrow, testable migration seam.

## Explicit non-goals

- No change to SOKBC v2 wire format.
- No change to stable Python v0.1.0 support guarantees.
- No Gate B1 reset or expansion.
- No claim of a SOK-native codec or self-hosted runtime.
- No broad filesystem API or arbitrary host-function interface.
- No implementation until the owner approves the semantic contract and unresolved decisions above.

## Owner review checklist

- [ ] Approve a dedicated byte-sequence type separate from text.
- [ ] Approve byte range, indexing, append, bounds, and aliasing semantics.
- [ ] Approve bounded whole-file binary read/write as the initial host I/O surface.
- [ ] Set maximum buffer/file sizes.
- [ ] Decide direct versus atomic file writes.
- [ ] Approve error/result representation.
- [ ] Approve implementation to begin only after the above are settled.
