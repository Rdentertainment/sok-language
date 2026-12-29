# SOK-Owned VM-S3D2: Host-Capability Module Import Contract

Status: design proposal only. No implementation, opcode admission, native loader changes, or compatibility claim is included.

Base: `main` at `a20d882312bf6fee815731c1b4f114bde5927885`, after VM-S3D1 merge.

## 1. Why S3D2 follows S3D1

VM-S3D1 binds every closure to its owning program descriptor. This is a prerequisite for importing separately compiled source modules: a function exported by a module must continue dispatching against that module's prototype table after the importing program resumes.

The native implementation already separates VM semantics from operating-system access. `runtime/native/src/sok_vm.c` handles `SOK_BC_IMPORT` by invoking a caller-supplied `SokVMImportFn`; the VM itself does not resolve paths or read files. The CLI-side host in `runtime/native/src/sok_main.c` implements resolution, project-root confinement, cache, cycle detection, module environments, compilation/loading, and export merging.

S3D2 should preserve this capability boundary rather than copy filesystem code into the SOK-written VM.

## 2. Goal

Add SOK-owned `IMPORT` execution semantics while keeping filesystem access behind an explicit, least-privilege host module capability.

The SOK-written VM and SOK compiler pipeline own:
- validating and dispatching the symbolic `IMPORT` instruction;
- asking the supplied host capability to resolve/read a module;
- compiling supported source modules through the SOK source-to-symbolic-VM pipeline;
- tracking active imports and successful module cache entries;
- creating module lexical environments parented by the shared global environment;
- merging module-local exported bindings into the importing environment;
- preserving closure ownership through S3D1 descriptors;
- structured failure propagation and cleanup.

The host owns only operations that require operating-system authority:
- resolving a logical module name relative to the importing source identity;
- canonicalizing and checking the resolved path against configured project/stdlib roots;
- reading the resolved source file under configured resource limits;
- returning an opaque canonical module identity and source content/handle.

The host capability must not expose arbitrary path reads, arbitrary directory enumeration, arbitrary writes, process execution, or ambient filesystem access to SOK code.

## 3. Proposed execution boundary

The SOK VM must not call native VM opcode dispatch and must not invoke the native module importer as a hidden execution fallback.

The SOK VM receives an explicit module-resolver capability and an opaque source identity through a separate capability-aware entry point. Keep the existing `run(program)` behavior stable by retaining it as the no-capability entry point; introduce a distinct capability-aware entry point rather than silently changing existing call arity.

The source identity is host-issued and opaque. It identifies the exact source currently being executed and is carried in VM execution state. When an imported module is executed, its returned identity becomes the source identity for that nested execution; when it returns, the caller's identity is restored with the rest of the caller frame. SOK code cannot forge or replace this identity with an arbitrary path string.

Conceptual host operation:

`resolve_and_read(importer_identity, module_name) -> result`

The VM passes its current opaque `importer_identity` to the capability on every import. This makes nested imports resolve relative to the module that contains the import instruction, rather than relying on mutable ambient host state.

Success returns a record containing:
- opaque canonical identity used for cache/cycle comparison;
- canonical source identity used as the parent for nested imports;
- module format;
- source bytes/text, bounded by host policy.

Failure returns a structured host error. The host must derive the importing directory from its trusted identity/handle, not trust a caller-supplied arbitrary path string.

The capability representation must be an explicit VM capability record or equivalent opaque host object, not a globally discoverable builtin. Its resolver operation receives the current opaque source identity and validated module name, and returns the next source identity with the bounded source payload. The concrete object representation must be chosen during implementation design review, but the identity propagation and nested-call restoration semantics in this contract are normative. It must be testable and unavailable when no capability is supplied.

### 3.3. Concrete host-resolver bridge ABI (proposed decision)

Use a **VM-private, operation-specific host hook**, not a general host-callable language value.

The capability-aware embedding entry point is conceptually:

```text
run_with_module_resolver(program, host_resolver, initial_source_identity)
```

Normative properties:

1. `host_resolver` and `initial_source_identity` are stored in private VM execution state. Neither is inserted into the program's global environment, lexical scopes, constants, or operand stack, and neither is exposed through reflection or ordinary variable lookup.
2. The only host operation exposed to SOK-owned VM dispatch is `resolve_and_read_module(importer_identity, validated_module_name)`. It is not a general callable value and cannot be invoked by arbitrary SOK expressions.
3. Only the VM's validated `IMPORT` dispatch may request this operation. The hook receives the current closure-owned source identity and the module-name string after identifier validation. It never accepts a path from SOK code.
4. On success, the hook returns a private host result containing an opaque canonical identity, an opaque source identity for nested imports, the declared format, and bounded source bytes/text. The VM validates the result shape/limits, compiles the source through its own pipeline, and executes it through its own dispatch loop.
5. The host resolver owns path resolution, realpath/root containment, regular-file checks, file reads, and host error translation. It does not compile source, execute bytecode, create SOK environments, cache modules, detect language-level cycles, or merge exports.
6. The host result and identity handles are not language values. They remain in VM-private state and are only used for cache/cycle keys and nested execution. No identity is converted back into a path string for SOK code.
7. If the entry point receives no resolver, the VM rejects a well-formed `IMPORT` with `IMPORT_CAPABILITY_UNAVAILABLE` before any host operation. The existing `run(program)` remains unchanged and has no resolver.
8. Resolver failure returns a closed, enumerated error category and bounded diagnostic. Raw host paths, arbitrary OS error strings, and host handles are not exposed to SOK programs.

This design deliberately avoids adding a generic foreign-function interface or a forgeable dictionary marker. It does require a small host integration hook in the execution adapter for each supported embedding runtime. That hook is narrowly scoped to resolving and reading one validated module name relative to one host-issued source identity; it is not a filesystem API.

#### Python reference-adapter feasibility audit

The current reference interpreter already has a host-callable value type: `BuiltinFunction` (a frozen dataclass). Its expression evaluator recognizes that type in the `call` expression and dispatches it through `Interpreter.call_builtin` (see `src/sok/interpreter.py`, approximately lines 99, 118, and 440–445). This provides a concrete integration path for the Python reference adapter:

- construct a dedicated resolver `BuiltinFunction` internally in the embedding adapter;
- pass it only as a private argument to the new VM capability-aware entry point, not through `global_env.define` and not as a language global;
- keep the resolver argument in the VM wrapper's lexical local state; the user program's symbolic VM scopes are separate and cannot `LOAD` that host object;
- in the SOK VM's validated `IMPORT` branch, invoke this private builtin directly with only the opaque source identity and validated module name;
- implement the dedicated name in `Interpreter.call_builtin` with bounded argument/result validation and no arbitrary path parameter.

The current `Interpreter.__init__` registers only the public standard builtins in `global_env`; the private resolver must not be added to that list. This is a plausible reference-runtime adapter, not yet implemented or tested.

The native C11 embedding adapter still needs a matching private builtin/capability injection mechanism. It must not expose the existing `SokVMImportFn` callback as a second module execution path: the private hook is only the host read/resolve operation called by SOK-owned `IMPORT` semantics. This distinction needs a dedicated native integration design and tests before S3D2A implementation can be approved.

#### Native C11 adapter feasibility audit

The native VM represents builtins as closures with reserved function IDs. Its `CALL` dispatch recognizes the builtin-ID range and routes those calls through `builtin_call`; ordinary `LOAD` can synthesize a builtin only when its name appears in the public `BUILTIN_NAMES` table. This suggests a constrained native adapter design:

- reserve one internal resolver capability ID that is not present in `BUILTIN_NAMES` and cannot be produced by source-level `LOAD`;
- create that capability only through a dedicated embedding API, not `sok_closure_new` with a caller-guessed ID exposed to user code;
- inject the resulting opaque closure only into the private lexical environment of the capability-aware SOK VM wrapper, never the user program's global environment;
- route its invocation through a dedicated `builtin_call` case that reads a resolver callback/context from the active VM execution options and accepts only opaque source identity plus validated module name;
- do not route it to `SokVMImportFn`; that callback remains the native bytecode import implementation and must not execute imported modules on behalf of SOK-owned dispatch.

This is an adapter design candidate, not an approved ABI yet. The public C API needs an explicit capability constructor/execute option, GC-safe lifetime for the resolver context, and a way to retain/release opaque source identities in closures. The current `SokClosureObject` API retains environment and bytecode image only; source identity must be added as private closure metadata and saved/restored in native call frames if the SOK VM itself is hosted by the C11 runtime.

##### Native opaque source-identity ownership contract (required)

