# SOK-Owned VM: Opaque Runtime Values Contract

Status: design proposal; no runtime implementation is included in this change.
Target: SOK-owned VM experimental runtime.
Base: current `main` at the time this branch was created.

## 1. Problem statement

The SOK-owned VM currently represents closures and VM-owned execution metadata with ordinary SOK dictionaries. A reserved dictionary key is not an object boundary: a program can construct the same key/value pair, and ordinary dictionary indexing can expose or mutate fields unless every path is guarded. A numeric ID stored in a normal SOK value is also not an opaque capability if a program can guess, copy, or forge it.

The native C11 value runtime already has distinct object kinds, including dictionary, environment, closure, and binding. That separation is useful evidence, but it does not automatically make SOK-level dictionaries opaque. The SOK-owned VM needs a corresponding language-runtime value contract.

### 1.1 Substrate audit (verified against current main)

The implementation audit found three distinct execution layers. They must not be conflated:

- `runtime/native/include/sok_value.h` defines `SokValueType` and distinct `SokObjectType` values, including `SOK_OBJECT_DICTIONARY`, `SOK_OBJECT_ENVIRONMENT`, `SOK_OBJECT_CLOSURE`, and `SOK_OBJECT_BINDING`. The C API exposes typed closure and environment operations.
- `src/sok/interpreter.py` implements the reference interpreter with host-language values. Its `Function` and `BuiltinFunction` classes are classified as `"fungsi"` by `jinis`; lists and dictionaries are classified as `"list"` and `"kamus"`. The interpreter's `konci` and `nilai` builtins operate on ordinary Python dictionaries.
- `runtime/vm.sok` is itself SOK source executed on a SOK host runtime. Its `scope_anyar()` returns an ordinary dictionary with `values` and `mutable`; closure creation/call logic currently reads and writes dictionary fields. The SOK-owned VM therefore cannot directly use C's `SokObjectType` values unless an explicit host/runtime bridge is added.

This establishes a real integration prerequisite: a C-only opaque closure type would protect native C VM objects but would not make the SOK-source VM's own dictionaries opaque. Likewise, adding a Python class alone would only protect the reference interpreter and would not automatically provide the same value semantics in the native runtime.

The current SOK source/runtime boundary does not yet document a private intrinsic-call mechanism that is callable by `runtime/vm.sok` but inaccessible to arbitrary user SOK programs. Simply adding public builtins such as `opaque_closure_new` and `opaque_closure_get_owner` would not satisfy the private-interface requirement. The implementation design must therefore explicitly solve both the representation and the privilege boundary.

## 2. Normative invariant

A VM-internal value MUST have a runtime type/tag that cannot be constructed, forged, or reinterpreted by ordinary SOK source code.

The following are internal values:
- closure;
- lexical environment and binding cell;
- validated/owned program image or descriptor;
- instruction/prototype metadata where retained at runtime;
- call-frame and iterator-frame records if represented as heap values.

The following are ordinary user values and MUST remain indexable/mutable according to the language specification:
- dictionary values, regardless of their keys or contents;
- lists;
- strings and numbers.

A dictionary key, field name, boolean, numeric ID, marker, or magic string MUST NOT be used as the sole proof that a value is VM-internal.

## 3. Required value model

Add an opaque runtime value category (name is provisional: `OPAQUE`) to the runtime value model. Each opaque value carries:
1. an implementation-owned object reference/handle;
2. a runtime-defined opaque subtype (for example CLOSURE, ENVIRONMENT, PROGRAM, BINDING);
3. lifetime ownership managed by the runtime/GC.

The representation MUST NOT be a SOK dictionary or list. Source code MUST have no constructor, literal syntax, cast, reflection API, or deserializer that can manufacture an opaque value.

Opaque identity MUST be reference identity, not structural equality. Equality of two opaque values is true only when they refer to the same live runtime object. The language MUST NOT expose the raw pointer, object address, allocation slot, or reusable numeric object index.

The runtime MUST validate that an opaque handle belongs to the current runtime/heap before dereferencing it. Stale, foreign-runtime, or wrong-subtype handles fail safely with a structured runtime error.

## 4. Typed internal API

The VM implementation MUST use typed operations rather than dictionary indexing. The minimum conceptual API is:

