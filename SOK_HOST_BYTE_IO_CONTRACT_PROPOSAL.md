# SOK Byte-Buffer and Binary-I/O Host Contract

Date: 2026-12-24

Status: **approved design baseline; implementation may proceed in staged PRs**.

The repository owner delegated the remaining design choices to the maintainer. This document records the selected defaults. It defines a narrow migration seam for implementing the SOKBC v2 codec in SOK; it does not itself implement a byte-buffer, change the language syntax, change the SOKBC wire format, alter the stable Python v0.1.0 contract, or modify Gate B1.

## Design objective

SOK must own:
- SOKBC header and record parsing/serialization;
- little-endian integer and binary64 bit-pattern packing/unpacking;
- constant, instruction, prototype, and source-map validation;
- codec error classification and byte offsets;
- compiler and module policy.

The native host may provide only:
- storage and primitive access for arbitrary bytes;
- bounded whole-file binary input/output;
- later, narrowly scoped OS path/file operations for the module loader.

The host must not expose SOKBC encode/decode/validate operations, compiler-descriptor conversion, general endian helpers, general typed packing helpers, or a generic C-call escape hatch.

### Narrow language-level binary64 primitive exception (owner-approved 2026-12-24)

The repository owner explicitly approved one narrowly scoped exception: the experimental native SOK VM may expose the language-level primitives `tambah_f64_byte(buffer, number)` and `baca_f64_byte(buffer, offset)` for exact IEEE-754 binary64 bit transfer using the defined little-endian byte order. This is a SOK language/runtime semantic primitive, not an expansion of the byte-buffer host API.

This exception:
- does not add range append or any other byte-buffer host operation; storage still uses append-exactly-one-byte and indexed read;
- does not add u16/u32/u64, general endian, float-formatting, or arbitrary typed-packing APIs;
- does not permit C-side SOKBC tags, headers, records, constants, instructions, prototypes, source maps, validation, codec errors, or offset policy;
- does not change the stable Python v0.1.0 contract; the primitive remains experimental native-VM functionality;
- requires exact bit-preserving tests for negative zero and NaN payloads, plus explicit compile-time enforcement of IEEE-754 binary64 assumptions.

SOK source remains responsible for the SOKBC format and all higher-level codec behavior.

## A. Byte-sequence contract

Introduce a dedicated byte-buffer object, distinct from text strings.

1. Each element is an unsigned byte in the range 0..255.
2. Length is an exact non-negative integer.
3. Indexing is zero-based. An out-of-range read or write returns a bounds error; it must never read or write outside allocated storage.
4. Append accepts exactly one byte. Values outside 0..255 return an invalid-byte error.
5. Embedded NUL and arbitrary byte values, including invalid UTF-8, are preserved exactly.
6. Conversion between bytes and text is explicit. No implicit UTF-8 decoding, normalization, or NUL termination.
7. Buffer objects have owned storage and reference semantics: assigning/passing a buffer refers to the same buffer; mutation is visible through aliases. An explicit clone operation creates independent storage. No borrowed pointer may outlive a host call.
8. A failed append leaves the original buffer and its length unchanged.
9. The hard maximum buffer size is **64 MiB (67,108,864 bytes)**. Attempts to exceed it return a resource-limit error before allocation or mutation.

The first milestone needs only creation, length, indexed read, append, and explicit clone. No host-provided u16/u32/u64, endian, float bit-cast, SOKBC record, or codec operations are allowed. SOK source must implement those algorithms using byte-level operations.

## B. Binary file I/O contract

Initial host surface is limited to whole-file operations:

- Read a file as raw bytes, with a caller-supplied maximum not exceeding 64 MiB.
- Write an exact byte sequence to a path, without text encoding, newline conversion, or NUL termination.
- No streaming, seek, append mode, directory enumeration, or generic file-handle API in the first milestone.

Writes use **atomic replacement**: write a temporary file in the destination directory, flush and close it, then rename it over the destination. If any step before replacement fails, the old destination must remain intact and temporary files must be cleaned up where possible. The implementation must not claim crash-durable persistence unless file and directory synchronization are explicitly implemented and tested. Atomic replacement is defined for the supported Ubuntu POSIX targets; unsupported platforms must report an explicit unsupported-operation error rather than silently falling back to a partial direct write.

Reads and writes are each capped at 64 MiB. A file larger than the configured limit is rejected before its contents are exposed as a successful result.

## C. Errors and allocation behavior

Use structured results with stable machine-readable error codes. Human-readable messages are diagnostic and are not a compatibility guarantee.

Minimum error categories:
- `invalid_argument`
- `invalid_byte`
- `out_of_bounds`
- `resource_limit`
- `allocation_failure`
- `not_found`
- `permission_denied`
- `io_error`
- `unsupported_operation`

Host I/O errors must remain distinguishable from malformed SOKBC errors. Codec errors (invalid format/program, truncation, trailing data, and byte offset) are produced by SOK code, not the host adapter.

Allocation failure for these operations must be returned as `allocation_failure`; it must not leave a partially modified buffer or terminate the process. All size arithmetic and bounds must be checked before allocation/access. A decoder must not expose a partially decoded image as success.

## D. Implementation sequence and gates

1. Add language/runtime design notes and conformance tests for bytes 0, 1, 127, 128, 254, 255, embedded NUL, invalid UTF-8, bounds, aliasing, clone independence, failed append atomicity, and the 64 MiB boundary.
2. Implement only the minimal byte-buffer storage/access primitive in the native trusted substrate. Keep all codec logic out of C.
3. Implement bounded raw file read and atomic write adapters, with failure-injection tests for cleanup and destination preservation.
4. Implement the SOKBC v2 encoder in SOK. Compare byte-for-byte against the independent golden vector and every valid fixture.
5. Implement the SOKBC v2 decoder in SOK. Test every malformed fixture against the native C11 decoder/validator oracle, including exact error classes and offsets where specified.
6. Add cross-process tests: native writes/SOK reads and SOK writes/native reads.
7. Only after encoder/decoder parity, move CLI and module orchestration policy into SOK.
8. Retire each C implementation only after SOK parity is demonstrated by tests. Keep the native runtime as trusted substrate until each individual replacement is proven.

## Non-goals

- No SOKBC v2 wire-format change.
- No change to the stable Python v0.1.0 support guarantee.
- No Gate B1 reset or expansion.
- No claim that the codec, VM, or runtime is already self-hosted.
- No broad filesystem API or arbitrary host-function interface.
- No removal of C11 before a tested SOK replacement exists.

## Approval record

The repository owner delegated these design choices to the maintainer on 2026-12-24. The values above are the approved baseline for implementation. Any change to the 64 MiB limit, aliasing model, atomic-write guarantee, or error-code contract requires a documented rationale and a compatibility review. Implementation must still proceed through small reviewable PRs with tests; this approval is not permission to bypass CI or merge failing changes.
