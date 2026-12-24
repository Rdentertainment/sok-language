# SOK Byte Buffer VM Bridge Design

Date: 2026-12-24  
Baseline: `main` after PR #279 (merge `7cc41968e73591a2f8196203ea4739fddbf7081a`).

Status: Bridges A, B, and C are implemented in the experimental native C11 VM/CLI. Codec D remains unimplemented. No SOKBC v2 wire-format or stable Python v0.1.0 contract change.

## 1. Current boundary

The native host layer now provides:

- `SokByteBuffer`: an opaque, bounded (64 MiB) byte container with append, indexed read, clone, and reference counting.
- `sok_byte_io_read_file`: bounded whole-file binary read.
- `sok_byte_io_write_file_atomic`: same-directory temporary-file write followed by atomic rename.

The native runtime now represents byte buffers as GC-owned `SokValue` objects; SOK-visible byte builtins and capability-gated file builtins are implemented. The SOK-written compiler still emits a structured descriptor; the C adapter and C codec remain responsible for descriptor conversion and serialization.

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

Implemented experimental SOK-visible byte builtins are `jieun_byte()`, `panjang_byte(buffer)`, `baca_byte(buffer, index)`, `tambah_byte(buffer, byte)`, and `salin_byte(buffer)`. File builtins are `baca_file_byte(path)` and `tulis_file_byte(path, buffer)`. These belong to the native experimental surface, not the stable Python v0.1.0 contract.

## 4. Binary file I/O host boundary

File access is a host capability, not part of the SOKBC codec algorithm.

- The host adapter may read a regular file into a byte buffer, bounded by 64 MiB.
- The host adapter may atomically replace a destination file with the exact contents of a byte buffer.
- The host adapter must return structured, distinguishable errors for invalid arguments, resource limit, allocation failure, missing file, permission denial, generic I/O failure, and unsupported operation.
- A failed read must not return a partial buffer.
- A failed write before replacement must leave the previous destination intact and remove its temporary file where possible.
- Atomic rename is not a claim of crash-durable persistence; no `fsync` durability guarantee is currently made.
- The host layer must not inspect SOKBC magic, version, tags, instructions, prototypes, source maps, or semantic validity.

The current file builtins surface failures as VM execution error codes and instruction offsets; successful reads return a GC-owned byte-buffer value and successful writes return `kosong`. This is an exception-based VM error path, not a result object.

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

### Bridge A — VM-owned byte-buffer object — IMPLEMENTED

- Opaque object kind and GC lifecycle are implemented.
- Internal C value APIs cover create, length, read, append, and clone.
- Native tests cover runtime ownership, alias visibility, clone independence, invalid type, bounds, byte range, GC reclamation, and sanitizer execution.

Evidence: PR #275.

### Bridge B — SOK-visible primitive API — IMPLEMENTED

- Native experimental builtins: `jieun_byte`, `panjang_byte`, `baca_byte`, `tambah_byte`, and `salin_byte`.
- SOK-level/native VM tests cover byte values, invalid ranges, aliases, and independent clones.

Evidence: PR #276.

### Bridge C — bounded file capabilities — IMPLEMENTED, WITH HARDENING GAPS

- `baca_file_byte(path)` and `tulis_file_byte(path, buffer)` call explicit host callbacks.
- The standalone VM enables the callbacks only with `--io-root <directory>`; default execution is disabled.
- Root-confined `openat`/no-follow host APIs enforce path confinement; imported modules inherit the capability.
- Tests cover raw-byte round-trip, capability-disabled behavior, and traversal rejection.

Evidence: PRs #277–#279. The broader proposed matrix still includes additional permission, injected-failure, and symlink-race tests.

### Codec D — SOKBC v2 encoder/decoder — NEXT, NOT IMPLEMENTED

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