- `opaque_closure_new(owner_program, prototype_id, environment)`
- `opaque_closure_get_owner(closure)`
- `opaque_closure_get_prototype(closure)`
- `opaque_closure_get_environment(closure)`
- `opaque_environment_new(parent)`
- `opaque_environment_define(environment, name, value, mutable)`
- `opaque_environment_get(environment, name)`
- `opaque_environment_assign(environment, name, value)`
- `opaque_program_snapshot(program)`
- `opaque_program_get_instruction(program, index)`
- `opaque_program_get_prototype(program, index)`

These names describe required semantics, not approved public SOK builtins. They should be private VM/runtime interfaces, unavailable to ordinary source programs.

All accessors MUST validate both the opaque category and expected subtype. A failed accessor MUST return a structured error; it MUST NOT fall back to treating the value as a dictionary.

### 4.1 Privilege boundary requirement

A private VM/runtime interface must not be exposed as an ordinary global builtin that every SOK program can call. Acceptable implementation directions for evaluation include:
- a VM execution context/capability passed by the host when it loads the trusted VM module, with accessors checking that capability without placing it in user-visible values; or
- dedicated VM/runtime opcodes or a host-managed VM object API, where source code cannot synthesize the internal operation or operand.

The chosen design must explain how user code cannot obtain the capability, invoke private accessors, or inspect their backing objects. A module name convention, underscore-prefixed builtin, hidden dictionary key, or random token stored in a normal SOK value is not a sufficient privilege boundary.

Do not choose either direction until the current module loader, interpreter call dispatch, and native VM host boundary have been audited for a minimal, testable integration point.

## 5. Indexing, reflection, and serialization rules

- `GET_INDEX` and `STORE_INDEX` MUST accept only ordinary list/dictionary values (plus other explicitly specified public indexable types).
- Attempting to index or mutate an opaque value MUST fail with a stable error such as `OPAQUE_VALUE_ACCESS`.
- Stringification/debug output MUST not reveal raw addresses, private owner-program tables, captured bindings, or internal IDs. A safe display such as `<closure>` is acceptable.
- User-visible type inspection may identify a broad category (for example `function`) but MUST NOT expose internal fields or subtype handles.
- Opaque runtime values MUST NOT be serializable into SOKBC constants or source literals. Serialization attempts fail with a structured unsupported-value error.
- Dictionary equality and ordinary dictionary semantics MUST not change as a side effect of this feature.

## 6. Garbage collection and lifetime

Opaque objects participate in the runtime's tracing/lifetime model.

- A closure strongly retains its owner program and captured environment.
- An environment strongly retains its parent and binding cells.
- Binding cells strongly retain their values.
- A call frame strongly retains its active program and all live opaque references needed to return safely.
- Runtime roots must include temporary opaque values across any allocation that may trigger collection.
- Releasing a frame must release its roots exactly once; returning a value must root it before frame roots are removed.
- Cycles among closures/environments must be handled by the collector or explicitly rejected by a documented ownership model.
- No raw pointer or slot index may be reused while an extant opaque value can refer to it.

## 7. Compatibility and rollout

This is an experimental runtime capability and MUST NOT change the stable Python reference interpreter compatibility promise, SOK 1.0 matrix, frozen Gate B1 subset, or existing source syntax.

Implementations should proceed in this order:

1. **Runtime contract:** document the opaque value representation, subtype checks, identity, errors, GC, and serialization behavior.
2. **Host privilege-boundary prototype:** identify the smallest host-managed mechanism by which the trusted SOK VM source can use private operations without exposing them as public SOK globals. Prove the mechanism with a minimal test before adding closure functionality.
3. **Reference implementation:** provide an implementation-private opaque object representation in the Python reference runtime, with tests proving source programs cannot construct or inspect its fields. This is a semantic oracle, not a claim that Python is removed from the bootstrap.
4. **Native runtime parity:** map the contract to tagged C11 runtime objects and typed accessors. Existing `SOK_OBJECT_CLOSURE`, `SOK_OBJECT_ENVIRONMENT`, and `SOK_OBJECT_BINDING` are candidate substrate types; audit their ownership and GC semantics before reuse.
5. **SOK-owned VM integration:** replace internal dictionaries in `runtime/vm.sok` with opaque values through the private VM/runtime interface. Do not emulate opacity with marker keys, numeric IDs, hidden dictionary fields, or random tokens stored in user-visible values.
6. **Conformance:** run collision, forged-handle, wrong-subtype, foreign-runtime, stale-handle, indexing, mutation, equality, serialization, GC-root, closure-capture, recursion, and cross-program-owner tests on exact CI heads.