The source identity must be a host-issued, opaque, reference-counted handle, not a `SokValue`, path string, public builtin, or forgeable closure marker. The embedding API must define retain/release operations for the handle and make their ownership rules explicit. The VM must never dereference the host payload or interpret it as a path.

Ownership rules:

1. The capability-aware entry point acquires one VM-owned reference to the initial source identity for the duration of the top-level execution. The caller keeps its own reference and may release it after the call returns.
2. A successful resolver result transfers one owned source-identity reference to the VM. If the VM rejects the result (invalid format, malformed payload, or resource-limit violation), it releases that transferred reference exactly once.
3. `MAKE_FUNCTION` retains the current identity into private closure metadata. This reference lives as long as the closure object lives, including after its defining module's top-level execution has returned.
4. When the native GC reclaims a closure, `free_object` releases its captured source-identity reference exactly once, alongside the existing bytecode-image release. The GC must not need to inspect or interpret the host identity payload.
5. Before `CALL` switches to a closure's identity, the VM retains the caller's current identity in the call frame. It then acquires an active reference to the callee closure's identity. `RETURN` releases the callee active reference and restores the saved caller reference. The frame must also be unwound on every VM error/early-exit path.
6. The active top-level module identity is released when that module execution exits. Exported closures keep their own retained references. Cache keys/canonical identity remain separate private values; a cache entry must not accidentally own or leak a source handle unless its documented cache policy requires it.
7. Resolver context lifetime is separate from source-identity lifetime. The capability-aware execution owns or retains its resolver context until all nested imports finish; closures must not retain a resolver callback/context unless the public embedding contract explicitly supports calling those closures after the embedding session ends. Calling a deferred-import closure after its resolver session has ended must fail closed with `IMPORT_CAPABILITY_UNAVAILABLE`, not use a dangling context.

Implementation requirements:

- Extend the native closure representation with private source-identity metadata; extend `SokVMCallFrame` with the caller identity; add the active identity to the VM execution state.
- Audit all paths that create, copy, cache, return, or reclaim closures. A closure created during module execution must capture the module identity, not the caller's identity.
- Ensure the GC lifecycle is exact: closure reclamation releases one reference; reachable closures preserve the handle; no double-release, use-after-free, or identity leak is permitted. If identity handles are represented as GC-managed objects instead, the closure must trace that object and the same lifetime guarantees still apply.
- Retain/release must be safe during VM allocation and GC. Release must be non-allocating and must not re-enter or mutate the VM/runtime; retain must either succeed atomically or leave ownership unchanged.
- On `CALL` or frame-allocation failure, preserve the previous active identity and release any partially acquired callee/frame references. On VM abort, unwind every retained frame identity and the active identity.
- Add tests for: closure survives collection after module top-level return; unreachable closure collection releases its identity; nested A→B→C calls restore the correct identity; recursion and early return in a loop; failed resolver result releases once; VM error unwinds every retained identity; and a deferred-import closure called after resolver-session teardown fails closed.

Current native evidence: `SokClosureObject` contains only `function_id`, `environment`, and `image`; its GC tracing marks only the environment, and `free_object` releases only the bytecode image. `SokVMCallFrame` stores return IP, operand-stack base, iterator depth, function end, previous environment, and previous image, but no source identity. Therefore this is a concrete native runtime representation change, not merely a typedef or adapter wrapper.




**Call-frame rule:** source identity is closure-owned. `MAKE_FUNCTION` copies the current opaque identity handle into the closure's private metadata; `CALL` switches the active identity from that metadata; the frame saves the caller identity; `RETURN` restores it. An imported module's top-level execution starts with the source identity returned by the resolver. Its exported closures retain that identity after module initialization returns.

**ABI acceptance tests:** no resolver; valid resolver; malformed module name never calls resolver; resolver cannot be obtained by SOK global/lexical lookup; ordinary SOK dictionaries cannot impersonate the hook; nested relative imports; exported function deferred import; nested foreign closure calls; recursive calls; resolver failure; source-byte limit; and source-identity restoration after both success and error.

This is the proposed concrete ABI for review. It does not authorize implementation until the host integration point is confirmed against the Python reference execution adapter and the supported native embedding boundary.

### 3.2. Source identity is closure-owned, not only dynamically scoped

The parser accepts an `IMPORT` statement in a function body, and the SOK bytecode compiler lowers every `import` AST node to an `IMPORT` instruction. Therefore an exported function may perform an import later, after the module's top-level execution has returned.

A source identity stored only in the current VM invocation is insufficient. S3D2A must make source identity part of closure ownership:

- capability-aware module execution starts with the host-issued identity of that module;
- `MAKE_FUNCTION` captures the current opaque source identity alongside `owner_program` and lexical environment;
- `CALL` switches the active source identity to the called closure's captured identity, even when the closure is invoked by another module or the entry program;
- the call frame saves the caller's active source identity;
- `RETURN` restores the caller's source identity with the rest of the frame;
- an `IMPORT` inside that function resolves relative to the function's defining module, not the file that happened to call it.

Add a regression fixture with an entry program importing a library module from the configured standard-library root. The library exports a function whose body imports `helper`; the project root also contains a different `helper.sok`. Calling the exported function must load the helper adjacent to the library module. Assert the returned value/printed marker identifies the standard-library helper. Also cover nested calls, recursion, and closure calls after the original module top-level frame has returned.

The native CLI currently tracks one mutable `current_source_path` around module top-level execution and restores it before returning to the importer. It does not attach source identity to native closure objects. Thus this deferred-import-in-exported-function case is a known parity risk in the current native host path; do not assume native behavior is correct here. S3D2A's closure-owned identity rule is normative and must be tested directly.

Source audit evidence on `main`: `runtime/native/src/sok_vm.c` creates a closure with `sok_closure_new_with_image(runtime, prototype, environment, active_image)` (around line 1188), and the CALL path restores the callee bytecode image from the closure (around line 1578), but neither operation carries a module source identity. `runtime/native/src/sok_main.c` swaps `loader->current_source_path` to the resolved module path only around the module's top-level `sok_vm_execute_in_environment_with_importer` call and restores the previous path immediately after it returns (around lines 344–350). This confirms the source-identity metadata gap; a dedicated native regression test is still needed to demonstrate the user-visible deferred-import failure before calling it a proven runtime bug.

### 3.2.1. Closure metadata encapsulation is a prerequisite

A further audit of `runtime/vm.sok` found that the SOK-written VM represents a function closure as an ordinary mutable dictionary with the keys `__sok_vm_function__`, `prototype`, `owner_program`, and `environment`. The same VM implements generic `GET_INDEX` and `STORE_INDEX` for dictionaries. `CALL` then reads those closure fields directly from the dictionary.

This means the closure's dispatch metadata is not private or immutable under the current value model. A program that obtains a function value can read its metadata with dictionary indexing and can overwrite fields such as `prototype`, `owner_program`, or `environment` with `STORE_INDEX`. In particular, changing `prototype` to another valid prototype index can redirect a call without forging the owner token. The owner-program snapshot protects against mutation of the original caller descriptor; it does not protect the closure dictionary that points to the snapshot.

This is directly relevant to S3D2: putting an opaque source identity in another closure-dictionary key would make the identity inspectable and replaceable in the same way. Do not add source identity as an ordinary dictionary field and do not claim closure-owned identity is secure until closure metadata is encapsulated.

Required follow-up before S3D2A implementation:
- Design a VM-private closure metadata representation that user SOK code cannot index, overwrite, clone, or forge. It must protect at least function/prototype identity, owner-program descriptor, captured lexical environment, and source identity.
- Audit whether the implementation needs a runtime-level opaque closure object, or a private identity registry/side table backed by a non-forgeable runtime object identity. A user-visible integer token or hidden dictionary key is not sufficient.
- Preserve the SOK-written VM ownership model: the VM controls closure creation/call/return; the host supplies only the minimal opaque storage/identity primitive if the existing language value model cannot provide it safely.
- Add adversarial tests that attempt to read and mutate each metadata field, substitute a different valid prototype, transplant metadata between closures, forge a closure-shaped dictionary, and reuse a copied ownership token. These attempts must fail closed or have no effect.
- Add a regression proving ordinary mutable user dictionaries remain mutable; the fix must not globally disable dictionary indexing or assignment.

Scope note: this is a newly identified hardening requirement for the already-merged S3D1 closure representation, not a reason to reopen Gate B1 or rewrite the accepted S3D1 semantics. It should be handled as a narrowly scoped closure-encapsulation prerequisite before S3D2A. PR #320 remains design-only and must stay Draft until the representation and tests are reviewed.

