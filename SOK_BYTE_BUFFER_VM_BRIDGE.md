# SOK Byte Buffer VM Bridge Design

Date: 2026-12-24  
Baseline: `main` after PR #273 (bounded atomic binary file I/O host adapter).

Status: implementation design for the next migration step. This document does not claim that byte buffers are currently visible to SOK programs, and it does not change the SOKBC v2 wire format or the stable v0.1.0 contract.

## 1. Current boundary

The native host layer now provides:

- `SokByteBuffer`: an opaque, bounded (64 MiB) byte container with append, indexed read, clone, and reference counting.
- `sok_byte_io_read_file`: bounded whole-file binary read.
- `sok_byte_io_write_file_atomic`: same-directory temporary-file write followed by atomic rename.

These APIs are not yet represented by `SokValue`, traced by the VM garbage collector, or callable from SOK code. The SOK-written compiler still emits a structured descriptor; the C adapter and C codec remain responsible for conversion and serialization.

## 2. Ownership and lifetime decision

The VM integration must use a dedicated opaque SOK object type, not a text string, list, or dictionary.

- Add a byte-buffer object kind to the native runtime object model.
- A byte-buffer SOK object owns exactly one native `SokByteBuffer` reference.
- The garbage collector releases that reference when reclaiming the SOK object.
- Assigning or passing the SOK object copies its `SokValue` reference; aliases therefore observe the same mutable buffer.
- An explicit clone operation creates a new SOK object wrapping an independent native buffer copy.
- A SOK byte-buffer object must never expose its native pointer or backing allocation to SOK code.
- All access must validate that the object belongs to the active runtime and has the byte-buffer object kind.
- The 64 MiB limit applies to each underlying buffer. Allocation failure and resource-limit failure must not partially mutate a buffer.

This gives the language the approved shared-reference semantics without requiring SOK code to manually retain or release native references. Reference counting remains an implementation detail of the native buffer allocation; the VM object is the GC-owned handle.

## 3. Minimal VM value operations

The first integration milestone should expose only the operations needed to implement a codec in SOK:

| Operation | Required behavior |
|---|---|
| Create | Return a new empty byte-buffer object |
| Length | Return exact byte count |
| Read byte | Zero-based index; return integer 0..255; out-of-range is a deterministic error |
| Append byte | Accept only integer values 0..255; failure leaves the buffer unchanged |
| Clone | Return an independent copy |
| Type inspection | Distinguish byte buffers from strings and collections |

No implicit conversion between text and byte buffers is permitted. No indexing syntax or overloaded string behavior is added in this milestone unless separately specified and tested.

The exact public Sundanese builtin spellings and error-result shape must be documented alongside their implementation before they are treated as stable language API. Internal C helper names are not themselves public SOK syntax.

## 4. Binary file I/O host boundary

File access is a host capability, not part of the SOKBC codec algorithm.

- The host adapter may read a regular file into a byte buffer, bounded by 64 MiB.
- The host adapter may atomically replace a destination file with the exact contents of a byte buffer.
- The host adapter must return structured, distinguishable errors for invalid arguments, resource limit, allocation failure, missing file, permission denial, generic I/O failure, and unsupported operation.
- A failed read must not return a partial buffer.
- A failed write before replacement must leave the previous destination intact and remove its temporary file where possible.
- Atomic rename is not a claim of crash-durable persistence; no `fsync` durability guarantee is currently made.
- The host layer must not inspect SOKBC magic, version, tags, instructions, prototypes, source maps, or semantic validity.

The SOK-facing file API should surface host errors without collapsing all failures into a success-shaped empty buffer. Its exact public result representation must be specified before implementation.

## 5. Codec responsibilities that remain in SOK

The SOK implementation must own all format logic:

1. Emit and parse the 28-byte header.
2. Encode/decode fixed-width unsigned little-endian integers.
3. Encode/decode constants, preserving raw string bytes and number-kind metadata.
4. Encode/decode 12-byte instructions.
5. Encode/decode function prototypes and parameter indexes.
6. Encode/decode source-map entries, including the null-length sentinel.
7. Check count/length arithmetic and enforce resource limits before allocation or loops.
8. Reject malformed tags, flags, opcodes, indexes, truncated records, invalid prototypes, invalid programs, and trailing bytes.
9. Produce deterministic codec-level error categories and byte offsets.
10. Match the C oracle byte-for-byte for valid fixtures and match its documented rejection behavior for malformed fixtures.

C may continue to provide raw memory storage and OS file operations. It must not become the hidden implementation of any of the above format responsibilities.

## 6. Staged implementation and gates

### Bridge A — VM-owned byte-buffer object

- Add the opaque object kind and GC lifecycle.
- Add internal C value APIs for create, length, read, append, and clone.
- Add unit tests for runtime ownership, alias visibility, clone independence, invalid type, bounds, byte range, GC reclamation, and allocation/resource failures where deterministic injection is available.
- Do not add file I/O builtins or codec logic in this stage.

Exit condition: native VM tests prove correct ownership and byte semantics under GC and sanitizers.

### Bridge B — SOK-visible primitive API

- Select and document public Sundanese builtin names and error semantics.
- Add builtins for create, length, read, append, and clone.
- Add SOK-level tests proving bytes 0, 1, 127, 128, 254, and 255 round-trip exactly, and 256 / negative / fractional values are rejected.
- Verify aliases share mutations and clones do not.

Exit condition: a SOK program can construct and inspect arbitrary byte sequences without treating them as text.

### Bridge C — bounded file capabilities

- Expose bounded binary read and atomic write through a narrow host-facing VM capability.
- Keep OS paths and syscalls in the host adapter.
- Test cross-process write/read, missing files, oversize files, invalid paths, permission errors where testable, and preservation of existing destinations on failed replacement.
- Keep codec parsing entirely in SOK.

Exit condition: SOK programs can persist and reload raw byte buffers, with structured host errors.

### Codec D — SOKBC v2 encoder/decoder

- Implement SOKBC v2 serialization and parsing in SOK source modules.
- Use the existing 145-byte golden vector and shared valid/malformed fixture corpus.
- Add independent byte-for-byte encoder checks, decoder fixture checks, and cross-process interoperability tests.
- Keep the C codec as oracle until all gates pass.

Exit condition: SOK encoder output matches the C oracle byte-for-byte; SOK decoder accepts valid fixtures and rejects malformed fixtures according to the conformance contract.

## 7. Non-goals and compatibility

- No change to the SOKBC v2 format.
- No removal of the C codec, descriptor adapter, or trusted native substrate in these bridge stages.
- No change to Gate B1 evidence or status.
- No change to the stable Python reference-interpreter contract for v0.1.0.
- No claim of full self-hosting, native runtime independence, or clean-room bootstrap.
- No promise of arbitrary-precision native numeric semantics; the native runtime remains binary64-oriented.

## 8. Evidence references

- `SOK_HOST_BYTE_IO_CONTRACT_PROPOSAL.md` — approved byte-buffer and binary-I/O contract.
- `SOKBC_V2_FORMAT.md` — existing SOKBC v2 wire format and conformance requirements.
- `SOKBC_CODEC_PREREQUISITES.md` — prerequisite audit.
- `NATIVE_API_HOST_BOUNDARY_AUDIT.md` — native implementation and host boundary inventory.
- `runtime/native/include/sok_byte_buffer.h` and `runtime/native/include/sok_byte_io.h` — host APIs.