If the current SOK value model cannot carry an opaque runtime value, that is a prerequisite gap. Do not ship a weakened dictionary-based approximation as a security fix.

## 8. Required conformance tests

### User dictionary must remain ordinary
- A dictionary containing `{"__sok_vm_internal_record__": true, "x": 42}` remains indexable at `"x"`.
- The same dictionary remains mutable and serializable wherever ordinary dictionaries are supported.
- Reserved-looking keys have no special meaning.

### Opaque values must remain opaque
- A closure cannot be indexed to read owner program, prototype, or environment.
- A closure cannot be indexed or assigned to mutate those fields.
- A program cannot forge an opaque closure/environment/program by creating a dictionary with matching keys.
- A wrong-subtype accessor fails without memory access or fallback.
- A handle from another runtime and a stale handle fail safely.
- Equality follows opaque reference identity, not structural dictionary/list equality.
- Printing, reflection, and serialization do not reveal or encode private metadata.

### VM semantic regressions
- Same-program closures, captured mutable bindings, nested calls, recursion, and return values remain correct.
- Cross-program closure calls dispatch to the closure's owner program.
- Nested A → B → C calls restore C → B → A execution state.
- Caller iterators and lexical environments remain isolated from callee-local state.
- GC during closure creation/call/return does not collect live owner programs, environments, bindings, arguments, or return values.

## 9. Explicit non-goals

- Implementing module `IMPORT` or filesystem module loading.
- Adding a public FFI or generic native-function registry.
- Replacing the Python reference interpreter or C11 bootstrap substrate.
- Declaring the SOK-owned VM production-ready.
- Claiming full self-hosting or full semantic parity.

## 10. Exit criteria

This design is ready for implementation only when the runtime maintainers agree on:
- the tagged opaque-value representation and subtype model;
- the private constructor/accessor boundary;
- GC ownership and root rules;
- equality, printing, reflection, and serialization behavior;
- exact conformance tests above.

The implementation PR must demonstrate that ordinary user dictionaries remain unaffected and that no SOK source program can forge or inspect VM-internal objects. Exact-head CI must pass before the closure-encapsulation work can be considered complete.


### 4.2 Existing host-capability precedent (verified)

The native bytecode VM already has a narrow capability-injection pattern:

- `SokVMFileCapability` contains host-provided read/write callbacks and a context pointer.
- `sok_vm_execute_in_environment_with_capabilities(..., file_capability)` receives that capability explicitly; a NULL capability disables file I/O builtins.
- Module loading is similarly injected through `SokVMImportFn` and `importer_context`.
- The VM's builtin dispatch remains an explicit internal switch; the callback capability is not serialized into ordinary SOK dictionaries.

This is a useful precedent for host-controlled authority, but it is not yet the needed VM-internal object API. File and import capabilities authorize host services; they do not provide typed opaque closure/environment/program operations to `runtime/vm.sok`.

A plausible next prototype is a separate, narrowly scoped VM-internal capability passed by the trusted host when loading/executing the SOK-owned VM module. It must be bound to that trusted module execution context, not installed in the global environment, not accessible through normal variable lookup, and not copied into user-visible values. The host should expose only the exact typed operations needed by the VM. Tests must prove that a separately executed user program cannot resolve or invoke those operations, while the trusted VM source can.

This is an architectural direction for a prototype, not a claim that the current runtime already supports trusted-module capabilities.

### 4.3 Trusted-module execution boundary audit (verified against current main)

The native execution path was traced from the CLI into module loading:

- `runtime/native/src/sok_main.c::run_file()` creates the root environment and calls `sok_vm_execute_in_environment_with_importer(...)` for the entry program.
- `module_import()` resolves an imported `.sok` or `.sokbc`, creates its environment with `sok_environment_new(runtime, loader->global_environment)`, then executes it through the same importer-enabled VM entry point.
- The module environment therefore inherits the global environment. A private operation installed as a global binding would also be visible to ordinary imported modules; it is not a safe trust boundary.
- `runtime/native/tests/fixtures/sok_owned_vm.sok` imports `vm` and `sokbc_serialize`; `runtime/native/tests/test_sok_owned_vm.sh` copies `runtime/vm.sok` into the fixture's compiler directory and invokes the native CLI. The SOK-owned VM is consequently loaded as a regular SOK module, not through a privileged VM-module loader.
- `sok_vm_execute_in_environment_with_capabilities()` currently accepts only the importer and file capability. The importer callback is host-controlled, but the VM module receives no separate private-intrinsics context. The file capability is consumed by native builtin dispatch and is not a channel for SOK source-level opaque-value operations.
- The Python reference interpreter has the same broad limitation: `Interpreter.import_module()` creates `Environment(self.global_env)` and executes the imported AST with that environment. It has no documented private intrinsic context either.

**Conclusion:** the current architecture has no trusted-module execution boundary for `runtime/vm.sok` in either host. Adding opaque operations to the global builtin set would expose them to imported user modules. Adding them only to the C native VM would also leave the Python reference semantics without a matching private path.

**Smallest viable prototype boundary:** introduce an explicit, host-owned *trusted module execution context* separate from the lexical/global environment. The loader must grant it only when resolving the designated VM implementation module from a trusted, canonical runtime location (not merely because the source says `paké vm` or the module name equals `vm`). The context should be passed out-of-band to the module execution call, and private operations should validate that context on every call. Imported application modules must execute with no such context, even though they inherit the same ordinary global bindings. The Python reference interpreter needs an equivalent implementation-private context so behavior can be tested consistently.

Before implementation, a minimal proof test must demonstrate all three conditions:
1. the trusted VM module can invoke one harmless private probe;
2. a normal project module imported by the same root program cannot resolve or invoke that probe;
3. a user-created module named `vm` or a project-local shadow of the VM module does not receive the privilege.

This is an architectural finding and implementation requirement only. No runtime behavior or public API is changed by this document update.

### 4.4 Prototype design decision: explicit trusted-module registration

The loader audit adds an important constraint: `resolve_module_path()` prefers a project-local module beside the importing source before searching the configured standard-library directory. Therefore, granting privilege by module name (`vm`), import statement, or the fact that a resolved path is inside the project root is unsafe. A project can shadow the name, and the current SOK-owned VM test deliberately copies `runtime/vm.sok` into a temporary compiler directory.

Do not infer trust from a filename or module name. The prototype should use explicit host registration of a canonical trusted module artifact:

1. The host/CLI receives or resolves a trusted VM artifact path from an installation-controlled runtime location. It canonicalizes the path with `realpath()` before starting user code.
2. The module loader compares the resolved module path to that exact registered canonical path. A project-local `vm.sok` or `vm.sokbc` shadow is untrusted and receives no private context.
3. The loader passes an opaque, host-owned execution context out-of-band to the VM execution call only for the exact registered artifact. It must not define a global variable, builtin, dictionary key, or importable capability object.
4. The execution context is valid only for that module execution. Nested imports do not inherit it automatically. The VM's private operations validate the context on every call.
5. The Python reference interpreter must use the same explicit registration rule and module identity semantics. It must not trust a module merely because its stem is `vm`.

Candidate internal C API shape (names illustrative; not public SOK API):

```c
typedef struct SokVMTrustedModuleContext SokVMTrustedModuleContext;

SokVMResult sok_vm_execute_trusted_module(
    SokRuntime *runtime,
    const SokBytecodeProgram *program,
    SokValue environment,
    SokVMOutputFn output,
    void *output_context,
    SokVMImportFn importer,
    void *importer_context,
    const SokVMTrustedModuleContext *trusted_context);
```

The context should be an incomplete/private C type created only by the host loader after exact artifact registration. Do not put a pointer, token, or handle to it in `SokValue`. The private operation dispatch should be a separate internal VM channel, not a public global builtin. If the existing opcode/call model cannot carry that channel without exposing it to user code, stop and design the opcode/runtime boundary first rather than leaking the context through the environment.