#### Preferred implementation direction for closure encapsulation

Prefer a dedicated opaque VM-closure value managed by each supported runtime adapter, rather than continuing to use a mutable dictionary as the callable object:

- Python reference adapter: a private VM-closure class/value whose metadata fields are not exposed as a language dictionary. The adapter's private constructor/accessor bridge is available to the trusted SOK VM implementation, not installed as user-program builtins.
- Native C11 adapter: a dedicated GC-managed VM-closure object type (or a clearly separated internal closure payload) with private accessors. GC must trace the owner-program descriptor and captured lexical environment, and release the opaque source-identity handle exactly once.
- SOK-written VM: `MAKE_FUNCTION` asks the private adapter bridge to create the opaque closure from prototype, owner-program descriptor, captured environment, and current source identity. `CALL` asks the bridge to validate/read that metadata, then performs parameter binding, program switching, frame management, and `RETURN` restoration itself.
- Ordinary dictionary `GET_INDEX`/`STORE_INDEX` on a VM closure must fail with a stable type error. The public `jinis` result may identify it as `fungsi`, but must not reveal its private metadata through dictionary operations or reflection.
- The bridge must not become a general FFI. Its operations are limited to closure construction and validated metadata retrieval for the trusted VM implementation; user SOK code cannot request arbitrary metadata or create a VM closure.

A side table keyed by runtime object identity is a possible alternative, but only if the key is a non-forgeable object identity, the table keeps the key alive, the native GC traces all metadata references, and collection removes entries without leaks. Do not key the table by a user-visible integer, string, or dictionary marker. The opaque runtime-managed closure value is the simpler preferred direction because it makes the callable identity and metadata lifetime explicit.

This direction preserves the ownership boundary: the host runtime stores/roots opaque metadata, while the SOK-written VM remains responsible for language-level call semantics. It does not authorize native VM dispatch as a fallback and does not change the frozen Gate B1 or stable Python reference-interpreter compatibility target.

##### Adapter-specific representation contract and trust boundary

The audit distinguishes three closure representations; they must not be conflated:

1. The stable Python reference interpreter's ordinary language functions are already represented by the private `Function` dataclass (`params`, `body`, `closure`) in `src/sok/interpreter.py`. SOK code cannot access Python attributes through the language's expression model. The interpreter's `jinis` builtin recognizes `Function` as `fungsi`.
2. The native C11 runtime already has an opaque `SOK_OBJECT_CLOSURE` (`SokClosureObject`) for its own bytecode VM. It stores a function ID, lexical environment, and optional bytecode image; the GC traces the environment and releases the image. This is not automatically the same object as the symbolic closure constructed by `runtime/vm.sok`.
3. The SOK-written VM currently constructs its own guest function values as ordinary SOK dictionaries in `MAKE_FUNCTION`. That VM code executes on both the Python reference interpreter and the native C11 runtime. Therefore fixing only `SokClosureObject` does not fix the SOK-written VM's dictionary-backed guest closures.

Python adapter requirements:
- Introduce a private VM-closure value type distinct from the reference interpreter's source-level `Function` and `BuiltinFunction`. It carries the SOK VM prototype index, owning program descriptor, captured VM scope chain, and opaque source identity.
- The type must not be a `dict` subclass and must not expose a language-level attribute/index protocol. The SOK `GET_INDEX`/`STORE_INDEX` operations must reject it; the `jinis` builtin may report only `fungsi`.
- Construction and metadata retrieval must be available only to a trusted VM execution context. Do not install a callable `BuiltinFunction` in `global_env`, a user scope, constants, or the operand stack. A normal SOK function must not be able to capture or call the constructor/accessor.
- The trusted VM bridge must validate the VM-closure type and return a bounded internal record to the VM dispatch logic. It must not expose Python object attributes or a generic reflection facility.

Native C11 adapter requirements:
- Add a distinct GC-managed opaque object kind for SOK-written-VM closures (proposed name `SOK_OBJECT_VM_CLOSURE`), rather than silently changing the semantics of the existing native bytecode `SOK_OBJECT_CLOSURE`.
- Its private payload contains the validated prototype index, owner-program descriptor, captured VM scope chain, and opaque source-identity handle. GC marking must trace the owner descriptor and scope chain; object finalization must release the source identity exactly once.
- Provide private native construction/accessor operations for the trusted SOK VM execution context only. Do not add the operations to `BUILTIN_NAMES` or make them resolvable through ordinary SOK `LOAD`.
- Update native `jinis` to report the new object as `fungsi`, while generic dictionary operations continue to reject it. Preserve existing public native closure behavior and existing `SOK_OBJECT_CLOSURE` API.

Trusted VM bridge invocation is the remaining design seam. It must not be implemented as a normal guest-callable builtin injected into the global environment or a guest lexical scope. Acceptable designs are a runtime-private VM intrinsic available only while executing the trusted VM implementation, or an explicit private execution-context channel that the SOK VM can invoke but guest bytecode cannot name, load, or capture. The chosen mechanism must work identically in Python and C11, be absent from public reflection/name lookup, and be covered by a guest-program isolation test. If the existing runtime cannot provide that boundary without a general FFI, stop and revise the embedding design rather than weakening the boundary.

Required parity and adversarial tests:
- A closure created by `runtime/vm.sok` is callable and reports `jinis(closure) == "fungsi"` on both runtimes.
- `GET_INDEX` and `STORE_INDEX` against the closure fail with the same stable type-error category on both runtimes; no metadata key names or values are observable.
- Guest code cannot discover, load, call, or capture the private constructor/accessor through global names, local names, dictionary keys, constants, or forged dictionary records.
- A forged dictionary containing `__sok_vm_function__`, `prototype`, `owner_program`, and `environment` remains an ordinary dictionary and is rejected by `CALL`.
- Ordinary user dictionaries remain readable, writable, and mutable; list/dictionary semantics outside closure values are unchanged.
- Mutating the original source program, copied descriptor, guest environment, or a forged dictionary after closure creation cannot redirect the closure or replace its captured environment/source identity.
- Native GC retains owner descriptor, captured scopes, and source identity while a closure is reachable, and releases them once after the closure becomes unreachable. Python object lifetime must exhibit equivalent observable behavior without manual reference counting.
- Exercise nested foreign-program calls, recursion, closures returned from module top-level execution, deferred imports after module return, and resolver-session teardown.

Decision gate: do not implement the opaque closure adapter until the private bridge invocation mechanism is specified for both runtimes. A Python private class alone is not sufficient if SOK VM source cannot construct/inspect it without exposing a guest-callable builtin; a native GC object alone is not sufficient for the same reason.

##### Candidate private bridge placement: isolated VM implementation parent environment

A concrete candidate now exists that avoids adding a new SOK opcode or a guest-visible global builtin. Load the trusted SOK VM implementation into an isolated implementation environment with a host-created, non-exported parent environment:

- The host creates a private implementation-capability environment containing only narrowly scoped primitives such as `vm_closure_create`, `vm_closure_inspect`, and (for S3D2) `vm_import_resolve`.
- The trusted `runtime/vm.sok` module's lexical environment has this private environment as a parent. Its own declared functions can resolve the primitives through normal lexical lookup.
- The guest VM's symbolic `scopes` and guest module environments remain ordinary VM-owned data structures and are never populated with the implementation-capability environment or its values.
- The module loader exports only the trusted VM module's own local bindings. The private parent environment is not enumerated as module-local exports and is not merged into the caller's environment.
- User programs execute in their normal global/module environments, which do not inherit from the implementation-capability environment. There is no public name in `global_env` or guest scopes by which user code can resolve the primitives.
- The private environment is created only by the trusted runtime bootstrap path for the bundled VM implementation. Loading a user-supplied module with the same filename or declaring the same identifier must not grant the capability.

Python feasibility: `Interpreter` already models lexical environments as `Environment(parent)` and resolves through parents. The host can create a private parent containing immutable `BuiltinFunction` instances and use it only as the parent of the trusted VM implementation module environment. Those instances must not be inserted into `Interpreter.global_env`, and the trusted module loader must export only its own local bindings.

Native feasibility: the C11 runtime already supports parent-linked environment objects and local-only binding export. The host can create a private parent environment and insert internal builtin closure objects there using reserved IDs that are not present in `BUILTIN_NAMES`; the trusted VM module environment is parented by that private environment. The reserved IDs must be constructible only by the trusted loader/bootstrap path and must not be synthesizable by ordinary `LOAD` or user source names.

