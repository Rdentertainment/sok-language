# SOK native bytecode binary format

Status: version 1 codec implemented in the native C runtime. The SOK-written compiler still emits an in-memory descriptor; it does not yet write this format.

## Container

All integers are unsigned little-endian. The header is 28 bytes:

| Offset | Width | Meaning |
|---:|---:|---|
| 0 | 8 | Magic bytes: `SOKBC\r\n\x1a` |
| 8 | 4 | Bytecode format version (currently 1) |
| 12 | 4 | Constant count |
| 16 | 4 | Instruction count |
| 20 | 4 | Function prototype count |
| 24 | 4 | Source-map record count |

The current codec requires IEEE-754 binary64 for numeric constants. Counts and string lengths are limited to 32-bit unsigned values. The decoder rejects truncated data, trailing bytes, unsupported versions, invalid tags, malformed booleans, and bytecode rejected by `sok_bytecode_validate`.

## Records

Records are contiguous in this order: constants, instructions, prototypes, source-map entries.

### Constants

Each constant starts with a one-byte tag matching `SokBytecodeConstantType`:

- `0`: null; no payload.
- `1`: boolean; one byte, exactly 0 or 1.
- `2`: number; eight bytes containing the IEEE-754 binary64 bit pattern, little-endian.
- `3`: string; a four-byte byte length followed by exactly that many UTF-8/source bytes. Strings are length-delimited and may contain NUL bytes.

### Instructions

Each instruction is exactly 12 bytes:

- opcode: u32
- operand `a`: u32
- operand `b`: u32

Opcode numbers are the stable numeric values of `SokBytecodeOpcode` in `runtime/native/include/sok_bytecode.h`.

### Function prototypes

Each prototype begins with four u32 fields:

- name constant index
- parameter count
- instruction start offset
- instruction end offset (exclusive)

It is followed by `parameter_count` u32 constant indices.

### Source map

Each source-map entry begins with three u32 fields: line, column, and source-line byte length. A length of `0xffffffff` means the source-line pointer is null; zero means a present but empty source line. Otherwise the indicated number of bytes follows.

## C API and ownership

- `sok_bytecode_encode` validates the program before producing a malloc-owned byte buffer. The caller releases it with `free`.
- `sok_bytecode_decode` consumes one complete image and returns an immutable, deep-copied `SokBytecodeImage`. The caller releases it with `sok_bytecode_image_release`.
- Decode requires a result pointer and rejects trailing bytes; concatenated images are not accepted.
- The codec is a byte-buffer API only. File I/O, CLI loading, and SOK-language serialization are separate integration steps.

## Compatibility policy

The format version is independent from the SOK source-language version. Any incompatible field, tag, opcode numbering, or record-layout change requires a format-version increment and new fixtures. Do not serialize native C structs directly: their padding, alignment, and host endianness are not part of this format.