**Prototype test matrix (must run on both native and Python reference hosts):**

| Case | Expected privilege |
|---|---|
| Exact registered VM artifact | Private probe succeeds |
| Ordinary imported project module | No private probe binding or dispatch |
| Project-local `vm.sok` shadow | No privilege |
| Project-local `vm.sokbc` shadow | No privilege |
| Same module name from a different canonical path | No privilege |
| Nested module imported by trusted VM | No inherited privilege |
| Repeated import of exact trusted artifact | Same explicit registration; no duplicate or widened privilege |

**Important test-fixture correction:** `runtime/native/tests/test_sok_owned_vm.sh` currently copies `runtime/vm.sok` into a temporary project directory and imports it by name. That fixture cannot prove a trusted-artifact boundary. The implementation PR must register the copied canonical fixture path explicitly through a test-only host configuration, or change the fixture to load the trusted runtime artifact through the same host registration mechanism intended for production. A project-local shadow test must remain in place to prove that ordinary resolution cannot grant privilege.

**Decision:** use explicit host registration + canonical artifact identity as the prototype trust selector. This is a design choice for the prototype, not an implemented or security-reviewed mechanism. A production trust model still needs to define how the host obtains and protects the registered artifact (for example, installation ownership and integrity verification).


### 4.5 Trusted function-frame provenance (required refinement)

The host-context prototype in PR #334 currently proves only that the exact registered VM module can call a harmless private probe while that module's top-level code is executing. That is **not sufficient** for the SOK-owned VM: its exported functions are defined during module initialization but normally execute later, after the import has returned. A context scoped only to module initialization would make private operations unavailable to the VM's own functions.

The implementation must therefore distinguish module initialization from execution of functions whose code originated in the trusted VM artifact:

1. When a function/closure is created while executing the exact registered VM artifact, the host runtime records trusted-code provenance in implementation-private closure metadata. This provenance is not a SOK value, dictionary field, environment binding, source-visible token, or serializable identifier.
2. When that closure is invoked, the VM activates the private intrinsic context for that call frame only. The context is restored on every return and every error/unwind path.
3. A call from trusted VM code into an ordinary user-defined SOK function suspends the private context for the user function's frame. Returning to the trusted VM frame restores it.
4. A nested ordinary module import never inherits provenance merely because it was initiated by a trusted function. A function defined by that nested module remains untrusted.
5. A user may call an exported VM function; that does not grant the caller access to private operations. Only instructions executing as part of the trusted VM function's own frame receive the context.
6. If a private callable alias escapes into an ordinary environment, invoking it outside a trusted frame must fail. It must not carry ambient authority by itself.

The Python reference runtime can store provenance as a private host-only field on its Function object. The native C11 VM needs equivalent non-source-visible provenance on its closure/call-frame representation, tied to the exact registered immutable program image or trusted artifact identity. The SOK-owned VM's own closure dictionaries must not be used to carry this provenance; the host functions that implement the VM module are the initial trusted execution units. The provenance record must remain valid for every live closure that retains it: use a refcounted host context or a runtime-owned trusted-image identity, never a dangling pointer to a loader-owned allocation. At invocation, validate the closure's immutable owner image against the registered trusted identity before activating the frame privilege; a matching filename alone is insufficient.

**Required additional tests (both Python and native):**

- A function defined in the registered VM artifact can invoke a private operation after import has completed.
- A normal user function defined in the entry module cannot invoke that operation.
- A trusted VM function calling an ordinary user callback suspends privilege while the callback executes, then restores it on return.
- A trusted VM function importing an ordinary helper does not make the helper trusted.
- A private probe alias exported or copied into an ordinary binding cannot be called directly outside a trusted frame.
- Exceptions/runtime errors restore the previous frame privilege and do not leak context to later calls.

Until this frame-provenance contract is implemented and tested, PR #334 is only a module-initialization boundary prototype. It must not be treated as the completed private intrinsic channel or used to expose real opaque closure/environment operations.


### 4.6 Prototype implementation mapping (PR #334)

The first implementation prototype follows the frame-provenance rule without placing authority in SOK values:

- **Python reference interpreter:** each host `Function` records its source path and, only when created during execution of the exact registered VM artifact, a private interpreter-owned context token. Calling a function replaces the active source/context with that function's provenance and restores both in `finally`. Ordinary callbacks therefore suspend authority, including on exceptions.
- **Native C11 VM:** the host context retains the exact immutable `SokBytecodeImage` used to execute the registered VM artifact. Ordinary entry execution receives the context without probe injection. The registered artifact is executed through a separate host-only entry point that binds the image and injects the private probe. A probe call is accepted only when the currently active bytecode image pointer equals the retained trusted image. Existing closure objects already retain their originating bytecode image, so CALL image switching provides frame provenance without a SOK-visible marker or a new closure field.
- **Lifetime:** the host context retains the trusted image until loader teardown; closures retain their own image references. The loader destroys the context before destroying the runtime, after execution has stopped.
- **Privilege suspension:** CALL switches `active_image` to the called closure's image; a user callback therefore cannot invoke an escaped probe alias while its own image is active. RETURN restores the caller image from the call frame.
- **Boundary:** canonical path registration still decides which artifact may establish the trusted image. Image identity then governs execution-time privilege. Artifact authenticity/integrity at installation remains unresolved and must be designed before production use.

This is an implementation strategy for the prototype, not evidence that all native regression tests pass. CI results on the exact PR head remain the acceptance evidence.

### 4.7 Concrete migration map from runtime/vm.sok

The current SOK source was re-audited to identify the smallest safe replacement units:

| Current source representation | Required opaque representation | Private operations needed |
| --- | --- | --- |
| Closure dictionary created by MAKE_FUNCTION (prototype, owner_program, environment) | Opaque CLOSURE | create closure; get owner program; get prototype index; get captured environment |
| Scope record from scope_anyar (values, mutable) | Opaque ENVIRONMENT / scope cell | create scope; define binding; test local binding; get binding; assign mutable binding |
| Captured scope-chain list | Opaque ENVIRONMENT_CHAIN or immutable host-managed chain | capture chain; clone/extend call-local chain; inspect scope count / resolve binding |
| VM-owned descriptor snapshot returned by vm_salin_program_descriptor | Opaque PROGRAM | validate/snapshot external descriptor; read constant; read instruction; read prototype; inspect code length |
| Prototype/instruction dictionaries inside the owner descriptor | Private PROGRAM-owned records, never returned as user dictionaries | typed indexed accessors for fields required by verifier and dispatcher |
| Call-frame dictionaries (return_ip, stack_base, caller state) | Remain VM-local only for the first migration slice; they are not stored in exported closures | no public accessor; ensure they never escape into SOK values |
| Iterator dictionaries (iterable, index, scope restoration state) | Remain VM-local only for the first migration slice | no public accessor; ensure they never escape into SOK values |

Implementation order for runtime/vm.sok:

1. **Opaque closure only:** replace MAKE_FUNCTION dictionary construction and CALL's closure marker/field reads. Keep current scope chain and owner descriptor temporarily as payloads retained behind the opaque closure API. This closes direct user indexing/mutation of closure metadata without changing scope semantics.
2. **Opaque program:** wrap the validated immutable descriptor snapshot in a PROGRAM object. Replace direct owner_program/constants/instructions/prototypes indexing with typed accessors. The snapshot must copy instruction/prototype metadata once and preserve identity of runtime constants as the current implementation does.
3. **Opaque environment/scope:** replace scope records and captured scope-chain operations. Binding mutability and shared captured lexical scope semantics must remain unchanged.
4. **Conformance and GC:** test cross-program calls, nested A→B→C returns, captured mutable bindings, recursion, alias attempts, collection during closure creation/call/return, and root-before-release behavior.

Do not convert call-frame or iterator dictionaries merely because they are dictionaries. The security boundary is whether a record can escape into an ordinary SOK value or be reached through a closure/program reference. Keep local-only records as local data until evidence shows they escape.

A temporary opaque closure may privately retain ordinary host-managed payload references during step 1, but no payload reference or metadata dictionary may be returned to SOK source. Steps 2–3 replace those payloads with typed opaque owner-program and environment values. This staging is allowed only as an internal migration sequence; it is not the final opaque-value contract.