Critical isolation tests: assert that the internal primitives resolve from trusted VM implementation functions; are absent from public global bindings and imported module exports; cannot be named or loaded by guest VM bytecode; are not captured into guest lexical scope snapshots; and remain unavailable when a user substitutes a module that merely declares matching names. Also verify that ordinary user modules retain their current parent/global lookup and export behavior.

This is a candidate architecture, not yet verified against every loader path. Before accepting it, audit the actual native and Python module-loading/bootstrap paths to prove that the trusted VM implementation can receive the private parent without changing normal module semantics. If that audit fails, the alternative must be a dedicated runtime-private execution-context channel; do not fall back to a public builtin or generic FFI.





### 3.1. Host-call boundary audit (required design refinement)

The current SOK-written VM has no generic host-callable value representation:

- `run(program)` accepts only the program and creates its own execution state; it has no capability-aware entry point yet.
- The SOK VM's `CALL` dispatch accepts only a dictionary closure carrying `__sok_vm_function__ = true`; it rejects other callable values with `CALL_TYPE_ERROR`.
- A plain SOK dictionary containing a key such as `resolve` is not an invokable host capability and is forgeable by ordinary SOK code. Do not treat a marker dictionary or ordinary SOK closure as an OS-authority boundary.
- The native VM's existing `SokVMImportFn` callback belongs to native `SOK_BC_IMPORT` dispatch. Calling it as a fallback from SOK-owned VM execution would violate the no-native-opcode-fallback rule.

Therefore the capability-aware entry point needs a minimal, explicit host-call bridge. The implementation design must choose and test an opaque host-issued capability value (not constructible by SOK code) and a narrowly scoped invocation path that accepts only the current source identity and a validated module name, returning a bounded source payload plus the next opaque identity. The bridge must be unavailable without a supplied capability, must not expose arbitrary path/file operations, and must not call native VM opcode dispatch. A globally callable helper, if the embedding ABI requires one, must reject every call without the unforgeable invocation-scoped capability token and must not itself grant ambient filesystem authority.

This is a real prerequisite, not an implementation detail to postpone: S3D2A must not start until the host-call bridge ABI, token lifetime/ownership, failure representation, and nested source-identity restoration are specified and tested. Keep `run(program)` behavior unchanged; the new capability-aware entry point must be explicit.

## 4. Initial format scope

S3D2A initially supports source modules with the `.sok` format and compiles them using the SOK source-to-symbolic-VM pipeline.

The native loader currently prefers `.sokbc` over `.sok`. The SOK-owned VM does not yet decode/execute SOKBC images. Therefore:
- do not claim full native module-loader parity in S3D2A;
- do not silently treat SOKBC as source;
- if resolution selects a `.sokbc` artifact, return a stable unsupported-format error rather than executing it through native dispatch;
- document this temporary format boundary;
- consider S3D2B for SOKBC decode-to-symbolic descriptor integration only after S3D2A is proven.

No package manifests, registries, version solving, namespace paths, or package manager are part of S3D2A.

## 5. Loader semantics to preserve

The existing native behavior is the reference for the overlapping source-module subset:

1. Module names are validated identifiers; path separators and traversal syntax are not accepted as module names.
2. Source lookup is relative to the importing source file, not the process working directory.
3. Canonical paths must remain inside the configured project root or configured standard-library root. Symlink resolution must happen before containment validation.
4. Only regular files are loadable.
5. A canonical module identity already in the active import stack is a circular import and must fail deterministically.
6. A successfully evaluated module is cached by canonical identity. A subsequent import reuses the same module environment and binding identities; it does not re-execute the module body.
7. A module environment is parented by the shared global environment.
8. Only module-local bindings are exported; inherited global bindings are not re-exported.
9. Export merging preserves the exact binding-cell identity, not merely the current value. The native environment stores a `SokBindingObject` per local name; import copies the binding object reference into the destination. Mutability and later assignment are therefore shared between the module environment and importer.
10. Conflicting local names are detected in a preflight pass and reject the import before any export is installed.
11. The current native merge path does **not** prove full all-or-nothing behavior under allocation failure: it pre-reserves the destination hash table, but `sok_dictionary_set` can still allocate the insertion-order key array during the commit loop. S3D2A must reserve both structures before mutation or stage the complete merge, so any merge failure leaves the destination unchanged. Do not claim native OOM-atomicity parity until the native path is separately fixed and tested.
12. A failed module evaluation is not inserted into the successful path cache. However, the current CLI keeps module environments in `cache_roots` for the runtime lifetime, including an environment whose evaluation later fails. S3D2A must clean failed temporary environments/roots and bound successful cache retention.
13. Nested imports resolve relative to the nested module's own source identity.

The initial SOK implementation must match these rules for the supported `.sok` subset. Any unavoidable difference must be explicit and covered by a named test/limitation.

## 6. Required VM behavior

- `IMPORT` reads its module name from instruction operand `a` as a validated string constant and has no operand-stack result, matching native `SOK_BC_IMPORT` behavior. It does not consume an operand-stack value.
- With no resolver capability, `IMPORT` fails closed using the VM's import-error category; malformed constant index/type is invalid bytecode. SOK diagnostics may expose stable subcodes such as `IMPORT_CAPABILITY_UNAVAILABLE` and `IMPORT_INVALID_NAME`, but must preserve the distinction between missing capability and malformed bytecode.
- Invalid module-name constants and malformed import operands are rejected before host invocation.
- Host resolution/read failures are surfaced as structured import errors without leaking arbitrary host paths or sensitive OS details into language output.
- Module source is compiled by SOK's own source pipeline and executed by the SOK-written VM. No C/native opcode fallback.
- The importing lexical environment is the destination for exports; module-local declarations remain isolated.
- Module closures retain their S3D1 owner-program descriptor and remain callable after module initialization returns.
- Import execution must not corrupt caller operand stack, lexical scopes, active prototype, call frames, or iterator state.
- Failure must not leave partially merged exports, a stale active-import entry, or a successful cache entry.

## 7. Required tests

### Positive
- Import a simple source module and read an exported value.
- Import a module exporting a function, call it after module initialization, and verify the closure dispatches against the module's owner program.
- Same module imported more than once executes its body once and reuses binding identity.
- Mutating an exported mutable binding is observed through the imported binding according to language binding semantics.
- Nested imports resolve relative to the importing module, not the entry program.
- Two independent modules may each define prototype index zero; calls dispatch to the correct owner.
- Import inside a function or nested lexical scope targets the documented importing environment.
- Nested import A -> B -> C proves that each resolver call receives the source identity for the currently executing module (B when B imports C), then restores A's identity when B returns.
- Caller iterator and stack state remain valid across successful imports.

### Negative/security
- Missing resolver capability.
- Empty, malformed, traversal-like, or separator-containing module names.
- Module outside project root.
- Symlink resolving outside configured roots.
- Non-regular file, missing file, unreadable file, over-limit source.
- Circular import, including indirect A -> B -> A.
- Conflicting export names; assert no partial binding mutation.
- Syntax/semantic/verification/runtime failure in imported source; assert no successful cache entry.
- Unsupported `.sokbc` artifact in S3D2A; assert no native fallback.
- Malformed host response/identity and invalid source payload.
- Host resolver error must not cause execution of a different candidate.

### Differential
- Compare SOK-owned and native behavior for source-only cases with the same project layout, root policy, module graph, exports, and expected output/error category.
- Compare observable behavior, not internal environment representation or raw instruction offsets.
- Keep SOKBC-only behavior outside the parity claim until a later stage supports it.

## 8. Resource and security limits

### Audit of the current native baseline

The current native loader does not define explicit policy limits for module-name length, source bytes, number of unique imports, active import depth, aggregate instructions/constants, cache retention, or diagnostic length. `read_source` allocates from the file size without a loader-level ceiling; `ModuleLoader.loading` and `cache` grow dynamically; and `cache_roots` retains module environments for the runtime lifetime. `PATH_MAX` bounds path buffers, not module count or source size. The VM's default operand stack limit (`SOK_VM_DEFAULT_MAX_STACK`, 65,536) is not an import-depth or aggregate-program limit. These are implementation facts, not acceptable S3D2A policy defaults.

### Required S3D2A policy

The reproducible measurement procedure is specified in [`S3D2A_RESOURCE_LIMIT_BENCHMARK_PLAN.md`](S3D2A_RESOURCE_LIMIT_BENCHMARK_PLAN.md). It defines workload families, Ubuntu baselines, sampling, reporting, and acceptance gates. It is a plan, not evidence that measurements have already run.

Before implementation is considered ready, specify finite, deterministic, configurable defaults for:
- module-name length;
- source byte length;
- unique modules per execution;
- active import depth;
- per-module and aggregate compiled instruction/constant budgets;
- successful cache/environment retention;
- diagnostic length.

