# SOKBC v2 Wire Format

Status: documentation of the experimental SOKBC v2 format. The native C11 codec remains the reference encoder/decoder; an experimental SOK-written serializer now emits SOKBC v2 from symbolic compiler IR and is tested for byte parity on shared fixtures. SOK-written decoding and independent validation are not yet implemented. This document does not introduce a new format version or change the v0.1.0 stable Python contract.

Implementation reference:
- `runtime/native/src/sok_bytecode_io.c`
- `runtime/native/src/sok_bytecode.c`
- `runtime/native/include/sok_bytecode.h`
- `runtime/native/tests/test_bytecode.c`
- `runtime/native/tests/test_bytecode_golden.c`
- `compiler/sokbc_serialize.sok`
- `compiler/test_sokbc_serializer_parity.sok`
- `runtime/native/tests/test_sokbc_serializer_parity.c`

## Encoding conventions

- All fixed-width integers are unsigned little-endian.
- The file header is exactly 28 bytes.
- There is no implicit alignment or padding between fields.
- String and source-line payloads are raw byte sequences with explicit lengths. A trailing NUL byte is not serialized.
- Numeric constants store the 64-bit binary representation of a C `double`, followed by a one-byte integer/float-kind flag. The current native implementation is binary64-oriented; it does not provide Python arbitrary-precision integer semantics.
- Counts and string lengths are encoded as unsigned 32-bit values. The encoder rejects values that cannot be represented by the format.

## Header (28 bytes)

| Offset | Width | Field | Meaning |
|---:|---:|---|---|
| 0 | 8 | Magic | Bytes `53 4F 4B 42 43 0D 0A 1A` (`SOKBC\\r\\n\\x1A`) |
| 8 | 4 | Version | Must equal 2 |
| 12 | 4 | Constant count | Number of constant records |
| 16 | 4 | Instruction count | Number of instructions; must be nonzero |
| 20 | 4 | Prototype count | Number of function prototypes |
| 24 | 4 | Source-map count | Must equal instruction count under program validation |

Records follow in this order: constants, instructions, prototypes, source-map entries.

## Constant records

Every constant begins with a one-byte tag:

| Tag | Type | Payload |
|---:|---|---|
| 0 | Null | None |
| 1 | Boolean | One byte: 0=false, 1=true; other values invalid |
| 2 | Number | Eight bytes containing binary64 bits in little-endian order, then one byte `number_is_float` (0 or 1) |
| 3 | String | Four-byte byte length, then exactly that many raw bytes |

The number-kind flag preserves integer-versus-float representation metadata. It does not expand the numeric range beyond the native binary64 representation.

## Instruction records

Each instruction is exactly 12 bytes:

| Width | Field |
|---:|---|
| 4 | Opcode numeric value |
| 4 | Operand `a` |
| 4 | Operand `b` |

Opcode numeric values are the ordinal values of `SokBytecodeOpcode` in `runtime/native/include/sok_bytecode.h`. Version 2 currently defines HALT through IMPORT. The header enum is the authoritative opcode registry; do not renumber existing opcodes within v2.

## Prototype records

Each prototype has a 16-byte fixed header followed by zero or more parameter indices:

| Width | Field |
|---:|---|
| 4 | Name constant index |
| 4 | Parameter count |
| 4 | Start instruction offset |
| 4 | End instruction offset (exclusive) |
| 4 × parameter count | Parameter-name constant indices |

Prototype ranges are half-open: `[start, end)`. The validator requires a string name constant, a non-empty in-range instruction interval, string parameter constants, and no duplicate parameter indices.

## Source-map records

Each source-map entry begins with three 32-bit fields:

| Width | Field |
|---:|---|
| 4 | Source line number |
| 4 | Source column number |
| 4 | Source-line byte length, or `0xFFFFFFFF` for null |

If the length is not `0xFFFFFFFF`, exactly that many raw source-line bytes follow. A zero length represents a present but empty source-line string; it is distinct from null.

There must be one source-map entry per instruction. Program validation applies the additional location invariants in `sok_bytecode.c`.

## Decoder and validator requirements

A conforming v2 decoder must:
- reject a short header, wrong magic, unsupported version, truncated payloads, and trailing bytes;
- reject boolean and number-kind flag bytes other than 0 or 1;
- reject unknown constant tags;
- bounds-check all count-driven allocations and variable-length payloads before reading;
- preserve the exact numeric bit pattern and number-kind flag;
- preserve raw string/source-line bytes and their lengths;
- validate the decoded program before it is accepted as an executable image.

The native decoder reports a `SokBytecodeCodecCode` and byte offset. The structural validator reports a separate `SokBytecodeValidationCode` and instruction offset. A future SOK decoder should preserve this separation between wire-format errors and semantic/structural program errors, even if its public error representation differs.

## Compatibility and migration contract

1. The existing C11 encoder is the initial byte-for-byte oracle for valid v2 programs.
2. The existing C11 decoder and validator are initial rejection-behavior oracles, subject to documented native limitations.
3. The experimental SOK-written serializer in `compiler/sokbc_serialize.sok` matches C output byte-for-byte for the current shared parity fixtures, including all v2 opcode encodings, string-operand interning, constants, prototypes, and source maps. This does not establish parity for every valid program.
4. A SOK-written decoder must round-trip the shared fixtures and reject malformed inputs without out-of-bounds reads or partial acceptance.
5. Cross-process tests must write with one implementation and read with the other; current serializer parity checks do not by themselves establish this interoperability.
6. The C decoder and validator remain trusted until the SOK reader passes the agreed conformance suite. Do not remove the C codec as part of the first SOK codec milestone.

## Known implementation limits / open questions

- Native numbers use binary64; adjacent integers above the exact-integer boundary can collapse. Do not use this experimental native representation for exact financial arithmetic.
- Strings are byte sequences at the codec layer. Unicode validity and normalization are language-level concerns, not implied by this container format.
- The format uses 32-bit counts and lengths; the encoder rejects unrepresentable sizes. Practical memory limits are lower and implementation-dependent.
- The current native codec validates the decoded image after parsing. A future SOK implementation must independently enforce resource limits before allocating large tables.
- Version 2 has no checksum, compression, signature, or forward-compatible extension area. Unknown tags/opcodes are rejected by validation rather than skipped.
- The wire format is documented here from the current implementation and tests. Any discovered discrepancy must be resolved by tests and an explicit versioned change, not by silently changing v2 behavior.

## First shared conformance fixture

PR #263 added `runtime/native/tests/test_bytecode_golden.c`, a fixed 145-byte golden vector for a minimal valid SOKBC v2 program. The test asserts that the C encoder output matches the vector byte-for-byte, independently of the decoder round-trip test.

The golden program contains:
- string constant `name`;
- integer-kind number `42`;
- float-kind number `42.0`;
- three instructions: CONST, PRINT, HALT;
- three source-map entries, including a null source-line entry.

The shared corpus under `fixtures/sokbc-v2/` contains valid and malformed fixtures covering header, tags, flags, operands, prototypes, truncation, and trailing data. The native fixture harness checks these against the C decoder oracle. The SOK-written serializer has separate byte-parity and malformed-symbolic-IR tests; a SOK-written reader and cross-process codec interoperability remain future work.

The native experimental VM exposes GC-owned byte buffers and capability-gated raw binary file I/O (`baca_file_byte`, `tulis_file_byte`, `--io-root`). SOK owns an experimental v2 writer, but decoding, independent validation, and file-level cross-process interoperability remain open. See `SOKBC_CODEC_PREREQUISITES.md` for remaining codec risks.
