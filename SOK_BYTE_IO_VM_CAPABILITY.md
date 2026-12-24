# SOK Byte File-I/O VM Capability

Date: 2026-12-24  
Status: Bridge C implementation contract proposal. This document does not claim that file-I/O builtins are implemented.  
Baseline: `main` after PR #276.

## 1. Goal and non-goals

Expose the approved bounded binary-file adapter to SOK programs so a SOK-written SOKBC v2 codec can persist and reload byte buffers.

The VM must not perform operating-system file operations itself. It receives two narrow host callbacks. The host performs path resolution and raw file I/O; the SOK program owns all SOKBC parsing, encoding, validation, and error-offset logic.

This capability is experimental and native-only. It does not alter the stable Python reference-interpreter contract for v0.1.0, SOKBC v2, or Gate B1.

## 2. Public SOK API

Two builtins are proposed:

| Builtin | Signature | Result |
|---|---|---|
| `baca_file_byte(path)` | one text path | A new byte buffer containing the complete file |
| `tulis_file_byte(path, buffer)` | text path and byte buffer | `kosong` after successful atomic replacement |

The path is relative to an explicitly granted I/O root. It is not relative to the process working directory or the source file's directory.

There is no text decoding, newline conversion, implicit byte/string conversion, append-to-file mode, directory listing, file deletion, or arbitrary file metadata API.

## 3. Capability activation and path policy

File access is disabled unless the embedding host explicitly supplies both callbacks and an I/O root. A VM invocation without this capability returns `SOK_VM_FILE_ACCESS_UNAVAILABLE` for either builtin.

The native CLI must require an explicit `--io-root <directory>` option before granting this capability. The root is canonicalized once at startup and must be an existing directory. No default root is inferred.

SOK paths must satisfy all of the following:

- Non-empty, relative paths only; absolute paths and platform-specific rooted paths are rejected.
- Forward slash is the only path separator in the SOK API.
- Empty components, `.`, and `..` components are rejected.
- Embedded NUL bytes are rejected.
- Path length is bounded to 4096 bytes.
- The target must remain beneath the configured root.
- Symlinks are not followed in any path component. The host must use directory-relative operations with no-follow semantics rather than a vulnerable string-prefix check followed by ordinary `open`.
- Reads accept regular files only.
- Writes replace a regular file or create a new file in an existing directory; they never create directories.
- Temporary write files are created in the target directory and renamed within that directory.

These rules intentionally prevent a SOK program from using the capability to read or overwrite arbitrary host paths. The host is responsible for enforcing them against symlink and path-race attacks, not merely validating the string in the VM.

## 4. Size, byte and atomicity limits

- Each byte buffer remains limited to 64 MiB.
- A read rejects a file larger than 64 MiB before returning any SOK value.
- A file that grows beyond the limit while being read is rejected; no partial buffer is returned.
- A write accepts only a byte-buffer object owned by the active runtime.
- A write stages the exact bytes in a same-directory temporary file and atomically renames it over the destination.
- Any failure before rename leaves an existing destination unchanged and removes the temporary file where possible.
- Atomic rename is not crash-durable persistence; no `fsync` guarantee is claimed.
- The host must not inspect or interpret SOKBC content.

## 5. Host callback boundary

The VM API should accept a small host capability structure with:

- opaque host context;
- read callback: relative path bytes + length → owned native `SokByteBuffer` or structured `SokByteIOCode`;
- write callback: relative path bytes + length + borrowed native byte buffer → structured `SokByteIOCode`.

The VM validates SOK argument types, active-runtime ownership, and path string representation before invoking a callback. The VM wraps a successful read buffer in a GC-owned byte-buffer value and releases the native reference if wrapping fails. A write callback receives a borrowed buffer valid only for the duration of the call; it must not retain the pointer.

Existing VM entry points remain source-compatible wrappers with no file capability. A new explicit entry point accepts the host capability. Importer callbacks and file capability must both remain available when executing imported modules.

The native CLI owns the root-confined callback implementation. The VM and SOKBC codec must not link directly to POSIX file APIs.

## 6. Error contract

Errors must remain distinguishable. The VM result code should map host outcomes as follows:

| Host outcome | VM result |
|---|---|
| invalid path or invalid target type | `SOK_VM_FILE_PATH_ERROR` / `SOK_VM_TYPE_ERROR` |
| missing path component | `SOK_VM_FILE_NOT_FOUND` |
| permission or read-only filesystem | `SOK_VM_FILE_PERMISSION_DENIED` |
| size above 64 MiB | `SOK_VM_FILE_RESOURCE_LIMIT` |
| allocation failure | `SOK_VM_OUT_OF_MEMORY` |
| unsupported host operation | `SOK_VM_FILE_UNSUPPORTED` |
| other I/O failure | `SOK_VM_FILE_IO_ERROR` |
| no callbacks granted | `SOK_VM_FILE_ACCESS_UNAVAILABLE` |

Wrong arity remains `SOK_VM_ARITY_ERROR`. The failing instruction offset remains attached to `SokVMResult`. The CLI must print stable human-readable names for the new result codes.

## 7. Required tests

### VM contract tests

- No capability: both builtins fail with access-unavailable.
- Wrong arity, wrong path type, empty path, absolute path, NUL, `.`, `..`, and oversized path.
- Read success returns exact bytes including NUL and invalid UTF-8.
- Write success returns `kosong`; read-after-write in a separate process returns identical bytes.
- Reject string/list/dictionary values as write buffers.
- Reject a byte buffer owned by a different runtime.
- Verify GC ownership after read success and cleanup after failed wrapping.
- Preserve instruction offset and distinguish all mapped host error codes.

### Host path and filesystem tests

- Relative nested path under root succeeds.
- Absolute path and traversal attempts fail.
- Symlink at final component and symlink in an intermediate directory fail, including links that point outside root.
- Race-resistant path resolution uses directory file descriptors and no-follow semantics.
- Missing file, directory target, permission denial where testable, oversize file, and file growth during read.
- Existing destination is unchanged after every injected pre-rename write failure.
- Successful replacement is atomic and leaves no temporary file.
- Paths containing spaces and valid non-ASCII UTF-8 names work without locale-dependent interpretation.

### Regression and portability

- Strict C11 warnings, full native suite, ASan/UBSan.
- Ubuntu 22.04 and 24.04 native targets.
- Existing 12-job Python/package matrix remains green.
- No changes to v0.1.0 release artifacts or stable compatibility metadata.

## 8. Exit gate

Bridge C is complete only when a SOK program can write a byte buffer and a separate SOK process can read the exact bytes back, while all path, size, error, atomicity, and sanitizer tests pass.

Only then should Codec D begin. Codec D must implement the SOKBC v2 wire format entirely in SOK source and use the shared golden and malformed fixture corpus. The native C codec remains an independent oracle until byte-for-byte and rejection parity are proven.