Do not copy `PATH_MAX` or the operand stack limit as substitutes. Select actual numeric defaults only after a bounded stress/benchmark run on the supported CI platforms and document the observed memory/runtime envelope. Until those measurements and defaults are recorded, the resource-limit gate remains **open** and implementation must not begin. Every limit failure must be deterministic and must release temporary roots, environments, buffers, and active-import entries. The host resolver is a capability boundary, not a sandbox against arbitrary native code; its implementation and root policy remain security-critical.

## 9. Explicit exclusions

- Arbitrary filesystem access from the SOK VM.
- File writes, process execution, network access, dynamic loading, or directory listing.
- SOKBC module execution in S3D2A.
- Package manager, registries, manifests, semantic version resolution, namespace paths.
- Changes to the stable Python reference interpreter, v0.1.0 compatibility matrix, frozen Gate B1, or existing self-hosting acceptance criteria.
- Claims that the whole compiler/runtime/toolchain is self-hosted.
- Native dispatch fallback from the SOK-owned VM.

## 10. Exit criteria

- Capability interface and failure model are specified and tested.
- SOK-owned VM validates and dispatches `IMPORT` without native opcode fallback.
- Host resolver enforces canonical path and configured-root boundaries.
- Source modules compile and execute through the SOK compiler pipeline and SOK-written VM.
- Cache, cycles, module environments, export identity/mutability, atomic conflicts, and cleanup pass positive/negative tests.
- S3D1 cross-program closure tests continue to pass for imported functions.
- Source-only differential tests pass against native behavior for the explicitly overlapping subset.
- Exact-head SOK Tests and Native Runtime CI pass.
- Documentation clearly states that S3D2A is source-module support, not full SOKBC/package-manager support.

## 11. Stage split

- **S3D2A — source import through host capability:** host resolves and reads bounded source; SOK owns compile/execute/cache/cycle/environment/export semantics.
- **S3D2B — compiled module artifacts:** investigate SOKBC decoding into a SOK-owned executable descriptor without native dispatch fallback.
- **Later — resolver independence:** only after security and behavior are proven, consider moving more resolver policy into SOK while keeping the OS boundary capability-based.

This document is a proposal. Implementation must not begin until the capability representation, source identity model, export-binding semantics, and resource limits are reviewed and frozen.


### 3.4. Trusted VM bootstrap and private-parent loader audit

The proposed isolated implementation-parent environment is **not provided by the current loader paths**. The source audit found the following:

**Python reference interpreter (src/sok/interpreter.py, main at audit time):**
- Interpreter.__init__ creates one public global_env and installs the standard builtins there.
- Interpreter.import_module always creates imported module environments as Environment(self.global_env); it has no trusted-module mode, parent override, or non-exported implementation-parent parameter.
- import_module exports module_env.values into the importing environment, which is local-only, but the imported module's parent is always the ordinary public global environment.
- Function captures only its lexical Environment; it has no private VM-closure type or source-identity field.
- current_source_path is interpreter-wide mutable state. It is changed while a module's top-level body executes and restored immediately after that body. A later call to a function exported by that module therefore has no closure-owned source identity in the current reference interpreter.

**Native C11 CLI loader (runtime/native/src/sok_main.c, main at audit time):**
- Both run_file and the SOK compiler bootstrap create a single global environment and pass it to the normal VM execution entry point.
- module_import always creates an imported module environment with sok_environment_new(runtime, loader->global_environment); there is no trusted-VM-specific parent override or bootstrap-only capability environment.
- The loader merges only the module environment's local bindings through sok_environment_import_bindings. This supports non-export of inherited bindings, but does not by itself create or enforce a private parent for the bundled VM implementation.
- The loader's mutable current_source_path is swapped only around a module's top-level execution and restored immediately afterward. The native bytecode closure stores its environment and bytecode image, but no module source identity; the call frame likewise has no source-identity field.

**Conclusion on the candidate architecture:**
The private-parent design remains feasible as a narrowly scoped trusted-bootstrap feature, but it is not a configuration that can be enabled using the existing ordinary paké/module-import path. Simply adding internal primitives to a parent environment would not help unless the trusted runtime/vm.sok load is distinguishable from a user import and the loader guarantees that only the bundled trusted VM receives that parent.

Before implementation, the design must choose one explicit mechanism:

1. **Trusted bootstrap loader mode:** a host-controlled bootstrap API loads the exact bundled VM implementation from a pinned/trusted source identity into an environment whose parent is the private implementation-capability environment. The API must not be reachable by source-level module names or user-supplied files. Normal module imports retain their existing global parent and local-only export behavior.
2. **Private execution-context channel:** the VM implementation receives the minimal opaque bridge through runtime-private execution state, without placing bridge values in any guest-visible environment. This may be cleaner if both runtimes can expose the same trusted-only boundary.

Do not silently special-case a filename such as vm.sok, and do not treat a user module with the same basename or declarations as trusted. The trusted identity must be established by the embedding/bootstrap caller, not by guest-controlled path text.

**Required bootstrap isolation tests:**
- The exact bundled VM implementation can resolve private bridge operations; an ordinary user module with the same filename, module name, or declarations cannot.
- Private bridge names are absent from the public global environment and from every imported module's exported local bindings.
- A user import cannot cause the loader to return or reuse the trusted VM environment under a colliding logical name.
- Guest bytecode cannot resolve, enumerate, capture, or call the private bridge.
- Ordinary imported modules still inherit the public global environment and retain current local-only export semantics.
- Both Python and native adapters pass the same observable isolation tests.

**Source-identity finding:** both current runtimes have the same structural deferred-import gap. Python Function captures only Environment, while current_source_path is interpreter-wide and restored after module initialization. Native closures capture environment/image but not source identity, and the CLI restores current_source_path after top-level module execution. This is strong source-level evidence that deferred imports from exported functions cannot reliably resolve relative to their defining module; it is not yet labeled a proven user-visible regression until a dedicated Python and native fixture demonstrates the wrong-helper collision described in §3.2.

**Decision:** the isolated private-parent candidate is not accepted as-is. The existing loaders do not expose the required trusted bootstrap hook. The design gate remains open until the team selects and specifies either a trusted bootstrap loader mode or a private execution-context channel, then adds paired isolation and deferred-import regression tests. No runtime implementation is authorized by this audit.


### 3.5. Trusted bootstrap contract and deferred-import regression matrix

This section converts the loader audit into an implementable design gate. It does not select an implementation ABI or authorize runtime changes.

#### 3.5.1. Bootstrap identity must be explicit

A trusted VM implementation must be identified by the host bootstrap caller, never by a guest-controlled module name, basename, path string, or source declaration.

The bootstrap operation must receive or internally reference:
- the exact bundled VM source artifact selected by the build/package;
- its expected content identity (at minimum a build-pinned digest or equivalent immutable package identity);
- the host-created implementation environment;
- the private bridge capability set allowed for that VM build.

The bootstrap operation must fail closed if the artifact is absent, mismatched, supplied from an untrusted project root, or cannot be distinguished from an ordinary import. A user module named vm.sok, a module exporting functions named vm_closure_create/vm_closure_inspect/vm_import_resolve, or a module with copied source text must not receive the private environment.

No source-level IMPORT may invoke the trusted bootstrap operation. Normal module import must continue to create a normal module environment parented by the public global environment.

#### 3.5.2. Required trusted-bootstrap lifecycle

The following lifecycle is the minimum acceptable private-parent design if selected:

1. The embedding host creates a private implementation environment that is not reachable from the public global environment.
2. The host verifies the exact bundled VM artifact identity before parsing/executing it.
3. The host creates a trusted VM implementation environment whose parent is the private implementation environment.
4. Only the trusted VM implementation is executed in that environment. The VM's exported API is collected from its own local bindings only.
5. The host retains the trusted VM environment for the documented runtime lifetime. It must not insert the private parent into the public global environment, ordinary module environments, or guest VM scope chains.
6. Every ordinary module continues to use the existing public-global parent and local-only export semantics.
7. Teardown releases the trusted VM environment and private capability state according to the runtime's normal ownership/GC rules.

If a runtime cannot guarantee all seven properties without a public builtin or general FFI, the private-parent approach is rejected for that runtime. The design must then use an explicit runtime-private execution-context channel with equivalent observable isolation.

#### 3.5.3. Cross-runtime API shape

The two adapters may have different internal representations, but must expose the same conceptual host contract:

