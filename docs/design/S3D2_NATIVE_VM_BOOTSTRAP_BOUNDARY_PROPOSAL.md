# Proposed Native C11 SOK-VM Host Bootstrap Boundary

Status: design proposal for review; no runtime implementation and no dependency decision approved.

## Purpose

Turn the source audit into a concrete, testable host boundary for executing the SOK-written symbolic VM in the native C11 runtime. This proposal is limited to bootstrap and invocation. It does not implement opaque symbolic-VM closures, module imports, or S3D2A.

## Source-backed constraints

1. `sok_vm_execute_in_environment_with_capabilities(...)` executes a validated native `SokBytecodeProgram` in a supplied native lexical environment. It does not evaluate SOK source itself.
2. `sok_main.c` already has a source compilation path: read source, lex, parse, call `sok_compile_native`, then execute the resulting bytecode.
3. Every VM execution creates an immutable `SokBytecodeImage`. Native `MAKE_FUNCTION` creates an image-backed native closure retaining that image and the lexical environment. This is the correct existing mechanism for retaining the compiled trusted VM entry point; it is not the future opaque closure representation for SOK-owned symbolic functions.
4. The public value API can create/root lexical environments, define bindings, read bindings, and execute bytecode in a supplied environment.
5. The native VM's file/import callbacks are capabilities of the native bytecode VM. They must not be implicitly passed to the SOK-written symbolic VM.
6. The Makefile currently links `-lm` only. Adding `libcrypto` globally would alter every native target's build dependency.

## Proposed boundary

Keep the first adapter private to the native host/CLI implementation. Do not add bootstrap, trust, or invocation functions to the public `runtime/native/include` ABI.

Conceptual private host object:

```c
typedef struct SokTrustedSOKVM SokTrustedSOKVM;

typedef bool (*SokTrustedArtifactVerifyFn)(
    void *context,
    const uint8_t *artifact, size_t artifact_length,
    const uint8_t expected_sha256[32]);

typedef struct {
    const uint8_t *expected_sha256; /* exactly 32 bytes, host/package-owned */
    SokTrustedArtifactVerifyFn verify;
    void *verify_context;
} SokTrustedArtifactTrust;
```

Conceptual private operations:

```c
SokVMHostCode sok_trusted_sok_vm_bootstrap(
    SokRuntime *runtime,
    const uint8_t *artifact, size_t artifact_length,
    const SokTrustedArtifactTrust *trust,
    SokValue private_root_environment,
    SokTrustedSOKVM **out_vm);

SokVMHostCode sok_trusted_sok_vm_invoke(
    SokTrustedSOKVM *vm,
    SokValue guest_program_descriptor,
    SokValue *out_result);

void sok_trusted_sok_vm_release(SokTrustedSOKVM *vm);
```

Names and signatures are illustrative, not a committed ABI. The implementation may keep these operations static inside a dedicated host source file if no reusable embedding consumer exists.

### Trust verification

- The expected digest is supplied by reviewed host/package metadata, independently of the artifact bytes.
- The verifier callback is supplied by the trusted host. It must verify SHA-256 over the exact byte sequence and compare against the 32-byte pin; it must not accept a digest computed from the artifact at runtime as the expected value.
- A missing pin, missing verifier, malformed input, or mismatch fails closed before lexing/parsing.
- Do not shell out to `sha256sum`. Do not silently add OpenSSL to every native target. Do not add an unreviewed in-tree SHA-256 implementation.
- The callback keeps the runtime core portable across Ubuntu and Termux/Android, but moves cryptographic-provider responsibility to the embedding host. A production CLI must not enable this path until its provider and independent pin source are selected and tested.
- The test suite should use a real verifier implementation with published SHA-256 test vectors. A permissive mock callback may be used only for lifecycle/failure-injection tests, never as evidence of artifact integrity.

## Bootstrap and invocation lifecycle

1. Host reads the packaged `runtime/vm.sok` bytes with an explicit maximum size. The size limit is checked before allocation and before verification.
2. Host verifies the exact bytes using the independent package pin and trusted verifier.
3. Host lexes/parses/compiles the verified source using the existing C11 compiler path. Any diagnostic or allocation failure aborts bootstrap.
4. Host creates a private implementation environment rooted in a host-owned runtime environment. The trusted VM bytecode is executed in that environment with the normal minimal builtins it requires. No project importer or file capability is installed.
5. Host retains the `run(program)` binding as a native image-backed closure and keeps its private environment and runtime roots alive.
6. Host invokes that closure through a small host-generated native bytecode wrapper in a separate child invocation environment. The wrapper loads only the retained `run` binding and a host-supplied guest descriptor, calls it, and stores the returned result. This avoids adding a public SOK builtin or exposing the private environment as guest state.
7. The SOK-written VM's own symbolic `LOAD` resolves only against its own guest scope data structures. It does not resolve guest names against the native host environment. The host must preserve this separation in tests.
8. Release drops the retained closure/environment roots and private handle. The underlying runtime must outlive the handle; the handle must not outlive the runtime. No asynchronous invocation or cross-thread use is supported in this first design.

