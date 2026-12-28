# SOK-Owned VM-S3D1: Program-Bound Closures Contract

Status: implementation and exact-head CI complete on branch `feat/vm-s3d1-program-bound-closures`; PR #317 remains Draft and unmerged. No `IMPORT` admission or module-loader changes are included.

Base: `main` after VM-S3C merge `ff53793505b93bb9af5e0b7e7511e559ad569056`.

## Why this stage exists

The SOK-owned VM currently stores a closure as a prototype index plus a captured lexical scope chain. `CALL` resolves that prototype index against the single `prototypes` table belonging to the currently executing program.

That is sufficient for functions defined and called inside one symbolic program. It is not sufficient for functions exported by separately compiled modules: the same prototype index can refer to a different function in the caller's program.

The native VM already addresses this with immutable, reference-counted bytecode images. A native closure retains the image that owns its function prototype, and a call switches to that image before dispatch.

The native `IMPORT` opcode is serviced by a source-aware host importer. The native module loader compiles modules as separate programs and exported functions remain callable after module execution. The SOK-owned VM must establish equivalent program ownership before it can safely implement cross-module calls.

## Goal

Make every SOK-owned VM function closure unambiguously bound to the program/prototype table that created it, and make call frames preserve and restore the complete caller execution context.

This is a prerequisite for SOK-owned module imports. It does not implement `IMPORT`, filesystem resolution, module caching, or a package manager.

## Required behavior

1. A closure created by `MAKE_FUNCTION` retains an unambiguous owner-program reference, not only a numeric prototype index.
2. `CALL` resolves the function prototype against the closure's owner program, never against the caller's current prototype table.
3. The call frame records the caller's program descriptor, instruction table, constants, prototype table, instruction pointer/return location, active prototype/region, operand-stack base, lexical scopes, and iterator depth.
4. Entering a cross-program call switches execution to the callee's owner program and its prototype region.
5. `RETURN` restores the exact caller execution context and pushes exactly one return value.
6. Nested cross-program calls and recursion preserve the correct owner program at every frame.
7. A caller's active iterators remain isolated from callee-local iterators; callee return removes only iterators created in that frame.
8. A malformed closure with a missing, invalid, or inconsistent owner program fails with a structured VM error. It must not fall back to the caller's program.
9. Existing same-program closures, recursion, captured mutable bindings, and S3C iteration remain behaviorally unchanged.

## Program lifetime and immutability

The implementation must define how a closure's owner program remains valid for the closure's lifetime.

- A validated program must not silently change underneath an existing closure.
- If the VM retains a descriptor by reference, the contract must prove that the descriptor and all referenced tables remain immutable and alive until no closure or frame can use them.
- If that guarantee cannot be made by the current SOK runtime, the VM must create an owned snapshot of the descriptor and its instruction/constant/prototype metadata.
- Do not shallow-copy only the prototype index or instruction list and claim ownership safety.
- Avoid copying arbitrary runtime object graphs in constants unless the bytecode contract explicitly requires it; preserve constant value semantics and references.

### Selected implementation strategy

- Each `run(program)` invocation validates the supplied descriptor, then creates an owned descriptor snapshot for the VM execution.
- The snapshot copies the constants table container while retaining runtime constant values by reference, preserving list/dictionary/function identity semantics.
- The snapshot copies every instruction record and prototype record, including a fresh parameter-name list. This prevents external mutation of instruction operands or prototype ranges from redirecting an existing closure.
- Each `run` invocation creates a fresh opaque list-identity token. VM-owned snapshots carry that token; the marker is not a forgeable boolean or public constant.
- `MAKE_FUNCTION` stores this snapshot as `owner_program` on the closure.
- `CALL` validates and snapshots an externally supplied owner descriptor on first use. The resulting VM-owned snapshot carries the invocation token and is reused by subsequent calls, including recursion; a caller-supplied marker cannot impersonate it.
- This reuse is required to keep recursive call-depth checks bounded: revalidating and copying the whole program on each recursive `CALL` makes the path quadratic in call depth.
- The call frame retains the caller's descriptor/tables and restores them on `RETURN`.
- Runtime constant objects are deliberately not deep-copied; their identity and mutability remain language values, not executable metadata.

This is a structural metadata snapshot, not a deep clone of arbitrary runtime object graphs.

## Required tests

### Positive
- Existing same-program function, closure, recursion, and captured-mutation fixtures.
- Program A creates a closure; Program B calls it; the result comes from Program A's prototype, not Program B's same-numbered prototype.
- A cross-program closure calls another function owned by Program A.
- Nested calls A → B → C restore C → B → A correctly.
- Recursive calls within a foreign owner program.
- A function call inside an active S3C list/string iteration preserves the caller iterator.
- A function-owned iterator is cleaned up on return without consuming the caller iterator.

### Negative
- Missing owner-program metadata.
- Invalid owner-program descriptor or prototype index.
- Forged ownership marker on a caller-supplied descriptor is rejected.
- Owner-program prototype range outside its instruction table.
- Call frames are VM-private records with no supported external mutation surface. Direct corruption injection is therefore not exposed as a public fixture; runtime validates return-frame stack bounds and restores the saved owner/tables as one internal frame operation. This is a documented testability limitation, not a claim that arbitrary memory corruption is recoverable.
- No execution may continue in the caller's instruction table after switching to a foreign closure.
- No native dispatch fallback.

### Regression and differential
- Preserve S3A/S3B1/S3B2/S3C fixtures.
- Compare the SOK-owned cross-program closure result against a native VM module-loader fixture that imports a separate module and calls its exported function repeatedly.
- Compare output and stable error categories; do not compare raw symbolic instruction indices with native byte offsets.
- The native module-loader fixture is a behavioral oracle only; SOK-owned `IMPORT` remains explicitly unsupported in this stage.

## Explicit exclusions

- `IMPORT` execution and module export merging.
- Filesystem access, canonical path checks, symlink policy, project-root confinement, module cache, cycle detection, and standard-library search paths.
- Package manifests, registries, version resolution, namespace/multi-component module paths.
- SOKBC v2 serialization or opcode numbering changes.
- Changes to the stable Python reference interpreter, v0.1.0 compatibility matrix, frozen Gate B1, or self-hosting acceptance criteria.
- Claims of full self-hosting or full Python/native semantic parity.

## Exit criteria

- The ownership model is explicit and cannot leave dangling or mutable program references.
- Cross-program closures dispatch against their own program.
- Call frames restore all caller execution state, including iterator depth.
- Positive, negative, and regression fixtures pass on the exact PR head, including foreign prototype collision, owner snapshot mutation, nested A→B→C calls, foreign-owner recursion, iterator isolation, missing owner, invalid owner marker, invalid prototype index, and out-of-range owner prototype metadata.
- Native differential fixtures establish parity for the overlapping cross-program closure behavior; a native module-loader fixture imports a separate module and calls its export repeatedly as the behavioral oracle.
- Exact-head SOK Tests and Native Runtime CI pass at head `92b65563282963eb4aa7d0ee5029bb89594f321f`; Native Runtime includes strict C11, parser/statement/compiler differential tests, staged installation/CLI/uninstall, and ASan+UBSan.
- Documentation states that this is a prerequisite for imports, not module import support itself.

## Compatibility boundary

VM-S3D1 remains experimental. It does not change v0.1.0 stability, SOK 1.0 compatibility, frozen Gate B1, or the existing bounded compiler self-hosting claim.