- bootstrap_trusted_vm(artifact_identity, private_capabilities) -> trusted_vm_handle
- execute_sok_vm(trusted_vm_handle, program, optional_import_session) -> result
- resolve_and_read_module(importer_source_identity, validated_module_name) -> bounded_host_result

These are embedding/host operations, not SOK language functions. They must not be discoverable by guest name lookup, dictionary enumeration, reflection, or ordinary module import. The resolver session is invocation-scoped; source identities are closure-owned references and must not keep a destroyed resolver context alive.

The trusted VM handle is not a language value. The VM closure is also not a language dictionary: it remains an opaque private value with no guest-visible metadata fields.

#### 3.5.4. Deferred-import regression fixture

Add an identical logical fixture to the Python reference adapter and native C11 CLI before claiming deferred-import parity:

```text
fixture/
  project/
    main.sok
    helper.sok
  stdlib/
    library.sok
    helper.sok
```

Fixture behavior:
- project/main.sok imports library from the configured standard-library root and calls its exported function after the library's top-level initialization has completed.
- stdlib/library.sok exports ambil_helper(); the function body, not the module top level, imports helper and returns a marker exported by that helper.
- stdlib/helper.sok returns the marker stdlib-helper.
- project/helper.sok returns the different marker project-helper.

Expected result: stdlib-helper.

The test must prove all of the following:
- the exported function retains the source identity of stdlib/library.sok;
- its deferred import resolves adjacent to the defining module;
- the caller's source identity is restored after the function returns;
- a subsequent import from project/main.sok resolves against the project root, not the stdlib root;
- repeated calls reuse the canonical module cache and do not re-execute module top-level code;
- nested A -> B -> C imports preserve each active source identity;
- recursive and early-returning functions restore caller identity on every return path;
- resolver failure and VM failure restore identity and clear active-import state.

Use distinct output markers and explicit counters rather than relying only on successful exit status. Add a negative control in which the function is deliberately invoked from a second module with a third conflicting helper; its result must still come from the function's defining module.

#### 3.5.5. Bootstrap isolation fixture matrix

Run the same observable matrix on Python and native C11:
- trusted bundled VM artifact receives the private bridge and can create/inspect opaque VM closures;
- user module with the same basename cannot receive it;
- user module that declares every private bridge name remains an ordinary module;
- private names are absent from public globals, imported exports, guest scopes, constants, and VM-visible dictionaries;
- guest code cannot obtain a trusted VM handle or invoke the resolver directly;
- forged closure-shaped dictionaries are rejected by CALL;
- VM closures reject generic dictionary indexing and assignment;
- ordinary dictionaries remain fully mutable;
- a failed trusted bootstrap leaves no partially registered module or capability;
- repeated bootstrap is either safely idempotent for the same verified artifact or fails with a deterministic already-initialized result; it must never silently replace a live trusted VM.

#### 3.5.6. Current adapter gaps and implementation order

The current Python reference interpreter is not yet a trusted-bootstrap implementation: Interpreter.import_module always uses Environment(self.global_env), Function captures only its lexical environment, and current_source_path is interpreter-wide mutable state. The current native CLI likewise creates imported environments under the public global environment and temporarily swaps ModuleLoader.current_source_path; native closures and call frames do not retain source identity.

Therefore, do not start by adding resolver primitives to either runtime. First land paired regression fixtures that demonstrate the deferred-import behavior and pin the expected semantics. Then specify and implement the trusted bootstrap entry point and opaque VM-closure/source-identity representation. Finally add capability resolution, cache/cycle semantics, bounded resources, and OOM-safe export merge.

The Python reference interpreter's existing user-facing import semantics and the stable v0.1.0 compatibility matrix must remain unchanged unless a separately reviewed compatibility decision explicitly changes them. S3D2 implementation work must not silently use the reference interpreter as an experimental VM adapter or modify Gate B1.

#### 3.6. Closure-owned source identity: normative call-frame contract

The source identity captured by a function is not the mutable currently-executing-file string. It is an opaque, host-issued identity that binds the defining module to the resolver authority under which that module was loaded. It must be safe to retain after the module's top-level execution and resolver call have returned.

At MAKE_FUNCTION:
- capture the active module source identity into the new opaque closure;
- retain it using the runtime's explicit identity ownership rule;
- do not serialize it into guest dictionaries, constants, ordinary environments, or inspectable closure metadata;
- a closure created by the main program captures the main program identity under the same rule.

At CALL:
- validate that the callee is an authentic VM closure and that its source identity is valid for the active import session;
- save the caller's active source identity in the private call frame;
- activate the closure's defining source identity before executing its body;
- preserve this identity across nested calls, recursion, iterator execution, and early returns.

At every RETURN and every exceptional/error unwind:
- restore the caller identity exactly once;
- release frame-owned identity references exactly once;
- unwind active-import bookkeeping and temporary resolver results consistently;
- never leave a callee identity active after a failed call.

A call frame therefore needs a private source-identity slot in addition to the existing return instruction pointer, stack base, active program descriptor, lexical environment, and iterator depth. If the VM supports cross-program closures, the owner-program descriptor and source identity are separate pieces of state: program ownership answers which code/prototype/constants to execute; source identity answers which module authority resolves a deferred import. Neither may be inferred from the other.

The resolver-issued identity must represent both:
1. canonical defining-module identity, used for adjacency, cycle detection, and successful cache identity; and
2. the authorized resolution domain/capability, such as the project-root or standard-library-root authority, used for containment and policy.

A raw path string alone is insufficient as a capability. Guest code may not construct, modify, compare through reflection, or substitute source identities. The host resolver validates the opaque identity on every request and rejects identities from expired sessions. If a closure outlives the import session that created it, the implementation must either retain a safe resolver-session reference for that closure's documented lifetime or fail deferred import with a stable, explicit expired-session error; it must not dereference freed host context.

The current characterization in PR #321 is deliberately not the acceptance test for this contract. It pins the existing caller-relative behavior (project-helper) in both adapters without changing the v0.1.0 reference API. The S3D2 acceptance fixture is a separate future test and must expect stdlib-helper for a function defined by stdlib/library.sok, while proving that a later import from project/main.sok still resolves project/helper.sok. Do not invert the characterization test's expectation until the implementation and the full paired acceptance matrix land together.

Implementation gate remains unchanged: this section is a design contract only. It does not authorize changes to the stable Python reference interpreter, Gate B1, native CLI import semantics, or the SOK-owned VM source pipeline before the paired acceptance fixtures and trusted bootstrap boundary are reviewed.

#### 3.7. Opaque SOK-owned VM closure representation

The closure used by the SOK-written VM is a runtime-private value, distinct from both an ordinary SOK dictionary and the host runtime's ordinary language-function closure. It must not be represented by a dictionary plus a reserved marker key. A marker key is forgeable, and dictionary indexing lets guest code inspect or replace the prototype, owner program, lexical environment, or source identity.

Cross-runtime representation requirements:
- Python adapter: use a private runtime value type with identity-based authenticity. Do not register it as a public builtin or expose its constructor through the SOK environment.
- Native C11 adapter: use a distinct GC-managed object kind for SOK-owned VM closures (separate from the existing native bytecode-function closure object). Only trusted VM internals may construct or inspect it.
- Both adapters: `CALL` accepts only authentic SOK-owned VM closure values. A guest-created dictionary with lookalike keys must fail with the same stable `CALL_TYPE_ERROR` category.
- `jinis(closure)` reports the existing language-facing function type (`fungsi`) without exposing metadata. Exact cross-runtime error text is not required; error category and observable behavior are.

Guest-observable value semantics:
- A closure is not a dictionary: `GET_INDEX` and `STORE_INDEX` reject it with the normal non-indexable/type error path; dictionary enumeration, key enumeration, and dictionary length never reveal its fields.
- Ordinary dictionaries retain their existing mutability, insertion order, equality, and indexing semantics. No reserved key names are removed from ordinary dictionaries.
- Closure equality is identity equality, not structural equality over code, owner, environment, or source identity. A copied reference denotes the same closure; constructing a new closure creates a distinct identity.
- A closure is not a valid dictionary key unless the language's existing key contract is separately expanded. This work must not silently make closures hashable.
- String conversion, diagnostics, and debugging output must not serialize owner descriptors, environment contents, host handles, canonical paths, or resolver capability data.
- Closure metadata is not serializable as an ordinary SOK value or export record. If a future serializer supports closures, it requires a separate reviewed format and must not serialize live host capabilities.