The wrapper technique is a design candidate to validate in a minimal native harness before treating it as accepted. If it cannot preserve the expected closure image, environment roots, or return value, add a private C invocation primitive in the native implementation; do not expose it as a SOK builtin.

## Environment and capability rules

- The trusted VM implementation environment is host-owned and not inserted into the project/global guest environment.
- The guest descriptor is passed as one value to `run(program)`; it is not parented to the trusted implementation environment.
- No importer callback, filesystem capability, network capability, process API, or arbitrary FFI is supplied to the symbolic VM.
- The only host authority used in this stage is artifact verification, compilation of the pinned VM source, and invocation of the trusted entry point.
- The host must not return the trusted closure, trusted environment, verifier context, or private handle as a SOK-visible value.
- This is a capability boundary inside the native runtime, not an OS sandbox for arbitrary native extensions or memory-corrupting code.

## Error categories

The private adapter should report stable internal categories equivalent to:

- `TRUSTED_VM_ARTIFACT_INVALID`
- `TRUSTED_VM_BOOTSTRAP_UNAVAILABLE`
- `VM_PRIVATE_CAPABILITY_DENIED`
- `VM_PRIVATE_HANDLE_EXPIRED`
- `VM_PRIVATE_RUNTIME_MISMATCH`
- `VM_PRIVATE_OUT_OF_MEMORY`
- `VM_PRIVATE_EXECUTION_FAILED`

Do not overload ordinary guest `NAME_ERROR` or native bytecode `IMPORT_ERROR` for host trust failures.

## Required tests before accepting the boundary

### Trust and artifact integrity
- Valid artifact + independently pinned digest + real verifier succeeds.
- One-byte artifact mutation fails before lex/parse/execute.
- Missing verifier, missing pin, malformed pin, and wrong digest fail closed.
- Empty artifact, oversized artifact, invalid UTF-8/source, parse failure, and compile failure release all temporary resources.
- SHA-256 provider passes standard known-answer test vectors.

### Isolation and authority
- Ordinary `sok run` guest source cannot load or call the trusted entry point by name.
- Guest descriptor cannot inspect or mutate the native trusted closure or its lexical environment.
- A same-named guest binding/module cannot impersonate the trusted VM handle.
- Guest symbolic `LOAD` cannot resolve native private environment names.
- The trusted VM receives no project importer or file capability.
- The invocation wrapper cannot be supplied or modified by guest source.

### Lifecycle and GC
- Force GC between bootstrap and invoke; retained entry point and environment remain valid.
- Force GC during invocation at supported allocation points.
- Release invalidates the handle and drops roots exactly once.
- Runtime destruction before handle release is rejected or prevented by ownership design.
- Invocation with a handle from another runtime fails with `VM_PRIVATE_RUNTIME_MISMATCH`.
- Repeated bootstrap/release cycles do not leak runtime objects or native allocations.
- Allocation-failure injection at every bootstrap/invoke allocation site leaves no stale roots.

### Execution and parity
- The C11 adapter invokes the same fixture set and checks the same semantic outcomes as the Python adapter.
- Include success, invalid guest descriptor, VM validation error, runtime error, and result retrieval.
- Run strict C11, differential tests, ASan, and UBSan on Ubuntu 22.04/24.04.
- Add an Android/Termux build check before claiming the chosen verifier provider works there.

## Dependency strategy assessment

| Strategy | Portability | Security/maintenance | Current assessment |
|---|---|---|---|
| Link OpenSSL/libcrypto | Good where development package exists; adds a package/build dependency, including for Termux | Mature provider, but requires version policy, CI coverage, and explicit linking | Viable only if the project accepts the dependency explicitly |
| Vendor a small SHA-256 implementation | Broad compile portability | SOK maintainers own crypto review, vectors, constant-time comparison concerns, and ongoing maintenance | Not recommended without independent review |
| Host-supplied verifier callback | Core remains dependency-free; each embedding host supplies a provider | Clear separation, but every production host must supply a trustworthy verifier and independent pin | Recommended boundary for the runtime core |

### Recommendation

Adopt the host-supplied verifier callback as the private runtime-core interface, not as a claim that verification is already implemented. Keep production bootstrap disabled until the CLI/package host selects a real provider and independently managed pin source. This avoids silently imposing OpenSSL on all native targets and avoids maintaining cryptographic code inside SOK.

The callback itself is part of the trust root: only trusted host code may construct the trust descriptor. It must never be reachable from SOK guest code.

## Explicit non-goals

This proposal does not implement:
- a SHA-256 provider or production package pin;
- a native SOK-written VM bootstrap adapter;
- opaque SOK-owned symbolic-VM closures;
- module resolver or `IMPORT` execution;
- S3D2A/S3D2B pipeline admission;
- SOKBC v2 changes;
- changes to stable Python, Gate B1, or v0.1.0 compatibility.

## Acceptance gate

Do not start opaque symbolic-VM closure work or `IMPORT` implementation until:
1. this host-boundary design is reviewed;
2. the wrapper invocation technique is proven in a small native harness;
3. the real verifier and independent pin source are selected for each production host;
4. paired Python/C11 boundary tests pass;
5. strict C11, differential, ASan, and UBSan CI pass.
