# Native C11 Host-Bootstrap API Audit for SOK-Owned VM

Status: investigation record; no implementation decision approved.

## Purpose

Record the current C11 host/runtime boundary relevant to the S3D2 private bootstrap gate. This document is deliberately narrower than the S3D2 import contract. It does not authorize closure changes, import dispatch, or changes to the stable Python interpreter.

## Source-backed findings

### 1. Native value model

The public native value model currently declares these object kinds:

- string
- list
- dictionary
- environment
- closure
- binding
- byte buffer

The existing `SOK_OBJECT_CLOSURE` stores a native bytecode function ID, lexical environment, and optional retained `SokBytecodeImage`. Its API is explicitly bytecode-image oriented:

- `sok_closure_new`
- `sok_closure_new_with_image`
- `sok_closure_image`
- `sok_closure_function_id`
- `sok_closure_environment`

This is not yet an opaque closure representation for the SOK-written symbolic VM. Reusing it as-is would conflate two execution models and is not approved.

### 2. Existing native VM embedding surface

`runtime/native/include/sok_vm.h` exposes:

- `sok_vm_execute_in_environment_with_importer(...)`
- `sok_vm_execute_in_environment_with_capabilities(...)`
- `sok_vm_execute_in_environment(...)`
- `sok_vm_execute(...)`

These execute a `SokBytecodeProgram` in an existing lexical environment. The caller retains and roots that environment for the duration of execution.

The importer callback and `SokVMFileCapability` are capabilities of the native bytecode VM. They do not, by themselves, create a private host invocation boundary for the SOK-written symbolic VM. A separate, reviewed adapter would still need to compile/load the trusted `runtime/vm.sok` artifact, retain its trusted entry point, and invoke it without publishing private host handles into guest bindings.

### 3. Native CLI execution model

The current native CLI compiles SOK source into native bytecode and executes that bytecode using the native VM. The SOK-written `runtime/vm.sok` is exercised as an ordinary SOK program by the native test harness. There is no existing dedicated host-only API that authenticates the VM artifact and privately retains/invokes its `run(program)` function.

### 4. SHA-256 provider decision remains open

The native Makefile currently links `-lm`; it does not declare a cryptographic library dependency.

Do not:
- invoke an external `sha256sum` process as a trust boundary;
- silently add OpenSSL/libcrypto as a required dependency;
- introduce a newly written SHA-256 implementation without independent review, published test vectors, and sanitizer coverage;
- derive the expected digest from the same mutable artifact being verified.

The provider decision must explicitly account for supported build environments and CI. Candidate approaches require a separate comparison:
1. an explicitly declared system crypto dependency with documented minimum versions and CI installation;
2. a small, independently reviewed vendored SHA-256 implementation with attribution, test vectors, and maintenance ownership;
3. a host-supplied digest-verification interface, provided the trust root and CLI behavior are clearly specified and cannot silently bypass verification.

No option is selected by this audit.

## Required design before native implementation

1. Define the independent source of the pinned digest (reviewed build/package metadata, not the artifact itself).
2. Define fail-closed behavior for missing, malformed, or mismatched digest.
3. Define a host-only private bootstrap entry point for the SOK-written VM, separate from ordinary guest imports and public builtins.
4. Define how the host retains and invokes the trusted `run(program)` entry point while keeping the guest program environment separate.
5. Define root/GC lifetime for the private environment, entry point, guest descriptor, and any future opaque VM closure.
6. Define revocation and teardown semantics, including invocation failure and allocation failure.
7. Add paired positive/negative boundary tests that prove ordinary guest source cannot access private host capabilities or impersonate the trusted VM.
8. Run strict C11, differential, ASan, and UBSan CI.

## Explicit non-goals

This audit does not implement:
- SHA-256;
- a native SOK-written VM bootstrap adapter;
- opaque symbolic-VM closures;
- module resolver or `IMPORT` execution;
- S3D2A or S3D2B pipeline admission;
- SOKBC v2 changes;
- changes to the stable Python reference interpreter, Gate B1, or v0.1.0 compatibility contract.

## Current sequencing gate

The Python experimental adapter in PR #322 is an initial prototype only. Its green CI proves the current tests pass; it does not prove Python/C11 parity or complete S3D2 host-boundary acceptance.

Do not begin opaque symbolic-VM closure implementation or S3D2 import execution until:
- the Python adapter's security boundary and digest pin source are reviewed;
- the native SHA-256 and private invocation design are decided;
- both adapters pass paired boundary tests.