Private payload and ownership:
- The private payload contains the immutable owner-program descriptor, prototype index, captured lexical environment, opaque defining-source identity, and the minimal runtime/session ownership needed to validate later calls.
- The owner-program descriptor and source identity remain separate fields with separate validation and lifetime rules.
- The closure retains its lexical environment and owner descriptor for as long as the closure is reachable. The source identity retains only a safe resolver-session reference or a revocable session token; it must never retain a dangling callback context.
- Native GC tracing must visit the captured environment and owner descriptor references; source-identity retain/release must be balanced exactly once on allocation failure, normal collection, runtime teardown, and failed call unwind.
- Python reference release must not rely on `__del__` ordering for correctness. Use explicit session/handle ownership or a safe object-lifetime model; interpreter shutdown and cyclic closure/environment graphs must not call into destroyed host state.
- No guest operation may mutate any private payload field. Host APIs must validate object ownership against the current runtime instance to reject stale or foreign-runtime values.

Required adversarial tests in both adapters:
1. Read closure["prototype"], closure["owner_program"], closure["environment"], and closure["source_identity"]: reject as non-indexable.
2. Attempt closure["prototype"] = another_index and closure["owner_program"] = forged_program: reject and leave later invocation unchanged.
3. Pass a dictionary containing `__sok_vm_function__`, `prototype`, `owner_program`, and `environment` to CALL: reject as `CALL_TYPE_ERROR`.
4. Copy all apparent metadata from one closure into a dictionary or another closure: no authority or callability is transferred.
5. Attempt to use closure as a dictionary key: reject under existing key rules.
6. Verify `jinis(closure) == "fungsi"`, ordinary dictionaries remain indexable/mutable, and two references to one closure retain identity semantics.
7. Force GC while a closure is reachable only through a captured environment, then call it; verify owner program and environment remain valid.
8. Release the last closure reference and collect; verify source identity and resolver-session references are released exactly once.
9. Destroy/revoke the resolver session before a deferred call; receive a stable expired-session error, never use-after-free or fallback to caller identity.
10. Inject allocation failures at closure creation and frame creation; verify no leaked source identity, owner descriptor, roots, or partially published closure.

Migration boundary: this representation change applies to the experimental SOK-written VM closure only. It does not replace or alter ordinary source-language `Function` values in the stable Python reference interpreter, nor existing native C11 bytecode closures. It does not authorize changes to Gate B1, SOKBC v2, or the v0.1.0 compatibility matrix.

Implementation remains blocked pending review of this contract and a paired test harness that can exercise the private value boundary in both adapters. No source-pipeline opcode admission or runtime implementation is authorized by this section.

#### 3.8. Repository audit: trusted bootstrap and value-model feasibility

Audit baseline: `main` at the time of review; the following are code observations, not implementation claims.

**SOK VM loading path:** `runtime/native/tests/test_sok_owned_vm.sh` copies `runtime/vm.sok` into a temporary compiler directory, copies a test program beside it, and invokes the ordinary native CLI as `sok run <test-file>`. `runtime/vm_source_pipeline.sok` imports `parser`, `semantic`, `bytecode`, `verifier`, and `vm` using ordinary `paké` statements, then calls the public SOK function `run(symbolic)`. The pipeline's admitted opcode list ends at `ITER_NEXT`; it does not admit `IMPORT`. The test harness is useful for conformance testing but is not a trusted-bootstrap mechanism.

**No trusted bootstrap boundary was found in the inspected path:** the VM source is loaded as an ordinary source module alongside compiler modules. The inspected native CLI loader has no artifact-digest pinning, host-issued trusted VM handle, private parent environment, or execution-context capability argument. A filename, module name, or copied source file cannot be treated as proof of trust. Therefore the proposed trusted-bootstrap lifecycle cannot be implemented merely by adding a hidden-looking SOK variable or a special module basename.

**Python reference boundary:** `src/sok/interpreter.py` currently models source functions as `Function(params, body, closure)` and builtins as `BuiltinFunction(name)`. The interpreter's public global environment registers the builtins. `jinis` recognizes only the existing scalar/container/function classes; indexing accepts only list/string/dict; calls accept `BuiltinFunction` or `Function`. There is no separate SOK-owned VM value type or private execution context in this stable interpreter. Adding VM-only closure objects to this interpreter would expand its runtime value model and must not be smuggled into the v0.1.0 reference compatibility surface.

**Native C11 boundary:** `runtime/native/include/sok_value.h` and `runtime/native/src/sok_value.c` define `SOK_OBJECT_CLOSURE`, which is a native bytecode closure containing a function ID, lexical environment, and retained `SokBytecodeImage`. The native VM creates it at `SOK_BC_MAKE_FUNCTION`; its `CALL` path resolves a prototype in that native bytecode image. This is not a suitable representation for the SOK-written VM's symbolic program descriptors: reusing it would conflate native bytecode closures with SOK-owned VM closures and couple the latter to the wrong dispatch path. The native value model's GC already traces ordinary closure environments and releases retained bytecode images, but a new private object kind would need its own explicit payload and tracing/release rules.

**Consequent architecture decision:** do not implement opaque SOK VM closures by (a) adding reserved dictionary fields, (b) reusing `SOK_OBJECT_CLOSURE`, or (c) adding a public builtin to the stable Python reference interpreter. The next prerequisite is a separately scoped experimental VM host boundary in both adapters. That boundary must provide private create/inspect/call operations for the SOK-owned VM closure and an authenticated VM bootstrap handle, while remaining unreachable through guest globals, module imports, dictionary reflection, and ordinary source functions. The native and Python adapters may use different internal mechanisms but must expose identical guest-observable behavior.

**Implementation sequencing after this audit:**
1. Specify the experimental host API and trusted-artifact verification source (immutable embedded artifact or pinned digest); decide how it is supplied by packaging/build, not by guest code.
2. Add a private execution context to the experimental SOK VM runner, with no changes to the stable reference interpreter's public API or ordinary source-function semantics.
3. Add paired native/Python tests proving that ordinary guest code cannot obtain the bootstrap handle or construct an authentic VM closure.
4. Only then add the opaque closure value representation and its adversarial/GC tests.
5. Integrate closure-owned source identity and the resolver capability after closure authenticity is proven.

This audit does not authorize runtime changes, public builtins, a general FFI, arbitrary filesystem access, `IMPORT` admission, or changes to Gate B1 / SOKBC v2 / the stable v0.1.0 compatibility matrix.

#### 3.9. Experimental VM host API and trusted-bootstrap boundary

This section selects the **private trusted-module environment plus host-only invocation** model for the experimental SOK-owned VM. It is a design contract, not authorization to implement it in this change.

**Trust root and artifact identity**
- The trusted VM artifact is the exact packaged `runtime/vm.sok` byte sequence (including its encoding and line endings). The host verifies its SHA-256 against an expected digest pinned outside the artifact itself.
- The expected digest must be supplied by a reviewed host build/package input (for example, a generated constant committed with the release/build metadata). It must not be calculated from the same mutable file at runtime and then accepted as its own expected value.
- A test may inject a test-only expected digest through a private harness API. That override is unavailable to ordinary CLI arguments, SOK source, environment variables, or guest modules in production mode.
- A missing, malformed, or mismatched digest fails closed with `TRUSTED_VM_ARTIFACT_INVALID`; no fallback to ordinary module loading or native VM dispatch is permitted.
- The trusted identity is a host-issued opaque token bound to the verified artifact digest and current runtime instance. A path, basename, module name, or guest-provided string is never a trust token.

**Private host API (conceptual; not language builtins)**
```text
trusted_vm = host.bootstrap_sok_vm(artifact_bytes, pinned_digest, runtime_instance)
result = host.invoke_sok_vm(trusted_vm, guest_program, guest_environment, execution_limits)
host.release_sok_vm(trusted_vm)

private_env = host.create_vm_private_environment(runtime_instance)
vm_closure = host.vm_closure_create(private_env, owner_program, prototype, lexical_environment, source_identity)
payload = host.vm_closure_inspect(private_env, vm_closure)
host.vm_closure_retain_source_identity(vm_closure, source_identity)
host.vm_closure_release_source_identity(vm_closure)

module = host.resolve_and_read_module(importer_source_identity, validated_module_name, resolver_session)
```

The names above describe host-internal operations, not callable SOK identifiers or a stable public ABI. Adapters may use different private implementation details. The observable contract and error categories must match.

**Bootstrap lifecycle**
1. The embedding host obtains the packaged artifact bytes and independently obtains the pinned expected digest.
2. The host verifies the digest before parsing, compiling, or executing any VM source. No code from an unverified artifact executes.
3. The host creates a private implementation environment containing only the narrow VM-internal primitives required by the SOK VM implementation. It is not inserted into the guest global environment.
4. The host evaluates the verified VM artifact in a trusted module environment whose parent is that private implementation environment. Ordinary modules continue to use their existing global parent and cannot request this mode.
5. The host retains the trusted VM entry-point handle privately and invokes it directly. It does not publish the handle, VM module environment, private parent, or internal primitives as guest bindings, exports, constants, or values.
6. The VM receives a separate guest program environment. Guest `LOAD`, dictionary operations, reflection, and imports operate only on guest-visible state; they cannot resolve names from the VM implementation's private environment.
7. Teardown revokes the trusted handle, closes associated resolver sessions, and releases private roots only after active VM frames and closures have either completed or been safely revoked.

**Private primitive access rules**
- Private primitives are resolved lexically only by functions defined in the verified VM implementation environment. They are not registered in public `BUILTIN_NAMES`, standard global environments, module registries, or ordinary import search paths.
- Ordinary source code that uses the same spelling receives the ordinary undefined-name behavior. Importing a same-named user module cannot obtain the trusted VM environment.
- The host invokes the VM entry point through a private embedding path; there is no guest-visible `call_trusted_vm`, `make_vm_closure`, `inspect_vm_closure`, or general host-call facility.
- The private primitive set is operation-specific: VM closure construction/inspection, owner-program descriptor retention, source-identity retention, and resolver invocation. It does not include arbitrary Python/C calls, filesystem APIs, process execution, network access, or generic FFI.
- VM-internal primitive calls validate the trusted VM handle and runtime-instance identity on every use. A stale, foreign-runtime, or revoked handle fails closed.

**Guest environment separation**
- `guest_environment` is never parented by `private_env` or the trusted VM module environment.
- Guest functions created by the guest program capture only guest lexical environments and the guest program descriptor/source identity supplied by the VM. They cannot capture VM implementation locals or private primitive bindings.
- VM implementation functions may access private primitives through their trusted lexical parent, but the VM must not return those function values or their environments to guest code.
- Diagnostics and output must not reveal artifact paths, pinned digests, private environment contents, resolver handles, or internal primitive names.

**Adapter obligations**
- Python: implement this in a private experimental host/VM adapter, not by adding names to `Interpreter.global_env` or changing stable `Function` semantics. Python underscore-prefixed modules are organization, not the security boundary; the actual boundary is that only host code retains and invokes the trusted entry point and guest SOK environments never receive private objects.
- Native C11: implement the private bootstrap and invocation path in internal host code, not through `BUILTIN_NAMES` or ordinary `LOAD`. The trusted entry point and private context must be rooted for the duration of execution; all new private values must participate in native GC and teardown rules.
- Both: reject guest attempts to access private primitive names, obtain trusted handles, or pass forged values as private handles. Paired conformance tests must prove the same guest-observable result.

**Stable error categories**
- `TRUSTED_VM_ARTIFACT_INVALID`: digest absent, malformed, or mismatched.
- `TRUSTED_VM_BOOTSTRAP_UNAVAILABLE`: adapter cannot create the required private execution boundary.
- `VM_PRIVATE_CAPABILITY_DENIED`: an untrusted or guest-originated caller attempts a private operation.
- `VM_PRIVATE_HANDLE_EXPIRED`: trusted handle or resolver session has been revoked or expired.
- `VM_CLOSURE_INVALID`: value is not an authentic closure owned by this VM/runtime instance.
- `IMPORT_CAPABILITY_UNAVAILABLE`: VM has no authorized resolver capability for this execution.

**Required boundary tests before opaque-closure implementation**
1. Correct pinned artifact bootstraps; one-byte artifact modification, absent digest, and wrong digest all fail before VM source executes.
2. Ordinary CLI execution of a copied or same-named `vm.sok` does not receive private capabilities.
3. Guest code cannot resolve private primitive names, inspect trusted module globals, import the trusted VM handle, or obtain it through a returned value.
4. A user module with the same basename/module name as the trusted VM remains an ordinary module and cannot shadow or impersonate the trusted artifact.
5. Guest program environment has no private parent; guest-defined functions cannot call or capture private primitives.
6. The host can invoke the trusted VM entry point, and only that entry point can create authentic SOK-owned VM closures.
7. Cross-runtime tests assert identical error categories and guest-visible outputs for all cases.
8. Revocation during active execution is deferred safely until frames unwind; post-revocation calls fail with `VM_PRIVATE_HANDLE_EXPIRED` and never dereference freed context.

**Implementation gate:** do not start opaque closure object changes until the private bootstrap boundary passes the paired tests above in both adapters. If either adapter cannot provide this boundary without exposing a public builtin or general FFI, stop and revise the architecture rather than weakening the isolation contract. This remains separate from S3D2A import implementation and does not authorize `IMPORT` admission.


#### 3.10. Host-bootstrap implementation audit — adapter split and native trust-root blocker

Audit baseline: repository `main` at commit `a20d882312bf6fee815731c1b4f114bde5927885`; this section records implementation feasibility, not a runtime change.

**Python execution boundary**

- `Environment(parent)` provides lexical parent isolation, and `Function` retains the environment in which it was created. This is a viable mechanism for a trusted VM implementation environment only if the host constructs and retains that environment directly.
- The stable `Interpreter.__init__` currently creates its own public `global_env`, registers the standard builtins there, and exposes no host-only trusted-module bootstrap or host-only entry-point invocation.
- `Interpreter.run(source, source_path)` always executes in `self.global_env`. Ordinary imports create module environments parented by that same public global environment. Therefore, merely evaluating `runtime/vm.sok` with `run()` cannot create the required private-parent boundary.
- A Python adapter must be a distinct experimental host component. It must own construction of the private environment, evaluate the verified VM source into that environment through a deliberately private execution path, retain the VM entry point outside SOK globals, and create guest environments with no parent edge to the private environment. Do not add a `trusted` flag to ordinary guest source or a private name to the public builtin registry.
- Python's `hashlib.sha256` is available in the standard library, so the digest calculation itself introduces no third-party dependency. This does not solve how the expected digest is reviewed, pinned, and distributed.

**Native C11 execution boundary**

- The existing native public embedding API in `sok_vm.h` executes native bytecode programs. `SokVMImportFn` and `SokVMFileCapability` belong to that native bytecode VM; neither is a private execution API for the SOK-written symbolic VM.
- The current CLI owns module loading in `sok_main.c`. Its ordinary run path creates a global environment, compiles source to native bytecode, and invokes the native bytecode VM. The SOK-written `runtime/vm.sok` is therefore currently an ordinary guest program when exercised by the native test harness.
- The C11 value model has a native bytecode closure object and GC support, but no distinct SOK-written-VM private value or trusted VM handle. The native bytecode closure must not be repurposed.
- `runtime/native/Makefile` currently links the runtime with `-lm`; no SHA-256 or cryptographic provider is declared. A C11 adapter cannot claim to verify the pinned artifact until the project chooses and tests a digest provider that is available on every supported build target. Calling an external `sha256sum` process is not an acceptable substitute: it adds ambient process execution, platform dependence, and a second trust boundary.
- Before native implementation, choose one reviewed strategy: (a) an explicitly accepted cryptographic library dependency with documented minimum versions and CI coverage, or (b) a small, independently reviewed SHA-256 implementation with published test vectors and sanitizer coverage. Do not silently introduce OpenSSL or write unreviewed cryptographic code as part of the adapter patch.
- Native bootstrap also needs an internal host path to create the trusted implementation environment, compile/execute the VM source in that environment, retain its entry point, and invoke it with a separate guest environment. The current public `sok_vm_execute_in_environment_with_capabilities` signature does not provide that SOK-written-VM operation.

**Sequencing decision**

The original paired-adapter requirement remains the final acceptance gate, but implementation should be staged to avoid a false claim of parity:

1. Resolve the native SHA-256 provider and private environment/invocation design in a short C11 host-boundary decision record. No source code is changed while either choice is unresolved.
2. Implement the Python experimental adapter and its host/guest isolation tests in a separate PR. These tests prove only the Python adapter; they do not satisfy the paired gate.
3. Implement the C11 adapter using the reviewed digest strategy and a distinct private execution path. Do not route SOK-owned VM `IMPORT` through `SokVMImportFn`.
4. Add paired tests for digest failure, guest isolation, handle revocation, and host-only invocation. Only after both adapters pass may opaque SOK VM closure implementation begin.

**Explicit non-goals for this stage:** no changes to the stable Python reference interpreter's public semantics, native bytecode import behavior, `runtime/vm_source_pipeline.sok` opcode admission, SOKBC v2, Gate B1, or the v0.1.0 compatibility matrix. No `IMPORT` implementation and no closure representation changes are included.
